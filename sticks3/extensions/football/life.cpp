#include "creature.h"

#include "life/store.h"

namespace {
using namespace life;

constexpr uint16_t ENERGY = rgb(255, 203, 92), SKILL = rgb(130, 233, 209), SPIRIT = rgb(255, 157, 179);

const Need NEEDS[] = {
  // Saved in this order. Decay rates are hourly; Rest is an immediate boost, not a sleep mode.
  {T("Energy"), football::energyIcon, ENERGY, &Pet::energy, 74, BEFORE_SLEEP, {2.5f, 2.5f},   25, {}, {}},
  {T("Skill"),  football::skillIcon,  SKILL,  &Pet::skill,  60, BEFORE_SLEEP, {1, 1},         25, {}, {}},
  {T("Spirit"), football::spiritIcon, SPIRIT, &Pet::spirit, 66, BEFORE_SLEEP, {1.75f, 1.75f}, 25, {}, {}},
};
constexpr int NEED_COUNT = sizeof NEEDS / sizeof NEEDS[0];
static_assert(NEED_COUNT <= LifeSave::NEED_SLOTS, "too many needs for this save");

const MoodRule MOODS[] = {
  {{TIRED, T("Need a rest!")},   &NEEDS[0]},
  {{RUSTY, T("Time to train?")}, &NEEDS[1]},
  {{FLAT,  T("Cheer for me?")},  &NEEDS[2]},
};
const MoodInfo READY_MOOD = {READY, T("Match ready!")};
const AgeStage STAGES[] = {{T("Egg"), 0}, {T("Rookie"), 0}, {T("Striker"), 1}, {T("Adult"), 2}};
const AdultForm FORMS[] = {
  {T("Adult"), "", 0},  // form 0 is reserved for a plain adult
  {T("Legend"), T("Legend"), 0.68f},
  {T("Pro"), T("Pro"), 0.40f},
  {T("Free-styler"), T("Free-styler"), 0},
};
float Pet::*const CARE[] = {&Pet::energy, &Pet::skill, &Pet::spirit};

PetSave saves;
struct Best { uint16_t version = 1, penalty = 0, keepy = 0; };
}  // namespace

const life::Rules rules = {
  NEEDS, NEED_COUNT, MOODS, sizeof MOODS / sizeof MOODS[0], READY_MOOD,
  STAGES, sizeof STAGES / sizeof STAGES[0], FORMS, sizeof FORMS / sizeof FORMS[0],
  nullptr, 0, nullptr, 0, CARE, sizeof CARE / sizeof CARE[0],
};

void Pet::save() {
  Preferences prefs;
  if (!prefs.begin(SAVE_SPACE, false)) return;
  Best best;
  best.penalty = bestPenalty;
  best.keepy = bestKeepy;
  const life::Extra records[] = {life::extra("best", best)};
  saves.save(prefs, life::Snapshot::from(*this, rules), records, sizeof records / sizeof records[0]);
  prefs.end();
}

bool Pet::load() {
  Preferences prefs;
  if (!prefs.begin(SAVE_SPACE, true)) return false;
  life::Snapshot snapshot{};
  Best best;
  const life::Extra records[] = {life::extra("best", best)};
  bool loaded = saves.load(prefs, snapshot, records, sizeof records / sizeof records[0]);
  prefs.end();
  if (!loaded) return false;
  snapshot.apply(*this, rules);
  bestPenalty = best.penalty;
  bestKeepy = best.keepy;
  return true;
}
