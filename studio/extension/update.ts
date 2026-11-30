/**
 * Update: a new StickPets release into the family's game, keeping what they made. The release is merged on the
 * `stickpets-update` branch in its own checkout (`~/bunny/update`), every stick is checked there (`stickpets check`),
 * and only a green check moves her `main`. A red one leaves `main` as it was and names what broke; the branch stays
 * for a builder to fix with the `update-stickpets` skill. The Studio itself (Ultimate, this extension) comes with its
 * image, which only the computer running it can rebuild: `release` says when the game's `studio/` is newer than it.
 */
import { spawn } from 'node:child_process'
import { randomUUID } from 'node:crypto'
import { existsSync, mkdirSync, readFileSync, renameSync, writeFileSync } from 'node:fs'
import { homedir } from 'node:os'
import { join } from 'node:path'

const BUNNY = join(homedir(), 'bunny')
const STATE = join(BUNNY, 'update.json')
const CHECKOUT = join(BUNNY, 'update')
const BRANCH = 'stickpets-update'
/** Each lookup's own ref (refs/stickpets/look-<n>), so two lookups never meet; a red update's release stays at FAILED. */
const LOOK = 'refs/stickpets/look'
const FAILED = 'refs/stickpets/failed'
/** the staged bundle: the bundle studio/sync puts here with `docker exec` (no web request chooses this path), branch `dad`. */
const DAD = join(homedir(), 'bunny', 'dad.bundle')
// What the image was built from (written by studio/deploy and studio/doctor): `<commit> <tree of studio/>`.
const IMAGE = '/opt/studio/RELEASE'
const BUNDLE = '/opt/studio/esp32.bundle'
const CHECK_LIMIT = 45 * 60_000

/** Where the release comes from: the staged bundle (studio/sync), else `upstream`, else the image's copy. */
export type Source = { dad?: boolean }
export type Release = {
  /** The newest release, or undefined when there is none to fetch. */
  commit?: string
  date?: string
  /** Commits it has that the family’s game doesn't: 0 when the family’s game has it all. */
  behind: number
  /** CHANGELOG.md's lines that are new in the release, under their headings (Markdown). */
  news: string
  /** The Studio's own files (studio/) in the family’s game, with the release, differ from what its image was built from. */
  studio: 'current' | 'newer' | 'unknown'
  from: 'given' | 'upstream' | 'image'
}
export type UpdateState = {
  phase: 'idle' | 'running' | 'green' | 'red'
  step?: string
  /** The release, short, and its whole commit: what a builder merges to fix a red one (update-stickpets). */
  release?: string
  releaseCommit?: string
  /** Where a red one stopped. */
  stage?: 'get' | 'merge' | 'check' | 'land'
  /** Red, but the family’s game has that release by now (a builder brought it in): nothing left to fix. */
  resolved?: boolean
  /** the family’s game's main before, and after a green update. */
  before?: string
  after?: string
  /** What broke, one line each: a stick, an extension, a conflict. */
  failures?: string[]
  log?: string
  at?: number
  studio?: Release['studio']
}

type Group = { pid?: number }
/** `stopped`: this Studio is closing (a restart, or a new core taking over): its job writes and lands nothing more. */
export type Updater = { state: UpdateState; job?: Promise<void>; child?: Group; stopped?: boolean; run?: symbol }

/** Runs a command in its own process group and gives its exit code and output. After `limit` ms it is stopped (`late`):
 * TERM, so `stickpets check` stops its steps' own process groups too, then KILL 10 s later. */
function sh(cwd: string, cmd: string, args: string[], into?: Updater, limit = 120_000) {
  return new Promise<{ code: number; out: string; late: boolean }>((resolve, reject) => {
    const child = spawn(cmd, args, { cwd, detached: true, stdio: ['ignore', 'pipe', 'pipe'] })
    if (into) into.child = child
    let out = ''
    const take = (chunk: Buffer) => void (out = (out + chunk).slice(-200_000))
    child.stdout.on('data', take)
    child.stderr.on('data', take)
    let late = false
    let kill: NodeJS.Timeout | undefined
    const group = (signal: NodeJS.Signals) => {
      try {
        if (child.pid) process.kill(-child.pid, signal)
      } catch {}
    }
    const timer = setTimeout(() => {
      late = true
      group('SIGTERM')
      kill = setTimeout(() => group('SIGKILL'), 10_000)
    }, limit)
    child.on('error', reject)
    child.on('close', (code, signal) => {
      clearTimeout(timer)
      clearTimeout(kill)
      if (into) into.child = undefined
      resolve({ code: code ?? (signal ? 128 : 1), out, late })
    })
  })
}
const git = async (cwd: string, ...args: string[]) => {
  const { code, out } = await sh(cwd, 'git', args)
  if (code) throw new Error(`git ${args[0]}: ${out.trim().split('\n').at(-1)}`)
  return out.trim()
}
const gitOk = async (cwd: string, ...args: string[]) => (await sh(cwd, 'git', args)).code === 0

export function loadUpdate(): UpdateState {
  try {
    const state = JSON.parse(readFileSync(STATE, 'utf8')) as UpdateState
    // A Studio that stopped while it checked: that update never finished.
    return state.phase === 'running' ? { ...state, phase: 'red', failures: ['The Studio restarted during the update: run it again'] } : state
  } catch {
    return { phase: 'idle' }
  }
}
const keep = (state: UpdateState) => {
  mkdirSync(BUNNY, { recursive: true })
  writeFileSync(`${STATE}.new`, JSON.stringify(state, null, 2))
  renameSync(`${STATE}.new`, STATE) // whole, or not at all
}

/** Fetches the release into `ref`: the staged bundle, the `upstream` remote, or the image's own copy. */
async function fetchRelease(game: string, given: Source, ref: string): Promise<Release['from'] | undefined> {
  if (given.dad) {
    if (!existsSync(DAD)) throw new Error('No local release bundle to bring (studio/sync puts them in the Studio)')
    await git(game, 'fetch', '-q', DAD, `+refs/heads/dad:${ref}`)
    return 'given'
  }
  if (await gitOk(game, 'remote', 'get-url', 'upstream')) {
    await git(game, 'fetch', '-q', 'upstream', `+main:${ref}`)
    return 'upstream'
  }
  if (!existsSync(BUNDLE)) return undefined
  await git(game, 'fetch', '-q', BUNDLE, `+HEAD:${ref}`)
  return 'image'
}

/** The CHANGELOG lines the release adds, each under the headings it sits under. */
function newLines(before: string, after: string) {
  const old = new Set(before.split('\n'))
  const headings: string[] = []
  const out: string[] = []
  for (const line of after.split('\n')) {
    const level = /^(#+) /.exec(line)?.[1].length
    if (level) {
      headings.splice(level - 1, Infinity, line)
      continue
    }
    if (!line.trim() || old.has(line)) continue
    for (const heading of headings.splice(0)) out.push('', heading, '')
    out.push(line)
  }
  return out.join('\n').trim()
}

async function studioState(game: string, commit: string): Promise<Release['studio']> {
  if (!existsSync(IMAGE)) return 'unknown'
  const built = readFileSync(IMAGE, 'utf8').trim().split(' ')[1]
  const tree = await git(game, 'rev-parse', `${commit}:studio`).catch(() => undefined)
  return !built || !tree ? 'unknown' : built === tree ? 'current' : 'newer'
}

export async function release(game: string, given: Source = {}): Promise<Release & { oid?: string }> {
  const ref = `${LOOK}-${randomUUID()}`
  try {
    const from = await fetchRelease(game, given, ref)
    if (!from) return { behind: 0, news: '', studio: await studioState(game, 'HEAD'), from: 'image' }
    return { ...(await described(game, await git(game, 'rev-parse', `${ref}^{commit}`))), from }
  } finally {
    await gitOk(game, 'update-ref', '-d', ref)
  }
}

/** What a release commit brings, read once from its full id. */
async function described(game: string, commit: string) {
  const behind = Number(await git(game, 'rev-list', '--count', `HEAD..${commit}`))
  const changelog = (rev: string) => git(game, 'show', `${rev}:sticks3/CHANGELOG.md`).catch(() => '')
  return {
    oid: commit,
    commit: commit.slice(0, 7),
    date: await git(game, 'log', '-1', '--format=%cs', commit),
    behind,
    news: behind ? newLines(await changelog('HEAD'), await changelog(commit)) : '',
    studio: await studioState(game, behind ? commit : 'HEAD'),
  }
}

/**
 * Starts an update unless one runs. `health` names the Studio extensions that failed to load; `landed` runs once
 * her main moved (the Play panel plays the new game).
 */
export function startUpdate(u: Updater, game: string, given: Source, health: () => string[], landed: () => void) {
  if (u.state.phase === 'running' && !u.stopped) throw new Error('An update is running')
  const state: UpdateState = (u.state = { phase: 'running', step: 'Getting the new version', stage: 'get', at: Date.now() })
  const step = (text: string, stage: UpdateState['stage']) => {
    if (!mine()) throw new Error('The Studio closed during the update') // nothing more in the checkout
    Object.assign(state, { step: text, stage })
  }
  // This run owns the state until it ends or the Studio closes (stopUpdate); a later run gets its own.
  const run = Symbol('update')
  Object.assign(u, { run, stopped: false })
  const mine = () => u.run === run && !u.stopped
  const finish = (phase: 'green' | 'red', extra: Partial<UpdateState>, landing = false) => {
    if (!mine() && !landing) return // a landing that started is recorded whatever happens since
    Object.assign(state, { phase, step: undefined, at: Date.now() }, phase === 'green' ? { stage: undefined } : {}, extra)
    keep(state)
  }
  u.job = (async () => {
    keep(state)
    // Her main, as it is now: the update lands only onto exactly this.
    if ((await git(game, 'symbolic-ref', '--short', 'HEAD')) !== 'main') return finish('red', { failures: ['the family’s game is not on its main branch'] })
    const head = await git(game, 'rev-parse', 'HEAD')
    state.before = head.slice(0, 7)
    const found = await release(game, given)
    if (!found.oid) return finish('red', { failures: ['No new version to get: no `upstream` remote and no copy in the Studio'] })
    const target = found.oid // the one commit everything below names
    await git(game, 'update-ref', FAILED, target) // kept for a builder if this one ends red
    Object.assign(state, { release: found.commit, releaseCommit: target, studio: found.studio })
    if (!found.behind) return finish('green', { after: state.before })

    step('Bringing it into a copy of the game', 'merge')
    // Its own checkout, a worktree of the family’s game that only Update uses: anything else there is left alone.
    if (!existsSync(CHECKOUT)) {
      await sh(game, 'git', ['worktree', 'prune'])
      await git(game, 'worktree', 'add', '-q', '--detach', CHECKOUT, head)
    }
    const worktrees = (await git(game, 'worktree', 'list', '--porcelain')).split('\n')
    const top = await git(CHECKOUT, 'rev-parse', '--show-toplevel').catch(() => '')
    const common = await git(CHECKOUT, 'rev-parse', '--path-format=absolute', '--git-common-dir').catch(() => '')
    if (top !== CHECKOUT || top === game || !worktrees.includes(`worktree ${CHECKOUT}`) || common !== join(game, '.git'))
      return finish('red', { failures: [`${CHECKOUT} is not the Studio's update checkout: move it away and update again`] })
    // Clean, untracked files too: a stray family extension there would be checked but never landed.
    const clean = async () => !(await git(CHECKOUT, 'status', '--porcelain'))
    if (!(await clean()))
      return finish('red', { failures: [`${CHECKOUT} has changes someone made: save or remove them, then update again`] })
    await git(CHECKOUT, 'checkout', '-q', '-B', BRANCH, head)
    const message = given.dad ? 'Local StickPets update' : `StickPets update ${found.commit}`
    if (!(await gitOk(CHECKOUT, 'merge', '-q', '--no-edit', '-m', message, target))) {
      const files = (await git(CHECKOUT, 'diff', '--name-only', '--diff-filter=U')).split('\n').filter(Boolean)
      await sh(CHECKOUT, 'git', ['merge', '--abort'])
      return finish('red', {
        failures: files.map((file) => `Changed on both sides: ${file}`),
        log: 'the family’s game and the new version change the same lines. A builder can bring them together (update-stickpets).',
      })
    }

    const candidate = await git(CHECKOUT, 'rev-parse', 'HEAD')
    // The Studio's project extensions are checked by loading them, which only the serving Studio does: a release that
    // changes them goes through a builder, who sees them load.
    const extensions = (await git(game, 'diff', '--name-only', head, candidate, '--', '.ultimate/extensions')).split('\n').filter(Boolean)
    if (extensions.length)
      return finish('red', {
        failures: [`The new version changes the Studio's own extensions (${extensions[0]}${extensions.length > 1 ? ', …' : ''}): a builder brings it in and checks them`],
      })
    step('Checking every stick (this takes a while)', 'check')
    const check = await sh(join(CHECKOUT, 'sticks3'), './stickpets', ['check'], u, CHECK_LIMIT)
    const at = check.out.lastIndexOf('stickpets check: ')
    const summary = at < 0 ? '' : check.out.slice(at)
    const failures = check.code
      ? summary.split('\n').slice(1).map((line) => line.trim()).filter(Boolean)
      : []
    if (check.code && !failures.length) {
      // Stopped before its summary (too long, or killed): what was still running is where it hung.
      const running = new Map<string, string>()
      for (const line of check.out.split('\n')) {
        const step = /^\s*(?:…|ok|FAIL\S*) (.+?)(?: \(\d+s\)| \d+s)/.exec(line)?.[1]
        if (step) line.trim().startsWith('…') ? running.set(step, line.trim()) : running.delete(step)
      }
      const where = [...running.keys()].join(', ')
      const minutes = Math.round(CHECK_LIMIT / 60_000)
      failures.push(
        check.late
          ? `stickpets check took over ${minutes} minutes and was stopped${where ? `; still running: ${where}` : ''}`
          : `stickpets check stopped (exit ${check.code})${where ? `; still running: ${where}` : ''}`,
      )
    }
    failures.push(...health().map((name) => `Studio extension ${name}`))
    if ((await git(CHECKOUT, 'rev-parse', 'HEAD')) !== candidate || !(await clean()))
      failures.push('The update checkout changed during the check: run Update again')
    // The branch stays at the merge for a builder; the checkout lets go of it.
    await sh(CHECKOUT, 'git', ['checkout', '-q', '--detach'])
    if (failures.length) return finish('red', { failures, log: check.out.slice(-6000) })

    step('Putting it into the family’s game', 'land')
    // Exactly what was checked, onto exactly the main it was merged with.
    if ((await git(CHECKOUT, 'rev-parse', `${BRANCH}^{commit}`)) !== candidate)
      return finish('red', { failures: ['The update branch changed during the check: run Update again'] })
    const now = await git(game, 'rev-parse', 'HEAD')
    const branch = await git(game, 'symbolic-ref', '--short', 'HEAD')
    if (now !== head || branch !== 'main') return finish('red', { failures: ['the family’s game changed during the check: run Update again'] })
    if (!mine()) return // the Studio is closing: the next one says this update didn't finish
    if (!(await gitOk(game, 'merge', '-q', '--ff-only', candidate)))
      return finish('red', { failures: ['the family’s game changed during the check: run Update again'] }, true)
    finish('green', { after: (await git(game, 'rev-parse', '--short=7', 'HEAD')), log: summary.trim() }, true)
    if (mine()) landed() // a closing Studio leaves Play to the next one
  })().catch((error) => finish('red', { failures: [String(error instanceof Error ? error.message : error)] }))
  return state
}

/** The last result; a red one says whether the family’s game has its release by now. */
export async function updateStatus(u: Updater, game: string): Promise<UpdateState> {
  const { state } = u
  if (state.phase !== 'red' || !state.releaseCommit) return state
  return { ...state, resolved: await gitOk(game, 'merge-base', '--is-ancestor', state.releaseCommit, 'HEAD') }
}

/** Stops a running update and waits for it to settle (a landing that started is recorded) before the Studio lets go. */
export async function stopUpdate(u: Updater) {
  u.stopped = true
  if (u.child?.pid) {
    try {
      process.kill(-u.child.pid, 'SIGTERM')
    } catch {}
  }
  await u.job?.catch(() => {})
}
