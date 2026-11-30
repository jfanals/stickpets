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

Pet pet;

enum Icon : uint8_t { COOKIE, BOOK, FLASK, PLAY_ICON, SPELL_ICON, BACK_ICON };

namespace {
enum Screen { HATCH, NAME, HOME, STUDY, PLAY, COUNTDOWN, GAME, RESULT, UPDATING };
constexpr int FOOT = 177, PICKER = 193, HATCH_STEPS = 12;
constexpr int NAME_COUNT = sizeof NAMES / sizeof NAMES[0];
constexpr const char *FACTS[] = {
  T("Stargazing: The Moon does not make its own light. It reflects light from the Sun."),
  T("Night Flyers: An owl cannot move its eyes much. It turns its whole head to look around."),
  T("Comet Tails: A comet's gas tail points away from the Sun, even as the comet flies away."),
  T("Firefly Lights: Fireflies make light inside their bodies. Some flash to find a mate."),
  T("Rainbow Lab: Water droplets bend and split sunlight into the colors of a rainbow."),
};

Timed cheering;
Icon prop = PLAY_ICON;

void textAt(const char *text, int y, uint16_t ink = PAPER, bool bold = false) {
  c.setFont(bold ? font::title() : font::body());
  c.setTextDatum(middle_center);
  c.setTextColor(ink);
  c.drawString(tr(text), W / 2, y);
}

void iconAt(Icon icon, int x, int y) {
  switch (icon) {
    case COOKIE: drawCookie(c, x, y, 8); break;
    case BOOK: drawBook(c, x, y, LILAC); break;
    case FLASK: drawFlask(c, x, y); break;
    case PLAY_ICON: drawPlayIcon(c, x, y); break;
    case SPELL_ICON: drawSigil(c, x, y, 8, LILAC); break;
    case BACK_ICON: drawBackIcon(c, x, y); break;
    default: stickpets::registry.drawIcon(c, icon, x, y); break;
  }
}

void picker(Icon icon, const char *label, int index, int count) {
  textAt(T("A: pick   B: next"), 184);
  drawPickerFrame(PICKER);
  iconAt(icon, 22, PICKER + 18);
  drawPickerLabel(PICKER, label, index, count);
}

struct Home : Scene {
  Home() : Scene(HOME) {}
  void update(float dt) override;
  void draw() override;
} home;

features::FactCard factCard(STUDY, home, pet.shelf, FACTS, sizeof FACTS / sizeof FACTS[0]);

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
    if (scene != this) return home.draw();
    drawWorkshop(c, pet);
    textAt(T("Pick a name"), 28, PAPER, true);
    textAt(T("Your new familiar!"), 49, MUTED);
    drawWizard(c, W / 2, FOOT, 0.91f, DELIGHTED, PLAIN);
    picker(SPELL_ICON, pet.name(), choice, NAME_COUNT);
  }
} namePicker;

struct Hatch : Scene {
  Hatch() : Scene(HATCH) {}
  int shakes = 0;
  void update(float) override {
    if (!in.shake && !in.a) return;
    if (++shakes < HATCH_STEPS) {
      M5.Speaker.tone(420 + shakes * 35, 60);
      return;
    }
    life::hatch(pet, now(), rules);
    pet.naming = true;
    save();
    sound.play(jingle::hatch);
    go(namePicker);
  }
  void draw() override {
    if (scene != this) return namePicker.draw();
    drawWorkshop(c, pet);
    textAt(T("Rune Egg"), 28, PAPER, true);
    textAt(T("A little magic inside"), 49, MUTED);
    drawRuneEgg(c, shakes);
    c.fillRect(0, 189, W, H - 189, NIGHT);
    {
      font::Box box(0, 189, W, 215);  // Above the row of runes.
      textAt(T("Shake the egg!"), 201, PAPER, true);
    }
    for (int i = 0; i < HATCH_STEPS; i++) {
      drawSigil(c, 18 + i * 9, 218, 2, i < shakes ? MINT : EDGE);
    }
    font::Box box(0, 222, W, H);
    textAt(T("Or tap A"), 231, MUTED);
  }
} hatch;

const games::PlayEntry GAMES[] = {
  {potionStir, T("Potion Stir"), FLASK, &pet.bestStir},
  {spellCast,  T("Spell Cast"),  SPELL_ICON, &pet.bestSpell},
};

games::PlayFlow play({PLAY, COUNTDOWN, GAME, RESULT}, pet, home, GAMES, sizeof GAMES / sizeof GAMES[0], {
  BACK_ICON,
  [](uint8_t icon, const char *label, int index, int count) { picker(static_cast<Icon>(icon), label, index, count); },
  [] {
    drawWizard(c, W / 2, 221, 0.48f, DELIGHTED, static_cast<Form>(pet.form));
    textAt(T("A or B: home"), 232);
  },
  nullptr,  // Default star reward.
  nullptr,  // Default countdown art.
  true,     // Hold B to leave.
  true,     // Let the games play their own button sounds.
});

void cheer(Icon icon, const char *line) {
  prop = icon;
  cheering.start(2300);
  say(line, 2300);
}
void eat(Pet &p) {
  p.snacks = min(100.0f, p.snacks + 40);
  cheer(COOKIE, T("Crunch, crunch!"));
  sound.play(jingle::crunch);
  save();
}
void study(Pet &p) {
  p.curiosity = min(100.0f, p.curiosity + 42);
  p.shelf.finishBook();
  save();
  factCard.showLatest();
}
void brew(Pet &p) {
  p.mana = min(100.0f, p.mana + 42);
  cheer(FLASK, T("Fizz and sparkle!"));
  sound.play(jingle::star);
  save();
}
const life::Action MENU[] = {
  {"feed", T("Eat"), COOKIE, nullptr, eat},
  {"study", T("Study"), BOOK, nullptr, study},
  {"brew", T("Brew"), FLASK, nullptr, brew},
  {"play", T("Play"), PLAY_ICON, &play},
};
stickpets::HomeMenu menu(MENU, sizeof MENU / sizeof MENU[0]);

float wizardScale() { return pet.stage == ADULT ? 1.11f : pet.stage == APPRENTICE ? 1.00f : 0.91f; }

void spark() {
  stickpets::cuddle();
  cheer(PLAY_ICON, T("Tiny sparks!"));
}

bool needBubble(M5Canvas &c, uint8_t mood, int x, int y) {
  if (mood == HUNGRY) drawCookie(c, x, y, 9);
  else if (mood == LOW_MANA) drawFlask(c, x, y);
  else if (mood == RESTLESS) drawBook(c, x, y, LILAC);
  else return false;
  return true;
}

// Small shuffling steps; a tap or a shake still makes a little spell.
stickpets::HomeLife homeLife(pet, rules, {.hop = 2, .love = spark, .bounce = spark,
                                          .bounceSound = jingle::chirp, .bubble = needBubble});

void drawHome() {
  const auto &mood = life::mood(pet, rules);
  drawWorkshop(c, pet);
  stickpets::registry.drawRoom(c, pet);
  const int x = homeLife.x(), foot = FOOT - homeLife.lift();
  const bool reaction = cheering.left();
  const Mood face = reaction || homeLife.loving() ? DELIGHTED : pet.asleep ? LOW_MANA : static_cast<Mood>(mood.id);
  drawWizard(c, x, foot, wizardScale(), face, static_cast<Form>(pet.form),
             pet.asleep || homeLife.blinking(), homeLife.walk());
  stickpets::registry.drawWorn(c, x, foot, 1);
  homeLife.draw(c, FOOT);
  if (reaction) {
    int side = x > W / 2 ? -1 : 1;
    if (prop == PLAY_ICON) {
      drawSigil(c, x + side * 43, foot - 55, 5, HONEY);
      drawSigil(c, x + side * 52, foot - 71, 4, LILAC);
    } else {
      iconAt(prop, x + side * 43, foot - 28);
    }
  }
  c.fillRect(0, 0, W, 25, NIGHT);
  c.setFont(font::title());
  c.setTextDatum(middle_left);
  c.setTextColor(PAPER);
  {
    font::Box box(0, 0, W - 24, 25);
    c.drawString(tr(pet.name()), 9, 13);
  }
  drawBattery(c, W - 24, 8, battery, charging);
  textAt(life::stageName(pet, rules), 30, pet.stage == ADULT ? HONEY : MUTED);
  if (!homeLife.loving() && (saying.left() || !homeLife.showing())) {
    c.fillRoundRect(9, 39, W - 18, 16, 7, NIGHT);
    font::Box box(9, 39, W - 9, 55);
    textAt(saying.left() ? said.c_str() : mood.text, 47);
  }
}

void Home::update(float dt) {
  homeLife.touches.left = int(roundf(39 * wizardScale())) + 2;
  homeLife.touches.right = W - 1 - homeLife.touches.left;
  homeLife.update(dt);
  if (menuOpen) {
    if (in.b) choice = (choice + 1) % menu.count();
    if (in.a) {
      const auto &action = menu[choice];
      menuOpen = false;
      life::runAction(action, pet);
    }
    if (in.holdA || in.holdB) menuOpen = false;
  } else if (in.b) {
    menuOpen = true;
    choice = 0;
  }
}
void Home::draw() {
  drawHome();
  if (scene == &play) return;  // The Play picker draws over the workshop, not the needs bars.
  if (menuOpen) {
    const auto &item = menu[choice];
    picker(static_cast<Icon>(item.icon), item.label, choice, menu.count());
    return;
  }
  c.fillRect(0, 184, W, H - 184, NIGHT);
  for (int i = 0; i < rules.needCount; i++) {
    const auto &need = rules.needs[i];
    int y = 191 + 13 * i;
    c.setFont(font::body());
    c.setTextDatum(middle_left);
    c.setTextColor(PAPER);
    need.icon(c, 5, y - 3, need.color);
    {
      font::Box box(25, 184, 83, 226);  // Needs labels end where the bars begin.
      c.drawString(tr(need.name), 25, y);
    }
    drawBar(c, 83, y - 3, 45, pet.*need.field, need.color);
  }
  font::Box box(0, 226, W, H);
  textAt(T("B: menu"), 233, MUTED);
}

UpdatingScene updating(UPDATING, home);

void shiftClock(uint32_t, uint32_t shift) {
  if (pet.born && pet.born < CLOCK_REAL) pet.born += shift;
  if (pet.last && pet.last < CLOCK_REAL) pet.last += shift;
}
void tick(uint32_t clock) {
  if (!pet.stage || pet.naming || clock < pet.last + 60) return;
  uint8_t before = life::catchUp(pet, clock, rules);  // the stage before catching up
  if (before != pet.stage) {
    save();
    if (scene == &home) {
      cheer(PLAY_ICON, pet.stage == ADULT ? T("A new wizard!") : T("I grew!"));
      sound.play(jingle::levelUp);
    }
  }
}
void formatState(char *text, size_t size) {
  const auto &game = play.current().game;
  bool scored = scene->id == GAME || scene->id == RESULT;
  const char *mood = pet.stage ? life::mood(pet, rules).text : "Unhatched";
  snprintf(text, size, "stage %s name %s mood %s mana %.0f snacks %.0f curiosity %.0f health %.0f "
                       "books %u stars %u stir %u spell %u game %s score %d\n",
           life::stageName(pet, rules), pet.name(), mood, pet.mana, pet.snacks, pet.curiosity, pet.health,
           (unsigned)pet.shelf.books, (unsigned)pet.stars, (unsigned)pet.bestStir, (unsigned)pet.bestSpell,
           scored || scene->id == COUNTDOWN ? game.text.title : "-", scored ? game.score : 0);
}
}  // namespace

namespace stickpets {

void drawPet(M5Canvas &c, int x, int foot, float size, Expression e) {
  constexpr Mood moods[] = {DELIGHTED, HAPPY, RESTLESS, SICK, LOW_MANA};
  Mood face = moods[static_cast<uint8_t>(e)];
  drawWizard(c, x, foot, wizardScale() * size, face, static_cast<Form>(pet.form));
}

Anchor petHead(int x, int foot, float size) {
  float s = wizardScale() * size;
  // The wizard already wears a pointed hat; perch on its tip.
  return {x - int(roundf(2 * s)), foot - int(roundf(94 * s)), int(roundf(74 * s))};
}

void reward(Reward kind, float amount) {
  float &need = kind == Reward::FUN ? pet.curiosity : kind == Reward::FOOD ? pet.snacks : pet.mana;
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
