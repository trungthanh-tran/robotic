#include "chute.h"
#include "../approach/approach.h"

namespace chute {
static float aimDeg = cfg::GATE_OPEN;

void reset(const cfg::Profile&) { aimDeg = cfg::GATE_OPEN; }
void stop() {}                       // the gate servo belongs to the intake; nothing to switch off
float aim() { return aimDeg; }
float openAngle() { return (HAS_CHUTE_TILT && !approach::active()) ? aimDeg : cfg::GATE_OPEN; }

void update(const Cmd& c, const Tick& t) {
#if HAS_CHUTE_TILT
  if (c.aim == 0) return;
  aimDeg -= c.aim * cfg::CHUTE_AIM_DPS * t.dt;   // stick up = less gate angle = chute flatter, lip higher, further
  if (aimDeg < cfg::CHUTE_AIM_MIN) aimDeg = cfg::CHUTE_AIM_MIN;
  if (aimDeg > cfg::CHUTE_AIM_MAX) aimDeg = cfg::CHUTE_AIM_MAX;
#else
  (void)c; (void)t;
#endif
}
}
