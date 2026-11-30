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
#include "voice.h"

enum Icon : uint8_t { TANK, BISCUIT, PLANET, ARCADE, RADIO, BACK };  // the alien's own icon numbers for actions and games

namespace {
Pet pet;
enum Screen { HATCH, NAME, HOME, STAMP, PLAY, COUNTDOWN, GAME, RESULT, UPDATING };
constexpr int FOOT = 173, MENU_Y = 193, HATCH_SHAKES = 12;
constexpr int NAME_COUNT = sizeof NAMES / sizeof NAMES[0];
constexpr float TRIP_FUEL = 20;

void label(const char *text, int y, uint16_t ink = MILK) {
  text = tr(text);
  font::fit(c, text, W - 4, {font::body(), font::small()});
  c.setTextDatum(middle_center);
  c.setTextColor(ink);
  c.drawString(text, W / 2, y);
}

void title(const char *text, int y, uint16_t ink = MILK) {
  text = tr(text);
  font::fit(c, text, W - 4, {font::title(), font::body()});
  c.setTextDatum(middle_center);
  c.setTextColor(ink);
  c.drawString(text, W / 2, y);
}

struct Home : Scene {
  Home() : Scene(HOME) {}
  void update(float dt) override;
  void draw() override;
  void drawCabin() const;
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
    if (scene != this) return;
    drawHangar(c);
    label(T("FLIGHT BADGE"), 21, MINT);
    title(T("Pick a name"), 48);
    drawShip(c, W / 2, 158, 41, HAPPY);
    label(T("A: pick    B: next"), 184);
    drawPickerFrame(MENU_Y);
    drawStar(c, 22, MENU_Y + 17, 9, MINT);
    drawPickerLabel(MENU_Y, pet.name(), choice, NAME_COUNT);
  }
} namePicker;

struct Hatch : Scene {
  Hatch() : Scene(HATCH) {}
  int shakes = 0;
  void update(float) override {
    if (!in.shake || ++shakes < HATCH_SHAKES) return;
    life::hatch(pet, now(), rules);
    pet.naming = true;
    save();
    sound.play(jingle::hatch);
    go(namePicker);
  }
  void draw() override {
    drawHangar(c);
    label(T("HATCH BAY / 01"), 21, MINT);
    title(T("Hatch pod"), 46);
    drawEgg(c, shakes);
    label(T("Shake to hatch!"), 204);
    for (int i = 0; i < HATCH_SHAKES; i++) c.fillRoundRect(10 + i * 10, 221, 6, 5, 1, i < shakes ? MINT : DASH);
  }
} hatch;

struct Stamp : Scene {
  Stamp() : Scene(STAMP) {}
  int planet = 0;
  bool newStamp = false;
  void enter() override {
    newStamp = pet.trips < PLANET_COUNT;
    planet = newStamp ? pet.trips++ : PLANET_COUNT - 1;
    pet.fuel -= TRIP_FUEL;
    pet.fun = min(100.0f, pet.fun + 22);
    save();
    sound.play(newStamp ? jingle::star : jingle::chirp);
  }
  void update(float) override {
    if (in.a || in.holdB) go(home);
  }
  void draw() override {
    drawSky(c);
    label(newStamp ? T("NEW PLANET STAMP") : T("RETURN VISIT"), 20, MINT);
    title(PLANETS[planet].name, 44);
    c.drawCircle(W / 2, 106, 48, DASH);
    c.drawCircle(W / 2, 106, 44, DASH);
    drawPlanet(c, W / 2, 106, 31, planet);
    label(PLANETS[planet].message, 162, MILK);
    for (int i = 0; i < PLANET_COUNT; i++) {
      int x = W / 2 + (i - 1) * 30;
      c.drawCircle(x, 190, 11, i == planet ? MINT : DASH);
      if (i < pet.trips) drawPlanet(c, x, 190, 6, i);
    }
    char hint[40];
    snprintf(hint, sizeof hint, tr("%u/%d  |  A: home"), (unsigned)pet.trips, PLANET_COUNT);
    label(hint, 222, DUST);
  }
} stamp;

void recoverFuel(int score) { pet.fuel = min(100.0f, pet.fuel + min(20, score * 3)); }

const games::PlayEntry GAMES[] = {
  {asteroidDrift, T("Asteroid Drift"), TANK,  &pet.bestDrift, recoverFuel},
  {signalHome,    T("Signal Home"),    RADIO, &pet.bestSignal},
};

void drawPlayItem(uint8_t icon, const char *text, int index, int count) {
  label(T("A: pick    B: next"), 184);
  drawPickerFrame(MENU_Y);
  if (icon == TANK) drawFuel(c, 22, MENU_Y + 18, MINT);
  else if (icon == RADIO) drawMusicNote(c, 19, MENU_Y + 22, PEACH);
  else if (!stickpets::registry.drawIcon(c, icon, 22, MENU_Y + 18)) drawBackIcon(c, 22, MENU_Y + 18);
  drawPickerLabel(MENU_Y, text, index, count);
}

void drawFlightCountdown(const games::Game &game) {
  if (scene->id != COUNTDOWN) return;
  drawSky(c);
  label(T("PREPARE TO PLAY"), 20, MINT);
  title(game.text.title, 49);
  label(game.text.help, 79);
  label(game.text.controls, 98, LILAC);
  c.setFont(&fonts::FreeSansBold24pt7b);
  c.setTextDatum(middle_center);
  c.setTextColor(MINT);
  c.drawString(String(3 - (frameAt - sceneAt) / 700), W / 2, 142);
  label(T("Hold B: stop"), 219, DUST);
}

void drawResultShip() {
  drawShip(c, W / 2, 210, 28, HAPPY, static_cast<Form>(pet.form));
  label(T("A or B: home"), 231);
}

void rewardFlight(Pet &p, int stars) {
  p.stars = min(999, p.stars + stars);
  p.fun = min(100.0f, p.fun + 30);
}

games::PlayFlow play({PLAY, COUNTDOWN, GAME, RESULT}, pet, home, GAMES, sizeof GAMES / sizeof GAMES[0], {
  BACK, drawPlayItem, drawResultShip, rewardFlight, drawFlightCountdown,
  true,  // Hold B to leave the countdown or round, as well as A+B during the round.
  true,  // Keep button clicks from interrupting the radio.
});

void refuel(Pet &p) {
  p.fuel = min(100.0f, p.fuel + 55);
  say(T("Tank full!"));
  sound.play(jingle::chirp);
  save();
}

void feed(Pet &p) {
  p.snacks = min(100.0f, p.snacks + 55);
  say(T("Moon munch!"));
  sound.play(jingle::crunch);
  save();
}

const char *ifDry(const Pet &p) { return p.fuel < TRIP_FUEL ? T("Refuel to fly!") : nullptr; }
const life::Action MENU[] = {
  {"refuel", T("Refuel"), TANK, nullptr, refuel},
  {"feed", T("Feed"), BISCUIT, nullptr, feed},
  {"explore", T("Explore"), PLANET, &stamp, nullptr, ifDry},
  {"play", T("Play"), ARCADE, &play},
};
stickpets::HomeMenu menu(MENU, sizeof MENU / sizeof MENU[0]);

int shipRadius() { return pet.stage == 1 ? 41 : 47; }

bool needBubble(M5Canvas &c, uint8_t mood, int x, int y) {
  if (mood == LOW_FUEL) drawFuel(c, x, y, GLASS);
  else if (mood == HUNGRY) drawSnack(c, x, y, PEACH);
  else if (mood == BORED) drawStar(c, x, y, 9, METAL);
  else return false;
  return true;
}

// The saucer glides low over the landing pad; give the wider hull room when it grows.
stickpets::HomeLife homeLife(pet, rules, {.hop = 3, .bubble = needBubble});

void Home::update(float dt) {
  homeLife.touches.left = shipRadius() + 2;
  homeLife.touches.right = W - 1 - homeLife.touches.left;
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

void Home::drawCabin() const {
  const auto &mood = life::mood(pet, rules);
  drawHangar(c);
  stickpets::registry.drawRoom(c, pet);
  const int x = homeLife.x(), foot = FOOT - homeLife.lift(), r = shipRadius();
  const Mood face = homeLife.loving() || homeLife.bouncing() ? HAPPY : pet.asleep ? BORED : static_cast<Mood>(mood.id);
  drawShip(c, x, foot - r / 9 - r / 4, r, face, static_cast<Form>(pet.form), false, homeLife.blinking());
  stickpets::registry.drawWorn(c, x, foot, 1);
  homeLife.draw(c, FOOT);
  c.fillRect(0, 0, W, 24, DEEP);
  c.drawFastHLine(0, 24, W, DASH);
  {
    font::Box box(43, 0, W - 22, 24);
    title(pet.name(), 12);
  }
  drawStar(c, 9, 12, 5, PEACH);
  c.setFont(font::body());
  c.setTextColor(PEACH);
  c.setTextDatum(middle_left);
  {
    font::Box box(17, 0, 43, 24);
    c.drawString(String(pet.stars), 17, 12);
  }
  drawBattery(c, W - 22, 8, battery, charging);
  label(life::stageName(pet, rules), 39, MINT);
  if (saying.left() && !homeLife.loving()) drawBubble(c, said.c_str(), x, 94);
  else if (!homeLife.showing()) title(mood.text, 66);
}

void Home::draw() {
  if (scene != this && scene != &play) return;
  drawCabin();
  if (scene == &play) return;  // the Play picker draws its own bottom panel
  if (menuOpen) {
    const auto &item = menu[choice];
    label(T("A: choose    B: next"), 184);
    drawPickerFrame(MENU_Y);
    if (item.icon == TANK) drawFuel(c, 22, MENU_Y + 18, MINT);
    if (item.icon == BISCUIT) drawSnack(c, 22, MENU_Y + 18, PEACH);
    if (item.icon == PLANET) drawPlanet(c, 22, MENU_Y + 16, 8, 2);
    if (item.icon == ARCADE) drawPlayIcon(c, 22, MENU_Y + 18);
    stickpets::registry.drawIcon(c, item.icon, 22, MENU_Y + 18);
    drawPickerLabel(MENU_Y, item.label, choice, menu.count());
  } else {
    c.fillRect(0, MENU_Y, W, H - MENU_Y, DEEP);
    c.drawFastHLine(0, MENU_Y, W, DASH);
    for (int i = 0; i < rules.needCount; i++) {
      const auto &need = rules.needs[i];
      int x = 4 + 45 * i;
      font::Box box(45 * i, MENU_Y, 45 * (i + 1), 211);
      c.setFont(font::body());
      c.setTextDatum(middle_center);
      c.setTextColor(need.color);
      c.drawString(tr(need.name), x + 18, 203);
      drawBar(c, x, 211, 37, pet.*need.field, need.color);
    }
    font::Box box(0, 219, W, H);
    label(T("B: flight menu"), 230, DUST);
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
  if (pet.stage != before) save();
}

void formatState(char *text, size_t size) {
  const char *mood = pet.stage ? life::mood(pet, rules).text : "Unhatched";
  const auto &entry = play.current();
  const int game = &entry - GAMES + 1;
  snprintf(text, size,
           "stage %s name %s mood %s fuel %.0f snacks %.0f fun %.0f stamps %u form %u stars %u bestDrift %u bestSignal %u game %d score %d voice %s\n",
           life::stageName(pet, rules), pet.name(), mood, pet.fuel, pet.snacks, pet.fun, (unsigned)pet.trips,
           (unsigned)pet.form, (unsigned)pet.stars, (unsigned)pet.bestDrift, (unsigned)pet.bestSignal, game,
           entry.game.score, voice::on ? "on" : "off");
}
}  // namespace

namespace stickpets {
namespace {
int portraitRadius(float size) { return max(3, int(roundf(shipRadius() * size))); }
}  // namespace

void drawPet(M5Canvas &c, int x, int foot, float size, Expression e) {
  constexpr Mood moods[] = {HAPPY, BORED, LOW_FUEL, LOW_FUEL, BORED};
  Mood face = moods[static_cast<uint8_t>(e)];
  int r = portraitRadius(size);
  drawShip(c, x, foot - r / 9 - r / 4, r, face, static_cast<Form>(pet.form));
}

Anchor petHead(int x, int foot, float size) {
  int r = portraitRadius(size);
  return {x, foot - r / 9 - r / 4 - r / 2 - r * 9 / 13, r * 3 / 2};
}

void reward(Reward kind, float amount) {
  float &need = kind == Reward::FUN ? pet.fun : kind == Reward::FOOD ? pet.snacks : pet.fuel;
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
