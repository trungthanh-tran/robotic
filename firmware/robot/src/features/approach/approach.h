// features/approach - mountain release macro with the front distance sensor
// (HAS_DISTANCE). While the driver holds R3 (dead-man), the robot drives
// straight at what the sensor sees, slows down, stops at the release distance
// and releases the target-colour balls through the intake's normal selective
// release. The driver aims the robot first; the macro only drives forward/back.
//   APPROACH -> HOLD (settle at the target) -> RELEASE -> DONE
// Cancel: let go of R3, or move a stick hard. Blocked in climb mode, with the
// arm lowered, without a sensor or with nothing in range. Every phase is timed.
#pragma once
#include "../../core/feature.h"

namespace approach {
enum Phase : uint8_t { IDLE, APPROACH, HOLD, RELEASE, DONE };
void reset(const cfg::Profile& pf);
void assist(Cmd& c, const Tick& t);   // overrides drive and release while active
void update(const Cmd& c, const Tick& t);
void stop();
uint8_t phase();                      // Phase
bool    active();                     // APPROACH, HOLD or RELEASE
uint8_t rumble(uint32_t now);         // short buzz when the macro finishes
}
