// features/climb - ladder climb: climb mode, hook-switch interlock on the
// winch, manual and automatic climb, traverse along the bar. The winch is
// never driven down: a mechanical ratchet holds the robot with power off.
//
// Auto-climb (START in climb mode) is closed-loop where sensors are fitted:
//   SEAT      hook switch closed for AUTO_SEAT_MS in a row (the driver may still
//             nudge the robot); not seated within AUTO_SEAT_TIMEOUT_MS -> abort.
//             Skipped when the robot already hangs.
//   LIFT      winch until the top-of-lift switch closes (HAS_LIFT_LIMIT), or
//             AUTO_LIFT_MS of winch time (no switch, or as the limit if it never
//             closes). The winch pauses while the hook switch is open; open for
//             AUTO_HOOK_LOST_MS -> abort.
//   SETTLE    let the swing die down. IMU: yaw rate below SETTLE_RATE_DPS for
//             SETTLE_STILL_MS (at most AUTO_SETTLE_MAX_MS). No IMU: AUTO_SETTLE_MS.
//   TRAVERSE  AUTO_TRAVERSE_MS of traverse time, or until the bar-end switch
//             closes (HAS_TRAVERSE_END) or the bar mark is reached (HAS_BAR_MARK). Pauses while the hook switch is
//             open or (IMU) the robot twists faster than TRAVERSE_PAUSE_DPS.
//   DONE      short rumble. An abort gives a long rumble and a log line.
// Without hook switch and IMU this is the plain timed sequence.
// Manual winch / traverse input, leaving climb mode, failsafe and the match
// end cancel it; START again continues from where the robot is.
//
// Top-of-lift switch (HAS_LIFT_LIMIT, hal_liftLimit()): the winch stops when it
// closes, by hand (D-pad UP) and in auto LIFT, so it never stalls against the
// top stop. Read only in climb mode; closed while the robot is still on the
// floor = stuck switch: logged once and ignored until it opens.
// No top switch (HAS_LIFT_LIMIT 0): manual soft cap. D-pad UP stops once the winch
// has run MANUAL_LIFT_CAP_MS in this match (auto-climb included: the robot is surely
// at the top stop, where the MG996R would stall); after that each new press of UP
// winches one MANUAL_LIFT_BURST_MS burst. Logged once. Auto-climb is not affected
// (AUTO_LIFT_MS already ends its lift).
// Bar-end switch (HAS_TRAVERSE_END, hal_traverseEnd()): a lever ahead of the
// traverse wheel that closes at the far (Water) end of the bar. Traversing
// towards the end (RIGHT, +) stops while it is closed, by hand and in auto
// TRAVERSE, which then ends (done). Backing off (LEFT) still works. Same rules
// as the top switch: climb mode only, ignored while stuck closed on the floor.
//
// Winch stall (HAS_POWER_MONITOR, hal_currentA()): once the robot hangs, total
// current above WINCH_STALL_A for WINCH_STALL_MS while the winch runs = stalled at
// the top stop: the winch stops like at the top switch (logged once), until UP is
// pressed again or auto-climb starts; in auto LIFT it ends the lift.
// Bar mark (HAS_BAR_MARK, hal_barMark()): an IR sensor on the hook carriage sees a
// tape mark on the bar just inside Water. Reached while traversing towards the end:
// inWater(), a short buzz, and auto TRAVERSE ends (done). Reached while backing
// off: back in Land. Not saved: after a restart auto TRAVERSE runs on its timer.
//
// Hanging survives a board restart: the first time lifted() becomes true a
// small record is saved next to the match timer (NV_CLIMB_ADDR). When the match
// resumes after a restart, resume() turns climb mode on and counts the lift as
// done (with HAS_LIFT_LIMIT: only the lockout, so auto-climb lifts on to the top
// switch), so the drive stays locked. The height itself is not saved.
// match::forget() erases the record.
#pragma once
#include "../../core/feature.h"

namespace climb {
enum Phase : uint8_t { IDLE, SEAT, LIFT, SETTLE, TRAVERSE, DONE };
void reset(const cfg::Profile& pf);
void update(const Cmd& c, const Tick& t);
void stop();
bool mode();
bool lifted();                  // wheels have left the floor: drive must stay off
uint8_t phase();                // auto-climb Phase (IDLE when not running)
bool atTop();                   // top-of-lift switch closed (HAS_LIFT_LIMIT), last tick
bool atEnd();                   // bar-end switch closed (HAS_TRAVERSE_END), last tick
bool capped();                  // no top switch: MANUAL_LIFT_CAP_MS of winch time reached (UP in bursts only)
bool stalled();                 // power monitor: winch stalled, stopped until UP is pressed again (HAS_POWER_MONITOR)
bool inWater();                 // bar mark crossed towards the bar end: hook in Water (HAS_BAR_MARK)
bool running();                 // SEAT, LIFT, SETTLE or TRAVERSE
uint8_t rumble(uint32_t now);   // short buzz when auto-climb is done, long one when it aborts
bool resume();                  // at boot, match resumed: restore "hanging" if it was saved; true if so
// Lift time trim from the settings menu (ms, added to AUTO_LIFT_MS and MANUAL_LIFT_CAP_MS).
// Kept across reset(); robot.cpp loads it from EEPROM at start-up and saves it.
void setLiftTrim(int16_t ms);   // clamped to +-MENU_LIFT_MAX_MS
int16_t liftTrim();
uint16_t liftMs();              // AUTO_LIFT_MS + trim
}
