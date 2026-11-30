# StickPets for the StickS3

Virtual pets for the M5Stack StickS3 (ESP32-S3, 135×240 screen, motion sensor, speaker). Start with the starter,
try another pet in `sticks/`, or [make your own](MAKE-A-PET.md).

## Playing

- Shake the egg to hatch it. Press B to look through the names and A to pick one.
- At home, A interacts with the pet and B opens the menu. In a menu, B moves to the next row and A chooses it.
  Look for Back, or hold B to leave a game.
- Feed it, play games, and let it rest. The starter plays Star Catch: tilt to catch stars and dodge rocks.
  Other pets have different games, care and ways of growing up. A stick can add more through extensions.
- On battery, the screen dims and the stick naps when left alone. Press A or B to wake it. The pet keeps living
  while the stick naps. Plug it into USB to keep it awake for an update.

## Building and updating

Install [PlatformIO Core](https://docs.platformio.org/en/latest/core/installation/index.html) and run these commands
from `sticks3/`. Flashing replaces the stock firmware. Back up anything you want to keep first.

```sh
STICK=starter pio run                     # build the starter
STICK=starter pio run -t upload           # flash over USB; pass --upload-port if needed
STICK=starter pio run -e ota -t upload    # flash over Wi-Fi; the default upload host is sticks3.local
./device-check                           # build without flashing and verify rollback support
```

`STICK=<setup>` picks `family/sticks/<setup>.json` or `sticks/<setup>.json`. It can also be a path to a setup file.
The default is `starter`. A setup names one pet, its extensions and its language. Updating a pet keeps its save in
flash; switching to a different pet uses a different save namespace.

Set `WIFI_SSID`, `WIFI_PASSWORD` and `OTA_PASSWORD` as environment variables before building, or provide them
through `ultimate-secret` (Ultimate's Secrets panel). The environment takes priority. A build with `WIFI_FROM_NVS=1`
uses the Wi-Fi credentials already saved on the stick, or plays offline if there are none. This still needs an OTA
password. For a local build check, `WIFI_FROM_NVS=1 OTA_PASSWORD=x ./device-check` is enough. Use a strong OTA password
for firmware you flash.

An update over Wi-Fi is on trial until it has been online for 5 seconds in a row. A restart or a minute without
being kept makes the bootloader go back to the previous version. A USB flash is not on trial.

### On the local network

The stick's pages have no login. Use them only on a trusted network:

- `http://sticks3.local/screen.bmp` shows the screen; `/state` shows the pet's state and the firmware version.
- `/press?key=a` presses A. Other keys include `b`, `holdA`, `holdB` and `shake`.
- `/imu` shows the motion sensor; `/nap?timer=20` naps now and wakes after 20 seconds.
- `/state` also lists why each new egg started: `N` New egg in Settings, `L<bytes>` a save that didn't load.
- Its last line, `firmware <commit> trusted <0|1> wifi <saved|none> image <sha> rejected <sha|->`, says which commit runs (`+`: built with changes), whether it is still on trial, whether Wi-Fi is saved, and the running image and the one the bootloader last turned down, by the first 16 hex digits of the SHA-256 at the end of each image (the last 32 bytes of `firmware.bin`). A turned-down image is followed by why, as the first start after it saw it: `gave-up` (not online 5 s in a row within its minute) or `aborted` (restarted while on trial), then how that start came about: `panic` (a crash), `watchdog`, `power-on` (the power button or a flat battery), `brownout`, `reset-pin`, `restart`, `nap`, `usb` or `other`. For example `rejected 0123456789abcdef aborted power-on`: the power went off before the new version was kept.

### Stick link

A paired stick can contact a Studio to send its state and screen and ask for updates (`core/link.cpp`). Before it
installs an update, it checks the image's length and SHA-256. The download and ArduinoOTA cannot run at the same
time. The new firmware goes on trial just as it does with ArduinoOTA.

`STICK_PAIRING=1` bakes the address from `STUDIO_URL`. `STICK_PAIRING=token` also bakes `STICK_TOKEN`. The stick saves
pairing values in flash. Builds without `STICK_PAIRING` use the saved ones.

`sim/link-check` tests the link against a fake Studio. Pass a `firmware.bin` to use it as the first image; otherwise
the check makes its own images.

## Simulator

The same game code runs on a computer through M5Unified's SDL2 build (`env:sim`). Install SDL2 so `sdl2-config` is on
`PATH` (`brew install sdl2` on macOS, or the SDL2 development package on Linux). Then, from `sticks3/`:

```sh
sim/run                      # play starter in a window; the save is in sim/save/
STICK=chicken sim/run        # play another setup (use SIM_SAVE to pick a save directory)
sim/run play.sim             # run a script headless, from a new egg; screenshots go to sim/out/
sim/run -e 'shake 30; wait 3s; shot hatched.png'
sim/run --show play.sim      # run a script in the window, in real time
sim/run --serve              # headless and plugged in; the stick's pages answer on localhost:8133
```

**In the window:**

- **A and B:** click the buttons, or press the A and B keys (also ← and ↓). Holding is a hold, as on the stick.
- **Power:** P, or the side button.
  - The first press switches the stick off; the next switches it on.
  - Switching on starts the program from scratch, and the clock syncs again.
- **Shake:** hold Space. Each jolt goes through the game's own shake detection.
- **Tilt:** hold `,` or `.`, or drag the screen sideways.
- **Hum:** hold T to hum the note a listening game wants. The computer's microphone works too if the app has permission to use it.
- **Time:** F adds an hour and Shift+F a day, to check what happens while time passes. The title shows the stick's clock.
- **Nap:** N naps now, and A or B wakes it.
  - Waking starts the program again, as on the stick: RTC memory is kept, the rest starts afresh.
  - On battery, which is the default, it naps by itself after 20 s untouched.
  - U plugs USB power in or out.
- **Window size:** drag to resize.
- **The stick's pages:** they answer at `http://localhost:8133` (`/screen.bmp`, `/state`, `/press?key=a`, `/imu`, `/nap`), just like on a stick. They don't answer while it naps, as on the stick.

**Scripts** have one command per line, and `#` starts a comment. A script runs in game time:

- Each frame takes exactly 33 ms of game time, however long it really takes.
- Random numbers start from the same seed.
- So the same script gives the same screens every time, and an hour of play takes a few seconds.

A script's world starts at 10:00 on 20 November 2026. Leading `clock`, `internet` and `usb` lines set things up before the stick starts. Script time runs on through naps and restarts: a `wait` or a run of shakes carries on after the stick wakes.

Wait at least a frame before the first `shot` (otherwise the screen is still black), and after a `clock` jump before `expect` so life sees the new time. `extensions/starter/check.sim` shows both waits.

| Command | |
|---|---|
| `press a` / `press b` / `press ab` | a click |
| `hold a 2s` | a hold, 1 s by default |
| `power` | the power button: off, or on again |
| `shake 30` | 30 shakes, 0.2 s apart |
| `tilt -0.5` | tilts left (-1) to right (1); `tilt 0` is flat |
| `hum 440` / `hum right` / `hum off` | hums a note; `right` hums the one a listening game wants |
| `clock 2026-11-20 19:25` / `clock 19:25` / `clock +3h` | sets or moves the world's time, in UK time; units are `ms` `s` `m` `h` `d` |
| `internet off` | the clock doesn't sync after a start |
| `usb on` / `usb off` | USB power: on battery it naps when left alone |
| `nap` | naps now |
| `wait 2s` | lets the game run |
| `shot name.png` | saves the screen to `SIM_OUT` (default `sim/out/`) |
| `state` / `call /imu` | prints `/state` or another page |
| `state name.txt` | saves the raw `/state` response to `SIM_OUT`, like `shot` |
| `expect stage Baby .* stars [1-9]` | fails the run with exit code 1 unless `/state` matches the regular expression |

## Checks

- `sim/check [setup]` replays the pet's `check.sim` from a new egg. Screenshots go to `sim/out/<setup>/`.
- `./stickpets check [setup]` runs simulator checks and device builds. Leave out the setup to check every stick
  in `sticks/` and `family/sticks/`. `--strict` makes extension safety warnings fail the check. A step that runs
  over 15 minutes (`STICKPETS_STEP_LIMIT` seconds) has stalled: it is stopped with all its processes and fails,
  named in the summary, with its last lines kept in its log under `.pio/check/`.
- `./stall-check` checks that: a stalled step is stopped, named and fails the check.
- Use the real stick to check what the simulator can't: how buttons and motion feel, battery and deep sleep,
  sound and the microphone, Wi-Fi and hardware rollback, and memory limits.

## Languages

English is `en`; set `"language": "es"` or `"language": "it"` in a setup for Spanish or Italian. Try another
language without changing the setup with `STICK_LANGUAGE=es sim/run`. See [Languages](extensions/README.md#languages)
for translations and text checks.

## Layout

- `core/`: the shared engine, life rules, games and hooks. See [DESIGN.md](DESIGN.md).
- `extensions/`: the built-in pets, extra games, features and language packs. See [Extensions](extensions/README.md).
- `sticks/`: ready-to-use setup files.
- `family/`: [where to put your own pets and sticks](family/README.md).
- `sim/`: the simulator's hardware stand-ins and check tools.

## Hardware notes

- **Buttons:** A is G11 and B is G12, both active low. They wake the stick through ext1.
- **A nap** (`core/power.h`) keeps only what waking needs, after M5Stack's power levels (docs.m5stack.com/en/arduino/m5sticks3/m5pm1): the M5PM1, the ESP32-S3 in deep sleep with the buttons' pull-ups (L2), and the BMI270 (L1) in its suspend mode. L3B (M5PM1 G2: LCD backlight, mic, speaker) and the amplifier (G3) go off, and so does Wi-Fi; M5Unified powers them again at the next start. L1 stays on: the BMI270 shares the I2C bus with the M5PM1, and an unpowered chip on it is untested. Shake to wake (BMI270 any-motion → M5PM1 G4 → ESP32 G13) was removed on 20 November 2026 to save the battery.
- **The BMI270's INT1** stays switched off while awake. M5Unified maps data-ready to it, and that pulse woke the stick at once and turned a power-button press straight back on.
  - Do not unmap data-ready instead: M5Unified reads a sample only when the data-ready status is set, so the accelerometer then reads 0.
- **Flashing over USB:** the reset after a USB upload must be `watchdog_reset`. An RTS reset leaves the S3 in download mode.
- **Volume:** stays under about 60 %. Louder can reset the stick on battery.
