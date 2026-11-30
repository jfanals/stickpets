#pragma once

#include "engine/ui.h"
#include "pet.h"

inline constexpr uint16_t SPACE = rgb(18, 20, 48), DEEP = rgb(10, 13, 32);
inline constexpr uint16_t MINT = rgb(125, 245, 204), PEACH = rgb(255, 180, 133), LILAC = rgb(202, 176, 255);
inline constexpr uint16_t MILK = rgb(249, 244, 255), DUST = rgb(145, 149, 205), DASH = rgb(61, 67, 113);
inline constexpr uint16_t COSMIC_ROSE = rgb(248, 118, 178), GLASS = rgb(68, 92, 146), METAL = rgb(104, 107, 182);

struct Planet { const char *name, *message; uint16_t color, shade; };
inline constexpr Planet PLANETS[] = {
  {T("Waffle Moon"), T("Smells like breakfast!"), PEACH, rgb(211, 116, 94)},
  {T("Bubble Bay"), T("The puddles float!"), MINT, rgb(75, 162, 164)},
  {T("Ribbon Rock"), T("Its rings are glitter!"), LILAC, rgb(135, 98, 194)},
};
inline constexpr int PLANET_COUNT = sizeof PLANETS / sizeof PLANETS[0];

inline void drawFuel(M5Canvas &c, int x, int y, uint16_t color) {
  c.fillTriangle(x + 2, y - 7, x - 5, y + 1, x + 2, y + 1, color);
  c.fillTriangle(x - 2, y - 1, x + 5, y - 1, x - 2, y + 7, color);
}

inline void drawSnack(M5Canvas &c, int x, int y, uint16_t color) {
  c.fillRoundRect(x - 6, y - 5, 12, 10, 3, color);
  c.drawPixel(x - 2, y - 2, DEEP);
  c.drawPixel(x + 2, y + 1, DEEP);
  c.drawPixel(x - 3, y + 2, DEEP);
}

inline void drawSky(M5Canvas &c) {
  c.fillScreen(SPACE);
  for (int i = 0; i < 24; i++) {
    int x = (i * 59 + 8) % W, y = (i * 47 + 19) % H;
    c.drawPixel(x, y, i % 3 ? DASH : DUST);
  }
}

inline void drawPlanet(M5Canvas &c, int x, int y, int r, int planet) {
  const auto &p = PLANETS[planet];
  c.fillCircle(x, y, r, p.shade);
  c.fillCircle(x - r / 7, y - r / 6, r * 4 / 5, p.color);
  if (planet == 0) {
    for (int i : {-1, 1}) {
      int d = i * r / 4, span = r * 6 / 5;
      c.drawFastHLine(x - span / 2, y + d, span, p.shade);
      c.drawFastVLine(x + d, y - span / 2, span, p.shade);
    }
  } else if (planet == 1) {
    c.drawCircle(x - r / 4, y - r / 4, max(1, r / 4), p.shade);
    c.drawCircle(x + r / 3, y + r / 5, max(1, r / 6), p.shade);
  } else {
    c.drawEllipse(x, y + r / 5, r * 3 / 2, r / 3, PEACH);
    c.fillEllipse(x - r / 4, y - r / 5, r / 2, r / 3, p.color);
  }
}

inline void drawHangar(M5Canvas &c) {
  drawSky(c);
  drawPlanet(c, 109, 87, 13, 2);
  drawStar(c, 23, 90, 6, LILAC);
  c.fillEllipse(74, 220, 118, 72, rgb(46, 42, 88));
  c.fillEllipse(72, 222, 89, 66, rgb(54, 49, 99));
  c.fillEllipse(W / 2, 176, 56, 8, DEEP);
  c.drawEllipse(W / 2, 176, 55, 7, DASH);
  for (int x = 21; x < W - 16; x += 23) c.drawFastHLine(x, 184, 6, DUST);
}

inline void drawEgg(M5Canvas &c, int shakes) {
  int x = W / 2 + (shakes % 2 ? 3 : 0), y = 129;
  c.fillTriangle(x - 17, y + 9, x - 30, y + 39, x - 9, y + 34, METAL);
  c.fillTriangle(x + 17, y + 9, x + 30, y + 39, x + 9, y + 34, METAL);
  c.fillEllipse(x, y, 25, 43, METAL);
  c.fillEllipse(x - 2, y - 3, 21, 38, LILAC);
  c.fillEllipse(x - 5, y - 7, 16, 34, MILK);
  c.fillRoundRect(x - 16, y + 17, 32, 9, 4, PEACH);
  for (int i = -9; i <= 9; i += 9) c.fillCircle(x + i, y + 21, 2, INK);
  c.fillCircle(x, y - 6, 13, GLASS);
  c.fillCircle(x, y - 6, 10, SPACE);
  c.fillCircle(x - 4, y - 7, 2, MINT);
  c.fillCircle(x + 4, y - 7, 2, MINT);
  c.drawFastHLine(x - 2, y - 1, 5, MINT);
  if (shakes >= 4) {
    c.drawLine(x + 4, y - 42, x - 3, y - 33, GLASS);
    c.drawLine(x - 3, y - 33, x + 5, y - 28, GLASS);
    if (shakes >= 8) c.drawLine(x + 5, y - 28, x - 2, y - 20, GLASS);
  }
}

// r is the saucer's half-width; anchor y is the middle of its deck.
inline void drawShip(M5Canvas &c, int x, int y, int r, Mood mood, Form form = PLAIN, bool thrust = false,
                     bool blink = false) {
  const uint16_t hull = form == CAPTAIN ? PEACH : form == EXPLORER ? MINT : form == JUNK_PILOT ? rgb(230, 147, 101) : LILAC;
  if (thrust) {
    c.fillTriangle(x - r / 3, y + r / 5, x, y + r * 4 / 5, x + r / 3, y + r / 5, COSMIC_ROSE);
    c.fillTriangle(x - r / 5, y + r / 5, x, y + r / 2, x + r / 5, y + r / 5, PEACH);
  }
  c.fillEllipse(x, y + r / 9, r - 3, r / 4, METAL);
  c.fillEllipse(x, y, r, r / 4, hull);
  int domeY = y - r / 2, faceY = y - r * 2 / 3;
  c.fillEllipse(x, domeY, r * 3 / 4, r * 9 / 13, DUST);
  c.fillEllipse(x, domeY, r * 3 / 4 - 2, r * 9 / 13 - 2, GLASS);
  c.drawArc(x, domeY - r / 9, r * 2 / 3 - 2, r * 2 / 3 - 2, 194, 248, LILAC);

  // The antenna and three wide eyes read even in the games' smaller cockpit.
  int antennaX = x + r / 6, antennaY = faceY - r * 3 / 8;
  c.drawLine(x, faceY - r / 5, antennaX, antennaY, MINT);
  c.fillCircle(antennaX, antennaY, max(2, r / 12), mood == LOW_FUEL ? PEACH : COSMIC_ROSE);
  c.fillEllipse(x, faceY + 2, r * 3 / 5, r * 2 / 5, rgb(58, 177, 154));
  c.fillEllipse(x - 1, faceY, r * 3 / 5 - 2, r * 2 / 5 - 2, MINT);
  for (int i = -1; i <= 1; i++) {
    int eyeX = x + i * (r / 3), eyeY = faceY - (i == 0 ? r / 12 : 0), eyeR = max(2, r / 9);
    if (mood == BORED || blink) c.fillRoundRect(eyeX - eyeR, eyeY - 1, eyeR * 2, 3, 1, DEEP);
    else {
      c.fillCircle(eyeX, eyeY, eyeR + 1, MILK);
      c.fillCircle(eyeX + (mood == LOW_FUEL ? -1 : 1), eyeY + 1, eyeR - 1, DEEP);
    }
  }
  for (int side : {-1, 1}) c.fillEllipse(x + side * r / 3, faceY + r / 5, max(2, r / 11), max(1, r / 20), COSMIC_ROSE);
  int mouthY = faceY + r / 6;
  if (mood == HAPPY) {
    c.fillEllipse(x, mouthY + 1, r / 7, r / 10, DEEP);
    c.fillRect(x - r / 7, mouthY - r / 10, r * 2 / 7 + 1, r / 10, MINT);
  } else if (mood == HUNGRY) c.fillCircle(x, mouthY + 1, r / 10, DEEP);
  else if (mood == LOW_FUEL) c.drawArc(x, mouthY + r / 8, r / 7, r / 7 - 1, 205, 335, DEEP);
  else c.drawFastHLine(x - r / 10, mouthY + 1, r / 5, DEEP);

  c.fillRoundRect(x - r, y - r / 10, r * 2 + 1, r / 5 + 1, r / 10, hull);
  for (int i = -2; i <= 2; i++) c.fillCircle(x + i * r / 3, y, max(1, r / 22), mood == LOW_FUEL ? PEACH : MILK);
  if (form == CAPTAIN) {
    c.drawFastHLine(x - r / 2, y + r / 5, r, PEACH);
    drawStar(c, x, y - r / 5, max(3, r / 8), GOLDEN);
  } else if (form == EXPLORER) {
    c.drawLine(x + r / 2, y, x + r * 2 / 3, y - r / 2, MINT);
    c.fillEllipse(x + r * 2 / 3, y - r / 2, r / 6, r / 12, MINT);
  } else if (form == JUNK_PILOT) {
    c.fillRoundRect(x + r / 3, y - r / 7, r / 3, r / 4, 2, PEACH);
    c.drawLine(x + r / 3 + 2, y + r / 15, x + r * 2 / 3 - 3, y - r / 10, INK);
    for (int side : {-1, 1}) c.fillCircle(x + side * r * 4 / 5, y + r / 7, r / 9, METAL);
  }
}
