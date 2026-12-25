Bunny Studio, the StickPets kit's Studio: a friendly iPad screen for chatting with Bun-Bun and its helpers and playing
the game live, the agents (`agents/`: Bun-Bun and the builders), the house rules every agent gets, and Update. The
image puts this folder in its Ultimate clone as the built-in `studio` extension (`studio/Dockerfile`), so a family's
`~/.ultimate` in the volume holds their settings, house rules and overlays.

- **The screen** (`web.solid.tsx`) is the surface `agent`: it sorts after upstream's own `agent` extension and takes
  its place, so every "show the conversation" in Ultimate (a question's Open, a landing, a card) lands on the Studio.
  Escape stops a run (`agent.stop`, as upstream's). If it fails to load, upstream's Agent screen shows instead.
- **Grown-ups** (`grownups.solid.tsx`): the header's quiet button, held 3 seconds (a tap or a keyboard or agent click
  only says to hold it), shows the parents' page in place of her screen: the model account (the models extension's
  login dialog through `auth.login`, Log out for a login stored here), the model the helpers (`default`) and quick
  jobs (`fast`, `tiny`) run on, saved with `saveFamilies` and taken by Bun-Bun at once, what it cost (`spend`),
  **Update** and the versions (`about`). With no account connected her chat says to ask a grown-up.
- **Agents** (`agents/`): Bun-Bun (`ultimate.md`, with `ultimate.overlay.md` adding `branch` and `remember`) and her
  builders (`coordinator.md`). They load as built-ins; a family changes one with an overlay in
  `~/.ultimate/agents/<name>.md` (`addTools: []` in its frontmatter, then their text), which Ultimate appends under
  "User additions".
- **House rules:** `~/.ultimate/house-rules.md` (seeded once from `studio/seed/`, then the family's) goes to every
  agent as the `house_rules` prompt section, with "speak Spanish/Italian" when `~/.ultimate/stickpets.json` says
  `"language": "es"` or `"it"` (its screen follows it too).
- **Back after hours:** her first message to Bun-Bun after three hours or more without one (a stick's 📟 line, marked
  with its stick, doesn't count) gets a note saying so (`studio.back`, from the `beforeInput` hook in `server.ts`), and
  Bun-Bun opens with a short recap: what waits in Practice, what is on the stick, her open questions. Only a message
  that starts Bun-Bun's run gets it; one steered into a running turn doesn't (its runs are short).
- **Update** (`update.ts`): `release` fetches the newest StickPets release (the staged bundle `studio/sync` gives,
  else the game's `upstream` remote, else the copy in the image, `/opt/studio/esp32.bundle`) and returns CHANGELOG.md's
  new lines. `update` merges it on the `stickpets-update` branch in `~/bunny/update`, runs `sticks3/stickpets check`
  there and checks every Studio extension still loads (an `upstream` release that changes `sticks3/family/`, other
  than its README, is red before that, naming the files; `studio/sync`'s bundle may change it); only then does her
  `main` fast-forward to it (Play restarts; sticks follow on their next hello). Red leaves `main` alone, names what broke, and keeps the branch for a builder
  (the game's `update-stickpets` skill). `updateStatus` follows it; the last result is in `~/bunny/update.json`.
  `studio: 'newer'` means the game's `studio/` differs from the image's (`/opt/studio/RELEASE`): rebuild the image.
  Its test, on throwaway repos: `node --test studio/extension/test/update.test.ts`; Friends' builders and steps:
  `node --test studio/extension/test/builders.test.ts`.

- **Friends:** Bun-Bun (@ultimate) and the builder jobs it hands off, each with its step in her words and a look from
  that step alone (bobbing in a soft pulsing ring with 🔨 while working, a warm ring with 🎮 while waiting for her,
  plain when quiet) (`builders.ts`: working on it for how long, putting its version in Practice, ready to try there, or
  waiting on the shelf; the `builder_name` tool gives agents the same). `builders.ts` is the one place that decides
  who Bun-Bun is, which jobs are its own and which Friends lists. Tap one to see its chat under that builder's name.
  Each job is its own forest animal (`builders.ts`: Builder Fox, Badger, Mouse, Hedgehog, Owl, Squirrel, Deer,
  Beaver, Raccoon, Frog), given the first time anyone asks and kept in
  `~/bunny/builders.json`: the first animal no job in sight (working, or within two days) uses. Agents learn it with
  the `builder_name` tool (a job's conversation `id`, or their own); Friends, the chat's header and Play with the
  `builders` action. Jobs finished before the animals stay Builder Fox. To hide a test job from her Friends, set its
  id to `"hidden"` in `builders.json`.
- **Chat:** the shown conversation without tool calls or file lines.
- **Play:** opens on 🎮 Practice, and goes back to it when a builder's version starts building there. The
  simulator's screen (`STICK=<setup> sticks3/sim/run --serve`, lent to the home network as port 4801
  by the container) with big A, B and Shake buttons, and a row of chips: **My game** and each builder version on the
  shelf (`builders.ts`' `shelf`); a tap plays it. Agents put their worktree's version in Practice and on its
  shelf with the `play` action: `{ copy: <checkout> }`, with an optional `pet` (only the family's game or its worktrees).
  `{ helper: <conversation id> }` plays that builder's shelf version with its pet. With neither, Play starts her
  own game with the given pet or the home pet. Practice keeps its choice and shelf in `~/bunny/play.json` across
  restarts. A builder's version leaves the shelf when its worktree goes away.
- **Connected sticks** (`stick.ts`, `door.ts`): it calls the door on port 4802 (`studio/STICK-LINK.md`) with hello,
  its screen and downloads; the Studio builds the family's newest game from a setup matching the stick's pet and offers it in a hello's answer. `pair` makes My stick's token and answers the address it calls.
  Play's 📟 My stick shows its last screen from the door. When My stick keeps a version it got from here, Bun-Bun gets a
  📟 note once (`stick-kept:mine:<commit>`; the stick's journal keeps it until told), so it tells her it's on her
  stick when it really is. A friend's stick gets no note: Bun-Bun read one as news about hers.
  The home pet in `~/.ultimate/stickpets.json` is
  Play's default and the pet for legacy `mine`. Pet labels use `animal` from the pet's extension manifest.
- **Access:** `server.ts` admits the home network at `STUDIO_ORIGINS` (the family supplies this list during deploy) with no
  login: the owner's choice.
