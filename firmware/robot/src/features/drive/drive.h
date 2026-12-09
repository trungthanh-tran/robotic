// features/drive - mecanum drive with deadzone, ramp, precision mode,
// speed cap while the arm is lowered, and a lockout while hanging.
#pragma once
#include "../../core/robot.h"
#include "../../../config.h"

namespace drive {
void reset();
void update(const Cmd& c, float dt, const cfg::Profile& pf, float armDeg, bool locked);
void stop();
float wheel(uint8_t i);
}
