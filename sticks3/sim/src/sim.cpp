// The StickS3 simulator: runs the game's own setup() and loop() on this Mac, in a window with the stick's buttons, or
// headless from a script with screenshots (sim/run, "Simulator" in README.md).
//
// The game thread runs setup() and loop() as the stick does; the main thread draws the window with SDL. Uptime is real,
// or in a headless script virtual: then only delay() moves it, by exactly the 33 ms each frame waits, so a run is the
// same every time.
// A nap or a restart starts this program again (exec), as the stick starts over from setup(), carrying the RTC memory,
// the clocks and the script's place in SIM_STATE.
#include <M5Unified.h>
#include <SDL.h>
#ifdef __APPLE__
#include <mach-o/dyld.h>
#include <mach-o/getsect.h>
#include <mach-o/ldsyms.h>
#endif
#include <pthread.h>
#include <signal.h>
#include <unistd.h>

#include <atomic>
#include <chrono>
#include <cmath>
#include <fstream>
#include <functional>
#include <regex>
#include <sstream>
#include <vector>

#include "../../core/net.h"
#include "../../core/stickpets/language.h"

void setup();
void loop();
void save();
void napNow();
extern M5Canvas c;

namespace {
const int BTN_A = 39, BTN_B = 38;  // M5Unified's emulated pins for the stick's A and B
const int FRAME_W = 240, FRAME_H = 418, BODY_X = (FRAME_W - 171) / 2, SCREEN_X = BODY_X + 18, SCREEN_Y = 24;

char **args;
bool headless = false, lockstep = false, booted = false;

// ------------------------------------------------------------------------------------------------------------ time

SDL_threadID gameThread = 0;
std::atomic<uint64_t> virtualMs{0};
std::atomic<int64_t> worldAt0{0}, stickAt0{0};  // epoch ms of the real world's clock and the stick's at uptime 0
std::atomic<int64_t> jumpBy{0};                 // a clock jump asked for from the window, for the game thread
bool internet = true;
uint64_t syncAt = 0;  // when the internet sets the stick's clock, 0 when it won't
void (*synced)(timeval *) = nullptr;

uint64_t realMs() {
  static auto start = std::chrono::steady_clock::now();
  return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start).count();
}
uint64_t uptime() { return lockstep ? virtualMs.load() : realMs(); }
bool onGameThread() { return gameThread && SDL_ThreadID() == gameThread; }
int64_t worldNow() { return worldAt0 + (int64_t)uptime(); }
int64_t stickNow() { return stickAt0 + (int64_t)uptime(); }
// Time passes for the world and, once it runs, for the stick's clock too (never back past 1970).
void jump(int64_t ms) {
  worldAt0 += ms;
  if (booted) stickAt0 = std::max<int64_t>(stickAt0 + ms, -(int64_t)uptime());
}

// ------------------------------------------------------------------------------------------------- what the stick feels

std::atomic<bool> shaking{false}, humming{false}, powerPressed{false}, napAsked{false}, quitAsked{false}, usbPower{false};
std::atomic<float> tilt{0};
int joltReads = 0;  // readings left that feel a jolt, so the game feels each one however slow its frames
uint64_t nextJolt = 0;
float humHz = 0, wantedHz = 0;
bool humRight = false;
std::atomic<bool> asleep{false}, off{false};

void jolt() {
  joltReads = 2;
}

// Held shaking (Space, or the Shake chip) jolts the stick about seven times a second.
void feel() {
  if (shaking && uptime() >= nextJolt) jolt(), nextJolt = uptime() + 140;
}

// ---------------------------------------------------------------------------------------------- the stick starting over

#ifdef __APPLE__
uint8_t *section(const char *name, unsigned long *size) {
  return getsectiondata(&_mh_execute_header, "__DATA", name, size);
}
#else
// The linker marks where each section starts and stops (Arduino.h names them rtc_data and rtc_noinit on Linux).
// Weak: a section nothing goes into has no markers, and then reads as empty.
extern "C" __attribute__((weak)) uint8_t __start_rtc_data[], __stop_rtc_data[], __start_rtc_noinit[], __stop_rtc_noinit[];
uint8_t *section(const char *name, unsigned long *size) {
  bool data = !strcmp(name, "__rtc_data");
  uint8_t *start = data ? __start_rtc_data : __start_rtc_noinit, *stop = data ? __stop_rtc_data : __stop_rtc_noinit;
  *size = stop - start;
  return start;
}
#endif
std::string sectionHex(const char *name) {
  unsigned long size = 0;
  uint8_t *data = section(name, &size);
  std::string hex;
  char two[3];
  for (unsigned long i = 0; i < size; i++) snprintf(two, sizeof two, "%02x", data[i]), hex += two;
  return hex;
}
void restoreSection(const char *name, const std::string &hex) {
  unsigned long size = 0;
  uint8_t *data = section(name, &size);
  for (unsigned long i = 0; i < size && i * 2 + 1 < hex.size(); i++) data[i] = std::stoi(hex.substr(i * 2, 2), nullptr, 16);
}

int wakeCause = ESP_SLEEP_WAKEUP_UNDEFINED;
uint64_t wakePins = 0;
int heldPins = 0;  // buttons held through the start, pressed again after it
std::atomic<int> windowX{INT32_MIN}, windowY{INT32_MIN};

// The script's place: its next line, when the current one is done, and what it set going (a press's release, the
// shakes still to come). All of it carries over a nap or a restart, so script time runs on through them.
size_t scriptAt = 0;
uint64_t busyUntil = 0;
const int JOLT = 0;
struct Later {
  uint64_t at;
  int what;  // a pin to let go of, or JOLT
};
std::vector<Later> later;

enum Start { POWER_ON, RESTART, WAKE };
Start startedAs = POWER_ON;

// Starts the program again. A wake keeps both RTC memories and the clock, a restart only RTC_NOINIT_ATTR and the
// clock, a power-on nothing: the stick's clock starts again at 1970, until the internet sets it.
[[noreturn]] void startAgain(Start start, int cause = ESP_SLEEP_WAKEUP_UNDEFINED, uint64_t pins = 0) {
  std::ostringstream state;
  state << "cause " << cause << " pins " << pins << " world " << worldNow() << " stick " << (start == POWER_ON ? 0 : stickNow())
        << " script " << scriptAt << " internet " << internet << " usb " << usbPower << " start " << start
        << " busy " << (busyUntil > uptime() ? busyUntil - uptime() : 0)
        << " held " << (!m5gfx::gpio_in(BTN_A) * 1 | !m5gfx::gpio_in(BTN_B) * 2) << " feel " << shaking * 1 + humming * 2
        << " tilt " << tilt << " x " << windowX << " y " << windowY;
  for (const Later &l : later) state << " later " << l.what << ":" << (l.at > uptime() ? l.at - uptime() : 0);
  if (start == WAKE) state << " rtc " << sectionHex("__rtc_data");
  if (start != POWER_ON) state << " noinit " << sectionHex("__rtc_noinit");
  setenv("SIM_STATE", state.str().c_str(), 1);
  fflush(stdout);
#ifdef __APPLE__
  char path[PATH_MAX];
  uint32_t size = sizeof path;
  _NSGetExecutablePath(path, &size);
#else
  const char *path = "/proc/self/exe";
#endif
  execv(path, args);
  perror("sim: starting again");
  _exit(1);
}

void readState() {
  const char *text = getenv("SIM_STATE");
  if (!text) return;
  std::istringstream state(text);
  std::string key, value;
  while (state >> key >> value) {
    if (key == "cause") wakeCause = std::stoi(value);
    else if (key == "pins") wakePins = std::stoull(value);
    else if (key == "world") worldAt0 = std::stoll(value);
    else if (key == "stick") stickAt0 = std::stoll(value);
    else if (key == "script") scriptAt = std::stoul(value);
    else if (key == "internet") internet = value == "1";
    else if (key == "usb") usbPower = value == "1";
    else if (key == "start") startedAs = (Start)std::stoi(value);
    else if (key == "busy") busyUntil = std::stoull(value);
    else if (key == "held") heldPins = std::stoi(value);
    else if (key == "feel") shaking = std::stoi(value) & 1, humming = std::stoi(value) & 2;
    else if (key == "tilt") tilt = std::stof(value);
    else if (key == "later") later.push_back({std::stoull(value.substr(value.find(':') + 1)), std::stoi(value)});
    else if (key == "x") windowX = std::stoi(value);
    else if (key == "y") windowY = std::stoi(value);
    else if (key == "rtc") restoreSection("__rtc_data", value);
    else if (key == "noinit") restoreSection("__rtc_noinit", value);
  }
}

void runScript();
void loopTick();

// Switched off with the power button: nothing runs and nothing is saved, until the button switches it on again.
[[noreturn]] void switchedOff() {
  off = true, powerPressed = false, syncAt = 0;
  net::web.stop();
  printf("[%.1fs] switched off\n", uptime() / 1000.0);
  for (;;) {
    loopTick();
    if (powerPressed) startAgain(POWER_ON);
    sim::delay(33);
  }
}

// ---------------------------------------------------------------------------------------------------------- script

// One line of a script, as words.
struct Command {
  int line;
  std::vector<std::string> words;
};
std::vector<Command> script;
bool scripted = false;
std::string outDir = ".";

[[noreturn]] void finish(int code) {
  fflush(stdout);
  _exit(code);
}

[[noreturn]] void fail(const Command &command, const std::string &why) {
  printf("sim: line %d: %s\n", command.line, why.c_str());
  finish(1);
}

// "500", "500ms", "2s", "5m", "3h", "1d" in milliseconds.
uint64_t duration(const Command &command, const std::string &text) {
  size_t end = 0;
  double n = std::stod(text, &end);
  std::string unit = text.substr(end);
  double ms = unit == "" || unit == "ms" ? 1 : unit == "s" ? 1e3 : unit == "m" ? 6e4 : unit == "h" ? 3.6e6 : unit == "d" ? 8.64e7 : -1;
  if (ms < 0) fail(command, "unknown unit in " + text);
  if (!(n >= 0 && n * ms < 1e13)) fail(command, "durations are 0 or more");
  return n * ms;
}

// A number from from to to.
float number(const Command &command, const std::string &text, float from, float to) {
  size_t end = 0;
  float n = std::stof(text, &end);
  if (end != text.size() || !(n >= from && n <= to))
    fail(command, text + " isn't a number from " + std::to_string((int)from) + " to " + std::to_string((int)to));
  return n;
}

// "2026-11-20 19:25" in UK time, as epoch milliseconds.
int64_t dateMs(const Command &command, const std::string &text) {
  tm t = {};
  if (!strptime(text.c_str(), "%Y-%m-%d %H:%M", &t)) fail(command, "dates look like 2026-11-20 19:25");
  t.tm_isdst = -1;
  return mktime(&t) * 1000LL;
}

void pressFor(int pin, uint64_t ms) {
  m5gfx::gpio_lo(pin);
  later.push_back({uptime() + ms, pin});
}

std::string state() { return net::web.call("/state"); }

std::string outputPath(const std::string &path) {
  return path.find('/') == std::string::npos ? outDir + "/" + path : path;
}

void shot(const Command &command, std::string path) {
  path = outputPath(path);
  size_t length = 0;
  void *png = c.createPng(&length, 0, 0, c.width(), c.height());
  FILE *f = png ? fopen(path.c_str(), "wb") : nullptr;
  if (!f) fail(command, "can't write " + path);
  fwrite(png, 1, length, f);
  fclose(f);
  free(png);
  printf("[%.1fs] shot %s%s\n", uptime() / 1000.0, path.c_str(), asleep || off ? " (the screen is off)" : "");
}

// Runs one command. Those that take time set busyUntil.
void run(const Command &command) {
  const auto &w = command.words;
  const std::string &verb = w[0], arg = w.size() > 1 ? w[1] : "";
  uint64_t now = uptime();
  const std::vector<std::string> bare = {"power", "nap"}, optional = {"shake", "state"};
  bool none = std::find(bare.begin(), bare.end(), verb) != bare.end();
  if (none && w.size() > 1) fail(command, verb + " takes nothing after it");
  if (!none && w.size() < 2 && std::find(optional.begin(), optional.end(), verb) == optional.end())
    fail(command, verb + " needs something after it");
  if ((verb == "usb" || verb == "internet") && arg != "on" && arg != "off") fail(command, verb + " on or off");
  if (verb == "wait") {
    busyUntil = now + duration(command, arg);
  } else if (verb == "press" || verb == "hold") {
    if (arg != "a" && arg != "b" && arg != "ab") fail(command, verb + " a, b or ab");
    uint64_t ms = verb == "press" ? 100 : w.size() > 2 ? duration(command, w[2]) : 1000;
    if (arg != "b") pressFor(BTN_A, ms);
    if (arg != "a") pressFor(BTN_B, ms);
    busyUntil = now + ms + 300;
  } else if (verb == "power") {
    powerPressed = true;
    busyUntil = now + 300;
  } else if (verb == "shake") {
    int times = arg.empty() ? 1 : number(command, arg, 1, 1000);
    for (int i = 0; i < times; i++) later.push_back({now + i * 200, JOLT});
    busyUntil = now + times * 200 + 100;
  } else if (verb == "tilt") {
    tilt = number(command, arg, -1, 1);
  } else if (verb == "hum") {
    humRight = arg == "right", humHz = arg == "off" || humRight ? 0 : number(command, arg, 50, 4000);
  } else if (verb == "clock") {
    if (arg[0] == '+') {
      jump(duration(command, arg.substr(1)));
    } else if (arg.find('-') == std::string::npos) {  // a time today
      time_t now = worldNow() / 1000;
      char today[16];
      strftime(today, sizeof today, "%Y-%m-%d", localtime(&now));
      jump(dateMs(command, std::string(today) + " " + arg) - worldNow());
    } else {
      jump(dateMs(command, arg + " " + (w.size() > 2 ? w[2] : "")) - worldNow());
    }
  } else if (verb == "internet") {
    internet = arg != "off";
  } else if (verb == "usb") {
    usbPower = arg != "off";
  } else if (verb == "nap") {
    napNow();
  } else if (verb == "call") {
    printf("[%.1fs] %s\n%s", now / 1000.0, arg.c_str(), net::web.call(arg).c_str());
  } else if (verb == "shot") {
    shot(command, arg);
  } else if (verb == "state") {
    if (w.size() > 2) fail(command, "state takes at most one filename");
    if (arg.empty()) {
      printf("[%.1fs] state\n%s", now / 1000.0, state().c_str());
    } else {
      std::string path = outputPath(arg);
      std::ofstream file(path, std::ios::binary);
      file << state();
      file.close();
      if (!file) fail(command, "can't write " + path);
    }
  } else if (verb == "expect") {
    std::string pattern = command.words[1];
    for (size_t i = 2; i < w.size(); i++) pattern += " " + w[i];
    std::string text = state();
    if (!std::regex_search(text, std::regex(pattern))) fail(command, "expected /" + pattern + "/ in the state:\n" + text);
  } else {
    fail(command, "unknown command " + verb);
  }
}

void runNext() {
  const Command &command = script[scriptAt++];
  try {
    run(command);
  } catch (const std::exception &) {  // std::stoi and friends on a word that isn't a number
    fail(command, "can't read this line");
  }
}

// Runs the script's commands that are due, between frames.
void runScript() {
  uint64_t now = uptime();
  for (size_t i = 0; i < later.size();) {
    if (later[i].at > now) {
      i++;
      continue;
    }
    int what = later[i].what;
    later.erase(later.begin() + i);
    if (what == JOLT) jolt();
    else m5gfx::gpio_hi(what);
  }
  if (!scripted || now < busyUntil) return;
  while (scriptAt < script.size() && uptime() >= busyUntil) runNext();
  if (scriptAt == script.size() && uptime() >= busyUntil && later.empty()) {
    printf("[%.1fs] done\n", uptime() / 1000.0);
    finish(0);
  }
}

// A line starting [es] runs only on a Spanish stick, [!en] on any but an English one, [!en !es] on neither: for the
// few steps that depend on the words, such as spelling a translated word.
bool forThisLanguage(std::string &line) {
  size_t start = line.find_first_not_of(" \t");
  if (start == std::string::npos || line[start] != '[') return true;
  size_t end = line.find(']', start);
  if (end == std::string::npos) return true;
  std::string want = line.substr(start + 1, end - start - 1);
  line = line.substr(end + 1);
#ifdef STICKPETS_LANGUAGE
  const std::string language = stickpets::LANGUAGE;
#else
  const std::string language = "en";
#endif
  std::istringstream tags(want);
  for (std::string tag; tags >> tag;)
    if (tag[0] == '!' ? tag.substr(1) == language : tag != language) return false;
  return true;
}

void readScript(const char *path) {
  std::ifstream file(path);
  if (!file) printf("sim: can't read %s\n", path), finish(1);
  std::string line;
  int number = 0;
  while (std::getline(file, line)) {
    number++;
    line = line.substr(0, line.find('#'));
    if (!forThisLanguage(line)) continue;
    std::istringstream words(line);
    Command command{number, {}};
    for (std::string word; words >> word;) command.words.push_back(word);
    if (!command.words.empty()) script.push_back(command);
  }
}

// Between frames, and while asleep or off: the window's asks, the internet clock, the script.
void loopTick() {
  if (int64_t by = jumpBy.exchange(0)) jump(by);
  if (syncAt && uptime() >= syncAt) {
    syncAt = 0;
    stickAt0 = (int64_t)worldAt0;
    timeval tv = {(time_t)(stickNow() / 1000), 0};
    if (synced) synced(&tv);
  }
  feel();
  runScript();
  if (quitAsked && !off) save();  // closing the window keeps the pet as it is now; switched off, it isn't running
  if (quitAsked) finish(0);
}

// ---------------------------------------------------------------------------------------------------------- window

struct PanelAccess : lgfx::Panel_sdl {
  static lgfx::monitor_t &monitorOf(lgfx::Panel_sdl *p) { return p->*(&PanelAccess::monitor); }
  static void invalidate(lgfx::Panel_sdl *p) { p->*(&PanelAccess::_invalidated) = true; }
};
lgfx::Panel_sdl *panel() { return (lgfx::Panel_sdl *)M5.Display.getPanel(); }
SDL_Window *window() { return panel() ? PanelAccess::monitorOf(panel()).window : nullptr; }

// The stick around the screen: the buttons, and chips for what a hand does to it. Clicking presses them.
enum Hit { NONE, A, B, POWER, SHAKE, TILT_LEFT, TILT_RIGHT, HUM, HOUR, DAY, NAP, USB, SCREEN };
struct Spot {
  Hit hit;
  int x, y, w, h;
};
std::vector<Spot> spots;
std::vector<uint32_t> frameImage;

void drawFrame() {
  M5Canvas f;
  f.setColorDepth(24);
  f.createSprite(FRAME_W, FRAME_H);
  const uint32_t desk = f.color888(30, 31, 36), body = f.color888(58, 60, 68), edge = f.color888(84, 87, 96),
                 orange = f.color888(255, 128, 40), text = f.color888(200, 200, 210);
  f.fillScreen(desk);
  // Side buttons first, so the body covers their inner half.
  f.fillRoundRect(BODY_X - 8, 82, 12, 34, 3, edge);
  f.fillRoundRect(BODY_X + 167, 82, 12, 50, 3, edge);
  f.fillRoundRect(BODY_X, 6, 171, 324, 18, body);
  f.drawRoundRect(BODY_X, 6, 171, 324, 18, edge);
  f.fillRoundRect(SCREEN_X - 5, SCREEN_Y - 5, 145, 250, 6, TFT_BLACK);
  f.fillRoundRect(FRAME_W / 2 - 34, 280, 68, 30, 10, orange);
  f.setTextDatum(middle_center);
  f.setFont(&fonts::Font2);
  f.setTextColor(TFT_WHITE);
  f.drawString("A", FRAME_W / 2, 296);
  f.setTextColor(text);
  f.drawString("P", BODY_X - 14, 99);
  f.drawString("B", BODY_X + 185, 107);
  spots = {{A, FRAME_W / 2 - 40, 276, 80, 38}, {POWER, BODY_X - 22, 76, 28, 46}, {B, BODY_X + 165, 76, 28, 62},
           {SCREEN, SCREEN_X, SCREEN_Y, 135, 240}};
  // The chips, each with its key.
  f.setFont(&fonts::Font0);
  const std::vector<std::vector<std::pair<Hit, const char *>>> rows = {
      {{SHAKE, "Shake (space)"}, {HUM, "Hum (T)"}},
      {{TILT_LEFT, "< Tilt (,)"}, {TILT_RIGHT, "(.) Tilt >"}},
      {{HOUR, "+1 hour (F)"}, {DAY, "+1 day (shift F)"}},
      {{NAP, "Nap (N)"}, {USB, "USB power (U)"}}};
  int y = 338;
  for (const auto &row : rows) {
    int width = -4;
    for (const auto &chip : row) width += f.textWidth(chip.second) + 12 + 4;
    int x = (FRAME_W - width) / 2;
    for (const auto &chip : row) {
      int w = f.textWidth(chip.second) + 12;
      f.drawRoundRect(x, y, w, 15, 7, edge);
      f.setTextColor(text);
      f.drawString(chip.second, x + w / 2, y + 8);
      spots.push_back({chip.first, x, y, w, 15});
      x += w + 4;
    }
    y += 19;
  }
  // As SDL wants it, RGBA in a 32-bit word; the screen's own window clear.
  frameImage.resize(FRAME_W * FRAME_H);
  for (int fy = 0; fy < FRAME_H; fy++)
    for (int fx = 0; fx < FRAME_W; fx++) {
      auto p = f.readPixelRGB(fx, fy);
      bool screen = fx >= SCREEN_X && fx < SCREEN_X + 135 && fy >= SCREEN_Y && fy < SCREEN_Y + 240;
      frameImage[fy * FRAME_W + fx] = (uint32_t)p.R8() << 24 | p.G8() << 16 | p.B8() << 8 | (screen ? 0 : 255);
    }
}

Hit hitAt(int x, int y) {
  for (const auto &s : spots)
    if (x >= s.x && x < s.x + s.w && y >= s.y && y < s.y + s.h) return s.hit;
  return NONE;
}

// A press on the frame starts what it shows; letting go ends what lasts.
void press(Hit hit, bool down) {
  switch (hit) {
    case A: down ? m5gfx::gpio_lo(BTN_A) : m5gfx::gpio_hi(BTN_A); break;
    case B: down ? m5gfx::gpio_lo(BTN_B) : m5gfx::gpio_hi(BTN_B); break;
    case POWER: if (down) powerPressed = true; break;
    case SHAKE: shaking = down; break;
    case TILT_LEFT: tilt = down ? -0.8f : 0; break;
    case TILT_RIGHT: tilt = down ? 0.8f : 0; break;
    case HUM: humming = down; break;
    case HOUR: if (down) jumpBy += 3600000; break;
    case DAY: if (down) jumpBy += 86400000; break;
    case NAP: if (down) napAsked = true; break;
    case USB: if (down) usbPower = !usbPower; break;
    default: break;
  }
}

int keyWatch(void *, SDL_Event *e) {
  if (e->type == SDL_WINDOWEVENT && e->window.event == SDL_WINDOWEVENT_CLOSE) quitAsked = true;
  if (e->type == SDL_QUIT) quitAsked = true;
  if (e->type != SDL_KEYDOWN && e->type != SDL_KEYUP) return 1;
  bool down = e->type == SDL_KEYDOWN;
  if (down && e->key.repeat) return 1;
  switch (e->key.keysym.sym) {
    case SDLK_SPACE: press(SHAKE, down); break;
    case SDLK_COMMA: press(TILT_LEFT, down); break;
    case SDLK_PERIOD: press(TILT_RIGHT, down); break;
    case SDLK_t: press(HUM, down); break;
    case SDLK_f: press(e->key.keysym.mod & KMOD_SHIFT ? DAY : HOUR, down); break;
    case SDLK_n: press(NAP, down); break;
    case SDLK_p: press(POWER, down); break;
    case SDLK_u: press(USB, down); break;
  }
  return 1;
}

// The main thread, between SDL's frames: the screen's brightness, the clock in the title, the mouse on the frame.
void windowTick() {
  lgfx::Panel_sdl *p = panel();
  if (!p) return;
  auto &m = PanelAccess::monitorOf(p);
  if (!m.window) return;
  static bool placed = false;
  if (!placed && windowX != INT32_MIN) SDL_SetWindowPosition(m.window, windowX, windowY);
  placed = true;
  int at[2];
  SDL_GetWindowPosition(m.window, &at[0], &at[1]);  // remembered for a restart, which reopens the window there
  windowX = at[0], windowY = at[1];

  // The stick's brightness 110 is a bright screen, its dim 20 still readable.
  int b = asleep || off ? 0 : M5.Display.getBrightness();
  int shade = b ? std::min(255, 70 + b * 185 / 110) : 0;
  static int shown = -1;
  if (shade != shown) SDL_SetTextureColorMod(m.texture, shade, shade, shade), PanelAccess::invalidate(p), shown = shade;

  static uint64_t titledAt = 0;
  if (realMs() - titledAt > 500) {
    titledAt = realMs();
    time_t now = stickNow() / 1000;
    char clock[40] = "clock not set";
    tm local;
    if (now > 1700000000) localtime_r(&now, &local), strftime(clock, sizeof clock, "%a %e %b, %H:%M", &local);
    std::string title = std::string("StickS3 ") + PET_NAME + " · " + clock + (usbPower ? " · USB" : "") +
                        (off ? " · off (P)" : asleep ? " · napping" : "");
    SDL_SetWindowTitle(m.window, title.c_str());
  }

  static bool held = false;
  static Hit pressed = NONE;
  static int dragFrom = 0;
  int x = m.touch_x + SCREEN_X, y = m.touch_y + SCREEN_Y;
  if (m.touched && !held) {
    pressed = hitAt(x, y), dragFrom = x;
    press(pressed, true);
  } else if (!m.touched && held) {
    if (pressed == SCREEN) tilt = 0;
    press(pressed, false);
  } else if (m.touched && pressed == SCREEN) {
    tilt = std::max(-1.0f, std::min(1.0f, (x - dragFrom) / 45.0f));  // dragging the screen sideways tilts the stick
  }
  held = m.touched;
}

// Ctrl-C or kill ends it as closing the window does, a second one at once. The signals are blocked in every thread
// and taken here, since SDL and Cocoa install handlers of their own that swallowed them.
int watchSignals(void *) {
  sigset_t set;
  sigemptyset(&set), sigaddset(&set, SIGINT), sigaddset(&set, SIGTERM);
  for (int sig;;)
    if (!sigwait(&set, &sig) && quitAsked.exchange(true)) _exit(1);
}

int game(void *) {
  gameThread = SDL_ThreadID();
  booted = true;
  if (getenv("SIM_STATE"))
    printf("[0.0s] %s\n", startedAs == POWER_ON                 ? "switched on"
                         : startedAs == RESTART                ? "restarted"
                         : wakeCause == ESP_SLEEP_WAKEUP_TIMER ? "woke up: timer"
                                                               : "woke up: button");
  setup();
  for (;;) {
    loopTick();
    if (powerPressed) switchedOff();
    if (napAsked) napAsked = false, napNow();
    loop();
  }
}
}  // namespace

// --------------------------------------------------------------------------------------- what the game and shims call

namespace sim {
uint32_t millis() { return uptime(); }
uint64_t micros() { return lockstep ? virtualMs * 1000 : realMs() * 1000; }
void delay(uint32_t ms) {
  if (lockstep && onGameThread()) virtualMs += ms;
  else SDL_Delay(ms);
}
int pin(int gpio) {
  if (gpio == 11) return m5gfx::gpio_in(BTN_A);
  if (gpio == 12) return m5gfx::gpio_in(BTN_B);
  return 1;
}
int wakeCause() { return ::wakeCause; }
int resetReason() {
  if (trialCrashed()) return ESP_RST_PANIC;
  return startedAs == POWER_ON ? ESP_RST_POWERON : startedAs == RESTART ? ESP_RST_SW : ESP_RST_DEEPSLEEP;
}
uint64_t wakePins() { return ::wakePins; }
void clockSyncing(void (*done)(timeval *)) {
  synced = done;
  syncAt = done && internet ? uptime() + 1500 : 0;  // joining Wi-Fi and asking the time server take a moment
}

// Napping: the screen off until a wake pin goes low or the timer runs out, then the stick starts over.
[[noreturn]] void deepSleep(uint64_t ext1Mask, uint64_t timerUs) {
  asleep = true;
  net::web.stop();  // no Wi-Fi while it naps
  uint64_t from = uptime();
  printf("[%.1fs] napping\n", from / 1000.0);
  for (;;) {
    loopTick();
    if (powerPressed) switchedOff();
    uint64_t pins = 0;
    for (int gpio : {11, 12})
      if ((ext1Mask >> gpio & 1) && !pin(gpio)) pins |= 1ULL << gpio;
    if (pins) startAgain(WAKE, ESP_SLEEP_WAKEUP_EXT1, pins);
    if (timerUs && uptime() - from >= timerUs / 1000) startAgain(WAKE, ESP_SLEEP_WAKEUP_TIMER);
    sim::delay(33);
  }
}
[[noreturn]] void restart() { startAgain(RESTART); }

void accel(float &ax, float &ay, float &az) {
  ax = -tilt / 2.2f, ay = 0, az = sqrtf(1 - ax * ax);  // loop() reads tilt as -ax * 2.2
  if (joltReads > 0) joltReads--, az += 1.4f;
}
bool usb() { return usbPower; }
const int16_t *hum(int count, int rate) {
  float hz = humming || humRight ? wantedHz : humHz;
  if (!hz && !lockstep) return nullptr;  // in a script, silence: the Mac's microphone runs in real time
  static std::vector<int16_t> samples;
  static double phase = 0;
  samples.resize(count);
  for (int i = 0; i < count; i++) samples[i] = hz ? 8000 * sin(phase) : 0, phase += 2 * M_PI * hz / rate;
  phase = fmod(phase, 2 * M_PI);
  return samples.data();
}
void listeningFor(float hz) { wantedHz = hz; }
}  // namespace sim

// The stick's clock, for time() anywhere in the program: set from the internet, or by the game after a power-on.
extern "C" time_t time(time_t *t) {
  time_t now = stickNow() / 1000;
  if (t) *t = now;
  return now;
}
extern "C" int settimeofday(const timeval *tv, const struct timezone *) {
  stickAt0 = tv->tv_sec * 1000LL + tv->tv_usec / 1000 - (int64_t)uptime();
  return 0;
}
// LovyanGFX's "dbg" thread naps 1 ms at a time and takes a gap of over 64 ms for a debugger's breakpoint; then the
// game's display() waits for the window to draw. During M5.begin() nothing draws (main() waits for the board first), so
// a busy computer that kept that thread waiting froze the stick at its start for good. Its clock moves 1 ms per look.
namespace {
bool onDebuggerThread() {
  thread_local int dbg = -1;
  if (dbg < 0) {
    char name[16] = "";
    pthread_getname_np(pthread_self(), name, sizeof name);
    dbg = !strcmp(name, "dbg");
  }
  return dbg;
}
uint64_t ticks() {
  thread_local uint64_t looks = 0;
  return onGameThread() ? uptime() : onDebuggerThread() ? ++looks : realMs();
}
}  // namespace
// M5Unified's buttons time their clicks and holds with SDL's clock: on the game thread, the simulator's.
extern "C" Uint32 SDL_GetTicks(void) { return ticks(); }
extern "C" Uint64 SDL_GetTicks64(void) { return ticks(); }

int main(int, char **argv) {
  args = argv;
  setvbuf(stdout, nullptr, _IOLBF, 0);
  sigset_t signals;
  sigemptyset(&signals), sigaddset(&signals, SIGINT), sigaddset(&signals, SIGTERM);
  pthread_sigmask(SIG_BLOCK, &signals, nullptr);  // before any thread starts, so all of them inherit it
  SDL_CreateThread(watchSignals, "signals", nullptr);
  const char *script = getenv("SIM_SCRIPT");
  headless = getenv("SIM_HEADLESS") && *getenv("SIM_HEADLESS") == '1';
  lockstep = script && headless;
  if (getenv("SIM_OUT")) outDir = getenv("SIM_OUT");
#ifdef __APPLE__
  const char *noWindow = "dummy";
#else
  const char *noWindow = "offscreen";  // Linux SDL 2.32's dummy driver leaks every frame: 1 GB an hour served
#endif
  if (headless) setenv("SDL_VIDEODRIVER", noWindow, 0), setenv("SDL_AUDIODRIVER", "dummy", 0);
  setenv("TZ", net::TIMEZONE, 1), tzset();
  // A headless script's world starts on a fixed day, unless its clock line says otherwise; the window's is today.
  worldAt0 = lockstep ? dateMs({0, {}}, "2026-11-20 10:00")
                      : std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count();
  randomSeed(lockstep ? 1 : (unsigned)worldAt0.load());
  if (script) readScript(script), scripted = true;
  // A script's first clock, internet and usb lines set the world up before the stick starts.
  auto setsUp = [](const Command &c) { return c.words[0] == "clock" || c.words[0] == "internet" || c.words[0] == "usb"; };
  // Served (sim/run --serve), it starts plugged in: napping it would stop answering, and nobody could wake it.
  if (!getenv("SIM_STATE")) usbPower = headless && !script;
  if (!getenv("SIM_STATE"))
    while (scriptAt < ::script.size() && setsUp(::script[scriptAt])) runNext();
  readState();

  SDL_SetHint(SDL_HINT_MOUSE_FOCUS_CLICKTHROUGH, "1");  // the first click on the window already presses
  if (lgfx::Panel_sdl::setup()) return 1;
  if (heldPins & 1) m5gfx::gpio_lo(BTN_A);  // setup() let go of every pin
  if (heldPins & 2) m5gfx::gpio_lo(BTN_B);
  lgfx::Panel_sdl::addKeyCodeMapping(SDLK_a, BTN_A);
  lgfx::Panel_sdl::addKeyCodeMapping(SDLK_b, BTN_B);
  SDL_AddEventWatch(keyWatch, nullptr);
  if (!headless) drawFrame();
  SDL_Thread *thread = SDL_CreateThread(game, "game", nullptr);
  // M5.begin() sets the board once the panel is set up and listed for SDL; only then may the loop below run, which
  // opens the window for the panel, and the frame has to be on it before that.
  while (M5.getBoard() == m5::board_t::board_unknown) SDL_Delay(1);
  if (!headless) panel()->setFrameImage(frameImage.data(), FRAME_W, FRAME_H, SCREEN_X, SCREEN_Y);
  while (!lgfx::Panel_sdl::loop())
    if (!headless) windowTick();
  quitAsked = true;
  SDL_WaitThread(thread, nullptr);
  return 0;
}
