// features/heading - IMU driver aids (HAS_IMU): field-oriented drive and
// heading hold. An assist: it rewrites the driver's vx / vy / w before any
// feature runs. Without an IMU (or after it is lost) the command passes
// through unchanged: plain robot-oriented drive.
//
//   field-oriented (L3 toggles): the stick is relative to the field, not the
//     robot: stick forward always drives away from the driver. "Forward" is the
//     heading at the first driver input after a reset (match start), or when
//     D-pad RIGHT is pressed.
//   heading hold: while the robot translates and the driver gives no rotation,
//     a P+D term on w keeps the heading it had when rotation stopped (captured
//     HOLD_SETTLE_MS later). Off with the stick centred (no creep), in climb
//     mode, while hanging and while the approach macro (R3) drives.
#pragma once
#include "../../core/feature.h"

namespace heading {
void reset(const cfg::Profile& pf);
void assist(Cmd& c, const Tick& t);
void update(const Cmd& c, const Tick& t);   // nothing to drive: all work is in assist()
void stop();
bool ok();              // IMU fitted and giving readings
bool fieldOriented();   // field-oriented drive is on (and working)
bool holding();         // heading hold is correcting this tick
float relDeg();         // heading relative to field "forward", -180..180 (0 if no IMU)
}
