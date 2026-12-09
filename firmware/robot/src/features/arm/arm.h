// features/arm - flag arm: presets (up / plant / stow), rate limit so the
// flag does not swing, and fine trim at the plant position.
#pragma once
#include "../../core/robot.h"

namespace arm {
void reset();
void update(const Cmd& c, float dt);
void hold();          // keep the current angle (match over, failsafe)
float angle();
}
