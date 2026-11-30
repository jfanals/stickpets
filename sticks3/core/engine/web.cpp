#include "web.h"

#include "../link.h"
#include "../net.h"
#include "../power.h"
#include "../stickpets/home_life.h"
#include "../stickpets/registry.h"
#include "engine.h"
#include "input.h"
#include "screens.h"
#include "ui.h"

String clockText() {
  time_t t = now();
  tm local;
  localtime_r(&t, &local);
  char s[24];
  strftime(s, sizeof s, "%Y-%m-%d %H:%M:%S %Z", &local);
  return String(s);
}

// The screen as a 24-bit BMP: a header, then the rows from the bottom up.
static const int ROW = (W * 3 + 3) & ~3;
const size_t SCREEN_BMP = 54 + ROW * H;

static void bmpHeader(uint8_t *header) {
  memset(header, 0, 54);
  header[0] = 'B', header[1] = 'M';
  auto put32 = [&](int at, uint32_t v) { memcpy(header + at, &v, 4); };
  put32(2, SCREEN_BMP), put32(10, 54), put32(14, 40), put32(18, W), put32(22, H);
  header[26] = 1, header[28] = 24;
}

static void bmpRow(int y, uint8_t *line) {
  for (int x = 0; x < W; x++) {
    uint16_t p = c.readPixel(x, y);
    line[x * 3] = (p & 0x1F) << 3, line[x * 3 + 1] = (p >> 5 & 0x3F) << 2, line[x * 3 + 2] = (p >> 11) << 3;
  }
  memset(line + W * 3, 0, ROW - W * 3);  // each row is padded to 4 bytes: zeros, not what the memory held
}

void screenBmp(uint8_t *out) {
  bmpHeader(out);
  for (int y = H - 1; y >= 0; y--) bmpRow(y, out + 54 + (H - 1 - y) * ROW);
}

static void (*appState)(char *, size_t);

void stateText(char *text, size_t size) {
  size_t used = snprintf(text, size, "scene %d menu %d choice %d ", scene->id, menuOpen, choice);
  appState(text + used, size - used);
  used = strlen(text);
  stickpets::formatHomeLife(text + used, size - used);  // a line of its own; nothing for a pet without HomeLife
  used = strlen(text);
  stickpets::registry.formatState(text + used, size - used);
  // Which version runs, whether it is still on trial (see net.h), and whether Wi-Fi is in its storage: the Studio
  // reads this line to update the stick. A rejected image is followed by why (net.h), e.g. `aborted power-on`.
  used = strlen(text);
  snprintf(text + used, size - used, "firmware %s trusted %d wifi %s image %s rejected %s%s%s\n", net::firmware(),
           net::trusted, net::wifiSaved ? "saved" : "none", net::image.c_str(), net::rejected.c_str(),
           net::why.length() ? " " : "", net::why.c_str());
}

void beginWeb(UpdatingScene &updating, void (*formatState)(char *, size_t),
              const char *extraKey, bool (*extraPress)(const String &)) {
  appState = formatState;
  ArduinoOTA.onStart([&updating] {
    save();
    go(updating);
  });
  ArduinoOTA.onProgress([&updating](unsigned done, unsigned total) { updating.showProgress(done, total); });
  // The screen as a picture, and button presses, over Wi-Fi.
  net::web.on("/screen.bmp", [] {
    uint8_t header[54];
    bmpHeader(header);
    net::web.setContentLength(SCREEN_BMP);
    net::web.send(200, "image/bmp", "");
    net::web.sendContent((const char *)header, 54);
    static uint8_t line[ROW];
    for (int y = H - 1; y >= 0; y--) {
      bmpRow(y, line);
      net::web.sendContent((const char *)line, ROW);
    }
  });
  // The IMU as M5Unified and the BMI270 itself see it.
  net::web.on("/imu", [] {
    char text[200];
    float ax = 0, ay = 0, az = 0;
    readAccel(ax, ay, az);
    uint8_t r[6] = {};
    const uint8_t regs[] = {0x00, 0x21, 0x40, 0x7C, 0x7D, 0x02};
    for (int i = 0; i < 6; i++) r[i] = M5.In_I2C.readRegister8(power::IMU, regs[i], 400000);
    snprintf(text, sizeof text, "type %d enabled %d accel %.2f %.2f %.2f | id %02x status %02x accconf %02x pwrconf %02x pwrctrl %02x err %02x\n",
             (int)M5.Imu.getType(), M5.Imu.isEnabled(), ax, ay, az, r[0], r[1], r[2], r[3], r[4], r[5]);
    net::web.send(200, "text/plain", text);
  });
  net::web.on("/state", [] {
    char text[STATE_TEXT];
    stateText(text, sizeof text);
    net::web.send(200, "text/plain", text);
  });
  // Nap now, even on USB power: for testing the wake-ups.
  net::web.on("/nap", [] {
    if (!net::trusted) return net::web.send(503, "text/plain", "a new version is on trial: no naps for a minute\n");
    net::web.send(200, "text/plain", "napping\n");
    if (net::web.hasArg("timer")) esp_sleep_enable_timer_wakeup(net::web.arg("timer").toInt() * 1000000ULL);
    delay(100);
    napNow();
  });
  net::web.on("/press", [extraKey, extraPress] {
    String key = net::web.arg("key");
    if (extraPress && extraPress(key)) return net::web.send(200, "text/plain", "ok\n");
    injected = key == "a" ? 'a' : key == "b" ? 'b' : key == "holdA" ? 'A' : key == "holdB" ? 'B' : key == "shake" ? 's' : 0;
    if (injected) net::web.send(200, "text/plain", "ok\n");
    else {
      String help = "keys: a b holdA holdB shake";
      if (extraKey) help += String(" ") + extraKey;
      net::web.send(200, "text/plain", help + "\n");
    }
  });
  net::begin();
  studio::begin(updating);
}
