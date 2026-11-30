#pragma once

#include "engine/ui.h"
#include "pet.h"

namespace popstar {

inline constexpr uint16_t NIGHT = rgb(30, 24, 58), FLOOR = rgb(49, 34, 78);
inline constexpr uint16_t LILAC = rgb(211, 178, 255), MINT = rgb(110, 232, 212);
inline constexpr uint16_t CREAM = rgb(255, 239, 206), PEACH = rgb(255, 176, 139);
inline constexpr uint16_t CORAL = rgb(230, 107, 140), BERRY = rgb(136, 45, 102);
inline constexpr uint16_t PLUM = rgb(53, 24, 58), GOLD = rgb(255, 210, 97);

inline void glint(M5Canvas &c, int x, int y, int r, uint16_t ink) {
  c.drawFastHLine(x - r, y, 2 * r + 1, ink);
  c.drawFastVLine(x, y - r, 2 * r + 1, ink);
  c.fillCircle(x, y, 1, ink);
}

inline void drawStage(M5Canvas &c, bool quiet = false) {
  const uint16_t curtain = quiet ? rgb(61, 38, 75) : BERRY;
  const uint16_t fold = quiet ? rgb(82, 48, 94) : rgb(177, 65, 121);
  const uint16_t light = quiet ? rgb(47, 35, 76) : rgb(77, 53, 105);
  c.fillScreen(NIGHT);
  c.fillTriangle(52, 14, 83, 14, W - 6, 174, light);
  c.fillTriangle(52, 14, W - 6, 174, 6, 174, light);
  c.fillRect(0, 156, W, H - 156, FLOOR);
  c.fillEllipse(W / 2, 168, 60, 15, light);
  c.fillEllipse(W / 2, 168, 53, 12, quiet ? light : rgb(93, 62, 123));
  for (int side : {0, W - 1}) {
    const int s = side ? -1 : 1;
    c.fillTriangle(side, 0, side + s * 33, 0, side, 140, curtain);
    c.fillTriangle(side, 0, side + s * 21, 0, side, 88, fold);
    c.fillTriangle(side, 0, side + s * 10, 0, side, 122, curtain);
    c.fillTriangle(side, 113, side + s * 13, 159, side, 159, curtain);
    c.drawLine(side, 117, side + s * 6, 111, quiet ? LILAC : GOLD);
  }
  glint(c, 22, 80, 3, quiet ? LILAC : GOLD);
  glint(c, 109, 96, 4, LILAC);
  c.drawPixel(29, 116, MINT);
  c.drawPixel(110, 67, CREAM);
}

inline void drawEgg(M5Canvas &c, int shakes) {
  const int x = W / 2 + (shakes % 2 ? 2 : 0), y = 125;
  c.fillEllipse(W / 2, 165, 38, 6, PLUM);
  c.fillEllipse(x, y, 31, 39, PLUM);
  c.fillEllipse(x, y, 28, 36, LILAC);
  c.fillEllipse(x - 2, y - 3, 24, 31, CORAL);
  c.fillCircle(x, y + 5, 21, NIGHT);
  c.drawCircle(x, y + 5, 17, BERRY);
  c.drawArc(x, y + 5, 13, 13, 175, 310, LILAC);
  c.fillCircle(x, y + 5, 9, GOLD);
  c.fillCircle(x, y + 5, 2, PLUM);
  c.drawArc(x, y - 5, 25, 24, 207, 262, CREAM);
  drawStar(c, x + 15, y - 18, 6, CREAM);
  if (shakes >= 4) {
    c.drawLine(x + 1, y - 36, x - 4, y - 26, PLUM);
    c.drawLine(x - 4, y - 26, x + 2, y - 22, PLUM);
    if (shakes >= 8) c.drawLine(x + 2, y - 22, x - 3, y - 14, PLUM);
  }
}

// Draw the same little songbird on its home stage and as the mascot in both games.
// px/py scale the artwork around the feet, so the smaller bird fits below the game UI.
inline void drawBird(M5Canvas &c, int x, int foot, int scale, Mood mood, Form form,
                     uint8_t outfit, bool singing = false, bool blink = false, float walk = 0) {
  const auto s = [scale](int n) { return n * scale / 100; };
  const auto px = [x, s](int dx) { return x + s(dx); };
  const auto py = [foot, s](int dy) { return foot + s(dy); };
  const auto ellipse = [&](int dx, int dy, int rx, int ry, uint16_t ink) {
    c.fillEllipse(px(dx), py(dy), s(rx), s(ry), ink);
  };
  const auto circle = [&](int dx, int dy, int r, uint16_t ink) {
    c.fillCircle(px(dx), py(dy), max(1, s(r)), ink);
  };
  const auto triangle = [&](int ax, int ay, int bx, int by, int cx, int cy, uint16_t ink) {
    c.fillTriangle(px(ax), py(ay), px(bx), py(by), px(cx), py(cy), ink);
  };
  const auto line = [&](int ax, int ay, int bx, int by, uint16_t ink) {
    c.drawLine(px(ax), py(ay), px(bx), py(by), ink);
  };

  ellipse(0, 0, 36, 5, PLUM);
  ellipse(-11, walk > 0.3f ? -7 : -3, 9, 4, GOLD);
  ellipse(12, walk < -0.3f ? -7 : -3, 9, 4, GOLD);
  triangle(-44, -29, -17, -27, -10, -7, PLUM);
  triangle(-39, -26, -10, -25, -13, -9, BERRY);
  triangle(-41, -37, -14, -28, -13, -10, PLUM);
  triangle(-37, -34, -14, -26, -15, -13, CORAL);
  ellipse(1, -21, 30, 19, PLUM);
  ellipse(3, -48, 28, 24, PLUM);
  ellipse(1, -22, 27, 17, CORAL);
  ellipse(8, -20, 18, 14, PEACH);
  uint16_t face = mood == SICK ? rgb(218, 174, 178) : PEACH;
  ellipse(3, -48, 26, 22, face);
  ellipse(5, -38, 19, 13, mood == SICK ? LILAC : CREAM);
  ellipse(-17, -22, 10, 13, BERRY);
  ellipse(-18, -24, 8, 10, CORAL);
  ellipse(-20, -26, 3, 5, PEACH);

  // Each grown-up is a different kind of musician, not a bigger version of the chick.
  if (form == SUPERSTAR) {
    triangle(-22, -63, -22, -78, 1, -64, BERRY);
    triangle(1, -64, 27, -78, 27, -62, BERRY);
    ellipse(2, -63, 26, 4, GOLD);
    drawStar(c, px(3), py(-75), s(14), GOLD);
    circle(3, -75, 3, CREAM);
  } else if (form == INDIE) {
    ellipse(0, -65, 27, 8, PLUM);
    ellipse(-2, -68, 24, 8, LILAC);
    ellipse(-8, -68, 13, 4, BERRY);
    line(-5, -76, -8, -80, LILAC);
  } else if (form == BUSKER) {
    circle(8, -80, 4, GOLD);
    ellipse(4, -68, 25, 13, PLUM);
    ellipse(4, -69, 22, 11, MINT);
    ellipse(-1, -65, 25, 4, MINT);
    line(6, -68, 21, -68, rgb(51, 161, 157));
    circle(18, -69, 3, GOLD);
  } else {
    triangle(-11, -68, -15, -79, 10, -69, PLUM);
    triangle(-9, -68, -11, -77, 12, -68, CORAL);
    triangle(-3, -70, 10, -79, 10, -69, PEACH);
  }

  for (int side : {-1, 1}) {
    const int eye = 3 + side * 12;
    ellipse(3 + side * 18, -39, 4, 2, CORAL);
    if (blink || mood == ASLEEP || mood == HOARSE) {
      line(eye - 4, -49, eye, -46, PLUM);
      line(eye, -46, eye + 4, -49, PLUM);
    } else {
      ellipse(eye, -50, 4, mood == LONELY ? 6 : 5, PLUM);
      circle(eye - 1, -52, 1, TFT_WHITE);
      if (mood != HAPPY) line(eye - 3 * side, -58, eye + 4 * side, -55, BERRY);
    }
  }
  if (singing || mood == HUNGRY) {
    ellipse(3, -38, 7, 8, GOLD);
    ellipse(3, -37, 4, 5, PLUM);
    ellipse(3, -35, 2, 2, CORAL);
  } else {
    triangle(-5, -41, 11, -41, 3, -32, PLUM);
    triangle(-4, -41, 10, -41, 3, -34, GOLD);
    line(-2, -41, 7, -41, CREAM);
  }

  if (outfit == RIBBON) {
    ellipse(8, -26, 16, 3, BERRY);
    triangle(16, -27, 26, -22, 22, -13, BERRY);
    circle(15, -25, 3, LILAC);
  } else if (outfit == BOW_TIE) {
    triangle(-7, -28, -7, -16, 5, -22, PLUM);
    triangle(17, -28, 17, -16, 5, -22, PLUM);
    circle(5, -22, 3, MINT);
  } else {
    circle(16, -22, 8, BERRY);
    drawStar(c, px(16), py(-22), s(6), GOLD);
  }
}

}  // namespace popstar
