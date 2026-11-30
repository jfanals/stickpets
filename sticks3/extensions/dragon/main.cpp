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

enum Icon : uint8_t { PEPPER, FIRE, HOARD, PLAY_ICON, BACK };

namespace {
using namespace dragon;

Pet pet;
enum Screen { HATCH, NAME, HOME, PLAY, COUNTDOWN, GAME, RESULT, UPDATING };
enum Reaction { NONE, ROASTING, PUFFING, NAPPING, PURRING };
constexpr int FOOT = 171, MENU_Y = 193;
constexpr int NAME_COUNT = sizeof NAMES / sizeof NAMES[0];
Reaction reaction = NONE;
unsigned long reactionAt = 0;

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
    cave(c);
    label(c, T("You hatched it!"), W / 2, 36, CREAM, true);
    label(c, T("Give me a name"), W / 2, 62, MIST);
    creature(c, W / 2, FOOT, size(pet), PLAIN, CHEERY);
    label(c, T("A: pick   B: next"), W / 2, 184);
    drawPickerFrame(MENU_Y);
    gem(c, 22, MENU_Y + 17, 7, EMBER);
    drawPickerLabel(MENU_Y, pet.name(), choice, NAME_COUNT);
  }
} namePicker;

struct Hatch : Scene {
  Hatch() : Scene(HATCH) {}
  int shakes = 0;
  void enter() override { shakes = 0; }
  void update(float) override {
    if (!in.shake) return;
    if (++shakes < 12) {
      sound.play(jingle::click);
      return;
    }
    life::hatch(pet, now(), rules);
    pet.naming = true;
    save();
    sound.play(jingle::levelUp);
    go(namePicker);
  }
  void draw() override {
    cave(c);
    egg(c, shakes);
    const char *heading = tr("DRAGON EGG");
    font::fit(c, heading, W - 8, {font::title(), font::body()});
    c.setTextDatum(middle_center);
    c.setTextColor(CREAM);
    c.drawString(heading, W / 2, 39);
    label(c, shakes >= 8 ? T("It's cracking!") : T("A warm little egg"), W / 2, 65, MIST);
    c.fillRect(0, MENU_Y, W, H - MENU_Y, NIGHT);
    {
      font::Box box(0, MENU_Y, W, 225);
      label(c, T("Shake the egg!"), W / 2, 207, CREAM, true);
    }
    for (int i = 0; i < 12; ++i) c.fillCircle(18 + i * 9, 227, i < shakes ? 2 : 1, i < shakes ? EMBER : MIST);
  }
} hatch;

const games::PlayEntry GAMES[] = {
  {flameBreath, T("Flame Breath"), FIRE,  &pet.bestFlame},
  {skyDodge,    T("Sky Dodge"),    HOARD, &pet.bestSky},
};

void drawIcon(Icon icon) {
  int y = MENU_Y + 17;
  switch (icon) {
    case PEPPER: pepper(c, 22, y, EMBER); break;
    case FIRE: flame(c, 22, y + 2, 11, EMBER); break;
    case HOARD: gem(c, 22, y, 8, GOLDEN); break;
    case PLAY_ICON: drawPlayIcon(c, 22, y); break;
    case BACK: drawBackIcon(c, 22, y); break;
    default: stickpets::registry.drawIcon(c, icon, 22, y); break;
  }
}

void drawPlayPicker(uint8_t icon, const char *name, int index, int count) {
  label(c, T("A: play   B: next"), W / 2, 184);
  drawPickerFrame(MENU_Y);
  drawIcon(static_cast<Icon>(icon));
  drawPickerLabel(MENU_Y, name, index, count);
}

void drawGameHeader(const char *title) {
  c.fillRect(0, 0, W, 30, ROCK);
  font::Box box(0, 0, W, 30);
  label(c, title, W / 2, 15, CREAM, true);
}

void drawDragonCountdown(const games::Game &game) {
  const auto &text = game.text;
  drawCountdown(text.title, text.help, text.controls);
  drawGameHeader(text.title);
  if (&game == &flameBreath) label(c, T("Soft puffs or tap A"), W / 2, 94, MIST);
  if (&game == &skyDodge) label(c, T("Tilt. Dodge storm clouds!"), W / 2, 94, MIST);
}

void drawDragonResult();
games::PlayFlow play({PLAY, COUNTDOWN, GAME, RESULT}, pet, home, GAMES, sizeof GAMES / sizeof GAMES[0], {
  BACK, drawPlayPicker, drawDragonResult,
  [](Pet &p, int stars) { p.stars = min(999, p.stars + stars); p.happy = min(100.0f, p.happy + 15); },
  drawDragonCountdown, true, true,  // Hold B to leave; quiet buttons while playing.
});

void drawDragonResult() {
  drawGameHeader(play.current().game.text.title);
  creature(c, W / 2, 217, 0.56f, static_cast<Form>(pet.form), CHEERY);
  label(c, T("A or B: home"), W / 2, 231, MIST);
}

void react(Reaction r, const char *line, int ms = 1800) {
  reaction = r;
  reactionAt = frameAt;
  say(line, ms);
  sound.play(jingle::chirp);
}
void roast(Pet &p) {
  p.food = min(100.0f, p.food + 36);
  react(ROASTING, T("Extra crispy!"));
  save();
}
void practice(Pet &p) {
  p.fire = min(100.0f, p.fire + 40);
  react(PUFFING, T("Tiny fireball!"));
  save();
}
void doze(Pet &p) {
  p.happy = min(100.0f, p.happy + 38);
  react(NAPPING, T("Hoard nap..."), 2800);
  save();
}
const life::Action MENU[] = {
  {"feed", T("Roast pepper"), PEPPER, nullptr, roast},
  {"practice", T("Flame practice"), FIRE, nullptr, practice},
  {"sleep", T("Hoard nap"), HOARD, nullptr, doze},
  {"play", T("Play"), PLAY_ICON, &play},
};
stickpets::HomeMenu menu(MENU, sizeof MENU / sizeof MENU[0]);

void petDragon() {
  bool happier = pet.happy < 100;
  stickpets::reward(stickpets::Reward::FUN, 3);
  reaction = PURRING;
  say(T("Prrr!"));
  if (happier) save();  // a purr alone changes nothing worth writing to flash
}

bool needBubble(M5Canvas &c, uint8_t mood, int x, int y) {
  if (mood != COLD) return false;
  flame(c, x, y + 3, 11, rgb(216, 73, 40));
  return true;
}

constexpr float WING_HOP = 9;
stickpets::HomeLife homeLife(pet, rules, {
  .hop = WING_HOP, .love = petDragon, .loveSound = jingle::chirp, .bubble = needBubble,
});

void Home::update(float dt) {
  float s = size(pet);
  homeLife.touches.left = roundf(48 * s) + 3;       // wing
  homeLife.touches.right = W - roundf(54 * s) - 3;  // tail
  bool napping = reaction == NAPPING && saying.left();
  homeLife.touches.wander = homeLife.touches.slide = !napping;
  homeLife.touches.hop = napping ? 0 : WING_HOP;
  homeLife.touches.love = napping ? nullptr : petDragon;
  homeLife.touches.bounce = napping ? nullptr : stickpets::cuddle;
  if (napping) homeLife.still();
  homeLife.update(napping ? 0 : dt);  // a hoard nap stays where it started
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
  const auto &mood = life::mood(pet, rules);
  Reaction r = saying.left() ? reaction : NONE;
  if (r == NONE) reaction = NONE;
  cave(c);
  stickpets::registry.drawRoom(c, pet);
  const int x = homeLife.x(), foot = FOOT - homeLife.lift();
  bool dozing = pet.asleep || r == NAPPING;
  Mood face = dozing ? DOZING : r != NONE || homeLife.loving() || homeLife.bouncing() ? CHEERY : static_cast<Mood>(mood.id);
  int flap = dozing ? 0 : roundf(homeLife.walk() * 4);
  if (r == PUFFING) flap += max(0, 5 - abs((int)(frameAt - reactionAt) - 150) / 30);
  creature(c, x, foot, size(pet), static_cast<Form>(pet.form), face, homeLife.blinking(), flap);
  stickpets::registry.drawWorn(c, x, foot, 1);
  homeLife.draw(c, FOOT);
  if (r == NAPPING && !pet.asleep) label(c, "z Z", min(x + 39, W - 15), foot - 60, CREAM, true);
  if (r == ROASTING) {
    int pepperX = max(x - 36, 10);
    flame(c, pepperX, foot - 16, 13, EMBER);
    pepper(c, pepperX, foot - 40, rgb(255, 118, 115));
  }
  if (r == PUFFING) {
    int flameX = max(x - 38, 12);
    flame(c, flameX, foot - 36, 8, EMBER);
    gem(c, flameX - 7, foot - 48, 3, GOLDEN);
  }

  c.fillRect(0, 0, W, 24, ROCK);
  {
    font::Box box(0, 0, W - 22, 24);
    label(c, pet.name(), W / 2, 12, CREAM, true);
  }
  drawBattery(c, W - 21, 8, battery, charging);
  if (r != PURRING) label(c, life::stageName(pet, rules), W / 2, 39, MIST);
  if (saying.left()) drawBubble(c, said.c_str(), x, r == PURRING ? 56 : 93);
  else if (!homeLife.showing()) label(c, mood.text, W / 2, 69, CREAM, true);

  if (menuOpen) {
    label(c, T("A: choose   B: next"), W / 2, 184);
    drawPickerFrame(MENU_Y);
    const auto &item = menu[choice];
    drawIcon(static_cast<Icon>(item.icon));
    drawPickerLabel(MENU_Y, item.label, choice, menu.count());
  } else {
    c.fillRect(0, MENU_Y, W, H - MENU_Y, NIGHT);
    for (int i = 0; i < rules.needCount; i++) {
      const auto &need = rules.needs[i];
      int x = 6 + 43 * i;
      {
        font::Box box(i == 0 ? 0 : x - 2, MENU_Y, x + 41, 211);
        label(c, need.name, x + 18, 202, MIST);
      }
      need.icon(c, x, 211, need.color);
      drawBar(c, x + 13, 211, 24, pet.*need.field, need.color);
    }
    font::Box box(0, 218, W, H);
    label(c, T("A: pet    B: menu"), W / 2, 232, CREAM);
  }
}

UpdatingScene updating(UPDATING, home);

void shiftClock(uint32_t, uint32_t shift) {
  if (pet.born && pet.born < CLOCK_REAL) pet.born += shift;
  if (pet.last && pet.last < CLOCK_REAL) pet.last += shift;
}
void tick(uint32_t clock) {
  if (!pet.stage || pet.naming || clock < pet.last + 60) return;
  uint8_t before = life::catchUp(pet, clock, rules);  // the stage before catching up
  if (before == pet.stage) return;
  save();
  if (scene == &home) {
    reaction = NONE;
    say(T("Wings grew!"));
    sound.play(jingle::levelUp);
  }
}
void formatState(char *text, size_t size) {
  const char *mood = pet.stage ? life::mood(pet, rules).text : "Unhatched";
  const auto &game = play.current().game;
  snprintf(text, size, "stage %s name %s naming %d mood %s food %.0f fire %.0f joy %.0f stars %u bestFlame %u bestSky %u game %s score %d\n",
           life::stageName(pet, rules), pet.name(), pet.naming, mood, pet.food, pet.fire, pet.happy,
           (unsigned)pet.stars, (unsigned)pet.bestFlame, (unsigned)pet.bestSky, game.text.title, game.score);
}
}  // namespace

namespace stickpets {

void drawPet(M5Canvas &c, int x, int foot, float size, Expression e) {
  constexpr Mood moods[] = {CHEERY, CHEERY, LONELY, SICK, DOZING};
  Mood face = moods[static_cast<uint8_t>(e)];
  dragon::creature(c, x, foot, dragon::size(pet) * size, static_cast<Form>(pet.form), face);
}

Anchor petHead(int x, int foot, float size) {
  float s = dragon::size(pet) * size;
  return {x - int(roundf(9 * s)), foot - int(roundf(45 * s)) - int(roundf(20 * s)), int(roundf(54 * s))};
}

void reward(Reward kind, float amount) {
  float &need = kind == Reward::FOOD ? pet.food : pet.happy;  // a hoard nap cheers it up
  need = constrain(need + amount, 0.0f, 100.0f);
}

}  // namespace stickpets

void setup() {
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

void loop() { runFrame(updating); }
