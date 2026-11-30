#pragma once

#include "engine/ui.h"
#include "pet.h"

inline constexpr uint16_t NIGHT = rgb(27, 23, 48), ROOM = rgb(44, 33, 69), EDGE = rgb(83, 66, 113);
inline constexpr uint16_t PAPER = rgb(255, 242, 217), MUTED = rgb(198, 188, 222);
inline constexpr uint16_t HONEY = rgb(255, 199, 112), MINT = rgb(126, 232, 208), LILAC = rgb(201, 166, 250);

void drawWorkshop(M5Canvas &c, const Pet &p);
void drawRuneEgg(M5Canvas &c, int shakes);
void drawWizard(M5Canvas &c, int x, int foot, float scale, Mood mood, Form form, bool blink = false, float walk = 0);
void drawSigil(M5Canvas &c, int x, int y, int r, uint16_t color);
void drawCookie(M5Canvas &c, int x, int y, int r);
void drawBook(M5Canvas &c, int x, int y, uint16_t color);
void drawFlask(M5Canvas &c, int x, int y);
