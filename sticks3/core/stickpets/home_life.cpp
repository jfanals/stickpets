#include "home_life.h"

#include "pet.h"
#include "../engine/engine.h"
#include "../engine/input.h"
#include "../engine/scene.h"
#include "look.h"

namespace stickpets {
namespace {
const HomeLife *shown = nullptr;
constexpr unsigned long LOVE_MS = 1500, BOUNCE_MS = 900;
}  // namespace

void cuddle() { reward(Reward::FUN, 2); }

void HomeLife::love() {
  if (touches.love) touches.love();
  if (touches.hearts) react = LOVE, reactAt = frameAt, reactMs = LOVE_MS;
  if (touches.loveSound) sound.play(touches.loveSound);
}

void HomeLife::bounce() {
  if (touches.bounce) touches.bounce();
  react = BOUNCE, reactAt = frameAt, reactMs = BOUNCE_MS;
  if (touches.bounceSound) sound.play(touches.bounceSound);
}

void HomeLife::still() { react = NONE, hop = 0, squashed = 0, targetX = petX; }

bool HomeLife::loving() const { return react == LOVE && !pet.asleep && frameAt - reactAt < reactMs; }
bool HomeLife::bouncing() const { return react == BOUNCE && !pet.asleep && frameAt - reactAt < reactMs; }
bool HomeLife::blinking() const { return touches.blink && !pet.asleep && frameAt % 3500 < 140; }
float HomeLife::walk() const { return fabsf(targetX - petX) > 1 && !pet.asleep ? sinf(frameAt / 110.0f) : 0; }

uint32_t HomeLife::nextRandom() {  // xorshift32
  seed ^= seed << 13, seed ^= seed >> 17, seed ^= seed << 5;
  return seed;
}

void HomeLife::update(float dt) {
  shown = this;
  unsigned long t = frameAt;
  bool awake = !pet.asleep;
  if (!awake) still();
  // Within its room to move, which may have changed (it grew).
  petX = constrain(petX, float(touches.left), float(touches.right));
  targetX = constrain(targetX, float(touches.left), float(touches.right));
  // Now and then it wanders somewhere else on the floor.
  if (!wanderMs) wanderFrom = t, wanderMs = 2000;
  if (t - wanderFrom >= wanderMs) {
    wanderFrom = t, wanderMs = 3000 + nextRandom() % 4000;
    if (awake && touches.wander) targetX = touches.left + nextRandom() % max(1, touches.right - touches.left + 1);
  }
  bool input = awake && !menuOpen;
  // A clear tilt slides it along, faster than it walks.
  bool sliding = input && touches.slide && fabsf(in.tilt) > 0.5f;
  if (sliding) targetX = constrain(petX + (in.tilt > 0 ? 30 : -30), touches.left, touches.right);
  float dx = targetX - petX;
  if (fabsf(dx) > 1 && awake) {
    float speed = (sliding ? 70 : 40) * dt;
    petX += constrain(dx, -speed, speed);
    hop = fabsf(sinf(t / 110.0f)) * touches.hop;
  } else {
    hop = max(0.0f, hop - dt * 40);
  }
  squashed = max(0.0f, squashed - dt * 3);
  if (bouncing()) {
    hop = fabsf(sinf((reactMs - (t - reactAt)) / 90.0f)) * 18;
    squashed = hop < 3 ? 0.6f : 0;
  }
  if (!input) return;
  if (in.a && touches.love) love();
  if (in.shake && touches.bounce) bounce();
}

const life::MoodRule *HomeLife::needing() const {
  const life::MoodInfo &info = life::mood(pet, rules);
  for (int i = 0; i < rules.moodCount; i++) {
    if (&rules.moods[i].mood == &info) return rules.moods[i].need && rules.moods[i].need->icon ? &rules.moods[i] : nullptr;
  }
  return nullptr;
}

// What the bubble beside it shows: Zzz, a need's name, "sick", or nothing (when hearts or a saying are up instead).
const char *HomeLife::bubbleOf(const life::MoodRule *need) const {
  if (!touches.bubbles) return nullptr;
  if (pet.asleep) return "zzz";
  if (loving() || saying.left()) return nullptr;
  if (need) return need->need->name;
  return pet.sick ? "sick" : nullptr;
}

bool HomeLife::showing() const { return loving() || bubbleOf(needing()); }

void HomeLife::draw(M5Canvas &c, int foot) const {
  int x = this->x(), f = foot - lift();
  Anchor head = petHead(x, f, 1);
  unsigned long t = frameAt;
  // Hearts and bubbles go round its head, on the side with more room.
  int side = head.x > W / 2 ? -1 : 1, sideX = head.x + side * 40;
  const life::MoodRule *need = needing();
  const char *bubble = bubbleOf(need);

  if (touches.messy && touches.messy()) {
    for (int i = 0; i < 2; i++) {
      float a = t / 180.0f + i * 3;
      c.fillCircle(x + cosf(a) * 30, (head.y + f) / 2 + sinf(a * 1.3f) * 14, 2, INK);
    }
  }
  if (loving()) {
    float rise = float(t - reactAt) / reactMs;
    // From just above its head, up and away.
    drawHeart(c, head.x - 16, head.y - 8 - rise * 34, 1.1f, rgb(255, 80, 120));
    drawHeart(c, head.x + 17, head.y - 2 - rise * 26, 0.8f, rgb(255, 120, 160));
  }
  if (!bubble) return;
  if (pet.asleep) {
    c.setFont(font::title());
    c.setTextDatum(middle_center);
    for (int i = 0, phase = t / 500 % 4; i < phase; i++) {
      const char *z = i == 2 ? "Z" : "z";
      int zx = sideX + i * 7 * side, zy = head.y - i * 12;
      c.setTextColor(INK);
      c.drawString(z, zx + 1, zy + 1);
      c.setTextColor(TFT_WHITE);
      c.drawString(z, zx, zy);
    }
    return;
  }
  // A thought bubble, with little puffs from its head.
  int by = max(head.y - 14, 52);
  c.fillCircle(head.x + side * 18, head.y + 6, 3, INK), c.fillCircle(head.x + side * 18, head.y + 6, 2, TFT_WHITE);
  c.fillCircle(head.x + side * 26, head.y - 2, 4, INK), c.fillCircle(head.x + side * 26, head.y - 2, 3, TFT_WHITE);
  c.fillCircle(sideX, by, 15, INK);
  c.fillCircle(sideX, by, 14, TFT_WHITE);
  uint8_t mood = life::mood(pet, rules).id;
  if (touches.bubble && touches.bubble(c, mood, sideX, by)) return;
  if (need) {
    // The need's icon from its bar, at twice the size.
    static M5Canvas icon;
    constexpr uint16_t CLEAR = 0x0841;
    if (!icon.width()) icon.setColorDepth(16), icon.createSprite(20, 16);
    icon.fillSprite(CLEAR);
    need->need->icon(icon, 5, 5, need->need->color);
    icon.pushRotateZoomWithAA(&c, sideX, by, 0, 2, 2, CLEAR);
  } else drawHeart(c, sideX, by - 2, 1, rgb(230, 60, 80));  // sick: it needs looking after
}

void HomeLife::format(char *text, size_t size) const {
  const char *bubble = bubbleOf(needing());
  snprintf(text, size, "home x %d lift %d react %s bubble %s\n", x(), lift(),
           loving() ? "love" : bouncing() ? "bounce" : "-", bubble ? bubble : "-");
}

void formatHomeLife(char *text, size_t size) {
  if (shown) shown->format(text, size);
  else if (size) text[0] = 0;
}

}  // namespace stickpets
