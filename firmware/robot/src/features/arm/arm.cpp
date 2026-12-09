#include "arm.h"
#include "../../../config.h"
#include <math.h>

namespace arm {
static float target = cfg::ARM_UP, now_ = cfg::ARM_UP, trim;

void reset(const cfg::Profile&) { target = now_ = cfg::ARM_UP; trim = 0; }
void stop() { hal_servoAngle(S_ARM, now_); }
float angle() { return now_; }

void update(const Cmd& c, const Tick& t) {
  float dt = t.dt;
  if (c.armUp)    target = cfg::ARM_UP;
  if (c.armStow)  target = cfg::ARM_STOW;
  if (c.armPlant) { target = cfg::ARM_PLANT; trim = 0; }
  if (c.armTrim && fabsf(target - (cfg::ARM_PLANT + trim)) < 0.01f) {
    trim = clampf(trim + c.armTrim * cfg::ARM_TRIM_DEG, -cfg::ARM_TRIM_MAX, cfg::ARM_TRIM_MAX);
    target = cfg::ARM_PLANT + trim;
  }
  float step = cfg::ARM_RATE_DPS * dt;
  now_ += clampf(target - now_, -step, step);
  hal_servoAngle(S_ARM, now_);
}
}
