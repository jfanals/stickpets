#include "creature.h"

void drawSigil(M5Canvas &c, int x, int y, int r, uint16_t color) {
  c.fillTriangle(x, y - r, x - r / 2, y, x + r / 2, y, color);
  c.fillTriangle(x, y + r, x - r / 2, y, x + r / 2, y, color);
  c.drawFastHLine(x - r, y, 2 * r + 1, color);
}

void drawCookie(M5Canvas &c, int x, int y, int r) {
  c.fillCircle(x, y, r, HONEY);
  c.fillCircle(x - r / 3, y - r / 3, 1, ROOM);
  c.fillCircle(x + r / 3, y + 1, 1, ROOM);
  c.drawPixel(x - 1, y + r / 2, ROOM);
}

void drawBook(M5Canvas &c, int x, int y, uint16_t color) {
  c.fillRoundRect(x - 8, y - 5, 17, 11, 2, color);
  c.drawFastVLine(x, y - 4, 9, ROOM);
  for (int dx : {-6, 2}) {
    c.drawFastHLine(x + dx, y - 1, 4, ROOM);
    c.drawFastHLine(x + dx, y + 2, 4, ROOM);
  }
}

void drawFlask(M5Canvas &c, int x, int y) {
  c.fillCircle(x, y + 3, 6, MINT);
  c.fillRect(x - 2, y - 7, 5, 8, MINT);
  c.drawFastHLine(x - 3, y - 7, 7, PAPER);
  c.drawFastHLine(x - 4, y + 2, 9, rgb(46, 143, 150));
  c.drawPixel(x - 2, y + 4, ROOM);
}

void drawWorkshop(M5Canvas &c, const Pet &p) {
  c.fillScreen(ROOM);
  for (int x = 6; x < W; x += 20) c.drawFastVLine(x, 64, 86, rgb(50, 38, 78));
  // An arched window onto the night sky.
  c.fillRoundRect(7, 67, 35, 79, 17, EDGE);
  c.fillRoundRect(10, 70, 29, 73, 14, NIGHT);
  c.fillCircle(23, 90, 8, rgb(164, 152, 223));
  c.fillCircle(27, 86, 7, NIGHT);
  drawSigil(c, 31, 105, 3, PAPER);
  c.drawPixel(16, 107, PAPER);
  c.drawPixel(25, 123, PAPER);
  c.drawFastHLine(8, 115, 33, EDGE);
  c.fillRoundRect(4, 141, 41, 5, 2, EDGE);

  // A growing library and a lower shelf for potion supplies.
  constexpr uint16_t COVERS[] = {LILAC, HONEY, MINT};
  c.fillRoundRect(91, 93, 42, 5, 2, EDGE);
  features::drawShelf(c, p.shelf, 92, 92, COVERS, 3);
  c.fillRoundRect(97, 136, 34, 5, 2, EDGE);
  drawFlask(c, 120, 126);
  drawSigil(c, 104, 125, 4, HONEY);

  c.fillRect(0, 150, W, H - 150, rgb(56, 41, 75));
  c.drawFastHLine(0, 150, W, EDGE);
  c.fillEllipse(W / 2, 172, 57, 16, EDGE);
  c.fillEllipse(W / 2, 170, 54, 15, rgb(105, 79, 148));
  c.drawEllipse(W / 2, 170, 47, 12, rgb(143, 110, 181));
}

void drawRuneEgg(M5Canvas &c, int shakes) {
  int x = W / 2 + (shakes % 2 ? 2 : 0);
  c.fillEllipse(W / 2, 172, 29, 5, NIGHT);
  c.fillEllipse(x, 134, 26, 36, NIGHT);
  c.fillEllipse(x, 133, 24, 34, rgb(119, 112, 205));
  c.fillEllipse(x - 2, 129, 21, 29, rgb(152, 141, 231));
  c.drawEllipse(x, 136, 19, 13, MINT);
  drawSigil(c, x, 136, 10, PAPER);
  c.fillCircle(x - 11, 114, 2, PAPER);
  c.fillCircle(x + 12, 153, 2, MINT);
  drawSigil(c, x - 34, 119, 4, HONEY);
  drawSigil(c, x + 32, 105, 5, LILAC);
  drawSigil(c, x + 37, 143, 3, MINT);
  if (shakes >= 4) {
    c.drawLine(x + 3, 100, x - 3, 110, NIGHT);
    c.drawLine(x - 3, 110, x + 3, 114, NIGHT);
    c.drawLine(x + 3, 114, x, 121, NIGHT);
  }
  if (shakes >= 8) {
    c.drawLine(x - 3, 110, x - 11, 112, NIGHT);
    c.drawLine(x + 3, 114, x + 11, 117, NIGHT);
  }
}

void drawWizard(M5Canvas &c, int x, int foot, float scale, Mood mood, Form form, bool blink, float walk) {
  // Drawn around the feet, so the same portrait can sit by the stove or at home.
  auto X = [&](int a) { return x + (int)roundf(a * scale); };
  auto Y = [&](int a) { return foot + (int)roundf(a * scale); };
  auto S = [&](int a) { return max(1, (int)roundf(a * scale)); };
  auto disk = [&](int a, int b, int r, uint16_t color) { c.fillCircle(X(a), Y(b), S(r), color); };
  auto oval = [&](int a, int b, int r, int h, uint16_t color) { c.fillEllipse(X(a), Y(b), S(r), S(h), color); };
  auto tri = [&](int a, int b, int d, int e, int f, int g, uint16_t color) {
    c.fillTriangle(X(a), Y(b), X(d), Y(e), X(f), Y(g), color);
  };
  auto line = [&](int a, int b, int d, int e, uint16_t color) { c.drawLine(X(a), Y(b), X(d), Y(e), color); };

  uint16_t robe = rgb(120, 76, 167), trim = LILAC;
  switch (form) {
    case SUN: robe = rgb(176, 78, 57); trim = HONEY; break;
    case STAR: robe = rgb(143, 66, 148); trim = rgb(255, 181, 224); break;
    case MOON: robe = rgb(55, 106, 166); trim = MINT; break;
    case PLAIN: break;
  }
  const uint16_t fur = mood == SICK ? rgb(207, 193, 185) : rgb(255, 212, 166);
  const uint16_t blush = rgb(228, 128, 125);

  oval(0, 0, 34, 5, NIGHT);
  oval(-12, walk > 0.4f ? -8 : -5, 9, 5, fur);
  oval(13, walk < -0.4f ? -8 : -5, 9, 5, fur);
  tri(-14, -38, -34, -11, 32, -11, NIGHT);
  tri(14, -38, 32, -11, -14, -38, NIGHT);
  tri(-13, -37, -31, -12, 29, -12, robe);
  tri(13, -37, 29, -12, -13, -37, robe);
  oval(0, -12, 30, 5, robe);
  line(-25, -11, 25, -11, trim);
  tri(-25, -38, -39, -59, -12, -53, NIGHT);
  tri(25, -38, 39, -59, 12, -53, NIGHT);
  tri(-24, -43, -35, -56, -13, -52, blush);
  tri(24, -43, 35, -56, 13, -52, blush);
  oval(0, -44, 29, 23, NIGHT);
  oval(0, -44, 27, 21, fur);
  oval(-11, -38, 12, 9, PAPER);
  oval(11, -38, 12, 9, PAPER);

  for (int side : {-1, 1}) {
    int eye = side * 10;
    if (mood == DELIGHTED) {
      line(eye - 4, -45, eye, -49, NIGHT);
      line(eye, -49, eye + 4, -45, NIGHT);
    } else if (blink) {
      line(eye - 4, -45, eye + 4, -45, NIGHT);
    } else if (mood == LOW_MANA) {
      line(eye - 4, -45, eye + 4, -45, NIGHT);
      oval(eye, -43, 2, 2, NIGHT);
    } else if (mood == SICK) {
      line(eye - 3, -48, eye + 3, -42, NIGHT);
      line(eye + 3, -48, eye - 3, -42, NIGHT);
    } else {
      int look = eye + (mood == RESTLESS ? 2 : 0);
      oval(look, -46, 4, 6, NIGHT);
      disk(look - 1, -48, 1, TFT_WHITE);
      if (mood == HUNGRY) line(eye - side * 4, -54, eye + side * 4, -51, NIGHT);
    }
    oval(side * 18, -36, 4, 2, blush);
  }
  if (mood == HAPPY || mood == DELIGHTED) {
    oval(0, -35, 5, 4, NIGHT);
    c.fillRect(X(-5), Y(-39), S(11), S(4), PAPER);
  } else if (mood == RESTLESS) {
    disk(0, -36, 3, NIGHT);
  } else {
    line(-4, -33, 0, -36, NIGHT);
    line(0, -36, 4, -33, NIGHT);
  }
  disk(0, -22, 4, trim);

  // Crooked point, broad brim, and an emblem that changes when the apprentice grows up.
  tri(-24, -62, 19, -61, -2, -94, NIGHT);
  tri(-2, -94, 27, -88, 7, -77, NIGHT);
  tri(-22, -64, 16, -63, -1, -91, robe);
  tri(-1, -91, 23, -88, 6, -79, robe);
  tri(-20, -66, 16, -66, 12, -73, trim);
  tri(-20, -66, -14, -73, 12, -73, trim);
  oval(0, -61, 37, 6, NIGHT);
  oval(0, -62, 34, 4, robe);
  const int badge = -75;
  disk(0, badge, 6, NIGHT);
  if (form == SUN) {
    disk(0, badge, 3, HONEY);
    for (int side : {-1, 1}) {
      line(side * 4, badge, side * 5, badge, HONEY);
      line(0, badge + side * 4, 0, badge + side * 5, HONEY);
    }
  } else if (form == MOON) {
    disk(0, badge, 4, MINT);
    disk(2, badge - 2, 3, NIGHT);
  } else if (form == STAR) {
    drawStar(c, X(0), Y(badge), S(5), trim);
  } else {
    drawSigil(c, X(0), Y(badge), S(3), PAPER);
  }
}
