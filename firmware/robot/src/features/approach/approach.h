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
// Line sensors (HAS_LINE_SENSORS, two IR sensors under the front corners):
//  - no distance target (no sensor, or nothing in range): creep forward at
//    LINE_CREEP until both sensors see the line, squaring up on it, then release;
//  - with a distance target: square up on the line when it is crossed within
//    LINE_SQUARE_RANGE_MM of the mountain, then go on to the release distance.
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
bool    onLine();                     // active and driving by the line sensors (no distance target)
uint8_t rumble(uint32_t now);         // short buzz when the macro finishes
// Release distance trim from the settings menu (mm, added to every release distance).
// Kept across reset(); robot.cpp loads it from EEPROM at start-up and saves it.
void    setDistTrim(int8_t mm);       // clamped to +-MENU_DIST_MAX_MM
int8_t  distTrim();
int16_t releaseMm();                  // APPROACH_TARGET_MM + trim (Slot 3 release distance)
}
