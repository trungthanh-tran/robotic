// features/climb - ladder climb: climb mode, hook-switch interlock on the
// winch, manual and automatic climb, traverse along the bar. The winch is
// never driven down: a mechanical ratchet holds the robot with power off.
#pragma once
#include "../../core/feature.h"

namespace climb {
void reset(const cfg::Profile& pf);
void update(const Cmd& c, const Tick& t);
void stop();
bool mode();
bool lifted();     // wheels have left the floor: drive must stay off
}
