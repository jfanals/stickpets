#pragma once

#include "engine/ui.h"
#include "pet.h"

namespace starter {

inline constexpr uint16_t BLOB = rgb(125, 223, 182), BLUSH = rgb(255, 166, 163);

inline void drawMeadow(M5Canvas &c, bool night) {
  const uint16_t sky = night ? rgb(47, 56, 97) : rgb(211, 238, 246);
  const uint16_t ground = night ? rgb(61, 84, 109) : rgb(153, 208, 170);
  c.fillScreen(sky);
  c.fillCircle(102, 54, 13, night ? rgb(253, 232, 174) : rgb(255, 220, 136));
  if (night) c.fillCircle(107, 49, 11, sky);
  c.fillEllipse(W / 2, 182, 96, 37, ground);
  c.fillRect(0, 182, W, H - 182, ground);
}

inline void drawEgg(M5Canvas &c, int shakes) {
  int x = W / 2 + (shakes % 2 ? 2 : 0);
  c.fillEllipse(W / 2, 174, 25, 5, rgb(115, 168, 143));
  c.fillEllipse(x, 142, 24, 31, INK);
  c.fillEllipse(x, 142, 22, 29, rgb(255, 237, 193));
  c.fillCircle(x - 8, 149, 3, BLUSH);
  c.fillCircle(x + 9, 138, 4, BLOB);
  if (shakes >= 5) {
    c.drawLine(x, 112, x - 4, 123, INK);
    c.drawLine(x - 4, 123, x + 4, 128, INK);
    c.drawLine(x + 4, 128, x - 2, 136, INK);
  }
}

// blink shuts its eyes for a moment (HomeLife says when).
inline void drawBlob(M5Canvas &c, int x, int footY, int radius, Mood mood, bool blink = false) {
  bool sleepy = mood == ASLEEP || mood == TIRED || blink;
  bool happy = mood == HAPPY;
  int y = footY - radius;
  c.fillEllipse(x, footY, radius + 3, 4, rgb(103, 158, 141));
  c.fillCircle(x, y, radius, INK);
  c.fillCircle(x, y, radius - 2, mood == SICK ? rgb(193, 207, 153) : BLOB);
  c.fillEllipse(x - radius / 3, y - radius / 2, 5, 2, rgb(222, 255, 222));
  for (int side : {-1, 1}) {
    int eyeX = x + side * radius / 3;
    if (sleepy) c.drawFastHLine(eyeX - 3, y - 2, 7, INK);
    else c.fillCircle(eyeX, y - 2, 3, INK);
    c.fillEllipse(x + side * radius / 2, y + 6, 4, 2, BLUSH);
  }
  if (happy) c.fillArc(x, y + 4, 4, 6, 0, 180, INK);
  else if (sleepy) c.drawCircle(x, y + 8, 3, INK);
  else c.fillArc(x, y + 12, 4, 6, 205, 335, INK);
}

}  // namespace starter
