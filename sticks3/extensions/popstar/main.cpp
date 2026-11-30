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

// life::Action's icon slot is the pet-defined global Icon enum.
enum Icon : uint8_t { SNACK_ICON, VOICE_ICON, SHOW_ICON, STYLE_ICON, REST_ICON, PLAY_ICON, BACK_ICON };

namespace popstar {
Pet pet;
namespace {

enum Screen { HATCH, NAME, HOME, PLAY, COUNTDOWN, ROUND, RESULT, UPDATING };
constexpr int FOOT = 176, PICKER_Y = 193, NAME_COUNT = sizeof NAMES / sizeof NAMES[0];
constexpr const char *OUTFIT_NAMES[] = {T("Ribbon"), T("Bow tie"), T("Star pin")};

// Original little cues: a warm-up and the bird's own song, no borrowed melodies.
const Note WARM_UP[] = {{392, 150}, {494, 150}, {587, 210}, {494, 190}, {0, 0}};
const Note ENCORE[] = {{587, 120}, {740, 190}, {659, 110}, {0, 80}, {494, 230},
                       {587, 150}, {880, 290}, {740, 120}, {784, 400}, {0, 0}};

Timed performing;

void textAt(const char *text, int y, uint16_t ink = CREAM, const lgfx::IFont *face = font::body()) {
  text = tr(text);
  if (face == font::body()) font::fit(c, text, W - 8, {face, font::small()});
  else c.setFont(face);
  c.setTextDatum(middle_center);
  c.setTextColor(ink);
  c.drawString(text, W / 2, y);
}

void title(const char *text) {
  c.fillRoundRect(4, 4, W - 8, 25, 7, BERRY);
  font::Box box(4, 4, W - 4, 29);
  textAt(text, 16, CREAM, font::title());
}

void drawPicker(uint8_t icon, const char *label, int index, int count) {
  drawPickerFrame(PICKER_Y);
  const int x = 22, y = PICKER_Y + 18;
  switch (icon) {
    case SNACK_ICON: c.fillTriangle(x - 8, y - 6, x + 8, y - 6, x, y + 9, GOLD); break;
    case VOICE_ICON: drawMusicNote(c, x - 2, y + 4, MINT); break;
    case SHOW_ICON: drawHeart(c, x, y - 3, 1.2f, CORAL); break;
    case STYLE_ICON: drawStar(c, x, y, 11, LILAC); break;
    case REST_ICON: drawSleepIcon(c, x, y); break;
    case PLAY_ICON: drawPlayIcon(c, x, y); break;
    case BACK_ICON: drawBackIcon(c, x, y); break;
    default: stickpets::registry.drawIcon(c, icon, x, y); break;
  }
  drawPickerLabel(PICKER_Y, label, index, count);
}

struct Home : Scene {
  Home() : Scene(HOME) {}
  void update(float dt) override;
  void draw() override;
} home;

struct Name : Scene {
  Name() : Scene(NAME) {}
  void enter() override {
    for (int i = 0; i < NAME_COUNT; ++i) if (strcmp(pet.name(), NAMES[i]) == 0) choice = i;
  }
  void update(float) override {
    if (in.b) choice = (choice + 1) % NAME_COUNT, pet.setName(NAMES[choice]), save();
    if (in.a) pet.naming = false, save(), go(home);
  }
  void draw() override {
    drawStage(c);
    title(T("Pick a name"));
    textAt(T("Hello, little singer!"), 67);
    drawBird(c, W / 2, FOOT, 85, HAPPY, PLAIN, pet.outfit);
    textAt(T("A: pick   B: next"), 185);
    drawPicker(STYLE_ICON, pet.name(), choice, NAME_COUNT);
  }
} namePicker;

struct Hatch : Scene {
  Hatch() : Scene(HATCH) {}
  int shakes = 0;
  void update(float) override {
    if (!in.shake || ++shakes < 12) return;
    life::hatch(pet, now(), rules);
    pet.naming = true;
    save();
    sound.play(jingle::hatch);
    go(namePicker);
  }
  void draw() override {
    drawStage(c);
    title(T("Encore Egg"));
    textAt(T("A star is inside..."), 57);
    drawEgg(c, shakes);
    c.fillRoundRect(6, 191, W - 12, 44, 8, NIGHT);
    {
      font::Box box(6, 191, W - 6, 222);
      textAt(T("Shake me!"), 206, CREAM, font::title());
    }
    for (int i = 0; i < 12; ++i) c.fillCircle(23 + i * 8, 224, i < shakes ? 2 : 1, i < shakes ? GOLD : LILAC);
  }
} hatch;

const games::PlayEntry GAMES[] = {
  {sing,   T("Sing it back"), VOICE_ICON, &pet.bestSing},
  {rhythm, T("Rhythm Tap"),   PLAY_ICON,  &pet.bestRhythm},
};

void drawGameCountdown(const games::Game &game) {
  drawStage(c);
  title(game.text.title);
  textAt(game.text.help, 68, CREAM, font::title());
  textAt(String(max(1, 3 - (int)((frameAt - sceneAt) / 700))).c_str(), 126, GOLD, &fonts::FreeSansBold24pt7b);
  textAt(game.text.controls, 193);
  if (&game == &rhythm) textAt(T("Hold B: quit"), 216, LILAC);
}

games::PlayFlow play({PLAY, COUNTDOWN, ROUND, RESULT}, pet, home, GAMES, sizeof GAMES / sizeof GAMES[0], {
  BACK_ICON,
  [](uint8_t icon, const char *label, int index, int count) {
    textAt(T("A: choose   B: next"), 185);
    drawPicker(icon, label, index, count);
  },
  [] {
    c.fillRect(0, 0, W, 30, NIGHT);
    title(play.current().game.text.title);
    drawBird(c, W / 2, 215, 50, HAPPY, static_cast<Form>(pet.form), pet.outfit);
    textAt(T("A or B: home"), 230);
  },
  [](Pet &p, int stars) {
    p.stars = min(999, p.stars + stars);
    p.fans = min(100.0f, p.fans + 12 + stars * 3);
  },
  drawGameCountdown,
  /*holdBLeaves=*/true, /*quietButtons=*/true,
});

const char *ifAsleep(const Pet &p) { return p.asleep ? T("Still resting") : nullptr; }
const char *beforeShow(const Pet &p) {
  if (p.asleep) return T("Still resting");
  return p.voice < 18 ? T("Rest my voice?") : nullptr;
}

void snack(Pet &p) {
  p.snacks = min(100.0f, p.snacks + 38);
  say(T("Crunch, crunch!"));
  sound.play(jingle::crunch);
  save();
}
void practise(Pet &p) {
  p.voice = min(100.0f, p.voice + 22);
  performing.start(700);
  say(T("La la la!"));
  sound.play(WARM_UP);
  save();
}
void perform(Pet &p) {
  p.voice -= 18;
  p.snacks = max(0.0f, p.snacks - 5);
  p.fans = min(100.0f, p.fans + 32);
  performing.start(1900);
  say(T("Encore!"));
  sound.play(ENCORE);
  save();
}
void dressUp(Pet &p) {
  p.style = min(100.0f, p.style + 38);
  p.outfit = (p.outfit + 1) % OUTFITS;
  say(OUTFIT_NAMES[p.outfit]);
  sound.play(jingle::star);
  save();
}
void rest(Pet &p) {
  p.asleep = !p.asleep;
  if (p.asleep) {
    p.voice = min(100.0f, p.voice + 25);
    performing.start(0);
    say(T("Shh..."), 900);
    sound.play(jingle::goodNight);
  } else {
    say(T("Back on stage!"));
    sound.play(jingle::goodMorning);
  }
  save();
}

const life::Action MENU[] = {
  {"feed", T("Snack"), SNACK_ICON, nullptr, snack, ifAsleep},
  {"practise", T("Practise"), VOICE_ICON, nullptr, practise, ifAsleep},
  {"perform", T("Perform"), SHOW_ICON, nullptr, perform, beforeShow},
  {"dress-up", T("Dress up"), STYLE_ICON, nullptr, dressUp, ifAsleep},
  {"sleep", T("Rest"), REST_ICON, nullptr, rest},
  {"play", T("Play"), PLAY_ICON, &play, nullptr, ifAsleep},
};
stickpets::HomeMenu menu(MENU, sizeof MENU / sizeof MENU[0]);

int birdScale() { return pet.stage == CHICK ? 85 : pet.stage == TEEN ? 96 : 107; }

void greet() {
  stickpets::cuddle();
  say(T("Hi, friend!"));
}

bool needBubble(M5Canvas &c, uint8_t mood, int x, int y) {
  if (mood != HOARSE) return false;
  drawMusicNote(c, x - 3, y + 5, BERRY);
  return true;
}

// Little skips on the stage; leave extra room for its tail on the left.
stickpets::HomeLife homeLife(pet, rules, {.hop = 6, .love = greet, .bubble = needBubble});

void Home::update(float dt) {
  homeLife.touches.left = 44 * birdScale() / 100 + 2;
  homeLife.touches.right = W - 2 - 36 * birdScale() / 100;
  homeLife.update(dt);
  if (menuOpen) {
    if (in.b) choice = (choice + 1) % menu.count();
    if (in.a) life::runAction(menu[choice], pet), menuOpen = false;
    if (in.holdA || in.holdB) menuOpen = false;
  } else if (in.b) {
    menuOpen = true;
    choice = 0;
  } else if (in.a && pet.asleep) {
    rest(pet);
  }
}

void drawHome(bool pickingGame = false) {
  const auto &mood = life::mood(pet, rules);
  drawStage(c, pet.asleep);
  stickpets::registry.drawRoom(c, pet);
  const int x = homeLife.x(), foot = FOOT - homeLife.lift();
  const bool singing = !pet.asleep && performing.left();
  const Mood face = homeLife.loving() || homeLife.bouncing() ? HAPPY : static_cast<Mood>(mood.id);
  drawBird(c, x, foot, birdScale(), face, static_cast<Form>(pet.form), pet.outfit, singing, homeLife.blinking(), homeLife.walk());
  stickpets::registry.drawWorn(c, x, foot, 1);
  homeLife.draw(c, FOOT);
  if (singing) {
    int side = x > W / 2 ? -1 : 1;
    drawMusicNote(c, x + side * 37, foot - 44, MINT);
    drawMusicNote(c, x + side * 48, foot - 57, GOLD);
    glint(c, x + side * 40, foot - 72, 3, CORAL);
  }
  c.fillRect(0, 0, W, 24, NIGHT);
  drawStar(c, 11, 12, 6, GOLD);
  {
    font::Box box(18, 0, W - 23, 24);
    textAt(pet.name(), 12, CREAM, font::title());
  }
  drawBattery(c, W - 23, 8, battery, charging);
  c.fillRoundRect(21, 24, W - 42, 13, 6, FLOOR);
  {
    font::Box box(21, 24, W - 21, 37);
    textAt(pickingGame ? T("Play a game") : life::stageName(pet, rules), 30, LILAC);
  }
  if (!pickingGame && !homeLife.loving()) {  // The greeting follows the hearts so they don't cover each other.
    if (saying.left()) drawBubble(c, said.c_str(), x, 81);
    else if (!homeLife.showing()) textAt(mood.text, 66, CREAM);
  }
}

void Home::draw() {
  if (scene == &play) return drawHome(true);
  drawHome();
  if (menuOpen) {
    const auto &item = menu[choice];
    textAt(T("A: choose   B: next"), 185);
    drawPicker(item.icon, item.icon == REST_ICON && pet.asleep ? T("Wake") : item.label, choice, menu.count());
    return;
  }
  c.fillRect(0, 184, W, H - 184, NIGHT);
  for (int i = 0; i < rules.needCount; ++i) {
    const auto &need = rules.needs[i];
    int x = 5 + (i % 2) * 66, y = 184 + (i / 2) * 19;
    c.setTextDatum(top_left);
    c.setFont(font::body());
    c.setTextColor(CREAM);
    {
      font::Box box(x + 14, y, x + 63, y + 14);
      c.drawString(tr(need.name), x + 14, y);
    }
    need.icon(c, x, y + 4, need.color);
    const float value = pet.*need.field;
    c.fillRoundRect(x, y + 14, 58, 3, 1, PANEL_HI);
    const int fill = 58 * value / 100;
    if (fill) c.fillRoundRect(x, y + 14, fill, 3, 1, need.low(pet) ? CORAL : need.color);
  }
  textAt(pet.asleep ? T("A: wake   B: menu") : T("A: say hi   B: menu"), 230, LILAC);
}

UpdatingScene updating(UPDATING, home);

void shiftClock(uint32_t, uint32_t shift) {
  if (pet.born && pet.born < CLOCK_REAL) pet.born += shift;
  if (pet.last && pet.last < CLOCK_REAL) pet.last += shift;
}
void tick(uint32_t clock) {
  if (!pet.stage || pet.naming || clock < pet.last + 60) return;
  const auto before = life::catchUp(pet, clock, rules);
  if (before != pet.stage) {
    save();
    if (scene == &home) say(T("New look!")), sound.play(jingle::levelUp);
  }
}
void formatState(char *text, size_t size) {
  const char *mood = pet.stage ? life::mood(pet, rules).text : "Unhatched";
  const auto &game = play.current().game;
  snprintf(text, size,
           "stage %s name %s naming %d mood %s voice %.0f fans %.0f snacks %.0f style %.0f outfit %s asleep %d "
           "stars %u bestSing %u bestRhythm %u game %s score %d mic %s\n",
           life::stageName(pet, rules), pet.name(), pet.naming, mood, pet.voice, pet.fans, pet.snacks, pet.style,
           OUTFIT_NAMES[pet.outfit], pet.asleep, (unsigned)pet.stars, (unsigned)pet.bestSing, (unsigned)pet.bestRhythm,
           game.text.title, game.score, voice::on ? "on" : "off");
}
}  // namespace
}  // namespace popstar

namespace stickpets {
namespace {
int portraitScale(float size) { return max(1, int(roundf(popstar::birdScale() * size))); }
}  // namespace

void drawPet(M5Canvas &c, int x, int foot, float size, Expression e) {
  constexpr Mood moods[] = {HAPPY, HAPPY, LONELY, SICK, ASLEEP};
  Mood face = moods[static_cast<uint8_t>(e)];
  const auto &p = popstar::pet;
  popstar::drawBird(c, x, foot, portraitScale(size), face, static_cast<Form>(p.form), p.outfit);
}

Anchor petHead(int x, int foot, float size) {
  int s = portraitScale(size);
  switch (popstar::pet.form) {
    case SUPERSTAR: return {x + 3 * s / 100, foot - 75 * s / 100 - 14 * s / 100, 56 * s / 100};
    case INDIE: return {x - 8 * s / 100, foot - 80 * s / 100, 54 * s / 100};
    case BUSKER: return {x + 8 * s / 100, foot - 84 * s / 100, 50 * s / 100};
    default: return {x + 3 * s / 100, foot - 48 * s / 100 - 24 * s / 100, 56 * s / 100};
  }
}

void reward(Reward kind, float amount) {
  auto &pet = popstar::pet;
  if (pet.asleep) return;
  float &need = kind == Reward::FUN ? pet.fans : kind == Reward::FOOD ? pet.snacks : pet.voice;
  need = constrain(need + amount, 0.0f, 100.0f);
}

}  // namespace stickpets

void setup() {
  using namespace popstar;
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

void loop() { runFrame(popstar::updating); }
