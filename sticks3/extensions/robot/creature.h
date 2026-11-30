#pragma once

#include "engine/ui.h"
#include "pet.h"

inline constexpr uint16_t NIGHT = rgb(15, 31, 45), STEEL = rgb(35, 65, 83), RIM = rgb(68, 108, 124);
inline constexpr uint16_t PAPER = rgb(227, 246, 237), FAINT = rgb(162, 206, 214);
inline constexpr uint16_t MINT = rgb(108, 248, 192), HONEY = rgb(255, 217, 112), PEACH = rgb(255, 152, 117);
inline constexpr uint16_t SCREEN = rgb(14, 44, 57), SHADOW = rgb(8, 23, 37), CORAL = rgb(251, 142, 143);

inline void robotText(M5Canvas &c, const char *text, int y, uint16_t ink = PAPER,
                      const lgfx::IFont *font = font::body(), int x = W / 2) {
  c.setFont(font);
  c.setTextColor(ink);
  c.setTextDatum(middle_center);
  c.drawString(tr(text), x, y);
}

inline void spark(M5Canvas &c, int x, int y, int r, uint16_t ink) {
  c.fillTriangle(x - r, y, x, y - r, x + r, y, ink);
  c.fillTriangle(x - r, y, x, y + r, x + r, y, ink);
}

inline void batteryIcon(M5Canvas &c, int x, int y, uint16_t ink) {
  c.drawRoundRect(x - 7, y - 5, 13, 11, 2, ink);
  c.fillRect(x - 5, y - 3, 8, 7, ink);
  c.fillRect(x + 6, y - 2, 2, 5, ink);
}

inline void oilIcon(M5Canvas &c, int x, int y, uint16_t ink) {
  c.fillTriangle(x - 5, y + 1, x, y - 7, x + 5, y + 1, ink);
  c.fillCircle(x, y + 1, 5, ink);
  c.drawPixel(x - 2, y + 1, SCREEN);
}

inline void funIcon(M5Canvas &c, int x, int y, uint16_t ink) { spark(c, x, y, 6, ink); }

inline void boltIcon(M5Canvas &c, int x, int y, int s, uint16_t ink) {
  c.fillTriangle(x + s, y - s, x - s, y + 1, x + 1, y + 1, ink);
  c.fillTriangle(x - s, y + 1, x + s, y - 1, x - s, y + s, ink);
}

inline void drawBug(M5Canvas &c, int x, int y, uint16_t ink) {
  for (int i = -3; i <= 3; i += 3) c.drawFastHLine(x - 6, y + i, 13, ink);
  c.fillRoundRect(x - 4, y - 5, 9, 11, 3, ink);
  c.drawPixel(x - 1, y - 2, SCREEN);
  c.drawPixel(x + 2, y - 2, SCREEN);
}

inline void drawWorkshop(M5Canvas &c) {
  c.fillScreen(NIGHT);
  // Traces along the walls; the center stays quiet behind the face.
  for (int side : {-1, 1}) {
    int x = side < 0 ? 0 : W - 1;
    c.drawLine(x, 120, x - 10 * side, 120, STEEL);
    c.drawLine(x - 10 * side, 120, x - 20 * side, 108, STEEL);
    c.drawFastVLine(x - 20 * side, 98, 11, STEEL);
    c.drawCircle(x - 20 * side, 96, 2, RIM);
    c.drawFastHLine(side < 0 ? 0 : W - 17, 143, 17, STEEL);
    c.drawCircle(x - 18 * side, 143, 2, STEEL);
  }
  c.fillRect(0, 159, W, H - 159, SCREEN);
  for (int x = -48; x <= W + 48; x += 31) c.drawLine((x + W / 2) / 2, 159, x, 191, STEEL);
  c.drawFastHLine(0, 159, W, STEEL);
  c.drawFastHLine(0, 181, W, STEEL);
}

inline void drawPod(M5Canvas &c, int shakes) {
  const int x = W / 2 + (shakes % 2 ? 2 : 0), y = 131;
  c.fillEllipse(W / 2, 174, 34, 6, SHADOW);
  c.drawEllipse(W / 2, 174, 36, 7, RIM);
  c.fillEllipse(x, y, 31, 40, SHADOW);
  c.fillEllipse(x, y - 1, 29, 38, FAINT);
  c.fillEllipse(x - 3, y - 5, 24, 34, PAPER);
  c.drawFastHLine(x - 29, y + 10, 59, SCREEN);
  c.drawFastHLine(x - 27, y + 12, 55, RIM);
  c.fillRoundRect(x - 17, y - 18, 35, 23, 7, RIM);
  c.fillRoundRect(x - 15, y - 16, 31, 19, 5, SCREEN);
  c.fillCircle(x - 5, y - 7, 2, MINT);
  c.fillCircle(x + 5, y - 7, 2, MINT);
  boltIcon(c, x, y + 25, 6, SCREEN);
  if (shakes >= 5) {
    c.drawLine(x + 4, y - 38, x + 10, y - 29, SCREEN);
    c.drawLine(x + 10, y - 29, x + 4, y - 24, SCREEN);
    c.drawLine(x + 4, y - 24, x + 9, y - 20, SCREEN);
    spark(c, x + 38, y - 21, 4, HONEY);
  }
}

// Foot-relative so all stages (and the smaller arcade cameo) stand on the same floor.
inline void drawRobot(M5Canvas &c, int x, int foot, float size, Mood mood, Form form,
                      bool blink = false, float lean = 0) {
  const int y = foot - 73 * size;
  // Lean the shell into a tilt without shifting the feet.
  const auto X = [=](int n, int height) { return x + int(n * size) + roundf(lean * max(0, 61 - height) / 11); };
  const auto Y = [=](int n) { return y + int(n * size); };
  const auto S = [=](int n) { return max(1, int(n * size)); };
  const auto box = [&](int a, int b, int w, int h, int r, uint16_t ink) {
    c.fillRoundRect(X(a, b), Y(b), S(w), S(h), S(r), ink);
  };
  const auto line = [&](int x1, int y1, int x2, int y2, uint16_t ink) {
    c.drawLine(X(x1, y1), Y(y1), X(x2, y2), Y(y2), ink);
  };
  const auto dot = [&](int a, int b, int r, uint16_t ink) { c.fillCircle(X(a, b), Y(b), S(r), ink); };
  const uint16_t shell = form == SHINY ? rgb(255, 235, 166) : form == RUSTY_COOL ? rgb(224, 159, 118) :
                         form == PATCHED ? rgb(203, 188, 248) : PAPER;
  const uint16_t trim = form == SHINY ? HONEY : form == RUSTY_COOL ? rgb(176, 103, 87) :
                         form == PATCHED ? rgb(151, 146, 213) : FAINT;
  const uint16_t light = mood == GLITCHY ? CORAL : mood == LOW_BATTERY || mood == SQUEAKY ? HONEY : MINT;

  c.fillEllipse(x, foot, S(40), S(5), SHADOW);
  for (int side : {-1, 1}) {
    int leg = side * 13, hand = side * 26;
    box(leg - 4, 61, 8, 11, 2, RIM);
    box(leg - 9, 67, 18, 6, 2, trim);
    line(leg - 6, 68, leg + 5, 68, shell);
    line(side * 16, 49, hand, 56, RIM);
    dot(hand, 56, 6, PEACH);
    dot(hand, 56, 3, shell);
    box(side * 31 - 5, 24, 10, 15, 3, trim);
    dot(side * 33, 30, 3, PEACH);
  }
  box(-20, 41, 40, 23, 7, trim);
  box(-17, 43, 34, 15, 5, shell);
  box(-8, 47, 16, 12, 3, SCREEN);
  boltIcon(c, X(0, 47), Y(53), S(4), light);
  line(0, 17, 0, 5, FAINT);
  dot(0, 4, 5, light);
  dot(-1, 2, 1, PAPER);

  box(-30, 15, 60, 34, 10, trim);
  box(-29, 15, 58, 30, 9, shell);
  box(-25, 20, 50, 23, 8, SCREEN);
  line(-16, 21, 16, 21, STEEL);
  for (int side : {-1, 1}) {
    int eye = side * 11;
    if (blink) {
      line(eye - 3, 29, eye + 3, 29, light);
    } else if (mood == HAPPY) {
      box(eye - 2, 25, 5, 8, 2, light);
      dot(eye - 1, 25, 1, PAPER);
    } else if (mood == GLITCHY) {
      line(eye - 3, 25, eye + 3, 31, light);
      line(eye - 3, 31, eye + 3, 25, light);
    } else if (mood == SQUEAKY) {
      line(eye - 3, 30, eye, 27, light);
      line(eye, 27, eye + 3, 30, light);
    } else {
      line(eye - 3, 29, eye + 3, 29, light);
    }
    dot(side * 18, 34, 2, CORAL);
  }
  if (mood == HAPPY) {
    line(-5, 34, -2, 37, light);
    line(-2, 37, 2, 37, light);
    line(2, 37, 5, 34, light);
  } else if (mood == LOW_BATTERY || mood == BORED) {
    line(-4, 36, 4, 36, light);
  } else {
    dot(0, 36, 2, light);
  }

  if (form == PATCHED) {
    box(9, 48, 9, 9, 2, MINT);
    line(12, 52, 15, 52, SCREEN);
    line(13, 50, 13, 54, SCREEN);
  } else if (form == RUSTY_COOL) {
    for (int side : {-1, 1}) dot(side * 27, 21, 2, SCREEN);
    line(-22, 24, 22, 24, PEACH);  // tinted visor strip
  } else if (form == SHINY) {
    spark(c, X(-35, 10), Y(10), S(6), HONEY);
    spark(c, X(37, 18), Y(18), S(4), PAPER);
  }
}
