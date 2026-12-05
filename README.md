# StickPets

A virtual pet your child looks after on a tiny real device, and a Studio where they change the game themselves, by
chatting with friendly AI helpers.

![Pets on the stick](docs/images/pets.png)

- **The stick:** an [M5Stack StickS3](https://docs.m5stack.com/en/core/StickS3), a pocket-sized computer with a colour
  screen, two buttons, a motion sensor, a speaker and a microphone. Its pet hatches from an egg, gets hungry, bored and
  sleepy, grows up, and plays games with you. Shake it, tilt it, sing to it.
- **The Studio:** your child's own web page on your home network. They tell Bun-Bun what they want ("a hat for my
  dragon", "a game where you catch stars"), and a builder makes it. They try the new version in the Studio's
  simulator, and only when they say yes does it go onto their stick, over Wi-Fi.
- **Pets to start from:** a starter blob, a dragon, a dinosaur, an alien, a robot, a wizard's cat, a football pup, a
  pop star and a chicken, plus extensions that add games, a fact book, dress-up and bedtime.

![The Studio](docs/images/studio.png)

## Two ways to change the pet

- **The Studio** (below): for your child. A web page on a computer at home, with helpers in a Docker container that
  keeps them away from your files; your child tries each change in a simulator and says yes before it reaches the
  stick.
- **Your own AI coding agent, without the Studio:** for a grown-up, or a child with one. Open Codex (with your
  ChatGPT account), Claude Code, Gemini CLI or another agent on this repository; it reads [AGENTS.md](AGENTS.md),
  changes the family's pets and games, tries them in the simulator and puts them on the stick. Nothing runs in the
  background and nothing needs to stay on. The agent works on your computer with your files, without the Studio's
  container, so watch what it does. See [Without the Studio](SETUP.md#without-the-studio).

## What you need

- A **StickS3** and a USB-C cable.
- A **computer that stays on** while your child plays, with [Docker](https://www.docker.com/products/docker-desktop/):
  a Mac, a Windows PC or a small Linux home server. The Studio runs in a Docker container on it, which mounts none of the computer's
  files.
- An **AI account** for the helpers: a Claude, ChatGPT or other subscription or API key, connected in the Studio's
  Grown-ups page. Your child never sees the key.
- Home **Wi-Fi** on 2.4 GHz (most home routers have it).

## Set it up in about 10 minutes

Open [Claude Code](https://www.anthropic.com/claude-code) or [Pi](https://github.com/earendil-works/pi) on the
computer that will run the Studio, plug the stick in, and paste:

```text
Set up StickPets for my family from https://github.com/jfanals/stickpets: clone it, read SETUP.md and follow it
step by step on this computer. Ask me before you install anything, and stop to ask me whenever you need me: to
choose my child's pet, for our Wi-Fi name and password, to log in, or to plug in the stick.
```

The agent checks Docker, builds and starts the Studio, puts the pet your child chose on the stick over USB (the only
time it needs the cable), and tells you the Studio's address. Open it on your child's tablet or computer and add it to
the home screen. Prefer to do it yourself? [SETUP.md](SETUP.md) has every step.

## How it works

```text
sticks3/             the stick's software
  core/              the shared engine: screens, needs, games, saving, updates
  extensions/        the pets and extensions everyone gets
  family/            your family's own pets, extensions and sticks: updates never touch it
  sticks/            one setup file per stick: its pet, its extensions, its language
  sim/               the simulator: play on your computer, or replay checks headless
studio/              the Studio: a Docker image with Ultimate and the StickPets Studio extension
```

A stick's setup file names its pet and extensions, for example
`{"pet": "dragon", "extensions": ["fact-book", "dress-up"], "language": "en"}`. The helpers in the Studio work in your
family's copy of this repository: new pets and games go into `sticks3/family/`, every change is checked in the
simulator, and the stick fetches the new version itself the next time it is awake. If a new version doesn't start, the
stick goes back to the one before.

## Updates keep your changes

New StickPets versions come from this repository. In the Studio, **Grown-ups → Update** shows what the new version
brings, merges it into your family's copy, checks every stick, and moves your copy only if everything passes. Your
family's pets and games live in `sticks3/family/`, which updates never touch. When an update changes something your
family's extensions use, [CHANGELOG.md](sticks3/CHANGELOG.md) says what to change under **Breaking changes**, and a
helper can fix it for you with one tap (**Fix it with a builder**).

![Grown-ups: Update](docs/images/update.png)

## Languages

Each stick is built in one language: English, Spanish (`"language": "es"`) or Italian (`"it"`). The Studio and its
helpers speak the family's language too (`"language"` in the Studio's `~/.ultimate/stickpets.json`). A new language is a folder with its letters, fonts and
translations, with no change to the core: see "Languages" in [extensions/README.md](sticks3/extensions/README.md#languages).

![Spanish and Italian](docs/images/languages.png)

## Make your own

- [Make a pet](sticks3/MAKE-A-PET.md), or ask Bun-Bun for one.
- [Extensions](sticks3/extensions/README.md): games, menu rows, things to wear, bedtime.
- [Design](sticks3/DESIGN.md): how the engine fits together.
- [The Studio](studio/README.md): how it runs, what the helpers may do, how to update it.

Share a pet or an extension by copying its folder into another family's `sticks3/family/extensions/`. To give it to
everyone, open a pull request: see [CONTRIBUTING.md](CONTRIBUTING.md).

## Safety and privacy

**Use it only on a home network you trust.** The Studio and the stick have no login: anyone on your Wi-Fi can open
the Studio, chat with its helpers (on your AI account) and send a new version to a stick.

- **Your data:** the Studio runs on your computer, with no account of ours and nothing sent to us. The AI provider
  you connect sees the conversations, like any chat with it.
- **What the container keeps out:** the helpers run inside the Studio's Docker container, which mounts none of your
  computer's files and never the Docker socket, and has CPU and memory limits. It does have network access, like
  any app: it needs the web and your stick.
- **What the helpers are told:** house rules every helper gets (`studio/seed/house-rules.md`, yours to change) keep
  them away from other devices on your network and from installing new firmware except through the Studio. These are
  instructions to an AI, not walls: keep the Studio on a network where that is enough.
- **Updates on the stick:** a stick checks every byte of a new version against its SHA-256 before installing it,
  tries it on trial, and goes back to the version before if it doesn't start. The check catches broken downloads; it
  doesn't prove which Studio sent it, so a stick trusts the Studio on its network (`studio/STICK-LINK.md`).
- **Wi-Fi password:** the stick keeps it in its own storage. The build that first puts it there runs on your computer
  and leaves it in its build folder (`sticks3/.pio/`, never in git). An extension may not
  use the stick's storage, Wi-Fi, web or updates, and a pet only its storage, for its save: a lint in
  `stickpets check` warns, and this repository's checks refuse it. The lint reviews code; it is not a sandbox, so
  read code from others before you build it.
- **Microphone:** on only during a singing or shouting game; sound is measured, never kept or sent.

## Licence

MIT: see [LICENSE](LICENSE). The Latin-1 fonts for Spanish and Italian (`sticks3/core/engine/fonts/`) are GNU
FreeFont, GPL v3 or later with its font exception, and u8g2's public-domain 5x8 font: see that folder's README. StickS3 and M5Stack are trademarks of M5Stack; StickPets is not affiliated with them.
