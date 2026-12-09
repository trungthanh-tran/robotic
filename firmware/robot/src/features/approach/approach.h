// features/approach - mountain release macro with the front distance sensor
// (HAS_DISTANCE). While the driver holds R3 (dead-man), the robot drives
// straight at what the sensor sees, slows down, stops at the release distance
// and releases the target-colour balls through the intake's normal selective
// release. The driver aims the robot first; the macro only drives forward/back.
//   APPROACH -> HOLD (settle at the target) -> RELEASE -> DONE
// Slot steps (D-pad DOWN while R3 is held, before the release): one ball from
// APPROACH_SLOT1_MM (lands in Slot 1), one from APPROACH_SLOT2_MM (Slot 2),
// the rest from APPROACH_TARGET_MM (Slot 3), so the mountain qualifies for the
// 40-point flag. Each step is APPROACH -> HOLD -> RELEASE of one ball.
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
uint8_t slot();                       // slot the current step aims at (1..3), 0 when not active
uint8_t rumble(uint32_t now);         // short buzz when the macro finishes
}
