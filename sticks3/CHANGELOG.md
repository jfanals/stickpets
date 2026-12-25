# Changelog

What changed in StickPets (the stick's core, upstream's extensions and the tools), newest first. A family's copy
follows upstream without shims: when the core changes, family extensions change with it. **Breaking changes** says
what a family extension or pet has to change and how; the `update-stickpets` skill reads it after an update, runs
`stickpets check` and fixes only `family/`.

Read the part an update brought with `git diff <before> HEAD -- sticks3/CHANGELOG.md`.

## [Unreleased]

### Breaking changes

- **Keyed strings are gone.** `stickpets::Text`, `r.strings()`, `r.text()` and `strings/en.h` are removed: write the
  English in the code, marked `T("Dress up")`, and draw it with `tr()` (or a core helper, which translates). A
  family extension with a `strings/en.h` moves each text to where `r.text("<key>")` read it, inside `T()`.
- **`strings/` in an extension holds translations only:** `strings/<language>.json`. Anything else there fails the
  build.

### Added

- **The Studio follows a builder's wish step by step.** Friends shows where each builder is (working on it for how
  many minutes, putting it in Practice, ready to try) and the `builder_name` tool says the same to Bun-Bun, which no
  longer guesses how long is left. Play switches to Practice when a builder's version goes in. When a stick keeps a
  new version, Bun-Bun gets a 📟 note to tell the child. Up to two builders work at once, each on its own wish.
- `DESIGN.md`: three lessons from children playing (shake games, chance, an unwell pet that still looks like itself).
- **Life at home** (`core/stickpets/home_life.h`, "Life at home" in `extensions/README.md`). `stickpets::HomeLife`
  gives a pet's home screen some life: it wanders and hops, slides when tilted, gets hearts and a chirp on A,
  bounces on a shake, blinks, and shows a thought bubble for a low need (Zzz asleep). Every upstream pet and the
  starter use it, each with its own touches; any part can be switched off. `/state` gains `home x … lift … react …
  bubble …` on pets that use it. `sim/sheet` makes a contact sheet of frames to judge motion.
- **Languages.** `"language": "es"` in a stick's setup file builds it in Spanish (`it`: Italian). A language is a
  pack, `extensions/lang-<code>/`, with its alphabet, fonts and translations; adding one needs no core change
  ("Languages" in `extensions/README.md`). English sticks are unchanged, byte for byte.
- Font roles, `font::title()`, `big()`, `body()`, `small()`, `reading()` (`core/engine/fonts.h`): today's fonts in
  English, Latin-1 versions in Spanish and Italian. `font::fit` and `font::Box`.
- `STICK_LANGUAGE=<code>` builds or replays any stick in another language (`sim/run`, `sim/check`,
  `sim/stick-check`, `device-check`), with the simulator's text audit (`SIM_TEXT_AUDIT=1`) on: text past its box or
  a letter its font lacks fails. `stickpets check` replays upstream's English sticks in every upstream pack and lists
  the words each language still lacks.
- `languages.py`: the words each pack is missing (`--todo` prints them as JSON to fill in).
- `check.sim` lines starting `[en]` or `[!en]` run only in English, or only in other languages.
- Spell It works on letters, not bytes, and takes its letters from the language pack (Ñ in Spanish).
- `sticks/starter-es.json`, `starter-it.json`, `wizard-es.json` and `dragon-it.json`.
- `/state` says why the bootloader turned the last image down, after `rejected <sha>`: `aborted <start>` (restarted
  while on trial) or `gave-up <start>` (not online in its minute), with how the start after it came about, e.g.
  `aborted power-on`. Kept in NVS (`trial`) until another image is turned down. Before, a turned-down update
  didn't say whether it crashed, gave up or lost power.

### Changed

- **Newer versions underneath:** M5Unified and M5GFX 0.3.2, M5PM1 pinned at 1.0.7, and the Studio on Ultimate v2
  (2026.12). A Studio built before this needs a new image, and a backup first: "From an image before December 2026" in
  [studio/README.md](../studio/README.md). The stick's platform stays at espressif32 8.0.0, because its firmware
  doesn't build on 9.0.0 (Arduino core 4, ESP-IDF 6.1) yet.

### Fixed

- **The simulator could freeze as the stick started** (about one start in two hundred on a busy computer, such as a
  Studio during its Update): LovyanGFX took a late thread for a debugger's breakpoint and waited for a frame that
  `M5.begin()` never let it draw. `stickpets check` then sat on that step for half an hour. Its clock thread no
  longer sees gaps (`sim/src/sim.cpp`).
- **`stickpets check` stops a stalled step:** each step runs in a process group of its own, and one that runs over
  15 minutes (`STICKPETS_STEP_LIMIT`) is stopped with all its processes and fails, named in the summary with its
  last lines. Stopping `stickpets check` stops its steps too. `stall-check` tests it.
- `studio/sync` says when the Studio gave no answer, and leaves the progress lines out of a red result.
- Bun-Bun can remember a child's ideas and likes again: Ultimate had stopped offering it the `remember` tool.

## [0.2.0] - 2026-11-29

### Breaking changes

- **The cookbook is gone.** `cookbook/`, its `starter.patch` recipes and `cookbook/check` are deleted. Every recipe
  is an extension now: `extensions/fact-book`, `second-game`, `dress-up` and `bedtime`. Something made from a recipe
  keeps working where it is; to share a new idea, make an extension (`.agents/skills/make-extension`).
- **`sim/check` names a stick's plain build after the stick,** not the pet (`.pio/<stick>.plain.json`). Only a script
  that read that file by name needs to change.
- **Landings run `sticks3/stickpets check`** (every stick) instead of `sticks3/sim/check` (one stick).

### Added

- `stickpets check [--strict] [-j N] [stick…]`: builds every stick for the simulator and the real stick,
  replays each pet's scripts and each extension's `check.sim`, and names exactly which stick or extension broke. It
  also runs the safety lint (extensions must not reach NVS, Wi-Fi, HTTP or updates; a warning unless `--strict`),
  `core-edit-check` (always a warning) and, checking every stick, `sim/stickpets/check`. Landings run it.
- `"checkStick"` in an `extension.json`: the stick its `check.sim` is written for, where `stickpets check` replays
  it (without it: on every stick that has the extension).
- Registry hooks `r.worn(fn)` (drawn on the pet at home, at its head anchor) and `r.minute(fn)` (each life minute,
  after the pet's own sleep rule). Pets call `stickpets::registry.drawWorn(...)` after drawing themselves at home;
  a pet that doesn't simply shows nothing worn. All eight public pets do.
- `extensions/dress-up` (a hat at the head anchor) and `extensions/bedtime` (asleep at night, up in the morning).
  `sticks/starter-demo.json` carries all four example extensions.
- This changelog, and the agent skills `update-stickpets` and `make-extension` in `.agents/skills/`.

## [0.1.0] - 2026-11-29

### Breaking changes

- **The core split.** `src/` became `core/` (shared code), `extensions/` (upstream's pets and extensions) and
  `family/` (a family's own pets, extensions and stick setup files, which upstream never touches). A pet in
  `src/pets/<name>/` moves to `family/extensions/<name>/` with an `extension.json` of kind `pet`.
- **Every stick builds from a setup file** (`family/sticks/<stick>.json` or `sticks/<stick>.json`, picked with
  `STICK=`); the `custom_pet` build option and the per-pet `[env:…]` sections are gone.
- **Every pet defines `stickpets::drawPet`, `petHead` and `reward`** (`core/stickpets/look.h`). There is no
  fallback: a pet without them doesn't link.
- **A home-menu `life::Action` starts with a stable lowercase id** (`"feed"`, `"play"`, …) before its label.

### Added

- Extensions: a folder with `extension.json`, a `registerExtension(stickpets::Registry &)`, `strings/en.h` and a
  `check.sim`. Hooks for Play rows, menu rows, saved records, new egg and full reset, the room, `/state`, icons and
  scenes. `stick.py` checks each extension and generates the stick's `registry.cpp`.
- A pet with its own save (`"ownSave": true`) keeps its extensions' records beside it.
