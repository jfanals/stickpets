# Pop-star pet

Shake the Encore Egg, then pick a name with B and confirm with A. You get a little songbird with four needs: **Voice**, **Fans**, **Snacks**, and **Style**. B opens the menu and moves through it; A picks the highlighted action. At home the bird skips across the stage. Tilt to slide it, shake to make it bounce, or tap A for hearts and a hello. A wakes it if it's resting.

- **Snack** keeps the bird well. **Practise** warms up its voice. **Perform** plays its own tune and makes fans happy, but uses a little voice and food.
- **Dress up** cycles through a ribbon, bow tie, and star pin. **Rest** gives back voice straight away and then keeps restoring it over time; pick Wake or press A at home to get up early.
- **Sing it back:** hum in any octave and hold the note when the needle reaches the middle. B replays the phrase. Finish four phrases or play until three misses. Audio is measured only for pitch and loudness and isn't saved or sent.
- **Rhythm Tap:** press A for the round note or B for the diamond when it reaches the line. There are eight beats; no sequence to memorise.

Hold B to leave the countdown or round in both games. Holding A+B also stops a round. Finishing a game earns fans and can earn stars.

The bird becomes a Teen after one day and an adult after three. Regular care leads to **Superstar** (gold crown) or **Indie** (lilac beret); a bird that had more time on its own becomes a **Busker** (mint cap). All three can still play, sing, and be cared for. The warm-up and show tunes are original, as is the rhythm chart; Sing it back generates short phrases from notes.

From `sticks3/`, `sim/check popstar` replays the full show and writes native PNGs under `sim/out/popstar/`, including singing, hearts and rest. `STICK=popstar sim/run` plays in a window. `STICK=popstar ./device-check` builds without flashing.

## Notes from making this pet

- To add a game, add a row to `GAMES` in [main.cpp](main.cpp): the game, its picker label and icon, and the `Pet` field for its best score. [MAKE-A-PET.md](../../MAKE-A-PET.md) shows how to save an added best. The shared [Play flow](../../core/games/play.h) handles the scenes and banking the score; Popstar supplies its art and the fans bonus through hooks.
- `beginDevice` calls `play.leaveScene()` when leaving a scene or napping. The shared flow counts singing as input, releases the mic on exit, and skips the result if the mic fails. [games.cpp](games.cpp) keeps the four-phrase finish and the final "Nice voice!" pause with the game rather than adding scenes.
- [DESIGN.md](../../DESIGN.md#game-templates-games) lists Memory for A/B input, but [memory.cpp:7–56](../../core/games/memory.cpp#L7) scores sequence recall with a per-step deadline, not taps on a beat. Rhythm Tap implements the same [Game interface](../../core/games/game.h#L19) locally, with two moving lanes and a forgiving timing window.
- An action's icon in [actions.h](../../core/life/actions.h) is a plain byte, so a pet's icon numbers can live in its own namespace.
- Adult forms aren't used in [starter/life.cpp:40–43](../starter/life.cpp#L40). [rules.cpp:79–100](../../core/life/rules.cpp#L79) computes good minutes from a mean need value above 55 and tests forms from index 1 in order. Popstar keeps slot 0 unset and orders its three named forms by care. Rather than adding a shared record, it extends the starter's [versioned extra save pattern](../starter/life.cpp#L43) to hold both bests and the outfit.
- The [simulator check](check.sim) shows how to hum and drive both games. `expect` uses text from the pet's own state callback ([engine/web.cpp:61–64](../../core/engine/web.cpp#L61)), so Popstar exposes mic, outfit, game and score. `shot` reads the existing canvas and a frame-zero shot was black ([sim.cpp:264–274](../../sim/src/sim.cpp#L264)); the check waits one moment first. `press` uses 100 ms down plus 300 ms of script pacing ([sim.cpp:288–294](../../sim/src/sim.cpp#L288)), so the rhythm waits account for that rather than waiting a full beat between presses. The shared [result card](../../core/games/play.cpp) also needs its dismissal delay before the next menu input.
- The starter puts three icon-only meters side by side ([starter/main.cpp:166–173](../starter/main.cpp#L166)). Putting names and bars beside one another crowded the labels on the native image. Popstar lays out two rows of two with the meters below the names.
