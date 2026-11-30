#include "creature.h"

namespace chicken {
namespace {
constexpr uint16_t SHADOW = rgb(104, 153, 132), NIGHT_SHADOW = rgb(44, 65, 92);
constexpr uint16_t STRAW = rgb(217, 164, 91), LIGHT_STRAW = rgb(251, 213, 136);
constexpr uint16_t SHELL = rgb(255, 235, 200), SHELL_SHADE = rgb(222, 180, 144), SPECKLE = rgb(165, 109, 92);
constexpr uint16_t DOWN = rgb(255, 223, 99), DOWN_SHADE = rgb(231, 172, 61), DOWN_LIGHT = rgb(255, 239, 153);
constexpr uint16_t FEATHER = rgb(255, 251, 234), FEATHER_SHADE = rgb(216, 196, 206);
constexpr uint16_t COMB = rgb(232, 55, 65), COMB_LIGHT = rgb(255, 116, 109);
constexpr uint16_t BILL = rgb(252, 163, 50), BILL_SHADE = rgb(212, 112, 37);

void eye(M5Canvas &c, int x, int y, int r, Mood mood, bool blink = false) {
  if (blink) {
    c.drawFastHLine(x - r, y, 2 * r + 1, INK);
  } else if (mood == ASLEEP || mood == TIRED || mood == SICK) {
    c.drawLine(x - r, y - 1, x, y + 1, INK);
    c.drawLine(x, y + 1, x + r, y - 1, INK);
  } else {
    c.fillEllipse(x, y, r, r + 1, INK);
    c.fillCircle(x + 1, y - 2, 1, TFT_WHITE);
  }
}

void toes(M5Canvas &c, int x, int y) {
  c.fillRoundRect(x - 2, y - 9, 5, 9, 2, INK);
  c.fillRect(x - 1, y - 7, 3, 5, BILL_SHADE);
  c.fillEllipse(x + 1, y - 2, 7, 3, INK);
  c.fillEllipse(x + 1, y - 2, 5, 2, BILL);
  c.drawPixel(x + 3, y - 1, BILL_SHADE);
}
}  // namespace

void drawMeadow(M5Canvas &c, bool night) {
  const uint16_t sky = night ? rgb(47, 56, 97) : rgb(211, 238, 246);
  const uint16_t ground = night ? rgb(61, 84, 109) : rgb(153, 208, 170);
  c.fillScreen(sky);
  c.fillCircle(102, 54, 13, night ? rgb(253, 232, 174) : rgb(255, 220, 136));
  if (night) c.fillCircle(107, 49, 11, sky);
  c.fillEllipse(W / 2, 182, 96, 37, ground);
  c.fillRect(0, 182, W, H - 182, ground);
}

void drawEgg(M5Canvas &c, int shakes) {
  const int nest = W / 2, x = nest + (shakes % 2 ? 2 : 0);
  c.fillEllipse(nest, 174, 32, 5, SHADOW);
  c.fillEllipse(nest, 166, 32, 10, INK);
  c.fillEllipse(nest, 165, 30, 8, STRAW);
  c.fillEllipse(nest, 163, 26, 5, SPECKLE);

  // A narrow top and a rounder base, in two overlapping ovals.
  c.fillEllipse(x, 134, 18, 24, INK);
  c.fillEllipse(x, 147, 22, 22, INK);
  c.fillEllipse(x, 134, 16, 22, SHELL_SHADE);
  c.fillEllipse(x, 147, 20, 20, SHELL_SHADE);
  c.fillEllipse(x - 2, 133, 14, 20, SHELL);
  c.fillEllipse(x - 3, 145, 17, 19, SHELL);
  c.fillEllipse(x - 6, 125, 4, 6, FEATHER);
  constexpr int spots[][3] = {{6, -19, 1}, {8, -10, 2}, {-10, -5, 2}, {2, -1, 1},
                              {12, 2, 1}, {-5, 7, 3}, {9, 12, 2}, {-12, 13, 1}, {1, 19, 1}};
  for (const auto &spot : spots) c.fillCircle(x + spot[0], 142 + spot[1], spot[2], SPECKLE);
  if (shakes >= 5) {
    c.drawLine(x, 111, x - 4, 122, INK);
    c.drawLine(x - 4, 122, x + 3, 128, INK);
    c.drawLine(x + 3, 128, x - 1, 137, INK);
    if (shakes >= 9) c.drawLine(x + 3, 128, x + 11, 125, INK);
  }

  // The front of the nest tucks the shell into the straw.
  c.fillEllipse(nest, 170, 29, 6, INK);
  c.fillEllipse(nest, 170, 27, 4, STRAW);
  for (int i = 0; i < 5; i++) {
    int sx = nest - 24 + i * 10, sy = 169 + (i % 2);
    c.drawLine(sx, sy, sx + 8, sy + 2 - 4 * (i % 2), LIGHT_STRAW);
  }
}

void drawChick(M5Canvas &c, int x, int footY, Mood mood, const Pose &pose) {
  // A waddle rocks the puff from side to side and lifts the foot it leaves behind; a peck dips it to the ground.
  const int sway = roundf(pose.walk * 2), dip = roundf(pose.peck * 5);
  c.fillEllipse(x, footY, 22, 4, mood == ASLEEP ? NIGHT_SHADOW : SHADOW);
  toes(c, x - 10, footY - (pose.walk > 0.4f ? 3 : 0));
  toes(c, x + 9, footY - (pose.walk < -0.4f ? 3 : 0));
  x += sway;
  int y = footY - 26 + dip;

  // One round puff with a little tuft and wings that frame the belly.
  c.fillEllipse(x, y, 21, 21, INK);
  c.fillEllipse(x - 16, y + 5, 7, 9, INK);
  c.fillEllipse(x + 16, y + 5, 7, 9, INK);
  c.fillEllipse(x - 3, y - 19, 5, 7, INK);
  c.fillEllipse(x + 3, y - 19, 5, 5, INK);
  c.fillEllipse(x - 3, y - 19, 3, 5, DOWN);
  c.fillEllipse(x + 3, y - 19, 3, 3, DOWN);
  c.fillEllipse(x, y, 19, 19, DOWN);
  c.fillEllipse(x, y + 9, 12, 9, DOWN_LIGHT);
  c.fillEllipse(x - 17, y + 5, 4, 7, DOWN_SHADE);
  c.fillEllipse(x + 17, y + 5, 4, 7, DOWN_SHADE);
  c.fillEllipse(x - 8, y - 13, 4, 2, DOWN_LIGHT);

  eye(c, x - 8, y - 4, 3, mood, pose.blink);
  eye(c, x + 8, y - 4, 3, mood, pose.blink);
  c.fillEllipse(x - 12, y + 2, 3, 2, BLUSH);
  c.fillEllipse(x + 12, y + 2, 3, 2, BLUSH);
  c.fillTriangle(x - 5, y + 2, x + 5, y + 2, x, y + 9, INK);
  c.fillTriangle(x - 3, y + 3, x + 3, y + 3, x, y + 7, BILL);
}

void drawHen(M5Canvas &c, int x, int footY, Mood mood, const Pose &pose) {
  int y = footY;
  c.fillEllipse(x, y, 30, 4, mood == ASLEEP ? NIGHT_SHADOW : SHADOW);
  toes(c, x - 10, y - (pose.walk > 0.4f ? 3 : 0));
  toes(c, x + 10, y - (pose.walk < -0.4f ? 3 : 0));
  x += roundf(pose.walk * 2);

  // Two rounded tail feathers fan out behind the body.
  c.fillEllipse(x - 32, y - 43, 6, 9, INK);
  c.fillEllipse(x - 32, y - 43, 4, 7, FEATHER_SHADE);
  c.fillCircle(x - 40, y - 44, 5, INK);
  c.fillTriangle(x - 16, y - 36, x - 37, y - 48, x - 28, y - 20, INK);
  c.fillTriangle(x - 42, y - 41, x - 32, y - 26, x - 26, y - 22, INK);
  c.fillCircle(x - 40, y - 44, 3, FEATHER);
  c.fillTriangle(x - 16, y - 35, x - 39, y - 46, x - 28, y - 24, FEATHER);
  c.fillEllipse(x - 4, y - 26, 30, 21, INK);
  c.fillEllipse(x - 4, y - 26, 28, 19, FEATHER_SHADE);
  c.fillEllipse(x - 5, y - 30, 25, 15, FEATHER);
  c.fillEllipse(x - 12, y - 27, 15, 10, FEATHER_SHADE);
  c.fillEllipse(x - 12, y - 30, 13, 7, FEATHER);
  c.drawLine(x - 21, y - 29, x - 16, y - 26, FEATHER_SHADE);
  c.drawLine(x - 17, y - 31, x - 10, y - 28, FEATHER_SHADE);

  // Comb, head and wattle make the grown-up silhouette distinct from the chick. A peck tips the head down and forward.
  x += roundf(pose.peck * 6), y += roundf(pose.peck * 16);
  c.fillCircle(x + 7, y - 57, 7, INK);
  c.fillCircle(x + 16, y - 62, 7, INK);
  c.fillCircle(x + 24, y - 59, 6, INK);
  c.fillCircle(x + 7, y - 57, 5, COMB);
  c.fillCircle(x + 16, y - 62, 5, COMB);
  c.fillCircle(x + 24, y - 59, 4, COMB);
  c.fillCircle(x + 15, y - 64, 2, COMB_LIGHT);
  c.fillEllipse(x + 27, y - 36, 7, 10, INK);
  c.fillEllipse(x + 27, y - 36, 5, 8, COMB);
  c.fillEllipse(x + 15, y - 43, 18, 19, INK);
  c.fillEllipse(x + 15, y - 43, 16, 17, FEATHER);
  c.fillEllipse(x + 11, y - 33, 12, 12, FEATHER);

  c.fillTriangle(x + 29, y - 47, x + 42, y - 41, x + 29, y - 36, INK);
  c.fillTriangle(x + 30, y - 45, x + 38, y - 41, x + 30, y - 38, BILL);
  c.drawFastHLine(x + 30, y - 41, 7, BILL_SHADE);
  eye(c, x + 20, y - 48, 4, mood, pose.blink);
  c.fillEllipse(x + 19, y - 40, 4, 2, BLUSH);
}

}  // namespace chicken
