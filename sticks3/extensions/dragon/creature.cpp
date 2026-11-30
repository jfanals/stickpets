#include "creature.h"

namespace dragon {

void label(M5Canvas &c, const char *text, int x, int y, uint16_t ink, bool bold) {
  c.setFont(bold ? font::title() : font::body());
  c.setTextDatum(middle_center);
  c.setTextColor(ink);
  c.drawString(tr(text), x, y);
}

void gem(M5Canvas &c, int x, int y, int s, uint16_t ink) {
  c.fillTriangle(x - s, y, x, y - s, x + s, y, ink);
  c.fillTriangle(x - s, y, x, y + s + 1, x + s, y, ink);
  c.drawLine(x - s + 1, y, x, y - s + 1, CREAM);
}

void pepper(M5Canvas &c, int x, int y, uint16_t ink) {
  c.fillEllipse(x - 1, y - 1, 4, 3, ink);
  c.fillTriangle(x - 4, y + 1, x + 3, y - 1, x + 5, y + 5, ink);
  c.drawLine(x - 2, y - 4, x - 3, y - 6, LEAF);
}

void flame(M5Canvas &c, int x, int y, int s, uint16_t ink) {
  c.fillEllipse(x, y, s * 2 / 3, max(1, s / 2), ink);
  c.fillTriangle(x - s * 2 / 3, y, x - s / 3, y - s, x + s * 2 / 3, y, ink);
  c.fillCircle(x, y + 1, max(1, s / 4), CREAM);
}

void cave(M5Canvas &c) {
  c.fillScreen(NIGHT);
  c.fillEllipse(67, 130, 58, 84, ROCK);
  c.fillEllipse(67, 134, 48, 56, rgb(44, 47, 83));
  c.fillTriangle(0, 0, 25, 0, 11, 72, ROCK);
  c.fillTriangle(102, 0, 134, 0, 126, 92, ROCK);
  c.fillTriangle(11, 114, 0, 142, 0, 183, SLATE);
  c.fillTriangle(126, 127, 134, 154, 134, 189, SLATE);
  c.fillEllipse(67, 188, 95, 23, ROCK);
  c.fillEllipse(67, 171, 47, 11, rgb(88, 56, 75));
  c.fillEllipse(67, 174, 42, 9, rgb(118, 67, 73));
  c.fillEllipse(67, 173, 34, 7, rgb(151, 83, 73));
  for (int i = 0; i < 6; ++i) {
    int x = 35 + 12 * i, y = 173 + (i * 7 % 5);
    c.fillEllipse(x, y, 4, 2, rgb(216, 139, 73));
    c.drawFastHLine(x - 2, y, 5, GOLDEN);
  }
  gem(c, 15, 163, 5, rgb(113, 216, 199));
  gem(c, 21, 168, 3, rgb(87, 152, 178));
  gem(c, 116, 163, 6, rgb(190, 150, 241));
  gem(c, 123, 171, 3, rgb(151, 104, 197));
  c.fillCircle(27, 111, 1, EMBER);
  c.fillCircle(104, 94, 1, EMBER);
  c.fillCircle(112, 117, 1, EMBER);
}

void egg(M5Canvas &c, int shakes) {
  int x = W / 2 + (shakes % 2 ? 2 : 0);
  uint16_t edge = rgb(97, 51, 75), base = rgb(228, 118, 106), light = rgb(255, 180, 126);
  c.fillEllipse(x, 169, 29, 6, NIGHT);
  c.fillEllipse(x, 135, 26, 34, edge);
  c.fillEllipse(x, 134, 24, 33, base);
  c.fillEllipse(x - 3, 127, 20, 25, light);
  c.fillEllipse(x - 8, 116, 5, 9, CREAM);
  gem(c, x + 9, 123, 5, rgb(148, 81, 131));
  gem(c, x - 10, 146, 6, rgb(148, 81, 131));
  gem(c, x + 12, 149, 4, rgb(148, 81, 131));
  if (shakes >= 4) {
    c.drawLine(x + 4, 101, x + 1, 115, edge);
    c.drawLine(x + 1, 115, x + 5, 120, edge);
    c.drawLine(x + 5, 120, x - 2, 129, edge);
  }
  if (shakes >= 8) {
    c.drawLine(x - 2, 129, x + 4, 137, edge);
    c.drawLine(x - 2, 129, x - 13, 131, edge);
    c.drawLine(x - 13, 131, x - 23, 125, edge);
  }
}

namespace {
struct Scales { uint16_t skin, shade, wings, web, horn; };
constexpr Scales COLORS[] = {
  {rgb(255, 150, 110), rgb(190, 82, 107), rgb(70, 151, 153), rgb(123, 211, 186), CREAM},
  {rgb(255, 209, 92), rgb(209, 127, 66), rgb(185, 81, 96), rgb(246, 135, 104), CREAM},
  {rgb(163, 178, 254), rgb(107, 114, 187), rgb(81, 98, 175), rgb(129, 208, 242), rgb(206, 246, 255)},
  {rgb(165, 225, 132), rgb(78, 153, 111), rgb(53, 125, 112), rgb(110, 184, 136), rgb(255, 211, 129)},
};
}  // namespace

float size(const Pet &p) { return p.stage == ADULT ? 1.04f : p.stage == FLEDGLING ? 0.94f : 0.84f; }

void creature(M5Canvas &c, int x, int foot, float s, Form form, Mood mood, bool blink, int flap) {
  const auto &p = COLORS[form];
  const uint16_t face = rgb(54, 33, 60);
  auto X = [&](int u) { return x + (int)roundf(u * s); };
  auto Y = [&](int v) { return foot + (int)roundf(v * s); };
  auto d = [&](int n) { return max(1, (int)roundf(n * s)); };
  auto oval = [&](int u, int v, int rx, int ry, uint16_t ink) { c.fillEllipse(X(u), Y(v), d(rx), d(ry), ink); };
  auto tri = [&](int a, int b, int e, int f, int g, int h, uint16_t ink) {
    c.fillTriangle(X(a), Y(b), X(e), Y(f), X(g), Y(h), ink);
  };
  auto line = [&](int a, int b, int e, int f, uint16_t ink) { c.drawLine(X(a), Y(b), X(e), Y(f), ink); };

  // Two wings, the left one tucked partly behind the head.
  oval(3, 0, 33, 4, NIGHT);
  tri(-15, -39, -48, -59 - flap, -40, -26 - flap, p.wings);
  tri(-19, -36, -40, -26 - flap, -32, -17, p.wings);
  tri(-23, -36, -44, -51 - flap, -38, -30 - flap, p.web);
  tri(10, -34, 44, -58 - flap, 41, -22 - flap, p.wings);
  tri(13, -35, 41, -22 - flap, 22, -17, p.wings);
  tri(21, -32, 41, -51 - flap, 38, -29 - flap, p.web);
  tri(21, -31, 38, -26 - flap, 25, -22, p.web);
  line(24, -34, 43, -55 - flap, p.horn);

  // Belly, curling tail and feet.
  oval(28, -10, 18, 6, p.shade);
  oval(38, -13, 11, 5, p.skin);
  tri(38, -18, 51, -28, 48, -11, p.shade);
  tri(45, -20, 54, -29, 52, -16, p.horn);
  oval(4, -21, 25, 19, p.shade);
  oval(1, -24, 23, 17, p.skin);
  oval(-3, -16, 15, 11, p.horn);
  line(-13, -15, 7, -15, p.shade);
  line(-10, -10, 6, -10, p.shade);
  oval(-16, -4, 10, 5, p.skin);
  oval(13, -4, 11, 5, p.skin);
  oval(-18, -3, 2, 2, p.horn);
  oval(10, -3, 2, 2, p.horn);

  // Broad snout, baby horns, and markings that distinguish the adults even without colour.
  tri(-29, -52, -32, -75, -13, -60, p.horn);
  tri(2, -60, 11, -75, 14, -52, p.horn);
  if (form == GOLD_FORM) tri(-16, -59, -9, -76, -3, -59, p.horn);
  if (form == STORM) {
    tri(11, -59, 22, -71, 19, -52, p.web);
    tri(12, -53, 23, -58, 18, -45, p.horn);
  }
  if (form == MOSS) {
    oval(-15, -63, 7, 4, p.wings);
    oval(-5, -65, 4, 6, p.web);
    oval(2, -62, 5, 3, p.wings);
  }
  oval(-9, -45, 27, 20, p.shade);
  oval(-10, -47, 25, 18, p.skin);
  oval(-15, -36, 21, 12, p.horn);
  if (form == GOLD_FORM) gem(c, X(-10), Y(-56), d(4), p.shade);
  if (form == STORM) {
    tri(-6, -62, -16, -53, -6, -54, p.horn);
    tri(-9, -55, -5, -55, -14, -48, p.horn);
  }
  if (form == MOSS) {
    oval(-17, -54, 2, 2, p.wings);
    oval(-10, -57, 2, 2, p.wings);
    oval(-4, -54, 2, 2, p.wings);
  }

  for (int u : {-23, 3}) {
    if (blink && mood != DOZING && mood != SICK) {
      line(u - 4, -46, u + 4, -46, face);
    } else if (mood == DOZING || mood == SICK) {
      line(u - 4, -45, u, -42, face);
      line(u, -42, u + 4, -45, face);
    } else {
      oval(u, -46, 5, mood == LONELY ? 4 : 6, face);
      oval(u - 1, -48, 2, 2, TFT_WHITE);
      if (mood == COLD) line(u - 5, -54, u + 3, -52, face);
    }
  }
  oval(-29, -36, 4, 2, p.skin);
  oval(1, -36, 4, 2, p.skin);
  oval(-22, -36, 1, 1, face);
  oval(-10, -36, 1, 1, face);
  if (mood == HUNGRY || mood == DOZING) oval(-16, -29, 3, 2, face);
  else if (mood == CHEERY) {
    line(-21, -30, -18, -28, face);
    line(-18, -28, -13, -28, face);
    line(-13, -28, -10, -31, face);
  } else {
    line(-21, -28, -17, -30, face);
    line(-17, -30, -12, -28, face);
  }
}

}  // namespace dragon
