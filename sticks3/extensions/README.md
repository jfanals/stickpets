# Extensions

An extension adds something to a pet without changing the pet or the shared code: a game in Play, a row on the home
menu, something in the room, its own saved record. All ten pets host extensions. A stick's setup file names its pet
and extensions, here `sticks/starter-demo.json`:

```json
{"pet": "starter", "extensions": ["second-game", "fact-book", "dress-up", "bedtime"], "language": "en"}
```

`STICK=starter-demo sim/run` plays it, `STICK=starter-demo ./device-check` builds it for the stick, and
`sim/stick-check starter-demo` replays every extension's `check.sim` on it. `stick.py` checks the setup file and every
extension before the build and stops with a message on anything wrong. It then generates `registry.cpp`, which calls
each extension's `registerExtension()` in the setup file's order; that order is the order of their rows.

`./stickpets check` checks every stick in `sticks/` and `family/sticks/` this way, for the simulator and the real
stick, and its summary names the stick or extension that broke; `./stickpets check <stick>` checks just one. Run it
after every change and after every update from upstream (`CHANGELOG.md` lists what a family's extensions may need
to change). It also warns about any extension that reaches the stick's storage, Wi-Fi, web or updates (`WiFi*`,
`HTTPClient`, `Preferences`, `nvs_*`, `Update.h`, `esp_*`): the home Wi-Fi password lives in that storage. An
extension saves through `r.record`; only a pet keeps its own save.

## Make an extension

Copy the closest example into `family/extensions/<name>/`, rename it (folder, `extension.json`'s `name`, namespace
`ext_<name>`), add its name to a stick's setup file, and write its `check.sim`. The `make-extension` agent skill
(`.agents/skills/` at the repository's root) walks through it:

| It should… | Copy |
|---|---|
| add a game to Play | [second-game](second-game/) |
| add a home-menu row, a scene and something in the room | [fact-book](fact-book/) |
| be worn by the pet | [dress-up](dress-up/) |
| happen with the time of day | [bedtime](bedtime/) |

## One extension

One folder, in `extensions/` (upstream's) or `family/extensions/` (a family's own, which wins over an upstream one
with the same name):

- `extension.json`: `name` (the folder's name: lowercase letters, digits or -, at most 12), `version`, `kinds`
  (`game`, `feature`), the `records` it saves, and `checkStick`, the stick its `check.sim` is written for (menus
  differ between pets, so `stickpets check` replays it only there; without it, on every stick that has it).

A pet is an extension of kind `pet`, named by the setup file's `"pet"`: its `extension.json` lists its own saved
record keys (any names), and `"ownSave": true` marks a pet with a save of its own, whose extensions' records are
kept beside it (`life::ExtensionRecords`). The optional `"animal"` is a short lowercase English name such as
`"chicken"`. Every pet defines `drawPet`, `petHead` and `reward`
([core/stickpets/look.h](../core/stickpets/look.h)) for extensions to use.
- A `.cpp` with `void ext_<name>::registerExtension(stickpets::Registry &r)` (`-` becomes `_`).
- Its words in English, in its code: `T("Dress up")`. A translation of them may sit in `strings/<language>.json`
  (see [Languages](#languages)).
- `check.sim`: a simulator script for a stick with it.
- `test/`: optional host-side tests. PlatformIO does not build sources in this folder.

When the extension is the stick's **pet**, `sim/check` runs its executable `test/run` after `check.sim`. The
working directory is `sticks3/`. `STICK` selects the same setup that ran `check.sim`, with add-on extensions
removed if needed. `SIM_OUT` is the same per-stick output folder. `SIM_SAVE` is an empty temporary directory for
this hook only, removed after the check. Use a fresh subfolder for each script that needs a new egg. The language
override and text audit, when enabled, carry over. A nonzero exit fails the check.

What `registerExtension` can add ([core/stickpets/registry.h](../core/stickpets/registry.h)):

| Call | What it adds |
|---|---|
| `r.play(game, label, icon, best)` | a Play row after the pet's games; `best` is a field in the extension's own record |
| `r.menu(action, "play")` | a home-menu row after the pet's row with that id (last when there is none) |
| `r.record("<name>", data)` | a record saved with the pet: keyed `<name>` or `<name>-x`, a struct starting with `uint16_t version` |
| `r.newEgg(fn)`, `r.fullReset(fn)` | run before a pet's new egg or full reset on pets that offer those actions (the pet then saves) |
| `r.room(fn)` | drawn in the pet's room, behind the pet |
| `r.worn(fn)` | drawn over the pet at its head anchor, on pets that call `drawWorn` at home |
| `r.minute(fn)` | run each life minute after the pet's sleep rule, including catch-up, in setup-file order |
| `r.state(fn)` | words added to `/state`, after the pet's line, for `check.sim` |
| `r.icon(fn)`, `r.scene()`, `r.home()` | an icon for a row, an id for its own scene, the home scene to go back to |

A home-menu `life::Action` starts with a stable lowercase id (`"feed"`, `"play"`, `"sleep"`, `"settings"`, etc.),
then its display label. For an extension's row, use the extension's name as the id. Anchors match ids, so changing
or translating a display label does not move the extension row.

A pet that already has a save keeps it when an extension is added: the new record starts at its starting values.
Taking an extension out again keeps the rest of the save; its record is dropped at the next save.

## Languages

A stick's setup file picks its language: `"language": "es"` (`sticks/starter-es.json`). English is the default and
needs nothing. Words are written in English in the code and marked, and that English is their key:

- `T("Feed")` marks a word kept as data: a menu label, a mood, a game's title, a bubble passed to `say()`. It stays
  English in memory, so `/state` and `check.sim` read the same in every language.
- `tr(text)` is what the screen shows. The core's helpers (`drawBubble`, `drawPickerLabel`, `drawCard`, the
  countdown and result screens) call it themselves; text an extension draws with `c.drawString` gets `tr(...)`, and
  numbers go through a format: `snprintf(text, size, tr("Best %u"), best)`.
- Fonts go through roles ([core/engine/fonts.h](../core/engine/fonts.h)): `font::title()`, `big()`, `body()`,
  `small()`, `reading()`. An English stick gets today's fonts; a language with accents gets the same faces with
  Latin-1 letters. `font::fit(c, text, width, {font::title(), font::body()})` takes a smaller one when a translation
  is too long, and `font::Box box(left, top, right, bottom);` tells the text audit where text must stay.

A **language pack** is an extension named `lang-<code>`, of kind `language`, with the language's capital letters
(Spell It picks from them) and the fonts it needs ([lang-es](lang-es/extension.json)):

```json
{"name": "lang-es", "version": "0.1.0", "kinds": ["language"], "language": "es",
 "alphabet": "ABCDEFGHIJKLMNÑOPQRSTUVWXYZ", "fonts": "latin1"}
```

Its `strings/core.json` translates the core, and `strings/<extension>.json` each pet and extension:
`{"English": "translation"}`. An extension may carry its own `strings/<code>.json` instead, which wins over the
pack's; a word the core has too ("Back") can be left to `core.json`. A word with no translation shows in English.
`stick.py` checks each translation keeps the English's `%` formats and only letters the fonts can draw. Every `%` in
marked words is a format (`%d %u %s %lu %02d %.1f`, `%%`); a percent sign a screen shows goes outside them.

**Adding a language** is one new folder, `extensions/lang-<code>/` (or `family/extensions/lang-<code>/`, which wins),
with no change to the core: copy `lang-es`, set its code and alphabet, and translate. `python3 languages.py --todo
--language <code>` prints every word still missing as JSON to fill in; `python3 languages.py` lists what's missing
or unused per language. Then make a stick in it and run `./stickpets check <stick>`.

`stickpets check` replays each of upstream's English sticks once more in every upstream language pack
(`STICK_LANGUAGE=es sim/check <stick>` does one by hand), with the simulator's **text audit** on: any text that runs
past its box or the screen, or has a letter its font lacks, fails the check. Spanish and Italian run about a quarter
longer than English on a 135-pixel screen: shorten the translation first, then let `font::fit` take a smaller font.
A `check.sim` line starting `[en]` runs only in English, `[!en]` only in the others and `[!en !es]` in neither, for the few steps that depend
on the words (spelling a word in Spell It).

## Drawing and rewarding the pet

Every pet implements the hooks in [core/stickpets/look.h](../core/stickpets/look.h). There is no shared fallback:
if an extension calls a hook a pet hasn't defined, the firmware won't link. Extensions use them without knowing
the pet's individual art or needs:

| Call | What it does |
|---|---|
| `stickpets::drawPet(c, x, foot, size, expression)` | draws the current stage, form and clothes; `size = 1` is its size at home, and fixed-size art keeps its own size |
| `stickpets::petHead(x, foot, size)` | returns the head's `x`, `y` and `width` at the same placement and size, for things like a hat |
| `stickpets::registry.drawWorn(c, x, foot, size)` | draws the registered worn items at that head anchor; call it after drawing the pet at home |
| `stickpets::reward(kind, amount)` | applies `Reward::FUN`, `FOOD` or `REST` to the pet's own needs, clamped to 0–100; a pet can decline a reward, for example while asleep |

Expressions are `HAPPY`, `NEUTRAL`, `SAD`, `SICK` and `ASLEEP`, mapped to each pet's available faces. `reward`
does not save: the extension saves after it has updated its own state and rewarded the pet.

## Life at home

A pet's home screen can use `stickpets::HomeLife` ([core/stickpets/home_life.h](../core/stickpets/home_life.h)),
which all ten pets do: it wanders about and hops as it goes, slides when the stick is tilted, sends hearts and a chirp
on A (with a small cuddle, `reward(Reward::FUN, 2)`), bounces on a shake, blinks, and shows what it needs in a
thought bubble: the low need's icon at twice its size, a heart while it's sick, Zzz while it sleeps. The pet still
draws itself, where HomeLife says:

```cpp
stickpets::HomeLife homeLife(pet, rules);

void Home::update(float dt) {
  homeLife.update(dt);  // first: it reads A and the shake while the menu is closed and the pet is awake
  ...                   // the menu, waking up
}
void Home::draw() {
  ...                   // the room
  drawBlob(c, homeLife.x(), FOOT - homeLife.lift(), radius, homeLife.loving() ? HAPPY : mood, homeLife.blinking());
  homeLife.draw(c, FOOT);  // hearts, the bubble and Zzz, round petHead()
  if (!homeLife.showing()) ...  // the mood word, when no bubble says it
}
```

Guidelines, not rules: `homeLife.touches` ([HomeTouches](../core/stickpets/home_life.h)) switches any part off or
changes it, at any time: `left` and `right` (room to move), `hop` (0 walks; `walk()` gives a waddle's sway),
`wander`, `slide`, `blink`, `hearts`, `bubbles`, what A and a shake do (`love`, `bounce`, or `nullptr` to keep the
button for the pet's own use), their sounds, its own picture in the bubble for each mood (`bubble`), and flies while
it's messy (`messy`). `love()` and `bounce()` run those reactions from the pet's own controls, and `still()` ends one and lands it (a nap of its own). `/state` gains
`home x 67 lift 0 react - bubble Food` on a line of its own, for `check.sim`. The chicken waddles and pecks, the robot rolls on its
wheels: their `main.cpp` show a pet's own touches.
