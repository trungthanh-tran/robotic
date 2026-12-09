// features/match - match timer (starts on first input, stops everything at
// 3:00), quick-config profiles before the match, reset after the match, and
// controller rumble warnings.
#pragma once
#include "../../core/robot.h"
#include "../../../config.h"

namespace match {
enum State : uint8_t { WAIT, RUN, OVER };
void reset();                 // back to WAIT (does not touch the saved timer)
void begin(uint32_t now);      // at boot: resume a match the board was running when it restarted
void forget();                 // erase the saved timer, "hanging", settings and hopper records (match reset or over)
bool resumed();                // this run of the match was resumed after a restart
// Returns true if this tick was used for quick config (skip the features);
// picked() is then the profile chosen this tick (-1: none), applied by the caller.
bool preMatch(const Pad& pad, const Cmd& c);
int8_t picked();
void setProfile(uint8_t p);    // quick config / settings menu: choose the profile (0..3)
void update(const Cmd& c, uint32_t now);
bool resetRequested(const Pad& pad, uint32_t now);   // SELECT+START held RESET_HOLD_MS
State state();
float secondsLeft(uint32_t now);
uint8_t profile();
const cfg::Profile& currentProfile();
uint8_t rumble(uint32_t now, bool hopperFull, bool battLow);   // battLow: filtered battery below BATT_WARN_V (robot.cpp)
}
