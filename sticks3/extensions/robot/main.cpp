#include "creature.h"
#include "games.h"

#include "engine/engine.h"
#include "engine/input.h"
#include "engine/screens.h"
#include "engine/web.h"
#include "games/play.h"
#include "life/actions.h"
#include "stickpets/home_life.h"
#include "stickpets/look.h"
#include "stickpets/registry.h"

// life::Action leaves these icon IDs and their art to the pet.
enum Icon : uint8_t { CHARGE_ICON, OIL_ICON, BUG_ICON, PLAY_ICON, BEEP_ICON, PATH_ICON, BACK_ICON };

namespace {
Pet pet;
enum Screen { HATCH, NAME, HOME, PLAY, COUNTDOWN, GAME, RESULT, DEBUG, UPDATING };
constexpr int FOOT = 176, MENU_Y = 188;
constexpr int NAME_COUNT = sizeof NAMES / sizeof NAMES[0];
constexpr int BUG_COUNT = 6, HATCH_SHAKES = 12;
constexpr Note powerUp[] = {{440, 55}, {660, 60}, {880, 130}, {0, 0}};

void drawHeader(const char *name, bool showStars = false) {
  c.fillRect(0, 0, W, 30, STEEL);
  c.drawFastHLine(0, 29, W, RIM);
  {
    font::Box box(0, 0, showStars ? 99 : W, 30);
    const lgfx::IFont *face = font::title();
    c.setFont(face);
    if (c.textWidth(tr(name)) > (showStars ? 94 : W - 14)) face = font::body();
    robotText(c, name, 15, PAPER, face, showStars ? 52 : W / 2);
  }
  if (showStars) {
    drawStar(c, 104, 15, 5, HONEY);
    char total[6];
    snprintf(total, sizeof total, "%u", (unsigned)pet.stars);
    font::Box box(109, 0, W, 30);
    robotText(c, total, 15, HONEY, font::small(), 120);
  }
}

void drawIcon(Icon icon, int x, int y) {
  switch (icon) {
    case CHARGE_ICON: batteryIcon(c, x, y, MINT); break;
    case OIL_ICON: oilIcon(c, x, y, HONEY); break;
    case BUG_ICON: drawBug(c, x, y, PEACH); break;
    case PLAY_ICON: drawPlayIcon(c, x, y); break;
    case BEEP_ICON: c.fillCircle(x, y, 6, MINT); break;
    case PATH_ICON: c.fillTriangle(x + 7, y, x - 5, y - 6, x - 5, y + 6, HONEY); break;
    case BACK_ICON: drawBackIcon(c, x, y); break;
    default: stickpets::registry.drawIcon(c, icon, x, y); break;
  }
}

void drawPicker(const char *label, Icon icon, int index, int count, const char *hint = T("A: choose   B: next")) {
  c.fillRect(0, MENU_Y, W, H - MENU_Y, SHADOW);
  c.fillRoundRect(4, MENU_Y + 2, W - 8, 27, 6, STEEL);
  drawIcon(icon, 20, MENU_Y + 15);
  {
    font::Box box(36, MENU_Y + 2, W - 4, MENU_Y + 29);
    label = tr(label);
    font::fit(c, label, W - 42, {font::title(), font::body()});
    c.setTextDatum(middle_left);
    c.setTextColor(PAPER);
    c.drawString(label, 36, MENU_Y + 15);
  }
  for (int i = 0; i < count; i++) c.fillCircle(W / 2 + 8 * i - 4 * (count - 1), 223, 2, i == index ? MINT : RIM);
  font::Box box(0, 226, W, H);
  robotText(c, hint, 234, FAINT, font::small());
}

float bodySize() { return pet.stage == ADULT ? 1.15f : pet.stage == ROOKIE ? 1.0f : .83f; }
Form bodyForm() { return static_cast<Form>(pet.form); }

struct Home : Scene {
  Home() : Scene(HOME) {}
  void update(float dt) override;
  void draw() override;
} home;

struct Name : Scene {
  Name() : Scene(NAME) {}
  void enter() override {
    for (int i = 0; i < NAME_COUNT; i++) if (strcmp(pet.name(), NAMES[i]) == 0) choice = i;
  }
  void update(float) override {
    if (in.b) {
      choice = (choice + 1) % NAME_COUNT;
      pet.setName(NAMES[choice]);
      save();
    } else if (in.a) {
      pet.naming = false;
      save();
      go(home);
    }
  }
  void draw() override {
    if (scene == &home) return home.draw();
    drawWorkshop(c);
    drawHeader(T("Robot Buddy"));
    robotText(c, T("Pick a name"), 61, PAPER, font::title());
    drawRobot(c, W / 2, FOOT, bodySize(), HAPPY, bodyForm());
    drawPicker(pet.name(), CHARGE_ICON, choice, NAME_COUNT, T("A: pick   B: next"));
  }
} namePicker;

struct Hatch : Scene {
  Hatch() : Scene(HATCH) {}
  int jolts = 0;
  void enter() override { jolts = 0; }
  void update(float) override {
    if (!(in.shake || in.a) || ++jolts < HATCH_SHAKES) return;
    life::hatch(pet, now(), rules);
    pet.naming = true;
    save();
    sound.play(jingle::hatch);
    go(namePicker);
  }
  void draw() override {
    if (scene == &namePicker) return namePicker.draw();
    drawWorkshop(c);
    drawHeader(T("Robot Buddy"));
    robotText(c, T("Wake the pod!"), 58, PAPER, font::title());
    drawPod(c, jolts);
    c.fillRect(0, MENU_Y, W, H - MENU_Y, SHADOW);
    for (int i = 0; i < HATCH_SHAKES; i++) c.fillRoundRect(10 + i * 10, 198, 5, 7, 2, i < jolts ? MINT : RIM);
    font::Box box(0, 205, W, H);
    robotText(c, T("Shake or tap A"), 224, PAPER);
  }
} hatch;

struct Debug : Scene {
  Debug() : Scene(DEBUG) {}
  int bugsOut = 0;
  unsigned long jiggleAt = 0;
  void enter() override { bugsOut = 0; jiggleAt = 0; }
  void update(float) override {
    if (in.holdA || in.holdB || in.b) return go(home);
    if (!(in.shake || in.a)) return;
    jiggleAt = frameAt;
    if (++bugsOut < BUG_COUNT) return sound.play(jingle::splash);
    pet.fun = min(100.0f, pet.fun + 35);
    save();
    go(home);
    say(T("Bug-free!"));
    sound.play(powerUp);
  }
  void draw() override {
    if (scene == &home) return home.draw();
    drawWorkshop(c);
    drawHeader(T("Shake out bugs"));
    int jitter = jiggleAt && frameAt - jiggleAt < 200 ? (bugsOut % 2 ? 4 : -4) : 0;
    drawRobot(c, W / 2 + jitter, FOOT, bodySize(), bugsOut ? HAPPY : SQUEAKY, bodyForm());
    for (int i = 0; i < BUG_COUNT; i++) {
      int x = 17 + i * 20;
      c.drawRoundRect(x - 8, 46, 17, 17, 4, RIM);
      if (i < bugsOut) spark(c, x, 54, 4, MINT);
      else drawBug(c, x, 54, PEACH);
    }
    c.fillRect(0, MENU_Y, W, H - MENU_Y, SHADOW);
    font::Box box(0, MENU_Y, W, H);
    robotText(c, T("Shake or tap A"), 208);
    robotText(c, T("B: back"), 231, FAINT, font::small());
  }
} debug;

const games::PlayEntry GAMES[] = {
  {beepSequence, T("Beep Sequence"), BEEP_ICON, &pet.bestBeep},
  {codePath,     T("Code Path"),     PATH_ICON, &pet.bestPath},
};

games::PlayFlow play({PLAY, COUNTDOWN, GAME, RESULT}, pet, home, GAMES, sizeof GAMES / sizeof GAMES[0], {
  BACK_ICON,
  [](uint8_t icon, const char *label, int index, int count) {
    drawWorkshop(c);
    stickpets::registry.drawRoom(c, pet);
    drawHeader(T("Play"), true);
    robotText(c, T("Pick a game"), 64, FAINT);
    drawRobot(c, W / 2, FOOT, bodySize(), HAPPY, bodyForm());
    drawPicker(label, static_cast<Icon>(icon), index, count);
  },
  [] {
    drawHeader(play.current().game.text.title);
    drawRobot(c, W / 2, 222, .70f, HAPPY, bodyForm());
    robotText(c, T("A or B: home"), 234, PAPER, font::small());
  },
  [](Pet &p, int stars) { p.stars = min(999, p.stars + stars); p.fun = min(100.0f, p.fun + 25); },
  [](const games::Game &game) {
    if (scene == &home) return home.draw();
    drawCountdown(game.text.title, game.text.help, game.text.controls);
    drawHeader(game.text.title);
  },
  true,  // holdBLeaves
  true,  // quietButtons
});

void charge(Pet &p) {
  p.charge = 100;
  say(T("Charged up!"));
  sound.play(powerUp);
  save();
}

void oil(Pet &p) {
  p.oil = 100;
  say(T("No squeaks!"));
  sound.play(jingle::splash);
  save();
}

const life::Action MENU[] = {
  {"charge", T("Charge"), CHARGE_ICON, nullptr, charge},
  {"oil", T("Oil"), OIL_ICON, nullptr, oil},
  {"debug", T("Shake out bugs"), BUG_ICON, &debug},
  {"play", T("Play"), PLAY_ICON, &play},
  {"back", T("Back"), BACK_ICON, &home},
};
stickpets::HomeMenu menu(MENU, sizeof MENU / sizeof MENU[0]);

void hello() {
  stickpets::cuddle();
  say(T("Beep boop!"), 900);
}

bool needBubble(M5Canvas &c, uint8_t mood, int x, int y) {
  // The bar icons are drawn round their centre, so draw them directly in the bubble.
  if (mood == LOW_BATTERY) batteryIcon(c, x, y, SCREEN);
  else if (mood == SQUEAKY) oilIcon(c, x, y + 1, rgb(214, 150, 40));
  else if (mood == BORED) drawPlayIcon(c, x, y);
  else return false;
  return true;
}

stickpets::HomeLife homeLife(pet, rules, {.hop = 5, .love = hello, .bubble = needBubble});

void Home::update(float dt) {
  // Leave room for the adult's bigger shell and the gold form's sparks.
  int margin = max(35, int((bodyForm() == SHINY ? 43 : 37) * bodySize()) + 5);
  homeLife.touches.left = margin;
  homeLife.touches.right = W - margin;
  homeLife.update(dt);
  if (menuOpen) {
    if (in.b) choice = (choice + 1) % menu.count();
    if (in.holdA || in.holdB) menuOpen = false;
    else if (in.a) {
      menuOpen = false;
      life::runAction(menu[choice], pet);
    }
  } else if (in.b) {
    menuOpen = true;
    choice = 0;
  }
}

void Home::draw() {
  if (scene == &play) return;  // Robot's Play picker paints the whole workshop.
  if (scene != this) return scene->draw();
  const auto &mood = life::mood(pet, rules);
  drawWorkshop(c);
  stickpets::registry.drawRoom(c, pet);
  drawHeader(pet.name(), true);
  const char *stage = life::stageName(pet, rules);
  c.setFont(font::body());
  const int badge = max(68, int(c.textWidth(tr(stage))) + 16);
  const int badgeLeft = (W - badge) / 2;
  c.fillRoundRect(badgeLeft, 33, badge, 18, 6, STEEL);
  {
    font::Box box(badgeLeft, 33, badgeLeft + badge, 51);
    robotText(c, stage, 42, MINT);
  }
  const int x = homeLife.x(), foot = FOOT - homeLife.lift();
  const Mood face = pet.asleep ? LOW_BATTERY : homeLife.loving() ? HAPPY : static_cast<Mood>(mood.id);
  const float lean = !pet.asleep && !menuOpen && fabsf(in.tilt) > 0.5f ? in.tilt : homeLife.walk() * .4f;
  drawRobot(c, x, foot, bodySize(), face, bodyForm(), homeLife.blinking(), lean);
  stickpets::registry.drawWorn(c, x, foot, 1);
  homeLife.draw(c, FOOT);
  if (saying.left()) drawBubble(c, said.c_str(), x, 83);
  else if (!homeLife.showing() && !homeLife.bouncing()) robotText(c, mood.text, 69, PAPER);
  if (menuOpen) {
    const auto &item = menu[choice];
    drawPicker(item.label, static_cast<Icon>(item.icon), choice, menu.count());
  } else {
    c.fillRect(0, MENU_Y, W, H - MENU_Y, SHADOW);
    for (int i = 0; i < rules.needCount; i++) {
      const auto &need = rules.needs[i];
      int x = 7 + i * 43;
      font::Box box(x - 5, MENU_Y, x + 39, 213);
      robotText(c, need.name, 201, need.color, font::body(), x + 17);
      drawBar(c, x, 213, 35, pet.*need.field, need.color);
    }
    font::Box box(0, 218, W, H);
    robotText(c, T("A: hello   B: menu"), 233, FAINT, font::small());
  }
}

UpdatingScene updating(UPDATING, home);

void shiftClock(uint32_t, uint32_t shift) {
  if (pet.born && pet.born < CLOCK_REAL) pet.born += shift;
  if (pet.last && pet.last < CLOCK_REAL) pet.last += shift;
}

void tick(uint32_t clock) {
  if (!pet.stage || pet.naming || clock < pet.last + 60) return;
  uint8_t before = life::catchUp(pet, clock, rules);
  if (pet.stage != before) {
    save();
    if (scene == &home) {
      say(pet.stage == ADULT ? T("All grown up!") : T("I grew!"), 1800);
      sound.play(jingle::levelUp);
    }
  }
}

void formatState(char *text, size_t size) {
  const char *mood = pet.stage ? life::mood(pet, rules).text : "Unhatched";
  const auto &game = play.current().game;
  snprintf(text, size,
           "stage %s name %s mood %s battery %.0f oil %.0f fun %.0f stars %u bestBeep %u bestPath %u game %s score %d bugs %d\n",
           life::stageName(pet, rules), pet.name(), mood, pet.charge, pet.oil, pet.fun, unsigned(pet.stars),
           unsigned(pet.bestBeep), unsigned(pet.bestPath), game.text.title, game.score, debug.bugsOut);
}
}  // namespace

namespace stickpets {

void drawPet(M5Canvas &c, int x, int foot, float size, Expression e) {
  constexpr Mood moods[] = {HAPPY, HAPPY, BORED, GLITCHY, LOW_BATTERY};
  Mood face = moods[static_cast<uint8_t>(e)];
  drawRobot(c, x, foot, bodySize() * size, face, bodyForm());
}

Anchor petHead(int x, int foot, float size) {
  float s = bodySize() * size;
  // The antenna is centred on top of the head shell.
  return {x, int(foot - 73 * s) + int(15 * s), int(60 * s)};
}

void reward(Reward kind, float amount) {
  float &need = kind == Reward::FUN ? pet.fun : kind == Reward::FOOD ? pet.oil : pet.charge;
  need = constrain(need + amount, 0.0f, 100.0f);
}

}  // namespace stickpets

void setup() {
  beginDevice(home, {[] { pet.save(); }, shiftClock, tick, [] { play.leaveScene(); }});
  pet.load();
  beginClock(pet.last);
  sound.begin(pet.volume);
  readPower();
  if (!pet.stage) go(hatch);
  else if (pet.naming) go(namePicker);
  else go(home);
  tick(now());
  beginWeb(updating, formatState);
}

void loop() { runFrame(updating); }
