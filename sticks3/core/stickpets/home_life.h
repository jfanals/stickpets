#pragma once

// A pet's life on its home screen: it wanders about and hops as it goes, slides when the stick is
// tilted, loves a press of A (hearts, a chirp and a cuddle), bounces on a shake, blinks, and shows what it needs in a
// thought bubble (Zzz while it sleeps, flies while it's messy). Guidelines, not rules: switch any part off in HomeTouches,
// give it your own, or leave HomeLife out and animate the pet yourself.
//
//   stickpets::HomeLife life(pet, rules, {...});   // beside the pet's home scene
//   update(): life.update(dt);                     // first, before the scene reads the buttons
//   draw():   drawPet(c, life.x(), FOOT - life.lift(), ..., life.blinking());  // the pet's own art, where life says
//             life.draw(c, FOOT);                  // hearts, the bubble, Zzz and flies, around the pet's head anchor
//
// A and the shake count only on the home screen with its menu closed and the pet awake: waking up stays the pet's.

#include "../engine/ui.h"
#include "../life/rules.h"
#include "../sound.h"

struct Pet;

namespace stickpets {

void cuddle();  // the default love and bounce: reward(Reward::FUN, 2)

// What HomeLife does for a pet, each part on by default.
struct HomeTouches {
  int left = 35, right = W - 35;  // where the pet's middle may go
  float hop = 6;  // how high it hops as it moves; 0 walks along the ground (waddle with walk())
  bool wander = true, slide = true, blink = true, hearts = true, bubbles = true;
  // What A and a shake do besides the hearts and the bounce; nullptr leaves that button to the pet.
  void (*love)() = cuddle, (*bounce)() = cuddle;
  const Note *loveSound = jingle::chirp, *bounceSound = jingle::jump;  // nullptr: silent
  // Draws the thought bubble's picture for a mood, centred on x, y. Return false for the default: the icon of the
  // mood's need, or a heart while the pet is sick.
  bool (*bubble)(M5Canvas &c, uint8_t mood, int x, int y) = nullptr;
  bool (*messy)() = nullptr;  // flies buzz round the pet while this is true
};

class HomeLife {
public:

  HomeLife(const Pet &pet, const life::Rules &rules, HomeTouches touches = {}) : touches(touches), pet(pet), rules(rules) {}
  HomeTouches touches;  // change them any time, e.g. room to move for each stage

  void update(float dt);
  void draw(M5Canvas &c, int foot) const;  // foot: the pet's ground line, as given to its art without lift()

  // What a press of A and a shake do: call them from your own controls too.
  void love();
  void bounce();
  void still();  // ends a reaction and lands where it is, e.g. as a nap starts (sleep does it by itself)

  int x() const { return int(petX); }
  int lift() const { return int(hop); }  // how far it is off the ground right now
  float squash() const { return squashed; }  // 0..0.6 as it lands from a bounce, for art that can squash
  float walk() const;  // -1..1, a step's sway while it moves, 0 when still
  int facing() const { return targetX > petX + 1 ? 1 : targetX < petX - 1 ? -1 : 0; }
  bool blinking() const;
  bool loving() const;  // the hearts are up: a good moment for its happiest face
  bool bouncing() const;
  bool showing() const;  // hearts, a thought bubble or Zzz are up: the pet may leave out its mood word meanwhile

  void format(char *text, size_t size) const;  // for /state, e.g. "home x 67 lift 0 react - bubble Food"

private:
  enum React : uint8_t { NONE, LOVE, BOUNCE };
  const life::MoodRule *needing() const;  // the mood rule behind the bubble, or nullptr
  const char *bubbleOf(const life::MoodRule *need) const;
  uint32_t nextRandom();

  const Pet &pet;
  const life::Rules &rules;
  float petX = W / 2, targetX = W / 2, hop = 0, squashed = 0;
  React react = NONE;
  unsigned long reactAt = 0, reactMs = 0, wanderFrom = 0, wanderMs = 0;  // elapsed times: safe when millis() wraps
  uint32_t seed = 2463534242u;  // its own numbers, so a game's random() draws are the same with or without it
};

// For /state: the home life drawn last, if any.
void formatHomeLife(char *text, size_t size);

}  // namespace stickpets
