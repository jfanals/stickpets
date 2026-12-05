# StickPets for AI coding agents

For any coding agent working in this repository: Codex, Claude Code, Gemini CLI, Cursor, Pi, or a builder in Bunny
Studio. **Inside Bunny Studio, the Studio's own instructions come first:** it tries a change in Practice, lands it with
its checks and sends it to the sticks itself, so never flash or push by hand there. The rest of this file is how a
grown-up and their agent change a family's pet without the Studio.

## What lives where

- `sticks3/core/`, `sticks3/extensions/`, `sticks3/sticks/` and the tools: StickPets itself, shared by every family.
  Don't change them for one family; a change for everyone is a pull request ([CONTRIBUTING.md](CONTRIBUTING.md)).
- `sticks3/family/`: this family's own pets, extensions and stick setups. Upstream never touches it: make changes
  here. A setup in `family/sticks/<setup>.json` wins over `sticks/<setup>.json`; it names one pet, its extensions and
  its language.
- `studio/`: Bunny Studio, not needed to build, play or flash.

## Make a change

1. Find the stick's setup (`sticks3/family/sticks/*.json`, else `sticks3/sticks/*.json`) and read it.
2. A game, a menu row, something to wear or a daily rhythm: read `.agents/skills/make-extension/SKILL.md` (Codex,
   Gemini CLI, Cursor and Pi also find it as the `make-extension` skill). A new pet: [sticks3/MAKE-A-PET.md](sticks3/MAKE-A-PET.md). How the engine fits
   together: [sticks3/DESIGN.md](sticks3/DESIGN.md).
3. Try it in the simulator, from `sticks3/`: `STICK=<setup> sim/run` opens a window; a script with a screenshot runs
   headless, e.g. `STICK=<setup> sim/run -e 'shake 30; wait 3s; shot hatched.png'` (more in
   [sticks3/README.md](sticks3/README.md)). Look at the screenshot before saying it works.
4. Check it: `./stickpets check <setup>` (every stick: `./stickpets check --strict`). To build firmware without the
   family's Wi-Fi details: `OTA_PASSWORD=x WIFI_FROM_NVS=1 ./stickpets check <setup>`.
5. Commit it in the family's copy.

## Put it on the stick

Ask the grown-up first. The Wi-Fi name, Wi-Fi password and update password come from the environment
(`WIFI_SSID`, `WIFI_PASSWORD`, `OTA_PASSWORD`), set by the grown-up; never write them into a file or a commit. From
`sticks3/`:

- **Over USB** (the first time, or a rescue): `STICK=<setup> pio run -e sticks3 -t upload`, with all three set. The
  stick keeps the Wi-Fi details.
- **Over Wi-Fi** after that, with the stick awake on the same network:
  `STICK=<setup> WIFI_FROM_NVS=1 OTA_PASSWORD=<the one it was built with> pio run -e ota -t upload`. A Wi-Fi update is
  on trial: if it doesn't come online, the stick goes back to the version before.

In a cloud sandbox there is no stick: push a branch or open a pull request on the family's copy, and give the grown-up
the command to run at home.

## Updates

`git fetch upstream && git merge upstream/main`, then `.agents/skills/update-stickpets/SKILL.md`: it checks every stick and fixes
only the family's own extensions.

## Rules

- Content is for children: kind, no scary or grown-up themes ("Content for children" in CONTRIBUTING.md).
- An extension never reaches the stick's storage, Wi-Fi, web or updates (`./stickpets check --strict` enforces it).
- No names, addresses, Wi-Fi details or keys in commits; `tools/leak-check` looks for them.
