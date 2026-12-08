/**
 * Each StickS3 follows the family’s game: whenever the game’s main moves (a change landed, or studio/sync), the
 * Studio builds that commit for each stick's pet, and offers it the next time that
 * stick says hello. The stick calls the Studio, never the other way round (studio/STICK-LINK.md, door.ts): every
 * minute while it is online it sends its /state text, whose line
 * `firmware <commit> trusted <0|1> wifi <saved|none> image <sha> rejected <sha|->` says what runs, whether it is still on
 * trial, and which image its bootloader last turned down (sticks3/core/net.h), by the start of the SHA-256 each image
 * carries at its end. The answer is `ok`, or `update <sha256> <bytes> <commit>`, which it downloads, checks and
 * installs. A turned-down image is never offered again.
 *
 * She can also send the version Play shows by hand (Send to my stick): the family’s game, or the builder's version she is
 * trying, as a snapshot commit of its checkout. That version stays the stick's target until the builder's checkout is
 * gone or she sends something else. When the checkout goes away, the stick follows the family’s game again. Any version
 * is built and checked here, offered only to a stick that kept what it runs, never again once turned down.
 */
import { execFile, spawn, type ChildProcess } from 'node:child_process'
import { createHash, randomBytes } from 'node:crypto'
import {
  appendFileSync,
  copyFileSync,
  existsSync,
  mkdirSync,
  readFileSync,
  renameSync,
  rmSync,
  writeFileSync,
} from 'node:fs'
import { homedir, tmpdir } from 'node:os'
import { dirname, join } from 'node:path'
import { promisify } from 'node:util'
import { PET_ID, petWord, setupOf } from './pets.ts'
import type { SendReason } from './strings.ts'

export type StickState =
  | 'off' // no hello from this stick yet
  | 'asleep' // no hello for 90 s: napping, at bedtime or out of the house
  | 'wrong-pet' // it says hello with the wrong pet, or a different stick hasn't named its pet
  | 'needs-mac' // it says hello but can't take an update (no Wi-Fi saved, or a /state line from before): one update
  // over USB first
  | 'building' // building her newest game for the stick
  | 'sending' // offered, or offered at its next hello, and not got yet
  | 'checking' // the new version runs, on trial
  | 'up-to-date'
  | 'rolled-back' // her newest game didn't work on the stick, which went back to the one before
  | 'cant-build' // her newest game doesn't build for the stick, or couldn't roll itself back
  | 'cant-send' // got three times without the stick keeping or turning it down, or the stick can't tell what it runs

/** What is kept across restarts in ~/bunny/stick.json. */
type Journal = {
  installed?: string // the image (digest) the stick last ran and kept
  failed: Record<string, 'rolled back' | 'not taken'> // commits never offered again
  attempt?: { target: string; sha: string; at: number; tries: number; from?: string } // the last image the stick said
  // got for: when, how many times, and the builder's checkout when it is a version she sent from there
  chosen?: { target: string; from: string } // a builder's version she sent by hand, while its checkout still exists
  hello?: { at: number; text: string; pet?: string } // the stick's last hello, until it is paired again
  rejected: string[] // every image (digest) the stick's bootloader turned down, whatever was offered then: never again
  news?: News[] // versions it kept that Bun-Bun hasn't been told of yet
}
/** A version the stick kept: its commit, and the builder's checkout when she sent it from there. */
export type News = { target: string; from?: string }

/** An image built for `head` that passed the checks: its digest as the stick names it, and its whole SHA-256. */
type Image = { head: string; path: string; sha: string; sha256: string; bytes: number }

type StickRecord = { id: string; pet: string; mac?: string; name?: string; petName?: string; firmware?: string; seen?: number }
export type Stick = StickRecord & Journal & {
  paths: { dir: string; journal: string; log: string; screen: string; source: string; built: string; token: string }
  state: StickState
  awake?: boolean // said hello in the last 90 s
  running?: string // the commit the stick said it runs, when last awake
  target?: string
  image?: Image // the target's, once built
  offer?: Image // the one on offer, from a hello's answer until got or no longer due: the door serves it, and nothing else
  generation: number // moves on when it is paired again and when this core lets go: a request let in before changes nothing
  screen?: Buffer // its last screen (a BMP), also in ~/bunny/screen.bmp
  game?: string
  wake?: () => void // checks now (after a check under way)
  tell?: (news: News) => Promise<boolean> // tells Bun-Bun it kept a version; false when it couldn't yet
  reserved?: boolean // a send is being set up
  brokenBuild?: { head: string; at: number } // tried again after 10 minutes, or with the next commit
  stopped: boolean
  tick?: Promise<void>
  child?: ChildProcess
  timer?: ReturnType<typeof setTimeout>
}

const run = promisify(execFile)
const BUNNY = join(homedir(), 'bunny')
const REGISTRY = join(BUNNY, 'sticks.json')
const SECRETS = join(homedir(), '.studio/secrets')
const LINE = /^firmware (\S+) trusted (\d) wifi (\w+) image (\S+) rejected (\S+)/m
const NAME = /\bname ([^\r\n]*?) (?:naming|mood|food) /m
export const STICK_MAC = /^[0-9a-f]{12}$/
const PROTOCOL = 'image %s rejected %s' // in the firmware of a version that names images on /state
// In the firmware of a version that calls the Studio and says got for an update (sticks3/core/link.cpp): without the
// first the next update would need USB, without the second the Studio could never tell a stick that downloads an image
// over and over without installing it.
const LINK = ['/hello', '/got/']
const HEX = /^[0-9a-f]{16}$/
const AWAKE = 90_000 // a hello every 60 s while it is online

// What the Studio's builds check (build): bumped when they change, so an image approved by fewer checks is built again.
const CHECKS = 'link-got-setup'

export const nameOf = (stick: Stick) => stick.name ?? (stick.id === 'mine' ? 'My stick'
  : stick.petName ?? (stick.game ? petWord(join(stick.game, 'sticks3'), stick.pet) : stick.pet))

export function newStick(id: string, pet: string): Stick {
  const mine = id === 'mine'
  const dir = mine ? BUNNY : join(BUNNY, 'sticks', id)
  const paths = {
    dir,
    journal: join(dir, 'stick.json'),
    log: join(dir, 'stick.log'),
    screen: join(dir, 'screen.bmp'),
    source: join(dir, 'firmware'),
    built: join(dir, 'built'),
    token: join(SECRETS, 'STICK_TOKEN'), // read only for My stick, which used it before MACs
  }
  return { id, pet, paths,
    state: 'off', failed: {}, rejected: [], stopped: true, generation: 0 }
}

export function loadSticks(homePet: string) {
  const sticks = new Map([['mine', newStick('mine', homePet)]])
  const saved: StickRecord[] = existsSync(REGISTRY) ? JSON.parse(readFileSync(REGISTRY, 'utf8')) : []
  for (const { id, pet, mac, name, petName, firmware } of saved) {
    if (id !== 'mine' && (!STICK_MAC.test(id) || !PET_ID.test(pet))) throw new Error('Invalid stick in sticks.json')
    const stick = sticks.get(id) ?? newStick(id, pet)
    Object.assign(stick, { mac, name, petName, firmware })
    sticks.set(id, stick)
  }
  return sticks
}

export function keepSticks(sticks: Map<string, Stick>) {
  const records = [...sticks.values()].map(({ id, pet, mac, name, petName, firmware, hello }) =>
    ({ id, pet, mac, name, petName, firmware, seen: hello?.at }))
  mkdirSync(BUNNY, { recursive: true })
  writeFileSync(`${REGISTRY}.new`, `${JSON.stringify(records, null, 2)}\n`)
  renameSync(`${REGISTRY}.new`, REGISTRY)
}

export function findStick(sticks: Map<string, Stick>, selector: string) {
  const key = selector.trim().toLowerCase()
  const byId = sticks.get(key)
  if (byId) return byId
  const matches = [...sticks.values()].filter((stick) => stick.mac === key || nameOf(stick).toLowerCase() === key)
  return matches.length === 1 ? matches[0] : undefined
}

/** One firmware build at a time; cached images and hellos don't have to wait. */
export function buildQueue() {
  let last = Promise.resolve()
  return (work: () => Promise<Image | undefined>) => {
    const next = last.then(work)
    last = next.then(() => {}, () => {})
    return next
  }
}

/** Checks every 30 s (5 s while an update is under way) until `stopStick`; reads the journal only now, after any
 * core before has let go. */
export function startStick(stick: Stick, game: string, enqueue: ReturnType<typeof buildQueue>, tell: (stick: Stick, news: News) => Promise<boolean>) {
  const { journal, screen: screenFile } = stick.paths
  const saved: Partial<Journal> = existsSync(journal) ? JSON.parse(readFileSync(journal, 'utf8')) : {}
  const { installed, failed, attempt, chosen, hello, rejected, news } = saved
  const screen = existsSync(screenFile) ? readFileSync(screenFile) : undefined
  Object.assign(stick, { installed, failed: failed ?? {}, rejected: rejected ?? [], attempt, chosen, hello, news, screen, game, stopped: false })
  stick.tell = (news) => tell(stick, news)
  let checking = false,
    again = false
  const tick = () => {
    checking = true
    stick.tick = check(stick, game, enqueue)
      .then(() => tellNews(stick))
      .catch((error) => log(stick, `check: ${error}`))
      .finally(() => {
        checking = false
        const soon = stick.state === 'sending' || stick.state === 'checking' ? 5000 : 30_000
        if (!stick.stopped) stick.timer = setTimeout(tick, again ? 0 : soon)
        again = false
      })
  }
  stick.wake = () => {
    if (checking) return void (again = true)
    clearTimeout(stick.timer)
    if (!stick.stopped) tick()
  }
  tick()
}

/** Stops checking and waits for a check under way to finish; a build cut short is stopped. */
export async function stopStick(stick: Stick, stopGroup: (pid: number) => Promise<void>) {
  stick.stopped = true
  stick.generation++
  clearTimeout(stick.timer)
  if (stick.child?.pid) await stopGroup(stick.child.pid)
  await stick.tick
}

export const log = (stick: Stick, text: string) => {
  mkdirSync(stick.paths.dir, { recursive: true })
  appendFileSync(stick.paths.log, `${new Date().toISOString()} ${text.trim()}\n`)
}

function keep(stick: Stick) {
  const { installed, failed, attempt, chosen, hello, rejected, news, paths: { journal } } = stick
  mkdirSync(stick.paths.dir, { recursive: true })
  writeFileSync(`${journal}.new`, JSON.stringify({ installed, failed, attempt, chosen, hello, rejected, news }))
  renameSync(`${journal}.new`, journal)
}

/**
 * Pairs a stick: a fresh token for its first install, which turns away the stick before (its hellos and screen are
 * forgotten). What the stick ran and turned down is kept: a stick paired again is usually the same one.
 */
export function pair(stick: Stick) {
  const { token, screen } = stick.paths
  mkdirSync(dirname(token), { recursive: true, mode: 0o700 })
  rmSync(`${token}.new`, { force: true })
  writeFileSync(`${token}.new`, randomBytes(16).toString('hex'), { mode: 0o600 })
  renameSync(`${token}.new`, token)
  stick.generation++ // a request the stick before was let in with changes nothing now
  Object.assign(stick, {
    hello: undefined, screen: undefined, offer: undefined, awake: false, running: undefined,
    mac: undefined, firmware: undefined, petName: undefined,
  })
  rmSync(screen, { force: true })
  keep(stick)
  stick.state = 'off'
  log(stick, 'paired: a new token; the stick before is turned away')
  stick.wake?.() // its image is built meanwhile
}

export const headOf = async (game: string) => (await run('git', ['-C', game, 'rev-parse', '--short=7', 'HEAD'])).stdout.trim()

/** What the stick follows now: the builder's version she sent while its checkout exists, else the family’s game. */
function follow(stick: Stick, main: string) {
  if (stick.chosen && !existsSync(stick.chosen.from)) {
    log(stick, `the checkout for ${stick.chosen.target} is gone: the stick follows the family’s game at ${main} again`)
    stick.chosen = undefined
    keep(stick)
  }
  return stick.chosen?.target ?? main
}

/**
 * A helper's checkout as a commit, its changes not yet committed included: HEAD when it is clean, else a commit of
 * its files (as git sees them, ignored ones left out) on top of HEAD, made with a separate index, so the checkout, its
 * index and its branch are untouched. Dated as HEAD, so the same files give the same commit, and the same image.
 */
async function snapshot(copy: string) {
  const git = async (args: string[], env: Record<string, string> = {}) =>
    (await run('git', ['-C', copy, ...args], { env: { ...process.env, ...env } })).stdout.trim()
  const head = await git(['rev-parse', 'HEAD'])
  if (!(await git(['status', '--porcelain']))) return head
  const index = join(tmpdir(), `studio-index-${randomBytes(8).toString('hex')}`)
  try {
    const env = { GIT_INDEX_FILE: index }
    await git(['read-tree', head], env)
    await git(['add', '-A'], env)
    const tree = await git(['write-tree'], env)
    const date = await git(['log', '-1', '--format=%cI', head])
    const who = { NAME: 'Bunny Studio', EMAIL: 'studio@bunny.local', DATE: date }
    const identity = Object.fromEntries(
      ['AUTHOR', 'COMMITTER'].flatMap((role) => Object.entries(who).map(([key, value]) => [`GIT_${role}_${key}`, value])),
    )
    return await git(['commit-tree', tree, '-p', head, '-m', 'The version she tried, sent to the stick'], identity)
  } finally {
    rmSync(index, { force: true })
  }
}

/**
 * The commit `copy` is now, as the stick would name it: the game’s main, or a helper's snapshot, kept reachable by
 * refs/studio/shown so the stick's build can fetch it. Play takes it around each build of the version it plays.
 */
export async function commitOf(game: string, copy: string) {
  if (copy === game) {
    // The family’s game goes to the stick as landed only: files changed in place aren't a version the stick can name.
    const { stdout } = await run('git', ['-C', game, 'status', '--porcelain'])
    return stdout.trim() ? undefined : headOf(game)
  }
  const full = await snapshot(copy)
  await run('git', ['-C', game, 'update-ref', 'refs/studio/shown', full])
  return (await run('git', ['-C', game, 'rev-parse', '--short=7', full])).stdout.trim()
}

/** Whether `commit`, the version Play plays (undefined: none yet, or not known for sure), can go to the stick now. */
export function sendable(stick: Stick, pet: string, commit: string | undefined, copy = stick.game): { commit?: string; reason?: SendReason } {
  if (pet !== stick.pet) return { reason: {
    gamePet: copy ? petWord(join(copy, 'sticks3'), pet) : pet,
    stickPet: stick.game ? petWord(join(stick.game, 'sticks3'), stick.pet) : stick.pet,
    name: stick.id === 'mine' ? undefined : nameOf(stick),
  } }
  if (stick.state === 'off') return { reason: 'off' }
  if (stick.state === 'wrong-pet') return { reason: 'wrongPet' }
  if (!commit) return { reason: 'tryFirst' }
  if (!stick.awake) return { commit, reason: 'wakeFirst' }
  if (stick.state === 'needs-mac') return { commit, reason: 'updateFirst' }
  if (stick.running === commit) return { commit, reason: 'alreadyHasIt' }
  const busy = stick.state === 'sending' || stick.state === 'checking' || stick.state === 'building'
  if (busy || stick.reserved || (stick.attempt && Date.now() - stick.attempt.at < 3 * 60_000))
    return { commit, reason: 'busy' }
  if (stick.failed[commit]) return { commit, reason: 'failed' }
  return { commit }
}

/**
 * Send to my stick: `commit`, the version Play plays from `copy`, becomes the stick's target (the landed game resumes normal
 * updates), offered at its next hello. Reserved before anything is awaited, so a second press meanwhile is turned
 * away.
 */
export async function send(stick: Stick, game: string, copy: string, pet: string, commit: string | undefined): Promise<{ sent: boolean; reason?: SendReason }> {
  const { reason } = sendable(stick, pet, commit, copy)
  if (reason !== undefined || !commit) return { sent: false, reason }
  stick.reserved = true
  const generation = stick.generation
  try {
    // The family’s game, as it was when Play built it: by now a newer one may have landed, which the stick gets anyway.
    if (copy === game && commit !== await headOf(game))
      return { sent: false, reason: 'changed' }
    // One ref per stick: another send or the next preview can't move this stick's snapshot out from under it.
    const ref = stick.id === 'mine' ? 'refs/studio/sent' : `refs/studio/sticks/${stick.id}/sent`
    if (copy !== game) await run('git', ['-C', game, 'update-ref', ref, commit])
    if (generation !== stick.generation || stick.state === 'wrong-pet')
      return { sent: false, reason: 'stickChanged' }
    stick.chosen = copy === game ? undefined : { target: commit, from: copy }
    keep(stick)
    log(stick, `she sent ${commit}${copy === game ? ' (the family’s game)' : ` from ${copy}`}`)
    stick.state = 'building' // busy until the check says how it goes
  } finally {
    stick.reserved = false
  }
  stick.wake?.()
  return { sent: true }
}

/** Runs a command in its own process group (stopStick stops it), its output to the log; resolves with its exit code. */
function child(stick: Stick, command: string, args: string[], cwd: string, env: NodeJS.ProcessEnv) {
  if (stick.stopped) return Promise.resolve(-1)
  return new Promise<number>((resolve) => {
    const process_ = spawn('nice', [command, ...args], { cwd, env, detached: true, stdio: ['ignore', 'pipe', 'pipe'] })
    stick.child = process_
    let text = ''
    const take = (chunk: Buffer) => void (text = (text + chunk).slice(-4000))
    process_.stdout.on('data', take)
    process_.stderr.on('data', take)
    const done = (code: number) => {
      stick.child = undefined
      log(stick, `${command} ${args.join(' ')} → ${code}\n${text}`)
      resolve(code)
    }
    process_.on('error', (error) => (take(Buffer.from(String(error))), done(-1)))
    process_.on('exit', (code) => done(code ?? -1))
  })
}

/**
 * The image built for `head` that passed build's checks as they are now: its record (`.ok`) holds `CHECKS` and the
 * full hash it passed with. A record from older checks (the push Studio's bare hash, from before images had to call
 * the Studio) is no approval: that commit is built and checked again.
 */
function cached(stick: Stick, head: string): Image | undefined {
  const path = join(stick.paths.built, `${head}.bin`)
  const passed = existsSync(`${path}.ok`) && existsSync(path) && readFileSync(`${path}.ok`, 'utf8')
  const bin = passed && readFileSync(path)
  if (!bin) return undefined
  const sha256 = createHash('sha256').update(bin).digest('hex')
  // The commit fixes the setup files as well as the code, even for a builder's snapshot.
  const [checks, , pet, hash] = String(passed).split(' ')
  if (checks !== CHECKS || pet !== stick.pet || hash !== sha256) return undefined
  // The start of the SHA-256 an image carries in its last 32 bytes, as the stick names images.
  return { head, path, sha: bin.subarray(-32, -24).toString('hex'), sha256, bytes: bin.length }
}

/**
 * The game at `head`, built for the stick (Wi-Fi left out: the stick has its own), or undefined. Only an image that
 * can roll itself back and names images on /state is kept, whatever the checkout's own checks say: without them a bad
 * version could need USB to fix.
 */
async function build(stick: Stick, game: string, head: string) {
  if (stick.stopped || stick.target !== head) return undefined
  const { built, source } = stick.paths
  const image = join(built, `${head}.bin`)
  mkdirSync(built, { recursive: true })
  if (!existsSync(source)) await run('git', ['clone', '-q', game, source])
  // Her branches and the version she sent by hand (refs/studio/*), which may be on no branch.
  await run('git', ['-C', source, 'fetch', '-q', 'origin', '+refs/heads/*:refs/remotes/origin/*', '+refs/studio/*:refs/studio/*'])
  await run('git', ['-C', source, 'checkout', '-q', '--detach', head])
  if (stick.hello && stick.state !== 'wrong-pet') stick.state = 'building'
  const project = join(source, 'sticks3')
  const setup = setupOf(project, stick.pet)
  if (!setup) {
    log(stick, `${head}: no setup file for ${stick.pet}; not for the stick`)
    return undefined
  }
  const buildDir = `.pio/sticks/${setup}`
  const env = { ...process.env, STICK: setup, PLATFORMIO_BUILD_DIR: buildDir }
  if ((await child(stick, 'pio', ['run', '-e', 'sticks3', '-s'], project, env)) !== 0) return undefined
  const out = join(project, buildDir, 'sticks3')
  const symbols = (await run('nm', [join(out, 'firmware.elf')], { maxBuffer: 64 << 20 })).stdout
  const bin = readFileSync(join(out, 'firmware.bin'))
  if (!/ T verifyRollbackLater$/m.test(symbols) || !bin.includes(PROTOCOL) || LINK.some((call) => !bin.includes(call))) {
    log(stick, `${head}: this version can't roll itself back, name its image or call the Studio; not for the stick`)
    return undefined
  }
  // Only My stick can keep using firmware from before the link carried the pet and MAC.
  if (stick.id !== 'mine' && !bin.includes('X-Stick-Pet')) {
    log(stick, `${head}: the firmware does not identify its pet; not for the stick`)
    return undefined
  }
  if (stick.stopped || stick.target !== head) return undefined
  copyFileSync(join(out, 'firmware.bin'), `${image}.new`)
  renameSync(`${image}.new`, image)
  writeFileSync(`${image}.ok`, `${CHECKS} ${setup} ${stick.pet} ${createHash('sha256').update(bin).digest('hex')}`)
  return cached(stick, head)
}

/** The build loop: the target, built and checked, then the state from the stick's last hello. It reaches nothing. */
async function check(stick: Stick, game: string, enqueue: ReturnType<typeof buildQueue>) {
  if (stick.id === 'mine' && !existsSync(stick.paths.token)) return void (stick.state = 'off')
  const head = await headOf(game)
  if (stick.stopped) return
  stick.target = follow(stick, head)
  const target = stick.target
  if (stick.offer && stick.offer.head !== target) stick.offer = undefined // superseded: the new one is built first
  if (stick.image?.head !== target) {
    const recentlyBroken = stick.brokenBuild?.head === target && Date.now() - stick.brokenBuild.at < 10 * 60_000
    // Built even when it failed before, so the stick can still be recognised running it; just never offered again.
    const image = cached(stick, target) ?? (recentlyBroken ? undefined : await enqueue(() => build(stick, game, target)))
    if (stick.stopped || stick.target !== target) return
    if (!image && !recentlyBroken) stick.brokenBuild = { head: target, at: Date.now() }
    stick.image = image
  }
  judge(stick)
}

/** A hello from the stick with its /state `text` (door.ts): the state now, and the answer, an update it should take
 * now or `ok`; undefined, changing nothing, once `generation` (when the door let it in) has passed. */
export async function hello(stick: Stick, text: string, pet: string, mac: string | undefined, generation: number) {
  const main = await headOf(stick.game!)
  if (generation !== stick.generation) return undefined // paired again, or this core let go, meanwhile
  const head = follow(stick, main)
  if (head !== stick.target) {
    stick.target = head // a newer change, or one she sent: built next
    stick.wake?.()
  }
  stick.hello = { at: Date.now(), text, pet }
  if (pet === stick.pet) {
    stick.mac = mac ?? stick.mac
    stick.petName = text.match(NAME)?.[1].trim() || undefined
    stick.firmware = text.match(LINE)?.[1]
  }
  const offer = judge(stick, true)
  keep(stick)
  if (!offer) return 'ok\n'
  log(stick, `offered ${offer.head} (${offer.sha}, ${offer.bytes} bytes)`)
  return `update ${offer.sha256} ${offer.bytes} ${offer.head}\n`
}

/**
 * The stick says `got` for the image on offer (door.ts): every byte arrived and matched, and it installs it now. That
 * is a try, once: the offer ends, and its trial starts now; its next hellos say how it went.
 */
export function got(stick: Stick, sha256: string) {
  const offer = stick.offer
  if (offer?.sha256 !== sha256) return false
  stick.offer = undefined
  const before = stick.attempt?.target === offer.head ? stick.attempt.tries : 0
  const from = stick.chosen?.target === offer.head ? stick.chosen.from : undefined
  stick.attempt = { target: offer.head, sha: offer.sha, at: Date.now(), tries: before + 1, from }
  keep(stick)
  stick.state = 'checking'
  log(stick, `the stick got ${offer.head} (try ${before + 1})`)
  return true
}

/** Tells Bun-Bun of each version the stick kept, oldest first; what isn't told yet stays in the journal for the next
 * check, also across a restart. */
async function tellNews(stick: Stick) {
  while (stick.news?.length && (await stick.tell?.(stick.news[0]))) {
    stick.news = stick.news.slice(1)
    keep(stick)
  }
}

/** The stick's screen, after its hello (door.ts). */
export function showScreen(stick: Stick, bmp: Buffer) {
  const { dir, screen } = stick.paths
  mkdirSync(dir, { recursive: true })
  writeFileSync(`${screen}.new`, bmp)
  renameSync(`${screen}.new`, screen)
  stick.screen = bmp
}

/**
 * The stick's state from its last hello, and the offer: a hello's answer (`offering`) puts on the image it should
 * download now, or ends the one before (`ok`); between hellos an offer ends as soon as it is no longer due (settled,
 * superseded, turned down, asleep). Synchronous, so nothing changes between the decision and a hello's answer.
 */
function judge(stick: Stick, offering = false): Image | undefined {
  const due = decide(stick)
  if (offering) stick.offer = due
  else if (stick.offer && stick.offer.sha256 !== due?.sha256) stick.offer = undefined
  return stick.offer
}

/** The state from the last hello, which also settles the image got last: kept, or turned down (never offered again);
 * the image due to the stick, when it is `sending`. */
function decide(stick: Stick): Image | undefined {
  const head = stick.target
  const image = head && stick.image?.head === head ? stick.image : undefined
  const sha = image?.sha
  const failed = () => (head ? stick.failed[head] : undefined)
  const failure = () => void (stick.state = failed() === 'rolled back' ? 'rolled-back' : 'cant-send')
  const said = stick.hello
  stick.awake = !!said && Date.now() - said.at < AWAKE
  if (!said) return void (stick.state = 'off')
  if ((said.pet ?? (stick.id === 'mine' ? stick.pet : undefined)) !== stick.pet) {
    stick.running = undefined
    return void (stick.state = 'wrong-pet')
  }
  // Asleep: the image it last ran and kept tells, then a past failure.
  if (!stick.awake) {
    if (sha && stick.installed === sha) return void (stick.state = 'up-to-date')
    if (failed()) return failure()
    return void (stick.state = 'asleep')
  }
  const line = said.text.match(LINE)
  if (!line || line[3] !== 'saved') return void (stick.state = 'needs-mac')
  const [, commit, trusted, , running, rejected] = line
  stick.running = commit
  // `?`: it can't tell what it runs. `-` for the running image: a build with no image digest (the simulator's own,
  // before its first update), which runs nothing the Studio sent.
  const named = (value: string) => HEX.test(value) || value === '-'
  if (!named(running) || !named(rejected)) return void (stick.state = 'cant-send')
  if (trusted === '1') stick.installed = running
  // The image it got last: its bootloader turned it down, or it runs and was kept (on trial it may still go
  // back). Settled before anything newer is offered.
  const sent = stick.attempt
  const kept = sent && running === sent.sha && trusted === '1'
  if (sent && rejected === sent.sha) stick.failed[sent.target] = 'rolled back'
  // Only My stick's news goes to Bun-Bun: a friend's stick is managed here but isn't the child's to play with, and
  // a 📟 line about it read as news about My stick.
  if (sent && kept && stick.id === 'mine') stick.news = [...(stick.news ?? []), { target: sent.target, from: sent.from }]
  if (sent && (rejected === sent.sha || kept)) stick.attempt = undefined
  // Remembered by image, not by what was on offer: an image downloaded just before the target moved on can still
  // come back turned down, and must never be offered again under any commit.
  if (HEX.test(rejected) && !stick.rejected.includes(rejected)) stick.rejected = [...stick.rejected, rejected].slice(-100)
  if (head && sha && stick.rejected.includes(sha)) stick.failed[head] = 'rolled back'
  keep(stick)
  if (kept) stick.wake?.() // tells Bun-Bun now
  // What the stick runs now comes first: a version kept on it is up to date, whatever happened to it before.
  if (sha && running === sha) return void (stick.state = trusted === '1' ? 'up-to-date' : 'checking')
  if (trusted !== '1') return void (stick.state = 'checking') // never over a version on trial: that overwrites its fallback
  if (failed()) return failure()
  if (!head || !image) return void (stick.state = head && stick.brokenBuild?.head === head ? 'cant-build' : 'building')
  // Any image got in the last 3 minutes may still be restarting onto the stick: its outcome first.
  if (stick.attempt && Date.now() - stick.attempt.at < 3 * 60_000) return void (stick.state = 'checking')
  const attempt = stick.attempt?.target === head ? stick.attempt : undefined
  if (attempt && attempt.tries >= 3) {
    stick.failed[head] = 'not taken'
    keep(stick)
    return void (stick.state = 'cant-send')
  }
  stick.state = 'sending' // now, or at its next hello
  return image
}
