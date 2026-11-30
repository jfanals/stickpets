#include "creature.h"

namespace dinosaur {
namespace {
constexpr uint16_t PETROL = rgb(35, 72, 72), SHALE = rgb(56, 66, 96);
constexpr uint16_t SAND = rgb(236, 196, 132), CLAY = rgb(179, 117, 84);

struct Scales { uint16_t skin, shade, belly, crest; };
constexpr Scales SCALES[] = {
  {rgb(110, 202, 151), rgb(47, 132, 117), rgb(233, 240, 163), SALMON},
  {rgb(162, 211, 108), rgb(75, 142, 90), rgb(238, 241, 163), rgb(111, 171, 85)},
  {rgb(111, 196, 195), rgb(49, 131, 149), rgb(186, 235, 218), WHEAT},
  {rgb(255, 173, 125), rgb(181, 93, 104), PARCHMENT, rgb(233, 116, 146)},
};
}  // namespace

void label(M5Canvas &c, const char *text, int x, int y, uint16_t color, bool bold) {
  c.setFont(bold ? font::title() : font::body());
  c.setTextDatum(middle_center);
  c.setTextColor(color);
  c.drawString(tr(text), x, y);
}

void fern(M5Canvas &c, int x, int y, int u, uint16_t color) {
  c.drawLine(x - u, y + 3 * u, x + u, y - 3 * u, color);
  c.fillEllipse(x + u, y - 3 * u, u, 2 * u, color);
  for (int i = 0; i < 3; ++i) {
    int py = y + (i * 2 - 2) * u;
    c.fillTriangle(x, py + u, x - 3 * u, py - u, x - u, py + u, color);
    c.fillTriangle(x, py + u, x + 4 * u, py - 2 * u, x + 2 * u, py + u, color);
  }
}

void track(M5Canvas &c, int x, int y, int u, uint16_t color) {
  c.fillEllipse(x, y + u, 2 * u, 2 * u, color);
  for (int i = -1; i <= 1; i++) c.fillEllipse(x + i * 2 * u, y - (i == 0 ? 3 : 2) * u, u, u, color);
}

void crescent(M5Canvas &c, int x, int y, int r, uint16_t color, uint16_t background) {
  c.fillCircle(x, y, r, color);
  c.fillCircle(x + r / 2, y - r / 2, r, background);
}

void hollow(M5Canvas &c, bool evening) {
  uint16_t sky = evening ? rgb(69, 75, 113) : rgb(218, 242, 220);
  uint16_t ridge = evening ? rgb(95, 98, 142) : rgb(180, 217, 190);
  uint16_t hill = evening ? rgb(65, 90, 111) : rgb(129, 185, 155);
  uint16_t turf = evening ? rgb(48, 77, 87) : rgb(89, 145, 121);
  c.fillScreen(sky);
  if (evening) crescent(c, 23, 90, 12, PARCHMENT, sky);
  else c.fillCircle(23, 92, 14, rgb(255, 222, 146));
  // A distant volcano and the two ridges behind the fern clearing.
  c.fillTriangle(60, 122, 97, 72, 134, 122, ridge);
  c.fillTriangle(82, 91, 96, 74, 107, 88, evening ? PERIWINKLE : rgb(199, 227, 202));
  c.fillEllipse(20, 126, 69, 30, ridge);
  c.fillEllipse(117, 152, 65, 36, hill);
  c.fillEllipse(21, 159, 63, 39, hill);
  c.fillEllipse(66, 187, 98, 41, turf);
  c.fillRect(0, 186, W, H - 186, turf);
  c.fillEllipse(66, 170, 49, 13, evening ? SHALE : SAND);
  c.fillEllipse(65, 167, 43, 10, evening ? rgb(83, 98, 126) : PARCHMENT);
  fern(c, 10, 152, 4, PETROL);
  fern(c, 126, 158, 4, PETROL);
  fern(c, 19, 172, 2, LICHEN);
  fern(c, 116, 176, 2, LICHEN);
  c.fillEllipse(11, 186, 6, 3, PETROL);
  c.fillEllipse(107, 184, 4, 2, PETROL);
  c.drawFastHLine(27, 183, 10, LICHEN);
  c.drawFastHLine(80, 186, 8, LICHEN);
}

void egg(M5Canvas &c, int x, int y, float s, int cracks, bool golden) {
  auto d = [s](int n) { return (int)roundf(n * s); };
  uint16_t base = golden ? WHEAT : PARCHMENT;
  uint16_t dot = golden ? CLAY : rgb(166, 112, 162);
  c.fillEllipse(x, y, max(1, d(23)), max(1, d(29)), BASALT);
  c.fillEllipse(x, y, max(1, d(21)), max(1, d(27)), base);
  c.fillEllipse(x - d(4), y - d(6), max(1, d(14)), max(1, d(17)), golden ? PARCHMENT : rgb(255, 251, 229));
  c.fillEllipse(x + d(10), y - d(7), max(1, d(4)), max(1, d(5)), dot);
  c.fillEllipse(x - d(9), y + d(9), max(1, d(5)), max(1, d(4)), dot);
  if (s < 0.5f) return;  // the two contrasting spots read better on the falling eggs
  c.fillEllipse(x + d(9), y + d(16), d(3), d(2), SALMON);
  c.fillEllipse(x - d(7), y - d(13), d(2), d(3), SALMON);
  if (cracks >= 4) {
    c.drawLine(x + d(3), y - d(27), x - d(2), y - d(17), BASALT);
    c.drawLine(x - d(2), y - d(17), x + d(4), y - d(13), BASALT);
    c.drawLine(x + d(4), y - d(13), x, y - d(5), BASALT);
  }
  if (cracks >= 8) {
    c.drawLine(x, y - d(5), x - d(9), y - d(3), BASALT);
    c.drawLine(x - d(9), y - d(3), x - d(17), y - d(9), BASALT);
    c.drawLine(x, y - d(5), x + d(5), y, BASALT);
  }
}

void hatchNest(M5Canvas &c, int shakes) {
  c.fillEllipse(67, 159, 41, 13, CLAY);
  c.fillEllipse(67, 156, 36, 10, BASALT);
  egg(c, 67 + (shakes % 2 ? 2 : -1), 130, 1.16f, shakes);
  c.fillEllipse(67, 163, 37, 8, CLAY);
  for (int i = 0; i < 7; ++i) {
    int x = 37 + 9 * i, y = 158 + i * 3 % 7;
    c.drawLine(x, y, x + 10, y + 3, SAND);
  }
  fern(c, 34, 155, 2, LICHEN);
  fern(c, 97, 160, 2, LICHEN);
}

float dinoSize(const Pet &p) { return p.stage == ADULT ? 1.02f : p.stage == JUVENILE ? 0.91f : 0.78f; }

void drawDino(M5Canvas &c, int x, int foot, float s, Form form, Mood mood, bool blink, float walk) {
  const auto &p = SCALES[form];
  const uint16_t skin = mood == SICK ? rgb(188, 191, 133) : p.skin;
  const bool sleepy = mood == SLEEPY;
  int head = form == LONG_NECK ? -76 : -48;
  auto X = [=](int u) { return x + (int)roundf(u * s); };
  auto Y = [=](int v) { return foot + (int)roundf(v * s); };
  auto d = [=](int n) { return max(1, (int)roundf(n * s)); };
  auto oval = [&](int u, int v, int a, int b, uint16_t ink) { c.fillEllipse(X(u), Y(v), d(a), d(b), ink); };
  auto tri = [&](int u, int v, int a, int b, int f, int g, uint16_t ink) {
    c.fillTriangle(X(u), Y(v), X(a), Y(b), X(f), Y(g), ink);
  };
  auto line = [&](int u, int v, int a, int b, uint16_t ink) { c.drawLine(X(u), Y(v), X(a), Y(b), ink); };
  auto footPad = [&](int u, int v, uint16_t ink) { oval(u, v, 11, 6, BASALT); oval(u + 1, v - 1, 9, 4, ink); };

  int stride = roundf(walk * 4);
  oval(0, 0, 34, 4, PETROL);
  footPad(14 - stride, stride < 0 ? -11 : -8, p.shade);
  // The raised tail and legs make the silhouette read as a little walking dinosaur.
  tri(-49, -33, -19, -29, -13, -11, BASALT);
  tri(-44, -30, -16, -26, -16, -15, p.shade);
  if (form == SPIKY) {
    tri(-39, -28, -32, -46, -22, -29, p.crest);
    tri(-25, -29, -20, -57, -5, -36, p.crest);
    tri(-10, -34, -5, -58, 8, -34, p.crest);
  } else if (form == FEATHERED) {
    tri(-42, -27, -54, -48, -28, -32, p.crest);
    tri(-39, -24, -53, -26, -29, -37, p.belly);
  }
  if (form == LONG_NECK) {
    c.fillRoundRect(X(3), Y(-76), d(23), d(64), d(11), BASALT);
    c.fillRoundRect(X(5), Y(-73), d(19), d(57), d(9), skin);
    c.fillRoundRect(X(16), Y(-65), d(7), d(43), d(3), p.belly);
  }
  oval(-5, -23, 27, 21, BASALT);
  oval(-5, -23, 25, 19, skin);
  oval(-5, -17, 19, 11, p.belly);
  oval(-14, -11, 13, 10, p.shade);
  oval(-14, -12, 11, 8, skin);
  int step = stride > 0 ? 3 : 0;
  footPad(-10 + stride, -5 - step, skin);
  line(-6 + stride, -6 - step, -5 + stride, -3 - step, BASALT);
  oval(-13, -30, 3, 2, p.shade);
  oval(-21, -26, 2, 2, p.shade);
  if (form == FEATHERED) {
    tri(-4, -30, 17, -37, -5, -21, p.crest);
    tri(-7, -25, 12, -26, -7, -18, p.crest);
  } else {
    oval(12, -25, 8, 4, p.shade);
    oval(12, -26, 7, 3, skin);
  }

  if (form == FEATHERED) {
    tri(-7, head - 13, -23, head - 32, 14, head - 16, p.crest);
    tri(-4, head - 13, -9, head - 35, 15, head - 15, SALMON);
    tri(4, head - 13, 8, head - 29, 24, head - 10, p.crest);
  } else if (form != LONG_NECK) {
    oval(-5, head - 10, 6, 8, p.crest);
    oval(3, head - 17, 7, 7, p.crest);
    oval(12, head - 19, 6, 6, p.crest);
  }
  // Rounded head, pale muzzle and the big, expressive eye.
  const int headR = form == LONG_NECK ? 19 : 23;
  oval(16, head, headR, 19, BASALT);
  oval(16, head - 1, headR - 2, 17, skin);
  oval(30, head + 5, 16, 12, BASALT);
  oval(30, head + 5, 14, 10, p.belly);
  oval(37, head + 1, 2, 1, BASALT);
  oval(25, head + 3, 4, 2, SALMON);
  if (blink && !sleepy && mood != SICK) {
    line(7, head - 6, 18, head - 6, BASALT);
  } else if (sleepy || mood == SICK) {
    line(8, head - 6, 12, head - 3, BASALT);
    line(12, head - 3, 17, head - 6, BASALT);
  } else {
    oval(13, head - 6, 7, 8, PARCHMENT);
    oval(14, head - 5, 5, 6, BASALT);
    oval(15, head - 8, 2, 2, TFT_WHITE);
    if (mood == RESTLESS) line(7, head - 16, 17, head - 13, BASALT);
  }
  if (mood == ROARING || mood == HUNGRY) {
    oval(31, head + 9, mood == ROARING ? 8 : 4, mood == ROARING ? 6 : 3, BASALT);
    if (mood == ROARING) oval(32, head + 12, 4, 2, SALMON);
  } else if (mood == SICK || mood == RESTLESS) {
    line(26, head + 10, 31, head + 8, BASALT);
    line(31, head + 8, 37, head + 9, BASALT);
  } else {
    line(25, head + 8, 30, head + 11, BASALT);
    line(30, head + 11, 35, head + 11, BASALT);
    line(35, head + 11, 39, head + 8, BASALT);
  }
}
}  // namespace dinosaur
