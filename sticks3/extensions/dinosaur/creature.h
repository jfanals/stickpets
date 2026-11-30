#pragma once

#include "engine/ui.h"
#include "pet.h"

namespace dinosaur {
inline constexpr uint16_t BASALT = rgb(38, 32, 57), THISTLE = rgb(71, 61, 101);
inline constexpr uint16_t PARCHMENT = rgb(255, 241, 205), WHEAT = rgb(255, 194, 98);
inline constexpr uint16_t LICHEN = rgb(155, 226, 158), SALMON = rgb(252, 151, 132);
inline constexpr uint16_t PERIWINKLE = rgb(202, 187, 246);

void label(M5Canvas &c, const char *text, int x, int y, uint16_t color = BASALT, bool bold = false);
void fern(M5Canvas &c, int x, int y, int unit, uint16_t color);
void track(M5Canvas &c, int x, int y, int unit, uint16_t color);
void crescent(M5Canvas &c, int x, int y, int radius, uint16_t color, uint16_t background);
void hollow(M5Canvas &c, bool evening = false);
void egg(M5Canvas &c, int x, int y, float scale, int cracks = 0, bool golden = false);
void hatchNest(M5Canvas &c, int shakes);
void drawDino(M5Canvas &c, int x, int foot, float scale, Form form, Mood mood, bool blink = false, float walk = 0);
float dinoSize(const Pet &p);
}  // namespace dinosaur
