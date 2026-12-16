// features/chute - aims the release chute (HAS_CHUTE_TILT). No motor of its own:
// past its open position the hopper gate servo (S3) tilts the chute through a link
// (docs/layout.md section 5), so the gate's open angle is the chute's aim.
// While the robot stands still (left stick centred), the right stick's Y axis moves
// the aim: up = chute lip higher, balls fly further; down = lip lower, nearer. The
// aim is kept until changed (a new match starts at GATE_OPEN, the chute as designed).
// While moving, the right stick only turns the robot, as before.
// The R3 approach macro always releases at GATE_OPEN: its release distances are
// measured for the chute as designed.
#pragma once
#include "../../core/feature.h"

namespace chute {
void  reset(const cfg::Profile& pf);
void  update(const Cmd& c, const Tick& t);
void  stop();
float aim();          // gate angle the chute is aimed at (GATE_OPEN without HAS_CHUTE_TILT)
float openAngle();    // gate angle for a release now: aim(), or GATE_OPEN while the approach macro runs
}
