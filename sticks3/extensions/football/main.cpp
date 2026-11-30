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

namespace football {
namespace {
Pet pet;
enum Icon : uint8_t { PASTA, TRAIN, REST, CHEER, BALL, BACK };
enum Screen { HATCH, NAME, HOME, PLAY, COUNTDOWN, GAME, RESULT, UPDATING };
constexpr int FOOT = 173;
constexpr int NAME_COUNT = sizeof NAMES / sizeof NAMES[0];
Timed restFace;

void titleAt(const char *text, int y) {
  c.setFont(font::title());
  c.setTextDatum(middle_center);
  c.setTextColor(CHALK);
  c.drawString(tr(text), W / 2, y);
}

void badge(int x, int y, uint16_t color) {
  c.fillRoundRect(x - 7, y - 8, 15, 12, 3, color);
  c.fillTriangle(x - 6, y + 2, x + 6, y + 2, x, y + 8, color);
  drawStar(c, x, y - 1, 4, DARK);
}

void ribbon(const char *title) {
  c.fillRect(0, 0, W, 31, NAVY);
  badge(16, 16, LIME);
  {
    font::Box box(24, 0, W - 24, 31);
    titleAt(title, 15);
  }
  drawBattery(c, W - 24, 11, battery, charging);
}

void picker(uint8_t icon, const char *label, int selected, int count) {
  c.fillRect(0, 179, W, H - 179, NAVY);
  centered(c, T("A: pick   B: next"), W / 2, 188, MIST);
  c.fillRoundRect(5, 199, W - 10, 28, 7, PANEL_BLUE);
  const int x = 21, y = 213;
  if (icon == PASTA) {
    c.fillEllipse(x, y + 1, 11, 7, CHALK);
    c.fillEllipse(x, y, 8, 4, GOLDEN);
    c.drawLine(x - 4, y + 2, x + 4, y - 2, FOX_SHADE);
  } else if (icon == TRAIN) {
    skillIcon(c, x, y, FOX);
  } else if (icon == REST) {
    energyIcon(c, x, y, LIME);
  } else if (icon == CHEER) {
    spiritIcon(c, x, y, rgb(255, 157, 179));
  } else if (icon == BACK) {
    drawBackIcon(c, x, y);
  } else if (!stickpets::registry.drawIcon(c, icon, x, y)) {
    drawBall(c, x, y, 9);
  }
  drawPickerLabel(195, label, selected, count);
}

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
    }
    if (in.a) {
      pet.naming = false;
      save();
      go(home);
      say(T("Let's play!"), 1200);
    }
  }
  void draw() override {
    drawPracticePitch(c);
    ribbon(T("New rookie"));
    c.fillRoundRect(10, 49, 115, 27, 9, NAVY);
    {
      font::Box box(10, 49, 125, 76);
      titleAt(T("Pick a name"), 62);
    }
    drawFox(c, W / 2, FOOT, 0.91f, READY);
    picker(CHEER, pet.name(), choice, NAME_COUNT);
  }
} namePicker;

struct Hatch : Scene {
  Hatch() : Scene(HATCH) {}
  void enter() override { shakes = 0; }
  void update(float) override {
    if (!in.shake && !in.a) return;
    if (++shakes < 12) {
      sound.play(jingle::chirp);
      return;
    }
    life::hatch(pet, now(), rules);
    pet.naming = true;
    save();
    sound.play(jingle::hatch);
    go(namePicker);
  }
  void draw() override {
    drawPracticePitch(c);
    ribbon(T("Kickoff!"));
    c.fillRoundRect(14, 49, 107, 25, 8, NAVY);
    {
      font::Box box(14, 49, 121, 74);
      centered(c, T("TOUCHLINE CLUB"), W / 2, 61, LIME);
    }
    drawEgg(c, min(shakes, 11));
    c.fillRect(0, 182, W, H - 182, NAVY);
    {
      font::Box box(0, 182, W, 210);
      titleAt(T("Shake the egg!"), 196);
    }
    for (int i = 0; i < 12; i++) c.fillRoundRect(10 + i * 10, 210, 5, 6, 2, i < shakes ? LIME : PANEL_BLUE);
    font::Box box(0, 216, W, H);
    centered(c, T("A works too"), W / 2, 229, MIST);
  }
  int shakes = 0;
} hatch;

const games::PlayEntry GAMES[] = {
  // Game, picker label, icon, saved best score, optional on-result effect
  {penalty, T("Penalty"),    BALL, &pet.bestPenalty, [](int score) { pet.skill = min(100.0f, pet.skill + 8 + score); }},
  {keepy,   T("Keepy-uppy"), BALL, &pet.bestKeepy,   [](int score) { pet.spirit = min(100.0f, pet.spirit + 8 + score); }},
};

void drawMatchTitle(const char *title) {
  c.fillRect(0, 0, W, 30, NAVY);
  font::Box box(0, 0, W, 30);
  titleAt(title, 15);
}

void drawMatchCountdown(const games::Game &game) {
  const auto &text = game.text;
  drawCountdown(text.title, text.help, T("Hold B to leave"));
  drawMatchTitle(text.title);
  centered(c, text.controls, W / 2, 93, LIME);
}

void drawMatchResult();
games::PlayFlow play({PLAY, COUNTDOWN, GAME, RESULT}, pet, home, GAMES, sizeof GAMES / sizeof GAMES[0], {
  BACK, picker, drawMatchResult, nullptr, drawMatchCountdown,
  true,  // hold B to leave
  true,  // no button clicks over match sounds
});

void drawMatchResult() {
  drawMatchTitle(play.current().game.text.title);
  drawFox(c, W / 2, 217, 0.57f, READY, static_cast<Form>(pet.form));
  centered(c, T("A or B: home"), W / 2, 231);
}

float foxScale() { return pet.stage == ROOKIE ? 0.91f : pet.stage == STRIKER ? 1.0f : 1.08f; }

void highPaw() {
  stickpets::cuddle();
  say(T("High paw!"), 850);
}

bool needBubble(M5Canvas &c, uint8_t mood, int x, int y) {
  // Draw the bottle, cone or heart at its real centre instead of doubling a bar icon.
  for (int i = 0; i < rules.moodCount; i++) {
    const auto &rule = rules.moods[i];
    if (rule.mood.id != mood || !rule.need || !rule.need->icon) continue;
    rule.need->icon(c, x, y, rule.need->color);
    return true;
  }
  return false;
}

// Let training and cheering share the bounce without adding another care reward.
stickpets::HomeLife homeLife(pet, rules, {.hop = 4, .love = highPaw, .bounce = [] {}, .bubble = needBubble});

void drawHomePitch() {
  drawPracticePitch(c);
  stickpets::registry.drawRoom(c, pet);
  ribbon(pet.name());
  uint16_t tag = pet.stage == ADULT && pet.form == LEGEND ? LIME : NAVY;
  c.fillRoundRect(24, 34, 87, 20, 8, tag);
  {
    font::Box box(24, 34, 111, 54);
    centered(c, life::stageName(pet, rules), W / 2, 44, tag == LIME ? DARK : CHALK);
  }

  const auto &mood = life::mood(pet, rules);
  const int x = homeLife.x(), foot = FOOT - homeLife.lift();
  const Mood face = homeLife.loving() ? READY : pet.asleep || restFace.left() ? TIRED : static_cast<Mood>(mood.id);
  drawBall(c, max(120, x + int(38 * foxScale()) + 10), 170, 9);  // nudged along when the fox comes close
  drawFox(c, x, foot, foxScale(), face, static_cast<Form>(pet.form), homeLife.blinking(), homeLife.walk());
  stickpets::registry.drawWorn(c, x, foot, 1);
  homeLife.draw(c, FOOT);
  if (saying.left()) drawBubble(c, said.c_str(), x, 88);
  else if (!homeLife.showing() && !homeLife.bouncing()) {
    c.fillRoundRect(8, 69, W - 16, 22, 8, CHALK);
    font::Box box(8, 69, W - 8, 91);
    centered(c, mood.text, W / 2, 80, DARK);
  }
}

void pasta(Pet &p) {
  p.energy = min(100.0f, p.energy + 32);
  say(T("Yum, pasta!"));
  sound.play(jingle::crunch);
  save();
}
void train(Pet &p) {
  p.energy -= 8;
  p.skill = min(100.0f, p.skill + 28);
  say(T("Quick feet!"));
  homeLife.bounce();
  save();
}
void rest(Pet &p) {
  p.energy = min(100.0f, p.energy + 24);
  say(T("Water break!"));
  restFace.start(1800);
  sound.play(jingle::stir);
  save();
}
void cheer(Pet &p) {
  p.spirit = min(100.0f, p.spirit + 34);
  say(T("Go, team!"));
  homeLife.bounce();
  sound.play(jingle::star);
  save();
}
const char *needRest(const Pet &p) { return p.energy < 12 ? T("Rest, then train!") : nullptr; }

const life::Action MENU[] = {
  {"feed", T("Pasta"), PASTA, nullptr, pasta},
  {"train", T("Train"), TRAIN, nullptr, train, needRest},
  {"rest", T("Rest"), REST, nullptr, rest},
  {"cheer", T("Cheer"), CHEER, nullptr, cheer},
  {"play", T("Play"), BALL, &play},
};
stickpets::HomeMenu menu(MENU, sizeof MENU / sizeof MENU[0]);

void Home::update(float dt) {
  homeLife.touches.left = max(35, int(38 * foxScale()));
  homeLife.touches.right = W - int(49 * foxScale());  // the tail needs more room than the nose
  homeLife.update(dt);
  if (menuOpen) {
    if (in.b) choice = (choice + 1) % menu.count();
    if (in.a) life::runAction(menu[choice], pet), menuOpen = false;
    if (in.holdA || in.holdB) menuOpen = false;
  } else if (in.b) {
    menuOpen = true;
    choice = 0;
  }
}

void Home::draw() {
  drawHomePitch();
  if (menuOpen) {
    const auto &item = menu[choice];
    picker(item.icon, item.label, choice, menu.count());
  } else {
    c.fillRect(0, 182, W, H - 182, NAVY);
    for (int i = 0; i < rules.needCount; i++) {
      const auto &need = rules.needs[i];
      int x = 8 + 42 * i;
      font::Box box(x - 4, 183, x + 38, 204);
      centered(c, need.name, x + 17, 194, need.color);
      drawBar(c, x, 204, 35, pet.*need.field, need.color);
    }
    c.drawFastHLine(8, 218, W - 16, PANEL_BLUE);
    font::Box box(0, 219, W, H);
    centered(c, T("A: pat   B: menu"), W / 2, 229, MIST);
  }
}

UpdatingScene updating(UPDATING, home);

void shiftClock(uint32_t, uint32_t shift) {
  if (pet.born && pet.born < CLOCK_REAL) pet.born += shift;
  if (pet.last && pet.last < CLOCK_REAL) pet.last += shift;
}
void tick(uint32_t clock) {
  if (!pet.stage || pet.naming || clock < pet.last + 60) return;
  const auto old = life::catchUp(pet, clock, rules);
  if (pet.stage != old) {
    if (scene == &home) {
      say(pet.stage == ADULT ? T("All grown up!") : T("New kit day!"), 3000);
      sound.play(jingle::levelUp);
    }
    save();
  }
}
void formatState(char *text, size_t size) {
  snprintf(text, size, "stage %s name %s mood %s energy %.0f skill %.0f spirit %.0f stars %u penalty %u keepy %u care %.0f%%\n",
           life::stageName(pet, rules), pet.name(), pet.stage ? life::mood(pet, rules).text : "Unhatched",
           pet.energy, pet.skill, pet.spirit, (unsigned)pet.stars, (unsigned)pet.bestPenalty, (unsigned)pet.bestKeepy,
           life::careScore(pet) * 100);
  if (scene->id == COUNTDOWN || scene->id == GAME || scene->id == RESULT) {
    const size_t used = strlen(text);
    const auto &g = play.current().game;
    snprintf(text + used, size - used, "round %s score %d\n", g.text.title, scene->id == COUNTDOWN ? 0 : g.score);
  }
}
}  // namespace
}  // namespace football

namespace stickpets {

void drawPet(M5Canvas &c, int x, int foot, float size, Expression e) {
  constexpr Mood moods[] = {READY, READY, FLAT, RUSTY, TIRED};
  Mood face = moods[static_cast<uint8_t>(e)];
  football::drawFox(c, x, foot, football::foxScale() * size, face, static_cast<Form>(football::pet.form));
}

Anchor petHead(int x, int foot, float size) {
  float s = football::foxScale() * size;
  return {x, foot - int(roundf(40 * s)) - int(roundf(21 * s)), int(roundf(60 * s))};
}

void reward(Reward kind, float amount) {
  auto &pet = football::pet;
  float &need = kind == Reward::FUN ? pet.spirit : pet.energy;  // pasta and rest both restore energy
  need = constrain(need + amount, 0.0f, 100.0f);
}

}  // namespace stickpets

void setup() {
  using namespace football;
  beginDevice(home, {[] { pet.save(); }, shiftClock, tick, [] { play.leaveScene(); }});
  pet.load();
  beginClock(pet.last);
  tick(now());
  sound.begin(pet.volume);
  readPower();
  if (!pet.stage) go(hatch);
  else if (pet.naming) go(namePicker);
  else go(home);
  beginWeb(updating, formatState);
}

void loop() { runFrame(football::updating); }
