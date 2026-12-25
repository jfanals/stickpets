# Bunny Studio

Bunny Studio is a child's workshop for [StickPets](../sticks3/README.md). Chat with Bun-Bun 🐰, send a forest
builder to make a change, and try it in Play before saying yes. Approved changes join the family's game and go to
its StickS3s when they wake up. The child can add the Studio to their tablet's home screen.

## Set up a Studio

Use Docker with Compose. Deploy from a Git checkout: the image contains the checkout's **committed
HEAD** as the starting game and update release, plus the Studio's built-in Ultimate extension. Save these shell
assignments in `studio/.env` (not tracked):

```sh
# The first address is what the sticks use, with its port + 2.
STUDIO_ORIGINS='http://studio.local:4800 http://localhost:4800'
```

Replace `studio.local` with the name or address reachable by your family, or use only `http://localhost:4800`
for a Studio you open on that computer. Then:

```sh
STUDIO_HOST=local studio/deploy              # Docker on this computer
STUDIO_HOST=user@studio.local studio/deploy  # a home server with Docker and SSH
```

Open one of the origins. Hold **Grown-ups** for three seconds to connect a model account on the Studio's computer
(`http://localhost:4800`, including through an SSH tunnel). Keys typed there stay off the Wi-Fi.

Deploy settings (environment values override `studio/.env`):

| Setting | Meaning |
| --- | --- |
| `STUDIO_HOST` | Required for `deploy` and `sync`: `local` or an SSH destination. Pass it in the environment. |
| `STUDIO_ORIGINS` | Required, space-separated allowed Studio addresses. The first is used by legacy pairing. |
| `STUDIO_PORT` | Default `4800`. Deploy publishes Play at that port + 1 and the stick door at + 2; forward all three together if tunnelling. |
| `STUDIO_PET`, `STUDIO_LANGUAGE` | Seed missing fields in `~/.ultimate/stickpets.json`. Defaults: `starter`, `en`. |
| `STUDIO_PIO_DIR`, `STUDIO_PIO_PREFETCH` | PlatformIO's directory in the container (default `/opt/platformio`) and whether to prefetch it when building (`1`, or `0` when reusing a toolchain in the home volume). |
| `STUDIO_MODELS` | Optional Pi provider entry as JSON (not the whole `providers` object). Supply it in the environment, not in Git. |
| `STUDIO_PROVIDER`, `STUDIO_DEFAULT_MODEL`, `STUDIO_FAST_MODEL` | Provider name (`proxy` by default) and the two model ids when supplying `STUDIO_MODELS`. Existing Ultimate model families win. |
| `OTA_PASSWORD` | Optional. Deploy uses it or `ultimate-secret OTA_PASSWORD`; if neither is available, the first start makes one. It lives in the volume and is used to build firmware. |
| `ULTIMATE_PIN` | Optional full upstream commit, otherwise `studio/ULTIMATE_PIN`. |

Deploy stages `compose.yaml` and `.env` in `~/bunny-studio.next`; the separate `studio.env` holds provider settings
and credentials (0600, excluded from image builds). If available, `ultimate-secret PARALLEL_API_KEY` seeds a missing
web search key. Compose reads the three published port settings `STUDIO_PORT`, `STUDIO_SIM_PORT`, and
`STUDIO_DOOR_PORT`, and sets `PLATFORMIO_CORE_DIR` from `STUDIO_PIO_DIR`. `DRY_RUN=1` with `deploy build` prints the
settings with secret values redacted, without running Docker or SSH.

## The game, family files and sticks

- The `bunny-studio_home` volume holds the family's game at `~/esp32` plus chats, saves, secrets and settings.
  The container mounts no host folders or Docker socket. Ultimate and `studio/extension/` ship in the image.
- `~/.ultimate/stickpets.json`: the home `pet` and the `language` (`en`, `es`, `it`). Change the file and restart the
  Studio for a new home pet; reload the page for a new language. The home pet is Play's default and the legacy
  stick's pet. It uses `~/bunny/save`; other pets use `~/bunny/save-<pet>`. Back up saves before switching the home pet.
- A setup's `pet` names the extension it builds. Studio searches `sticks3/family/sticks/` before `sticks3/sticks/`.
  In each folder it prefers `<pet>.json`, then the first matching filename in order. A family file shadows a public
  file of the same name. The pet's `extension.json` can give its English `animal` word; otherwise the pet id is used.
  The Studio translates known animal words in Spanish and Italian.
- `~/.ultimate/house-rules.md` is seeded once and passed to every agent. The family can add its own rules,
  Ultimate settings and extensions. An agent overlay at `~/.ultimate/agents/<name>.md` with `addTools: []` in the
  frontmatter appends its text to the built-in prompt under “User additions”. An ordinary definition replaces it.
- A stick's first install is over USB using its setup (from `sticks3/`,
  `STICK=<setup> pio run -e sticks3 -t upload`). See the firmware README for saving Wi-Fi. The Studio leaves Wi-Fi
  credentials out of its builds because each stick keeps its own. A stick finds the Studio with mDNS or a saved
  address and registers by MAC and pet. See [STICK-LINK.md](STICK-LINK.md) for pairing, mDNS and update checks.
  Play shows the sticks' last screens. **Send to my stick** sends a tested builder version only when pets match;
  the stick keeps it until that builder's work lands or is dropped, then follows the family's game again. It is the
  way to try games that use tilt, the microphone or the joystick, which Practice can't feel.

## Update, backup and development

- **Grown-ups → Update** gets the game's `upstream` remote, or the release in the image if there is none. It merges
  into `stickpets-update` and checks each stick plus the Studio extensions before moving the family's `main`.
  A red result leaves the game unchanged; **Fix it with a builder** hands the failed checks to a builder.
- `STUDIO_HOST=local studio/sync` (or the same SSH destination) puts this checkout's `main` through that same
  process. Set `REF` to choose another branch or commit. It stages a bundle via Docker; no web request can name
  an arbitrary source. Existing protocol names `dad` and `dad.bundle` are kept for compatibility. Its exit status
  is the result (0 only when green), so don't pipe it into `tail`.
- **Rebuild the Studio:** `studio/deploy build`, then `studio/deploy up` (set `STUDIO_HOST` for each). The image
  changes; the home volume stays. The previous deployment files remain at `~/bunny-studio.before`. Deploy will not
  replace `bunny-studio.next` or `bunny-studio.before` unless the directory has its `.stickpets-deploy` marker. If an
  older, unmarked directory is in the way, inspect it and move it aside before retrying. Back up the Docker volume
  and deployment settings before changing the image. A deployment from before the extension was
  built in runs `studio/migrate` first: it removes identical old built-ins and saves changed files or overlays.
- **From an image before December 2026** (Ultimate v2): back up the volume first, because the old image can't open it
  afterwards: `docker stop bunny-studio`, then `docker run --rm --entrypoint tar -v bunny-studio_home:/home/node:ro
  bunny-studio -C /home/node -czf - . >~/bunny-studio-backup.tgz` (one line; it holds keys and Wi-Fi details, so keep
  it private), then deploy. The new image opens the family's chats, builders and settings as they are, and its first
  start updates the list of extensions in `~/.ultimate/settings.json`. If the page stays empty and `docker logs
  bunny-studio` says “Ultimate stopped before it opened the history”, nothing was changed: the family had used
  Ultimate's chapters, or work of a removed feature was unfinished. Convert it once with the version in between, in
  the Studio's own image:
  1. `docker stop bunny-studio`
  2. `docker run --rm -it --init --entrypoint bash -v bunny-studio_home:/home/node bunny-studio -c
     'ULTIMATE_CLONE=~/.ultimate/clone-v2026.12.2 npx -y ultimate --ref v2026.12.2 ~/esp32 --no-open'`
     (one line), and Ctrl+C once it says `supervisor: ready`
  3. `docker start bunny-studio`; then delete `~/.ultimate/clone-v2026.12.2` in the volume.
- **Test:** `ULTIMATE=/path/to/ultimate studio/doctor` builds and checks the image in local Docker, runs Chrome and
  drives two pretend sticks (`link-check` and `pretend-stick`). Supply the model settings to test a real chat.
  Stop and remove its Docker objects with `studio/doctor stop`. Run it before changing `ULTIMATE_PIN`. It first
  checks that Docker has 12 GB free (`studio/docker-room`, `DOCKER_ROOM_GB`) and stops if not, naming
  `docker builder prune -f`; it never removes anything to make room.

## What the agents may do

The container is the boundary: agents can edit the game, run commands, install packages with `sudo`, browse the
web and build or run the simulator. Follow the family's house rules: no other home devices and no direct firmware
uploads. Sticks call the Studio, not the other way round. The Studio listens on plain HTTP with no login and offers
powerful tools to whoever can open it. Use only on a trusted home network; **do not expose these ports to the internet**.
