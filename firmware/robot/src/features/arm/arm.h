// features/arm - flag arm: presets (up / plant / stow), rate limit so the
// flag does not swing, and fine trim at the plant position.
#pragma once
#include "../../core/feature.h"

namespace arm {
void reset(const cfg::Profile& pf);
void update(const Cmd& c, const Tick& t);
void stop();          // keep the current angle (match over, failsafe)
float angle();
}
