# Wizard apprentice

Raise a little night familiar in its workshop. Shake the Rune Egg (or tap A) until it hatches, then use B to browse names and A to pick. At home the familiar shuffles around the workshop and slides when tilted. Tap A for hearts and sparks, or shake for a sparkling bounce. B opens the menu; B moves, A picks, and holding B backs out.

- **Eat:** a star cookie restores Snacks. Only staying low on Snacks can make the wizard unwell.
- **Study:** a book restores Curiosity, adds a spine to the shelf and opens a short real-world fact. The five facts cycle, so a favorite comes around again.
- **Brew:** a fizzy flask restores Mana. Mana is a care need, not a price for playing.
- **Play:** in **Potion Stir**, shake on `SHAKE!` and pause on `WAIT!`. Ten good shakes earn a star; a shake during `WAIT!` costs two points. In **Spell Cast**, remember a short word, then use B to move through the letters and A to pick. Each finished word earns a star; three misses end the round. Hold B to leave the countdown or a game, or hold A+B to leave a game. Leaving early doesn't award stars or a best score. Stars and both best scores are saved.

The familiar becomes an **Apprentice** after one day and follows **Sun**, **Star**, or **Moon** after two. Sun has an amber sun badge and red robe, Star has a pink star and plum robe, and Moon has a mint crescent and blue robe. The shared care history picks the path; all three keep the same actions and games.

From `sticks3/`, `sim/check wizard` hatches Nimbus, uses all three care actions, earns a star in each game, grows into Moon Path and checks the save across a power cycle. Open `sim/out/wizard/{egg,home,game1,game2,adult}.png` for the five screens. `STICK=wizard ./device-check` builds without flashing.

## Notes from following the kit

References below are relative to `sticks3/`. No kit or example files were changed.

- **First egg screenshot was black.** `MAKE-A-PET.md:20` waits on the *home* screen; an egg shot at time zero captured the sprite before the first draw (`sim/src/sim.cpp:264`, `core/engine/engine.cpp:193`). Added a short startup wait as in `extensions/starter/check.sim:3`.
- **Each game is one row.** In `main.cpp`, `GAMES` pairs a game from `games.cpp` with its picker label, icon and saved best-score field. `PlayFlow` runs the picker, countdown, round and result; it awards stars and updates the best. The wizard only supplies its picker art and the portrait below the result. The game's pace stays with the game, not the Play scenes.
- **Overstirring means ignoring the pause.** `core/games/shake_meter.cpp:9–24` picks random blocked windows; the skin cannot trigger one based on the rate of shaking. The first test resumed too early and dropped a score of six to zero. Kept the shared rule, made the state say `SHAKE!` or `WAIT!` as well as changing color, and used the seeded pause in the replay. Portrait and cauldron stay below the shared score and clock (`core/games/shake_meter.cpp:30–39`).
- **Spelling needed more breathing room.** `core/games/spell_it.cpp:15–20,54` sets memorizing and picking times in the game, not the skin. For a new reader, a four-letter word appears for about 1.3 seconds by default. The wizard feeds this game 60% of normal frame time, giving about 2.2 seconds to look and 8.3 seconds per letter at the start. The word and options are private (`core/games/spell_it.h:32–38`), and `/state` only shows what the pet adds (`core/engine/web.cpp:61–64`), so I read the seeded word and cards from screenshots and scripted actual button presses instead of adding a test-only input. The wizard's skin supplies its own short words and phase portraits.
- **Mood conditions are OR, not AND.** `core/life/rules.cpp` allows a mood to match a low need or an extra predicate. The wizard sticks to one condition per mood (sickness or one low meter).
- **Growth and reading need their own glue.** The starter has no adult forms and only catches up silently (`extensions/starter/life.cpp:40–44`, `extensions/starter/main.cpp:182–184`). The wizard reserves the plain adult in form slot 0 and does a short celebration on Home rather than adding a scene. `FactCard` finds the latest fact from the saved book count (`core/features/bookshelf.cpp:18–21`), so Study increments and saves the count before opening it. The wizard can reuse those pieces without copying the hobby scheduler or the optional-feature list.
