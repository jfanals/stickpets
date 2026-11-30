#pragma once

#include "engine/ui.h"
#include "pet.h"

namespace chicken {

inline constexpr uint16_t BLUSH = rgb(255, 166, 163);

void drawMeadow(M5Canvas &c, bool night);
void drawEgg(M5Canvas &c, int shakes);
// How it moves at home: eyes shut for a blink, a waddle's sway (-1..1) and a peck at the ground (0..1).
struct Pose {
  bool blink = false;
  float walk = 0, peck = 0;
};
void drawChick(M5Canvas &c, int x, int footY, Mood mood, const Pose &pose = {});
void drawHen(M5Canvas &c, int x, int footY, Mood mood, const Pose &pose = {});

}  // namespace chicken
