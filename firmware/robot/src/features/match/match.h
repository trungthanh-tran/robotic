// features/match - match timer (starts on first input, stops everything at
// 3:00), quick-config profiles before the match, reset after the match, and
// controller rumble warnings.
#pragma once
#include "../../core/robot.h"
#include "../../../config.h"

namespace match {
enum State : uint8_t { WAIT, RUN, OVER };
void reset();
// Returns true if this tick was used for quick config (skip the features).
bool preMatch(const Pad& pad, const Cmd& c);
void update(const Cmd& c, uint32_t now);
bool resetRequested(const Pad& pad, uint32_t now);   // SELECT+START held after the match
State state();
float secondsLeft(uint32_t now);
uint8_t profile();
const cfg::Profile& currentProfile();
uint8_t rumble(uint32_t now, bool hopperFull);
}
