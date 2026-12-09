#include "drive.h"
#include "../arm/arm.h"
#include "../climb/climb.h"
#include <math.h>

namespace drive {
static float w4[4];

void reset(const cfg::Profile&) { for (float& w : w4) w = 0; }

void stop() {
  for (uint8_t i = 0; i < 4; i++) { w4[i] = 0; hal_motor((Motor)i, 0); }
}

void update(const Cmd& c, const Tick& tk) {
  const cfg::Profile& pf = *tk.profile;
  float dt = tk.dt, armDeg = arm::angle();
  bool locked = climb::lifted();
  float s = (c.precision ? cfg::PRECISION : 1.0f) * pf.speed;
  if (armDeg < cfg::ARM_LOWERED && s > cfg::ARM_DOWN_CAP) s = cfg::ARM_DOWN_CAP;
  float vx = c.vx * s, vy = c.vy * s, w = c.w * s;
  // X-pattern mecanum: FL, FR, RL, RR
  float t[4] = { vx + vy + w, vx - vy - w, vx - vy + w, vx + vy - w };
  float m = 1;
  for (float v : t) if (fabsf(v) > m) m = fabsf(v);
  float a = 1 - expf(-dt / pf.rampTau);
  for (uint8_t i = 0; i < 4; i++) {
    float target = locked ? 0 : t[i] / m;
    w4[i] += (target - w4[i]) * a;
    if (locked) w4[i] = 0;
    hal_motor((Motor)i, w4[i]);
  }
}

float wheel(uint8_t i) { return w4[i]; }
}
