#pragma once

#include "engine/ui.h"
#include "pet.h"

namespace dragon {

inline constexpr uint16_t NIGHT = rgb(20, 22, 46), ROCK = rgb(32, 35, 65), SLATE = rgb(63, 68, 103);
inline constexpr uint16_t MIST = rgb(177, 191, 215), CREAM = rgb(255, 242, 201), EMBER = rgb(255, 156, 93);

void label(M5Canvas &c, const char *text, int x, int y, uint16_t ink = CREAM, bool bold = false);
void gem(M5Canvas &c, int x, int y, int size, uint16_t ink);
void pepper(M5Canvas &c, int x, int y, uint16_t ink);
void flame(M5Canvas &c, int x, int y, int size, uint16_t ink);
void cave(M5Canvas &c);
void egg(M5Canvas &c, int shakes);
// Draw at a set of feet, not at the centre. The home and both games use the same little dragon.
void creature(M5Canvas &c, int x, int foot, float scale, Form form, Mood mood, bool blink = false, int flap = 0);
float size(const Pet &p);

}  // namespace dragon
