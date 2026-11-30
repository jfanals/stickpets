#include "creature.h"

#include "engine/engine.h"
#include "engine/input.h"
#include "engine/screens.h"
#include "engine/web.h"
#include "games/catch.h"
#include "games/play.h"
#include "life/actions.h"
#include "stickpets/home_life.h"
#include "stickpets/look.h"
#include "stickpets/registry.h"

namespace chicken {
Pet pet;
enum Icon : uint8_t { FOOD_ICON, PLAY_ICON, SLEEP_ICON, SETTINGS_ICON, BACK_ICON };
enum Screen { HATCH, NAME, HOME, PLAY, COUNTDOWN, GAME, RESULT, UPDATING, SETTINGS, SENSORS, FULL_RESET };
constexpr int FOOT = 173, MENU_Y = 193;
constexpr int NAME_COUNT = sizeof NAMES / sizeof NAMES[0];

void textAt(const char *text, int y, uint16_t ink = INK) {
  c.setFont(&fonts::Font2);
  c.setTextDatum(middle_center);
  c.setTextColor(ink);
  c.drawString(text, W / 2, y);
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
    drawMeadow(c, false);
    drawChick(c, W / 2, FOOT, HAPPY);
    textAt("Pick a name", 27);
    textAt("A: pick   B: next", 184);
    drawPickerFrame(MENU_Y);
    drawHeart(c, 22, MENU_Y + 15, 0.9f, BLUSH);
    drawPickerLabel(MENU_Y, pet.name(), choice, NAME_COUNT);
  }
} namePicker;

extern SettingsScene settings;

struct Hatch : Scene {
  Hatch() : Scene(HATCH) {}
  int shakes = 0;
  void enter() override { shakes = 0; }
  void update(float) override {
    if (in.holdB) return go(settings);  // a new egg can be reset in full from there
    if (!in.shake || ++shakes < 12) return;
    life::hatch(pet, now(), rules);
    pet.naming = true;
    save();
    sound.play(jingle::levelUp);
    go(namePicker);
  }
  void draw() override {
    drawMeadow(c, false);
    drawEgg(c, shakes);
    textAt("Shake to hatch!", 27);
  }
} hatch;

const games::CatchSkin CATCH_SKIN = {
  {"Corn Catch", "Catch corn!", "Tilt. Dodge rocks."},
  [](M5Canvas &c) { drawMeadow(c, false); },
  [](M5Canvas &c, float x, float y, bool bonus, uint8_t) {
    c.fillEllipse(x, y, bonus ? 6 : 5, bonus ? 8 : 6, INK);
    c.fillEllipse(x, y, bonus ? 4 : 3, bonus ? 6 : 4, GOLDEN);
    if (bonus) c.fillTriangle(x - 6, y, x, y + 3, x, y + 8, LEAF);
    c.drawPixel(x - 1, y - 2, TFT_WHITE);
  },
  [](M5Canvas &c, float x, float y) { c.fillRoundRect(x - 6, y - 5, 13, 10, 4, rgb(92, 105, 124)); },
  [](M5Canvas &c, float x, float hurt, float reward) { drawChick(c, x, reward > 0 ? 219 : 221, hurt > 0 ? SICK : HAPPY); },
};
games::Catch catchGame(CATCH_SKIN);
const games::PlayEntry GAMES[] = {
  // Game, picker label, icon, saved best score, optional on-result effect
  {catchGame, CATCH_SKIN.text.title, PLAY_ICON, &pet.bestCatch},
};

void drawMenuItem(uint8_t icon, const char *label, int index, int count) {
  textAt("A: choose   B: next", 184, pet.asleep ? TFT_WHITE : INK);
  drawPickerFrame(MENU_Y);
  if (icon == FOOD_ICON) c.fillCircle(22, MENU_Y + 18, 8, GOLDEN);
  if (icon == PLAY_ICON) drawPlayIcon(c, 22, MENU_Y + 18);
  if (icon == SLEEP_ICON) drawSleepIcon(c, 22, MENU_Y + 18);
  if (icon == SETTINGS_ICON) drawSettingsIcon(c, 22, MENU_Y + 18);
  if (icon == BACK_ICON) drawBackIcon(c, 22, MENU_Y + 18);
  stickpets::registry.drawIcon(c, icon, 22, MENU_Y + 18);
  drawPickerLabel(MENU_Y, label, index, count);
}

games::PlayFlow play({PLAY, COUNTDOWN, GAME, RESULT}, pet, home, GAMES, sizeof GAMES / sizeof GAMES[0], {
  BACK_ICON, drawMenuItem,
  [] { drawChick(c, W / 2, 221, HAPPY); textAt("A or B: home", 231, TFT_WHITE); },
  [](Pet &p, int stars) { p.stars = min(999, p.stars + stars); p.fun = min(100.0f, p.fun + 25); },
});

const char *ifAsleep(const Pet &p) { return p.asleep ? "Zzz..." : nullptr; }
void feed(Pet &p) {
  p.food = min(100.0f, p.food + 30);
  say("Yum!");
  sound.play(jingle::chirp);
  save();
}
void toggleSleep(Pet &p) { p.asleep = !p.asleep; save(); }

// New egg keeps the stars; a full reset, offered once the pet is an egg again, starts over from nothing.
Scene &newEgg() {
  uint16_t stars = pet.stars;
  uint8_t volume = pet.volume;
  pet = Pet();
  pet.stars = stars, pet.volume = volume;
  save();
  return hatch;
}
Scene &wipe() {
  pet = Pet();  // every record back to its starting values, saved as one set
  save();
  sound.setVolume(pet.volume);
  return hatch;
}
SettingsScene settings(SETTINGS, SENSORS, FULL_RESET, home, hatch, pet.volume, "New egg (hold A)",
                       {newEgg, wipe, [] { return pet.stage == EGG; }});

const life::Action MENU[] = {
  {"feed", "Feed",  FOOD_ICON,  nullptr, feed, ifAsleep},
  {"play", "Play",  PLAY_ICON,  &play, nullptr, ifAsleep},
  {"sleep", "Sleep", SLEEP_ICON, nullptr, toggleSleep},
  {"settings", "Settings", SETTINGS_ICON, &settings},
};
stickpets::HomeMenu menu(MENU, sizeof MENU / sizeof MENU[0]);

// What it thinks of when it needs something: corn, a game, a nap.
bool needBubble(M5Canvas &c, uint8_t mood, int x, int y) {
  if (mood == HUNGRY) {  // a cob of corn in its husk
    c.fillEllipse(x + 1, y - 1, 5, 10, INK);
    c.fillEllipse(x + 1, y - 1, 4, 9, GOLDEN);
    for (int k = -6; k <= 4; k += 3) c.drawFastHLine(x - 2, y + k, 6, rgb(222, 160, 40));
    c.fillTriangle(x - 7, y - 2, x + 1, y + 10, x - 1, y + 3, LEAF);
    c.fillTriangle(x + 9, y - 2, x + 1, y + 10, x + 3, y + 3, LEAF);
    return true;
  }
  if (mood == BORED) return drawPlayIcon(c, x, y), true;
  if (mood == TIRED) return c.fillCircle(x, y, 8, GOLDEN), c.fillCircle(x + 4, y - 3, 7, TFT_WHITE), true;
  return false;
}

// It waddles about instead of hopping, and pecks at the ground while it stands still.
stickpets::HomeLife homeLife(pet, rules);

float peck() {
  if (pet.asleep || homeLife.walk() || homeLife.loving() || homeLife.bouncing()) return 0;
  unsigned long p = frameAt % 4700;
  return p < 300 ? sinf(p * PI / 300) : p >= 420 && p < 720 ? sinf((p - 420) * PI / 300) : 0;  // peck-peck
}

void Home::update(float dt) {
  homeLife.touches.left = pet.stage == HEN ? 48 : 30;
  homeLife.touches.right = W - (pet.stage == HEN ? 46 : 33);
  homeLife.update(dt);
  if (menuOpen) {
    if (in.b) choice = (choice + 1) % menu.count();
    if (in.a) life::runAction(menu[choice], pet), menuOpen = false;
    if (in.holdA || in.holdB) menuOpen = false;
  } else if (in.b) {
    menuOpen = true;
    choice = 0;
  } else if (in.a && pet.asleep) {
    toggleSleep(pet);
  }
}

void Home::draw() {
  const auto &mood = life::mood(pet, rules);
  drawMeadow(c, pet.asleep);
  stickpets::registry.drawRoom(c, pet);
  const int x = homeLife.x(), foot = FOOT - homeLife.lift();
  const Mood face = homeLife.loving() || homeLife.bouncing() ? HAPPY : static_cast<Mood>(mood.id);
  const Pose pose = {homeLife.blinking(), homeLife.walk(), peck()};
  if (pet.stage == HEN) drawHen(c, x, foot, face, pose);
  else drawChick(c, x, foot, face, pose);
  homeLife.draw(c, FOOT);
  c.fillRect(0, 0, W, 20, PANEL);
  textAt(pet.name(), 10, TFT_WHITE);
  drawBattery(c, W - 21, 6, battery, charging);
  textAt(life::stageName(pet, rules), 36, pet.asleep ? TFT_WHITE : INK);
  if (saying.left()) drawBubble(c, said.c_str(), x, 100);
  else if (!homeLife.showing()) textAt(mood.text, 83, pet.asleep ? TFT_WHITE : INK);  // the bubble says it instead

  if (menuOpen) {
    const auto &item = menu[choice];
    drawMenuItem(item.icon, item.icon == SLEEP_ICON && pet.asleep ? "Wake" : item.label, choice, menu.count());
  } else {
    c.fillRect(0, MENU_Y, W, H - MENU_Y, PANEL);
    for (int i = 0; i < rules.needCount; i++) {
      const auto &need = rules.needs[i];
      int x = 2 + 45 * i;
      need.icon(c, x, MENU_Y + 12, need.color);
      drawBar(c, x + 12, MENU_Y + 12, 29, pet.*need.field, need.color);
    }
    textAt(pet.asleep ? "A: wake   B: menu" : "B: menu", 229, TFT_WHITE);
  }
}

UpdatingScene updating(UPDATING, home);

void shiftClock(uint32_t, uint32_t shift) {
  if (pet.born && pet.born < CLOCK_REAL) pet.born += shift;
  if (pet.last && pet.last < CLOCK_REAL) pet.last += shift;
}
void tick(uint32_t clock) {
  if (pet.stage == EGG || pet.naming || clock < pet.last + 60) return;
  uint8_t before = life::catchUp(pet, clock, rules);  // the stage before catching up
  if (before == pet.stage) return;
  save();  // keep the new stage even if the power goes now
  if (scene == &home) say("I grew!"), sound.play(jingle::levelUp);
}
void formatState(char *text, size_t size) {
  const char *mood = pet.stage == EGG ? "Unhatched" : life::mood(pet, rules).text;
  snprintf(text, size, "stage %s name %s mood %s food %.0f fun %.0f energy %.0f asleep %d stars %u best %u\n",
           life::stageName(pet, rules), pet.name(), mood, pet.food, pet.fun, pet.energy, pet.asleep,
           (unsigned)pet.stars, (unsigned)pet.bestCatch);
}

void start() {
  homeLife.touches.hop = 2;
  homeLife.touches.bubble = needBubble;
  beginDevice(home, {[] { pet.save(); }, shiftClock, tick, [] { play.leaveScene(); }});
  pet.load();
  beginClock(pet.last);
  tick(now());
  sound.begin(pet.volume);
  readPower();
  if (pet.stage == EGG) go(hatch);
  else if (pet.naming) go(namePicker);
  else go(home);
  beginWeb(updating, formatState);
}

}  // namespace chicken

namespace stickpets {

void drawPet(M5Canvas &c, int x, int foot, float, Expression e) {
  using namespace chicken;
  constexpr Mood moods[] = {HAPPY, HAPPY, BORED, SICK, ASLEEP};
  Mood face = moods[static_cast<uint8_t>(e)];
  // The hen and chick use fixed-size art.
  if (chicken::pet.stage == HEN) chicken::drawHen(c, x, foot, face);
  else chicken::drawChick(c, x, foot, face);
}

Anchor petHead(int x, int foot, float) {
  return chicken::pet.stage == chicken::HEN ? Anchor{x + 16, foot - 69, 36} : Anchor{x - 3, foot - 52, 42};
}

void reward(Reward kind, float amount) {
  auto &pet = chicken::pet;
  if (pet.asleep) return;
  float &need = kind == Reward::FUN ? pet.fun : kind == Reward::FOOD ? pet.food : pet.energy;
  need = constrain(need + amount, 0.0f, 100.0f);
}

}  // namespace stickpets

void setup() { chicken::start(); }
void loop() { runFrame(chicken::updating); }
