// features/drive - mecanum drive (or plain wheels, skid steer: HAS_MECANUM 0) with deadzone, ramp, precision mode,
// speed cap while the arm is lowered, and a lockout while hanging.
#pragma once
#include "../../core/feature.h"

namespace drive {
void reset(const cfg::Profile& pf);
void update(const Cmd& c, const Tick& t);   // speed cap from the arm, locked while hanging
void stop();
float wheel(uint8_t i);
}
