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

namespace dinosaur {
Pet pet;
enum Icon : uint8_t { FERN_ICON, TRACK_ICON, NEST_ICON, PLAY_ICON, ROAR_ICON, EGG_ICON, BACK_ICON };
enum Screen { HATCH, NAME, HOME, PLAY, COUNTDOWN, GAME, RESULT, UPDATING };
enum Reaction { NONE, MUNCH, STOMP, NAP, PET };
constexpr int FOOT = 174, MENU_Y = 193;
constexpr int NAME_COUNT = sizeof NAMES / sizeof NAMES[0];
Reaction reaction = NONE;

void title(const char *text) {
  c.fillRect(0, 0, W, 30, BASALT);
  c.drawFastHLine(0, 29, W, THISTLE);
  font::Box box(0, 0, W, 29);
  label(c, text, W / 2, 14, PARCHMENT, true);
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
    if (in.b) choice = (choice + 1) % NAME_COUNT, pet.setName(NAMES[choice]), save();
    if (in.a) pet.naming = false, save(), go(home);
  }
  void draw() override {
    hollow(c);
    title(T("Hello, dino!"));
    label(c, T("Pick a name"), W / 2, 63, BASALT, true);
    drawDino(c, W / 2, FOOT, dinoSize(pet), PLAIN, HAPPY);
    c.fillRect(0, 180, W, H - 180, BASALT);
    {
      font::Box box(0, 180, W, MENU_Y + 3);
      label(c, T("A: pick  B: next"), W / 2, 187, PARCHMENT);
    }
    drawPickerFrame(MENU_Y);
    egg(c, 22, MENU_Y + 18, 0.34f);
    drawPickerLabel(MENU_Y, pet.name(), choice, NAME_COUNT);
  }
} namePicker;

struct Hatch : Scene {
  Hatch() : Scene(HATCH) {}
  int shakes = 0;
  void enter() override { shakes = 0; }
  void update(float) override {
    if (!in.shake) return;
    if (++shakes < 12) return sound.play(jingle::click);
    life::hatch(pet, now(), rules);
    pet.naming = true;
    save();
    sound.play(jingle::hatch);
    go(namePicker);
  }
  void draw() override {
    hollow(c);
    title(T("Fern Hollow"));
    label(c, T("Dino egg"), W / 2, 53, BASALT, true);
    label(c, shakes >= 8 ? T("It's cracking!") : T("What's inside?"), W / 2, 74);
    hatchNest(c, shakes);
    c.fillRect(0, MENU_Y, W, H - MENU_Y, BASALT);
    {
      font::Box box(0, MENU_Y, W, 225);
      label(c, T("Shake to hatch"), W / 2, 207, PARCHMENT, true);
    }
    for (int i = 0; i < 12; ++i) c.fillCircle(18 + 9 * i, 227, 2, i < shakes ? WHEAT : THISTLE);
  }
} hatch;

const games::PlayEntry GAMES[] = {
  {dinoRoar,    T("Dino Roar"),    ROAR_ICON, &pet.bestRoar},
  {volcanoDash, T("Volcano Dash"), EGG_ICON,  &pet.bestDash},
};

void drawPicker(uint8_t icon, const char *text, int index, int count, const char *hint) {
  c.fillRect(0, 180, W, H - 180, BASALT);
  {
    font::Box box(0, 180, W, MENU_Y + 3);
    label(c, hint, W / 2, 187, PARCHMENT);
  }
  drawPickerFrame(MENU_Y);
  int y = MENU_Y + 18;
  switch (icon) {
    case FERN_ICON: fern(c, 21, y, 2, LICHEN); break;
    case TRACK_ICON: track(c, 22, y, 2, SALMON); break;
    case NEST_ICON: crescent(c, 22, y, 9, PERIWINKLE, PANEL_HI); break;
    case PLAY_ICON: drawPlayIcon(c, 22, y); break;
    case ROAR_ICON: drawStar(c, 22, y, 10, WHEAT); break;
    case EGG_ICON: egg(c, 22, y, 0.34f); break;
    case BACK_ICON: drawBackIcon(c, 22, y); break;
    default: stickpets::registry.drawIcon(c, icon, 22, y); break;
  }
  drawPickerLabel(MENU_Y, text, index, count);
}

void drawPlayPicker(uint8_t icon, const char *text, int index, int count) {
  drawPicker(icon, text, index, count, T("A: pick  B: next"));
}
void drawDinoCountdown(const games::Game &game) {
  bool roar = &game == &dinoRoar;
  drawCountdown(game.text.title, roar ? T("Soft roars!") : game.text.help, game.text.controls);
  title(game.text.title);
  label(c, roar ? T("Or tap A") : T("Dodge the rocks"), W / 2, 93, PERIWINKLE);
}
void drawDinoResult();
games::PlayFlow play({PLAY, COUNTDOWN, GAME, RESULT}, pet, home, GAMES, sizeof GAMES / sizeof GAMES[0], {
  BACK_ICON, drawPlayPicker, drawDinoResult,
  [](Pet &p, int stars) { p.stars = min(999, p.stars + stars); p.stomp = min(100.0f, p.stomp + 20); },
  drawDinoCountdown, true, true,  // both games can be left with Hold B; clicks shouldn't interrupt the mic
});
void drawDinoResult() {
  title(play.current().game.text.title);
  drawDino(c, W / 2, 220, 0.48f, static_cast<Form>(pet.form), HAPPY);
  label(c, T("A or B: home"), W / 2, 232, PARCHMENT);
}

void react(Reaction r, const char *line, int ms = 1900) {
  reaction = r;
  say(line, ms);
}
// Fill a need; write the save only when it changed, so tapping a full meter doesn't wear the flash.
void fill(float &need, float amount) {
  float before = need;
  need = min(100.0f, need + amount);
  if (need != before) save();
}
void munch(Pet &p) {
  react(MUNCH, T("Crunch!"));
  sound.play(jingle::crunch);
  fill(p.food, 38);
}
void petDino() {
  react(PET, T("Hello, you!"));
  fill(pet.stomp, 2);
}
void thump() {
  if (!saying.left()) react(STOMP, T("Thump!"));
}

bool needBubble(M5Canvas &c, uint8_t mood, int x, int y) {
  if (mood == HUNGRY) {
    fern(c, x, y, 2, rgb(53, 136, 83));
    return true;
  }
  if (mood == RESTLESS) {
    track(c, x, y, 2, SALMON);
    return true;
  }
  if (mood == SLEEPY) {
    crescent(c, x, y, 8, THISTLE, TFT_WHITE);
    return true;
  }
  return false;
}

constexpr float STEP_HOP = 2;
stickpets::HomeLife homeLife(pet, rules, {
  .hop = STEP_HOP, .love = petDino, .bounce = thump, .loveSound = jingle::chirp, .bounceSound = jingle::bump, .bubble = needBubble,
});

void stomp(Pet &p) {
  react(STOMP, T("STOMP!"));
  homeLife.bounce();
  fill(p.stomp, 40);
}
void nap(Pet &p) {
  react(NAP, T("So snug..."), 3000);
  sound.play(jingle::goodNight);
  fill(p.cosy, 36);
}
const life::Action MENU[] = {
  {"feed",  T("Munch ferns"),  FERN_ICON,  nullptr, munch},
  {"stomp", T("Stomp around"), TRACK_ICON, nullptr, stomp},
  {"sleep", T("Nest nap"),     NEST_ICON,  nullptr, nap},
  {"play",  T("Play"),         PLAY_ICON,  &play},
};
stickpets::HomeMenu menu(MENU, sizeof MENU / sizeof MENU[0]);

void Home::update(float dt) {
  float s = dinoSize(pet);
  homeLife.touches.left = roundf((pet.form == FEATHERED ? 54 : 49) * s) + 3;  // tail
  homeLife.touches.right = W - max(int(roundf(46 * s)) + 3, int(roundf(16 * s)) + 30);  // muzzle or right heart
  bool napping = reaction == NAP && saying.left();
  homeLife.touches.wander = homeLife.touches.slide = !napping;
  homeLife.touches.hop = napping ? 0 : STEP_HOP;
  homeLife.touches.love = napping ? nullptr : petDino;
  homeLife.touches.bounce = napping ? nullptr : thump;
  if (napping) homeLife.still();
  homeLife.update(napping ? 0 : dt);  // a nest nap stays where it started
  if (menuOpen) {
    if (in.b) choice = (choice + 1) % menu.count();
    if (in.a) life::runAction(menu[choice], pet), menuOpen = false;
    if (in.holdA || in.holdB) menuOpen = false;
  } else if (in.b) {
    reaction = NONE;
    saying.start(0);
    menuOpen = true;
    choice = 0;
  }
}

void Home::draw() {
  const auto &mood = life::mood(pet, rules);
  unsigned long left = saying.left();
  Reaction r = left ? reaction : NONE;
  bool dozing = pet.asleep || r == NAP;
  hollow(c, dozing);
  stickpets::registry.drawRoom(c, pet);
  const int x = homeLife.x(), foot = FOOT - homeLife.lift();
  Mood face = dozing ? SLEEPY : homeLife.loving() ? HAPPY : r == MUNCH ? HUNGRY :
              r != NONE || homeLife.bouncing() ? HAPPY : static_cast<Mood>(mood.id);
  drawDino(c, x, foot, dinoSize(pet), static_cast<Form>(pet.form), face, homeLife.blinking(), dozing ? 0 : homeLife.walk());
  stickpets::registry.drawWorn(c, x, foot, 1);
  homeLife.draw(c, FOOT);
  if (r == MUNCH) fern(c, min(x + 55, W - 10), foot - (pet.form == LONG_NECK ? 65 : 28), 2, LICHEN);
  if (r == STOMP || homeLife.bouncing()) {
    track(c, max(x - 40, 6), FOOT - 10, 1, WHEAT);
    track(c, min(x + 46, W - 6), FOOT - 7, 1, WHEAT);
  }
  if (r == NAP && !pet.asleep) label(c, "z Z", max(x - 38, 15), foot - 63, PARCHMENT, true);

  title(pet.name());
  drawBattery(c, W - 23, 9, battery, charging);
  // Put the speech above the hearts and the long-neck's head, in place of the badge.
  bool speechReplacesStage = left && (r == PET || pet.form == LONG_NECK);
  if (!speechReplacesStage) {
    c.fillRoundRect(18, 32, W - 36, 17, 8, dozing ? BASALT : PARCHMENT);
    font::Box box(18, 32, W - 18, 49);
    label(c, life::stageName(pet, rules), W / 2, 40, dozing ? PARCHMENT : BASALT, true);
  }
  if (left) {
    int speechY = r == PET && pet.form == LONG_NECK ? 50 : speechReplacesStage ? 60 : 83;
    drawBubble(c, said.c_str(), x, speechY);
  } else if (!homeLife.showing()) label(c, mood.text, W / 2, 67, dozing ? PARCHMENT : BASALT);

  if (menuOpen) {
    const auto &item = menu[choice];
    drawPicker(item.icon, item.label, choice, menu.count(), T("A: choose  B: next"));
  } else if (scene != &play) {  // Play draws its own picker over this room.
    c.fillRect(0, MENU_Y, W, H - MENU_Y, BASALT);
    c.drawFastHLine(0, MENU_Y, W, THISTLE);
    for (int i = 0; i < rules.needCount; i++) {
      const auto &need = rules.needs[i];
      int x = 3 + 44 * i;
      {
        font::Box box(i == 0 ? 0 : x - 1, MENU_Y, x + 43, 212);
        label(c, need.name, x + 20, 203, need.color);
      }
      need.icon(c, x, 213, need.color);
      drawBar(c, x + 12, 213, 28, pet.*need.field, need.color);
    }
    font::Box box(0, 220, W, H);
    label(c, T("A: pet    B: menu"), W / 2, 231, PARCHMENT);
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
  if (before == pet.stage) return;
  save();
  if (scene == &home) {
    reaction = NONE;
    say(T("I grew!"));
    sound.play(jingle::levelUp);
  }
}
void formatState(char *text, size_t size) {
  const char *mood = pet.stage ? life::mood(pet, rules).text : "Unhatched";
  const auto &game = play.current().game;
  snprintf(text, size, "stage %s name %s naming %d mood %s food %.0f stomp %.0f cosy %.0f stars %u bestRoar %u bestDash %u game %s score %d\n",
           life::stageName(pet, rules), pet.name(), pet.naming, mood, pet.food, pet.stomp, pet.cosy,
           (unsigned)pet.stars, (unsigned)pet.bestRoar, (unsigned)pet.bestDash, game.text.title, game.score);
}

void start() {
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
}  // namespace dinosaur

namespace stickpets {

void drawPet(M5Canvas &c, int x, int foot, float size, Expression e) {
  using namespace dinosaur;
  constexpr Mood moods[] = {HAPPY, HAPPY, RESTLESS, SICK, SLEEPY};
  Mood face = moods[static_cast<uint8_t>(e)];
  const auto &p = dinosaur::pet;
  dinosaur::drawDino(c, x, foot, dinosaur::dinoSize(p) * size, static_cast<Form>(p.form), face);
}

Anchor petHead(int x, int foot, float size) {
  const auto &p = dinosaur::pet;
  float s = dinosaur::dinoSize(p) * size;
  bool longNeck = p.form == dinosaur::LONG_NECK;
  return {x + int(roundf(16 * s)), foot - int(roundf((longNeck ? 76 : 48) * s)) - int(roundf(19 * s)),
          int(roundf((longNeck ? 38 : 46) * s))};
}

void reward(Reward kind, float amount) {
  auto &pet = dinosaur::pet;
  float &need = kind == Reward::FUN ? pet.stomp : kind == Reward::FOOD ? pet.food : pet.cosy;
  need = constrain(need + amount, 0.0f, 100.0f);
}

}  // namespace stickpets

void setup() { dinosaur::start(); }
void loop() { runFrame(dinosaur::updating); }
