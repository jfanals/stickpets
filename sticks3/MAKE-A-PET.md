# Make your own pet

Start in `sticks3/` with PlatformIO and SDL2 installed (see the [README](README.md#simulator)). We'll use `test` as the new pet's folder name. Pick your own short name for a real pet: use lowercase letters, digits or hyphens, starting with a letter and up to 12 characters.

1. Make the folders with `mkdir -p family/extensions family/sticks`. Copy the starter: `cp -R extensions/starter family/extensions/test`, and change `"name"` in `family/extensions/test/extension.json` to `"test"`.
2. In `family/extensions/test/pet.h`, change `SAVE_SPACE` from `starter` to `test` so the two pets don't share a save. Change `Puddle`, the first choice in `NAMES`, to `Sunny`.
3. In `family/extensions/test/creature.h`, change `BLOB` to `rgb(255, 196, 100)`. Try drawing your own creature or egg. `life.cpp` sets its needs, moods and stages. `main.cpp` has its `MENU` and `CATCH_SKIN`. To add a game, make it from a skin or write your own, add a row to `GAMES`, and give it a best-score field in `pet.h` (`&pet.bestX` in the row). The Play flow's options (your own countdown art, hold B to leave, no clicks while listening) are in `core/games/play.h`. To save something new, follow the comment in `Pet::save()` in `life.cpp`: a record with its own key in both lists, its fields copied in `save()` and back in `load()` like `best`. A pet that is already being played keeps its save: the new record starts at its starting values. Once a record has been saved, don't change its fields; add another record instead.
4. Give it a stick: make `family/sticks/test.json` with `{"pet": "test", "extensions": [], "language": "en"}`. Extensions you add later go in its list ([extensions/README.md](extensions/README.md)).

5. Try it: `STICK=test sim/run -e 'usb on; shake 12; press a; wait 1s; shot test.png'`. Open `sim/out/test.png` to see Sunny. Run `STICK=test sim/run` to play it in a window. To keep a check, copy `extensions/starter/check.sim` to `family/extensions/test/check.sim` and change what it expects. `./stickpets check test` replays it and builds the pet for the simulator and the real stick (without flashing it); run it after every change. Building for the real stick also needs the Wi-Fi and update passwords from [Building and updating](README.md#building-and-updating).

For more tests, add an executable `test/run` inside your pet folder. `sim/check` runs it after `check.sim`, with a
fresh save directory. See [the hook’s environment](extensions/README.md#one-extension).

Keep your colours, icons and screens in your pet's namespace: names like `PINK`, `ORANGE` and `SING` are already used by library headers.

**A game that listens.** To sing a tune back, skin `SingBack`. For loudness (blow, roar, cheer), copy `DinoRoar` from [dinosaur/games.cpp](extensions/dinosaur/games.cpp):

- `start()` calls `voice::start()` (speaker off, microphone on) and `stop()` calls `voice::stop()`. The Play flow calls `stop()` on every way out, naps included.
- `update()` calls `voice::update()` and reads `voice::level`. Count a sound only after a quiet gap, and set `heard` only for a real sound: it keeps the stick awake.
- If `voice::failed`, stop listening and keep A working. With no A to fall back on, set `noMic` and return `false`; clear it in `start()`.
- Inside `#ifdef SIM`, `sim::listeningFor(440)` in `start()` lets `hum right` and the T key make a sound.

**Text on a 135-pixel screen.** Speech bubbles and the countdown don't shrink text: keep bubble lines to about 12 letters and the countdown's help short. For a second help line, draw it yourself, like `drawDinoCountdown` in [dinosaur/main.cpp](extensions/dinosaur/main.cpp). Then look at every screenshot.

**Life at home.** The starter's home screen uses `HomeLife` ([Life at home](extensions/README.md#life-at-home)): your pet wanders, slides when you tilt the stick, gets hearts when you press A, bounces when you shake it, blinks and shows what it needs in a bubble, without any code of yours. Its art only needs to go where `homeLife.x()` and `homeLife.lift()` say, with its eyes shut while `homeLife.blinking()`. To change how it moves, set `homeLife.touches` in `start()`: `homeLife.touches.hop = 0;` walks instead of hopping, and `homeLife.touches.love = nullptr;` keeps A for your own idea.

**Want more?** Copy what helps and leave what doesn't. Things children ask for are extensions you add to a stick's setup file, each with its own `check.sim`: a second game ([second-game](extensions/second-game/)), a fact book ([fact-book](extensions/fact-book/)), a hat ([dress-up](extensions/dress-up/)) and going to bed at night ([bedtime](extensions/bedtime/)). To make a new one, copy the closest example from `extensions/` into `family/extensions/` ([extensions/README.md](extensions/README.md), or the `make-extension` agent skill).

- A mic game: [dinosaur](extensions/dinosaur/), [dragon](extensions/dragon/), [alien](extensions/alien/), [popstar](extensions/popstar/).
- A game from scratch: [football](extensions/football/), [robot](extensions/robot/).
- Adult forms: [dragon](extensions/dragon/), [robot](extensions/robot/).
- Four needs in a 2×2 layout: [popstar](extensions/popstar/main.cpp).
- A fact book: [wizard](extensions/wizard/).
- Features and bedtime: [starter-demo](sticks/starter-demo.json).
