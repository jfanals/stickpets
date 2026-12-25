# Set up StickPets

Every step to go from a new StickS3 to a child playing with their pet and changing it in the Studio. An agent (Claude
Code, Pi) can follow this file for you: the README has the prompt. Commands run from this repository's folder. To
change the pet with your own coding agent instead, without the Studio, see [Without the Studio](#without-the-studio).

## 1. Choose the pet

Ask your child which pet they want: `starter`, `dragon`, `dinosaur`, `alien`, `robot`, `wizard`, `football`,
`popstar` or `chicken`. Each has a setup file in `sticks3/sticks/<pet>.json`, in English. Call it `PET` below (for
example `PET=dragon`).

For a stick in Spanish or Italian, give it your family's own setup file, which wins over the shared one, and commit
it (the Studio starts from this checkout's last commit):

```sh
mkdir -p sticks3/family/sticks
cp sticks3/sticks/$PET.json sticks3/family/sticks/$PET.json   # then set "language" to "es" or "it" in it
git add sticks3/family/sticks/$PET.json && git commit -m "Our $PET stick"
```

## 2. Install what the computer needs

- [Docker](https://www.docker.com/products/docker-desktop/) with Compose (Docker Desktop on a Mac or Windows; Docker
  Engine on Linux). Check: `docker compose version`.
- Git and Node.js 20 or newer (the deploy script uses `node` to write the Studio's settings).
- [PlatformIO Core](https://docs.platformio.org/en/latest/core/installation/index.html) for the stick's first install
  over USB, the only time the stick needs the cable: `pipx install platformio` (or `python3 -m pip install --user
  platformio`). Check: `pio --version`.

On Windows, run steps 3 and 5 in WSL 2 (Ubuntu) with Docker Desktop's WSL integration turned on, and find the
computer's address with `ipconfig` in PowerShell (the Wi-Fi adapter's IPv4 address, not WSL's). WSL can't see USB
devices by itself, so do step 4 in PowerShell, with Git, Python and PlatformIO installed in Windows.

## 3. Start the Studio

Find the computer's address on the home network (on a Mac `ipconfig getifaddr en0`, on Linux `hostname -I`), called
`IP` below. Then write `studio/.env`, which stays on this computer, with the real address and pet in place of these:

```sh
STUDIO_ORIGINS='http://192.0.2.10:4800 http://localhost:4800'
STUDIO_PET=dragon
STUDIO_LANGUAGE=en          # or es, it: the Studio's words and the helpers' language
```

Build and start it (the first build downloads Ultimate and the stick's toolchain, so it takes a while):

```sh
STUDIO_HOST=local studio/deploy
```

Let the family's copy follow this repository, so **Grown-ups → Update** offers new StickPets versions:

```sh
docker exec bunny-studio git -C esp32 remote add upstream https://github.com/jfanals/stickpets.git
```

Open `http://localhost:4800` on this computer. Hold **Grown-ups** for three seconds and **connect a model account**
(a Claude or ChatGPT subscription, or an API key). Do it on this computer, not over the Wi-Fi, so the key never
crosses the network. Then say hi to Bun-Bun: it should answer.

The Studio restarts with Docker. To run it on a home server instead, use `STUDIO_HOST=user@server studio/deploy`
from your computer, with the server's address in `STUDIO_ORIGINS`.

## 4. Put the pet on the stick

Plug the stick into this computer with USB-C. Flashing replaces the stick's original firmware: to keep a copy, back
it up first, **outside this folder** (a full backup holds whatever the stick saved, Wi-Fi included):
`pipx run esptool --chip esp32s3 read_flash 0 0x800000 ~/sticks3-original.bin`.

Then, from `sticks3/`, with your Wi-Fi's name and password (2.4 GHz) and the
Studio's address:

```sh
cd sticks3
WIFI_SSID='Our Wi-Fi' WIFI_PASSWORD='…' OTA_PASSWORD="$(openssl rand -base64 12)" \
  STICK_PAIRING=1 STUDIO_URL="http://$IP:4802" STICK=$PET pio run -e sticks3 -t upload
```

In PowerShell, set each variable first (`$env:WIFI_SSID='Our Wi-Fi'`, and so on), then run the `pio` command.

The stick saves the Wi-Fi name and password in its own storage. They never go into git or the Studio, but this
build leaves them in `sticks3/.pio/` on this computer: delete that folder afterwards if you like. If the upload can't
find the stick, pass `--upload-port` (`pio device list` shows it).

The stick restarts with an egg. Within a minute it says hello to the Studio, and Play's 📟 stick view shows its
screen. From now on every change your child says yes to reaches the stick by itself, the next time it is awake.

## 5. Hand it over

Open `http://IP:4800` on your child's tablet or computer and add it to the home screen. Show them:

- **Shake the egg** on the stick to hatch it.
- In the Studio, tell Bun-Bun what to make. A builder works on it; its chip in Play's 🎮 Practice plays it; saying
  yes sends it to the stick.

## Later

- **New StickPets versions:** Grown-ups → **Update**. Your family's own pets and games in `sticks3/family/` stay.
- **A new Studio image** (Ultimate or the Studio changed): `git pull`, then `STUDIO_HOST=local studio/deploy`. The
  family's game, chats and settings live in the `bunny-studio_home` Docker volume and stay.
  Back the volume up first; an image from before December 2026 can't open it again afterwards
  ([studio/README.md](studio/README.md)).
- **Another stick:** step 4 with its own setup (a copy of a setup file in `sticks3/family/sticks/`).
- **Something wrong?** `docker logs bunny-studio`, and [studio/README.md](studio/README.md).

## Without the Studio

A grown-up changes the pet with their own AI coding agent: [Codex](https://developers.openai.com/codex) (sign in
with your ChatGPT account), [Claude Code](https://www.anthropic.com/claude-code) (your Claude account), Gemini CLI,
Cursor or Pi. The agent reads [AGENTS.md](AGENTS.md): where a family's changes go, how to try them and how to put
them on the stick. No Docker, and no computer needs to stay on.

1. **Your own copy.** Fork this repository on GitHub and clone your fork (a cloud agent works on the fork), or clone
   this one; then `git remote add upstream https://github.com/jfanals/stickpets.git` for later updates.
2. **What the computer needs:** Git, [PlatformIO Core](https://docs.platformio.org/en/latest/core/installation/index.html)
   (`pipx install platformio`) and, to play in the simulator, SDL2 (`brew install sdl2` on a Mac, or your Linux's
   SDL2 development package). On Windows, use WSL 2 for the simulator and PowerShell for USB.
3. **The pet:** step 1 above. For a stick in Spanish or Italian, its setup goes in `sticks3/family/sticks/`.
4. **The first install over USB**, from `sticks3/` (back up the stick's original firmware first, as in step 4 above):

   ```sh
   WIFI_SSID='Our Wi-Fi' WIFI_PASSWORD='…' OTA_PASSWORD='a long password you keep' STICK=$PET pio run -e sticks3 -t upload
   ```

   Keep the update password somewhere safe (a password manager): the next updates over Wi-Fi need it.
5. **Ask your agent** for a change in the repository's folder, for example:

   ```text
   Read AGENTS.md. My child wants a game where the pet catches falling stars. Make it for our dragon stick, try
   it in the simulator and show me a screenshot, then run the checks. Ask me before you put it on the stick.
   ```

   It tries the change in the simulator (`sim/run`), runs `./stickpets check` and commits it. To put it on the stick
   over Wi-Fi, with the stick awake: `STICK=$PET WIFI_FROM_NVS=1 OTA_PASSWORD='…' pio run -e ota -t upload` from
   `sticks3/` (USB works too). Give the agent the passwords in the environment, never in the chat or a file.

A **cloud agent** (Codex in ChatGPT, Claude Code on the web) can make and check the change on your GitHub copy and
open a pull request, but it can't reach the stick: merge it, `git pull` at home, and flash from there.

**Updates:** `git fetch upstream && git merge upstream/main`, then ask your agent to follow the `update-stickpets`
skill: it checks every stick and fixes only your family's own extensions.

You can start the Studio later on the same copy: your family's pets and games come along.
