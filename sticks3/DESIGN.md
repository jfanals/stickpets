# StickPets: the engine's building blocks

A design for splitting this game into a small **engine**, **pets** (flavours) and **features**, so that a child's
agent can make a new pet, game or feature by copying an example. Scenes, data-driven life rules, separate save records,
five reusable games and optional features are in place. The starter shows how to use a
few of these pieces, including the shared Play flow. Timing Jump and Blow are still proposals.

## What it should feel like

- **Examples, not rules.** Many pets, games and features to copy from. Nothing has to follow a pattern to
  work: a pet can ignore any building block and draw or do whatever it likes in its own code.
- **One folder per pet.** Start with `extensions/<name>/pet.h` for its state. In the starter, `life.cpp` has the life
  tables, `creature.h` draws the art, and `main.cpp` sets up the scenes, actions and game. Copy the pieces you need.
- **Small, plain C++.** Structs of data and a few functions, no templates or macros to learn. The same code runs on
  the stick and in the simulator.
- **The simulator check is a help, not a gate.** Each pet, game and feature brings a short script that shows it works;
  agents run them to see they didn't break anything. A family can change or drop any of it.
- **Add, don't patch.** A new game or idea is an extension: a folder that hooks into any pet through the registry
  (`extensions/README.md`), picked by a stick's setup file. Upstream changes the core without shims, lists what
  breaks in `CHANGELOG.md`, and `./stickpets check` names the stick or extension that needs a fix.

## Layers

```
engine/     the stick: screen, buttons, shake and tilt, microphone, sound, naps, clock, Wi-Fi, updates, saving,
            scenes, menus and cards. Knows nothing about any pet.
life/       a pet's life: needs that drop over time, moods, naps, health, growing up, care, hatching and
            naming, the home screen, stats. Driven by a pet's data.
games/      game templates, each a whole game with a "skin" (what it looks like and says): Catch, Shake Meter,
            Memory, Sing Back, Spell It; Timing Jump and Blow later.
features/   optional extras a pet can switch on: hobby while away, collection (wardrobe, shelf), songbook, fact book,
            second food (teeth), bedtime by the clock, ...
stickpets/  the extension registry, the hooks a pet offers extensions (look.h: drawPet, petHead, reward) and
            its life at home (home_life.h: wandering, tilt, hearts on A, bounce, blinks, need bubbles).
extensions/ (beside core/) one folder per pet or extension: a pet's pet.h (state), creature.h (how it looks), its
            life tables, scenes and game skins; family/extensions/ holds a family's own.
sim/        the simulator, as today.
```

The starter lives in `extensions/starter/`. A stick's setup file, such as `sticks/starter.json`, picks one pet and
its extensions. `stick.py` builds just those beside `core/`. See [Make your own pet](MAKE-A-PET.md) for the setup file a new pet needs.

## The building blocks

### Scenes (engine)

Each screen is a scene object (`core/engine/scene.h`):

```cpp
struct Scene {
  const int id;
  const bool buttonClicks;

  explicit Scene(int id, bool buttonClicks = true) : id(id), buttonClicks(buttonClicks) {}
  virtual void enter() {}
  virtual void update(float dt) = 0;
  virtual void draw() = 0;
  virtual bool playing() const { return false; }
};
```

Scenes read the shared `in` and draw onto `c`. `go(scene)` switches scenes; the old scene still draws on the frame
when it switches, so it can hand off drawing. The engine runs input, the clock, power, naps, saving, sound and
Wi-Fi around the scenes.

### Input (engine)

As today: `a`, `b`, `holdA`, `holdB`, `shake` (one jolt), `tilt` (-1..1), plus `voice` (pitch and loudness while a
scene asks for the microphone). Presses from the Studio or the simulator come in the same way.

### Needs (life)

In `extensions/starter/life.cpp`, each need has its name, icon, colour, saved field, starting value, hourly drops,
and thresholds. For example:

```cpp
// Name, icon, colour, saved field, start, when to drop, {awake, asleep}, low, {hurt below, amount}, {mistake below, reset above}
{"Food", foodIcon, FOOD, &Pet::food, 65, BEFORE_SLEEP, {8, 3}, 25, {15, 10}, {}},
```

A separate mood list sets priority: the first matching rule wins, not the need with the lowest value. A rule can
check a need's low threshold or an extra condition (e.g. drowsy). If it lists both, either one is enough to match.
Each pet supplies its own byte mood IDs and a separate, required fallback mood. Health, sickness, tallying
mistakes and the care score are shared; each pet chooses which needs affect them. Each mistake row uses one
saved bit (eight are available): it can track a low need or explicitly track sickness. Needs point into named
fields in `struct Pet`. Pets inherit `life::State` for things the shared life rules and saves need, like the name,
stage, health, and timestamps.

A minute has hooks for pet-specific behaviour. Each need can use the sleep state before or after the sleep
hook. Then life caps the needs, runs feature minutes, and finally decides health and care.

### Actions (life)

Each home menu row has a label, a byte icon ID defined by the pet, and either a scene to open or an effect to run
in place. An optional refusal function returns a speech line and the shared runner plays the refusal sound.
See the starter's `MENU` in `extensions/starter/main.cpp`.

### Growing up (life)

The stage list gives names and start days, from egg through adult. An optional adult form list reserves slot 0
for the plain adult (for example, from an old save). The remaining rows give full and short names, minimum care
and optional maximum mistakes in priority order. If none match, the last form is the fallback. The starter shows a
commented-out form table in `life.cpp`. The dragon and robot use adult forms.

### The creature (pets)

The starter's `drawBlob(c, x, footY, radius, mood)` draws a creature from a few shapes. Its home screen and Catch
skin both use it; each decides what size and mood to draw. A pet draws its own egg and home. The engine shares helpers for stars, hearts, bars and
menu icons. You can also draw a pixel-art sprite instead of building it from shapes.

### Game templates (games)

`core/games/` has five reusable games. The `Game` interface takes frame input and draws onto a canvas; it doesn't
know about the pet or its saves. Each game's header defines its skin as a plain struct. The game owns the rules
and sounds and draws the shared score and prompts. The skin supplies the words, colours and pictures:

| Template | Played with | What the skin draws or supplies |
|---|---|---|
| Shake Meter | shake for points, pause while blocked | background, meter or object that grows, block warning, player |
| Catch | tilt to catch good things, dodge bad ones | background, good or bonus object, hazard, player |
| Memory | copy an A/B pattern | background, two symbols, pad labels and colours, player |
| Spell It | spell a word from memory | background, word list (at least two distinct uppercase words, easier first), player |
| Sing Back | sing the notes back (pitch) | background, listening and singing prompts, player |

Copy a skin from a pet such as the starter or popstar and keep it alive for as long as the game. For a new Catch
skin, change the sky, falling things, player and words. The timing, scoring and tilt stay the same unless you set
`CatchSkin::seconds` to cap the round (0 means no limit). The player drawing can read its own pet's state or ignore
it. The countdown and result title come from the skin; the Play picker can use a shorter label.

The optional `PlayFlow` in `core/games/play.h` gives a pet the picker, countdown, round and result. Copy the
starter's `GAMES` table in `main.cpp`. Each row names a game, picker label and icon, and best-score field the pet
saves. An optional result callback applies per-game rewards. The pet draws its home under the picker, its picker
art and any extras on the result card. Give the engine `play.leaveScene()` in its leave hook so it stops the game
even when napping. A whole new game is just another `Game`; see football or robot for examples.

### Features (features)

A feature is an extra a pet can leave out. Each entry in a pet's feature list names its saved record and any hooks
it needs (`core/features/feature.h`):

```cpp
struct Feature {
  const char *key;  // at most 13 characters before .a or .b
  FeatureRecord (*record)(Pet &);
  void (*minute)(Pet &) = nullptr;  // after needs are capped, before health and care
  bool (*news)(Pet &) = nullptr;    // consume one event, then the caller saves
  void (*drawRoom)(m5gfx::M5Canvas &, const Pet &) = nullptr;
};
```

`record` points to a versioned plain struct in the pet. New egg resets it along with the pet; there's no hidden
saved state in a scene. The table order also controls room layers, news priority and save checksums. There is no
generic action hook: list a feature's action where it belongs in the pet's menu. Bedtime is called from the
existing sleep hook rather than the later feature minute, so post-transition decay still uses the right sleep state.

- **Hobby** owns the in-progress job, project and one pending news slot. Activities share this scheduler so
  they keep working while away and only the latest completion that made news is shown.
- **Wardrobe**, **bookshelf** and **songbook** own the rewards separately. A completed craft auto-equips if wearable;
  a book adds to the shelf and shows the next fact; a new song goes in the songbook and is performed automatically.
  The robot can reuse the song picker and stage with its own singer, songs and reward without copying the hobby menu.
- **Second food** can affect a need without tracking a separate meter.
- **Bedtime** owns the clock schedule, night sleep and drowsiness. An energy-only nap still works without it.
  A dragon can reuse the policy, set its own hours, and decide how to draw the room or announce the alarm.

The reusable pieces (`Hobby`, `Bookshelf` with its card and shelf, `Songbook` with its picker and stage, and
`Bedtime` with its alarm clock drawing) are in `core/features/`.

### Saving (life)

Each pet has its own Preferences namespace. `life` holds the name as text, stage, form, care, whether the pet is
asleep and needs in the order of the pet's need table (up to eight); `player` holds stars and volume. The starter
also saves `best` for its Catch score. New egg keeps stars and resets the pet. Changing the order of saved need,
stage or form IDs needs a format migration; rearranging the fields in memory does not.

There are two sets of keys, with `.a` and `.b` suffixes. A save writes all of its parts to the inactive set, then
switches the single `active` record last. The marker carries each committed set's checksum, so a damaged active
set can fall back to the other complete set, but never to a mixture from an interrupted write.

With `life::PetSave` and `life::extra` (`core/life/store.h`), the marker covers `life`, `player` and a `save` list
of the save's number and the keys it wrote. Each extra record carries a checksum of its bytes and all three. A
record that is missing, damaged, of another size or version, not on the list, or left by an interrupted save
keeps its starting values. A pet can gain a record without losing its save, and older firmware after a rollback
still loads what it knows. A pet with its own save uses `life::ExtensionRecords` for its extensions instead.

### Words, colours and sounds

In each pet's files: names to choose from, mood words, action lines, stage and form names, and the palette.
A stick's setup file picks its language. See [Languages](extensions/README.md#languages) for translations and
fonts.

## A pet, all of it

Copy the [starter](extensions/starter/) for the smallest working example. A robot with a `battery` field could
supply a little drawing to show it and a quick effect to charge it. Separate records let it keep that field in
its own save:

```cpp
const Need NEEDS[] = {
  {"Battery", batteryIcon, BLUE, &Pet::battery, 80, BEFORE_SLEEP, {6, 1}, 20, {10, 5}, {10, 40}},
};
enum RobotMood : uint8_t { ROBOT_OK, LOW_BATTERY };
const MoodRule MOODS[] = {{{LOW_BATTERY, "Low battery!"}, &NEEDS[0]}};
const MoodInfo FALLBACK = {ROBOT_OK, "Ready!"};
const Need *const HURTS[] = {&NEEDS[0]};
const MistakeRule MISTAKES[] = {{LOW_NEED, &NEEDS[0]}, {SICKNESS}};
constexpr int MISTAKE_COUNT = sizeof MISTAKES / sizeof MISTAKES[0];
static_assert(MISTAKE_COUNT <= 8, "Pet::lows has only eight mistake bits");
float Pet::*const CARE[] = {&Pet::battery, &Pet::health};
enum Icon : uint8_t { I_PLUG };  // pet's own IDs, in its namespace
const Action MENU[] = {{"Charge", I_PLUG, nullptr, charge}};
const AgeStage STAGES[] = {{"Box", 0}, {"Kit", 0}, {"Bot", 1}, {"Mech", 3}, {"Mega", 6}};
const AdultForm FORMS[] = {
  {"Mega", "", 0}, {"Shiny Robot", "Shiny", 0.7f, 6}, {"Cool Robot", "Cool", 0.4f}, {"Patched Robot", "Patched", 0},
};
const Rules rules = {
  NEEDS, sizeof NEEDS / sizeof NEEDS[0], MOODS, sizeof MOODS / sizeof MOODS[0], FALLBACK,
  STAGES, sizeof STAGES / sizeof STAGES[0], FORMS, sizeof FORMS / sizeof FORMS[0],
  HURTS, sizeof HURTS / sizeof HURTS[0], MISTAKES, MISTAKE_COUNT,
  CARE, sizeof CARE / sizeof CARE[0],
};
```

The robot would also draw its body, then choose its games and the records and hooks in its own feature list.
A starter pet can use life and the menu without any feature records.
