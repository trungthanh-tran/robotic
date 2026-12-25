// config.h - QUICK CONFIG. Board choice, fitted hardware and every tuning
// value, grouped by feature. This is the only file most teams need to edit.
//
// Boards: every board implements the Board interface (src/hal/board.h).
//   Plain pins (any Arduino, ThingBot):  a pin table, see src/hal/boards/mega.cpp
//   Some parts via a vendor library:     subclass PinTableBoard, override those parts
//   Board with its own code / library:   subclass Board, see src/hal/boards/custom.cpp
// To add a board: copy a board file, give it a new number below, select it here.
// No file outside src/hal/ changes.
//
// The browser simulator copies these values into the `cfg` object at the top
// of its program. Keep the two in sync when you tune.
#pragma once
#include <stdint.h>

#define FW_VERSION "0.3.0"   // keep in step with /VERSION and CHANGELOG.md

#define BOARD_MEGA     1   // Arduino Mega 2560 + 2x TB6612FNG + PS2 receiver
#define BOARD_THINGBOT 2   // ThingBot: ESP32-C3 + PCA9685 (required at the National Final), see boards/thingbot.cpp
#define BOARD_CUSTOM   3   // any board, through its own code (boards/custom.cpp)
// your own boards: 10 and up, e.g.  #define BOARD_THINGBOT_V2 10

#ifndef BOARD
#define BOARD BOARD_MEGA
#endif

// ---- Optional hardware (set to 0 if not fitted) ---------------------------
#ifndef HAS_COLOUR_SENSOR
#define HAS_COLOUR_SENSOR 1   // TCS34725 at the intake throat (I2C)
#endif
#ifndef HAS_MECANUM
#define HAS_MECANUM       0   // 0 = 4 plain driven wheels, skid steer (no sideways drive); 1 = 4 mecanum wheels (drives sideways)
#endif
#ifndef HAS_HOOK_SWITCH
#define HAS_HOOK_SWITCH   1   // microswitch inside the climb hook
#endif
#ifndef HAS_LIFT_LIMIT
#define HAS_LIFT_LIMIT    0   // microswitch at the top of the lift: the winch stops there (no stall)
#endif
#ifndef HAS_TRAVERSE_END
#define HAS_TRAVERSE_END  0   // lever switch at the traverse wheel: stops the traverse at the far end of the bar
#endif
#ifndef HAS_HOPPER_BEAM
#define HAS_HOPPER_BEAM   0   // IR break-beam at the hopper entrance: exact ball count
#endif
#ifndef HAS_IMU
#define HAS_IMU           0   // yaw sensor (e.g. MPU6050 / BNO055): field-oriented drive, heading hold
#endif
#ifndef HAS_DISTANCE
#define HAS_DISTANCE      0   // front distance sensor (e.g. VL53L0X): mountain approach macro
#endif
#ifndef HAS_LINE_SENSORS
#define HAS_LINE_SENSORS  0   // 2 IR line sensors under the front corners: R3 squares up on / drives to a line
#endif
#ifndef HAS_BATTERY_SENSE
#define HAS_BATTERY_SENSE 0   // Mega only: divider 20k/10k into A0 (ask BTC first)
#endif
#ifndef HAS_DISPLAY
#define HAS_DISPLAY       0   // I2C OLED 128x64 (SSD1306, 0x3C): status screen (ThingBot kits ship one)
#endif
#ifndef HAS_DISTANCE2
#define HAS_DISTANCE2     0   // second front VL53L0X beside the first: R3 turns square to the mountain (with HAS_DISTANCE)
#endif
#ifndef HAS_POWER_MONITOR
#define HAS_POWER_MONITOR 0   // INA219 on I2C: battery volts (ThingBot too) and current; a stalled winch stops
#endif
#ifndef HAS_CHUTE_TILT
#define HAS_CHUTE_TILT    0   // link from the gate servo that tilts the chute: right stick Y aims it while stopped
#endif
#ifndef HAS_BAR_MARK
#define HAS_BAR_MARK      0   // IR sensor on the hook over a tape mark on the bar: auto-climb stops in Water
#endif
#define DEBUG_SERIAL      1   // print status at 115200 baud
#define RESUME_MATCH_AFTER_RESET 1  // a board restart mid-match (brown-out) resumes the match timer

namespace cfg {

// ---- Loop -----------------------------------------------------------------
constexpr uint16_t LOOP_MS        = 20;    // 50 Hz control loop
constexpr uint16_t PAD_TIMEOUT_MS = 100;   // no PS2 packet -> stop everything
constexpr uint16_t SOFT_START_MS  = 300;   // outputs held off after power-up

// ---- Drive (mecanum X pattern, or plain wheels with HAS_MECANUM 0) ----------
constexpr float DEADZONE     = 0.08f;
constexpr float RAMP_TAU_S   = 0.20f;  // first-order ramp on wheel power
constexpr float PRECISION    = 0.30f;  // L1 held
constexpr float ARM_DOWN_CAP = 0.50f;  // speed cap while the arm is lowered
// Flip a wheel if it spins backwards on "forward". Order: FL, FR, RL, RR.
constexpr bool MOTOR_INVERT[4] = {false, true, false, true};

// ---- Arm (MG996R 180 deg) ---------------------------------------------------
constexpr float ARM_UP       = 90.0f;   // flag upright (starting pose)
constexpr float ARM_PLANT    = 21.0f;   // flag base over the summit hole
constexpr float ARM_STOW     = 110.0f;  // folded back, out of the way
constexpr float ARM_RATE_DPS = 60.0f;   // slow enough that the flag doesn't swing
constexpr float ARM_TRIM_DEG = 2.0f;    // D-pad step at PLANT
constexpr float ARM_TRIM_MAX = 12.0f;
constexpr float ARM_LOWERED  = 60.0f;   // below this the speed cap applies

// ---- Intake roller (SG90 360) + hopper gate (SG90 180) ---------------------
constexpr float   INTAKE_IN      = 1.0f;
constexpr float   INTAKE_RELEASE = -0.40f;  // gentle, Fire Zone has no walls
constexpr float   INTAKE_REJECT  = -1.0f;   // reverse: manual spit (square), jam clearing
// Reverse power for the automatic reject of a wrong-colour ball while collecting. Full power fires the ball
// ahead of the robot, which meets it again and pushes it on (in the simulator, about 500 mm/s at -1.0: that
// carries greens into the Fire Zones). Gentler (e.g. -0.5) drops it just in front. Measure on the robot: a
// rejected ball should travel less than 30 cm and still leave the intake every time (raise REJECT_MS if not).
constexpr float   INTAKE_SORT_REJECT = -1.0f;
static_assert(INTAKE_SORT_REJECT <= -0.3f && INTAKE_SORT_REJECT >= -1.0f, "INTAKE_SORT_REJECT: -1.0 .. -0.3 (too weak and the ball stays in)");
constexpr uint16_t REJECT_MS     = 300;     // spit a wrong-colour ball out of the mouth (once it is back down at the roller)
// Ball lift (docs/layout.md section 5): a belt from the intake roller up to the raised hopper. The roller
// servo drives the belt too (no motor of its own: all 5 servos are used), so the belt runs whenever the
// roller does, at the roller's power. The colour sensor sits at the top of the lift, where it meets the
// hopper and the chute. A wrong-colour ball must ride the belt all the way back down and out of the mouth
// before the roller pulls in again, or it comes straight back up: the automatic reject lasts
// REJECT_MS + BALL_LIFT_MM / (BALL_LIFT_MM_S x |INTAKE_SORT_REJECT|) (intake::sortRejectMs()).
// Measure BALL_LIFT_MM_S on the robot: time a ball from the mouth to the sensor at INTAKE_IN (1.0).
constexpr uint16_t BALL_LIFT_MM   = 210;    // belt path, intake mouth -> colour sensor; 0 = no lift (sensor at the mouth)
constexpr uint16_t BALL_LIFT_MM_S = 200;    // belt speed at full roller power (SG90 360 ~1.6 rev/s x 40 mm pulley)
static_assert(BALL_LIFT_MM == 0 || BALL_LIFT_MM_S >= 50, "BALL_LIFT_MM_S: at least 50 mm/s (or the reject never ends)");
constexpr uint8_t  HOPPER_CAP    = 12;
constexpr uint16_t RELEASE_MS_PER_BALL = 250;
constexpr float   GATE_CLOSED = 0.0f;
constexpr float   GATE_OPEN   = 70.0f;      // open, chute as designed (also the R3 macro's release angle)
// Chute aim (HAS_CHUTE_TILT, features/chute): the gate servo opens further (or less) to tilt the chute through a
// link, 0.5 deg of chute per deg of servo (docs/layout.md section 5). The gate itself is fully open from 45 deg.
// Right stick Y while the robot stands still moves the aim at CHUTE_AIM_DPS: up = lip higher, balls fly further.
constexpr float   CHUTE_AIM_MIN = 50.0f;    // lip highest (chute 10 deg flatter than designed)
constexpr float   CHUTE_AIM_MAX = 140.0f;   // lip lowest (chute 35 deg steeper)
constexpr float   CHUTE_AIM_DPS = 60.0f;    // servo deg/s at full stick
static_assert(CHUTE_AIM_MIN <= GATE_OPEN && GATE_OPEN <= CHUTE_AIM_MAX && CHUTE_AIM_MIN >= 45.0f, "chute aim range must hold GATE_OPEN, gate fully open from 45 deg");
// Selective release: each ball is fed to the colour sensor, then pushed out
// (wanted colour) or pulled back into the hopper (kept) for KEEP_MS.
constexpr uint16_t KEEP_MS         = 250;
constexpr float    INTAKE_KEEP     = 0.5f;  // gentle pull-back: too slow to grab floor balls
constexpr uint16_t FEED_TIMEOUT_MS = 900;   // no ball arrives: hopper is empty
constexpr uint16_t JAM_MS          = 1500;  // ball stuck at the sensor this long = jam
constexpr bool     SORT_AT_INTAKE  = true;  // start-up value; D-pad LEFT toggles
// Counting touching balls of the same colour (the sensor sees no gap between
// them): time one ball stays in front of the sensor while the roller pulls in
// at INTAKE_IN. Colour seen 1.5x this long = the next ball. 0 = off.
constexpr uint16_t BALL_PASS_MS    = 130;
// Measuring BALL_PASS_MS in the pit (docs/quick-config.md): 1 = log how long each
// lone ball (gap before and after) is seen at the sensor while the roller pulls in,
// with the median / min / max of the last BALL_PASS_LOG_N. Set BALL_PASS_MS to the
// median. No effect on the robot's behaviour; 0 for matches (saves RAM and log time).
#ifndef LOG_BALL_PASS
#define LOG_BALL_PASS 0
#endif
constexpr uint8_t  BALL_PASS_LOG_N = 9;

// ---- Colour classification (calibrate with LOG_COLOUR_RAW, docs/quick-config.md section 3)
// TCS34725 raw counts: clear c below BALL_MIN_CLEAR = no ball; r > g * ORANGE_R_OVER_G
// = orange; g > r * GREEN_G_OVER_R = green; anything else = unknown.
constexpr uint16_t BALL_MIN_CLEAR = 120;   // below this: no ball in the throat
constexpr float    ORANGE_R_OVER_G = 1.25f;
constexpr float    GREEN_G_OVER_R  = 1.05f;
// Calibration in the pit: 1 = log the raw r g b c, the ratios r/g and g/r and the
// result every COLOUR_LOG_MS (ball or not). 0 for matches (saves RAM and log time).
#ifndef LOG_COLOUR_RAW
#define LOG_COLOUR_RAW 0
#endif
constexpr uint16_t COLOUR_LOG_MS  = 500;
// Sensor health (docs/error-handling.md). The TCS34725 driver asks the chip every
// COLOUR_CHECK_MS whether it answers on I2C; COLOUR_FAIL_N failures in a row, or the
// same raw values for COLOUR_STUCK_MS, = sensor lost (hal_colourOk() false). The
// intake then sorts nothing and every release is the timed release of everything.
// Sorting comes back only when the sensor has worked COLOUR_RECOVER_MS in a row AND
// the hopper is known empty (a timed release finished, or a reset) with no ball
// pulled in since: a flickering sensor never switches modes mid-release.
constexpr uint16_t COLOUR_CHECK_MS   = 100;    // board driver
constexpr uint8_t  COLOUR_FAIL_N     = 3;      // board driver
constexpr uint16_t COLOUR_STUCK_MS   = 2000;   // board driver
constexpr uint16_t COLOUR_RECOVER_MS = 2000;   // intake

// ---- Hopper beam (HAS_HOPPER_BEAM) ---------------------------------------------
// Mount the beam about 12 mm off the ball centre line: two touching balls then
// leave an 8 mm gap and are counted as two.
constexpr bool HOPPER_BEAM_ACTIVE_LOW = true;   // receiver output LOW = beam broken (Adafruit-style)

// ---- Front distance sensor (HAS_DISTANCE) ------------------------------------
constexpr int16_t  DIST_MAX_MM = 2000;       // readings above this are "nothing in range"

// ---- Heading: field-oriented drive + heading hold (HAS_IMU) --------------------
// L3 toggles field-oriented drive; D-pad RIGHT sets "forward" (also set at the
// first driver input after a reset). Heading hold works while translating
// with no rotation input; never with the stick centred, in climb mode or hanging.
constexpr bool     FIELD_ORIENTED_AT_START = false;  // field-oriented drive on at match start
constexpr bool     HEADING_HOLD      = true;    // keep the heading while driving without rotation
constexpr float    HOLD_KP           = 0.02f;   // w per degree of heading error
constexpr float    HOLD_KD           = 0.001f;  // w per degree/second of turn rate (damping)
constexpr float    HOLD_MAX_W        = 0.35f;   // correction limit (w is -1..1)
constexpr float    HOLD_DEADBAND_DEG = 1.0f;    // smaller errors are ignored (no buzzing)
constexpr uint16_t HOLD_SETTLE_MS    = 300;     // after a turn: wait, then capture the heading to hold
// MPU6050 board driver: gyro bias is measured at power-up (robot must be still)
constexpr uint16_t IMU_CAL_MS        = 500;
constexpr bool     IMU_INVERT        = false;   // true if the IMU is mounted upside down

// ---- Approach: mountain release macro (HAS_DISTANCE) ---------------------------
// Hold R3: drive straight at what the front sensor sees, stop at the release
// distance, release the target colour, stop. Distances: sensor (front face) to wall.
constexpr int16_t  APPROACH_RANGE_MM   = 600;    // only start if something is nearer than this
constexpr int16_t  APPROACH_TARGET_MM  = 36;     // release distance: outlet over Slot 3 (simulator default ramp: Slot 3 at 10-61)
constexpr int16_t  APPROACH_TOL_MM     = 20;     // +- this counts as "at the target"
constexpr float    APPROACH_KP         = 0.003f; // drive power per mm of error (simulator sweep: sim/test/bench)
constexpr float    APPROACH_MAX        = 0.45f;  // speed cap: never hit the mountain hard (about 0.3 m/s)
constexpr float    APPROACH_MIN        = 0.15f;  // least power that still moves the robot (TT motors)
constexpr float    APPROACH_OVERRIDE   = 0.5f;   // a stick moved further than this cancels the macro
constexpr uint16_t APPROACH_SETTLE_MS  = 150;    // stand at the target this long before releasing (simulator sweep; check on the robot)
constexpr uint16_t APPROACH_TIMEOUT_MS = 4000;   // must reach the target (and settle) in this time
constexpr uint16_t APPROACH_LOST_MS    = 200;    // bad or out-of-range readings this long = target lost
constexpr uint16_t APPROACH_RELEASE_MS = 8000;   // release phase limit (12 balls at about 0.5 s)
// Slot steps (D-pad DOWN while R3 is held): a released ball lands further out on
// the stepped mountain the further the robot stands. One ball from SLOT1, one from
// SLOT2, the rest from APPROACH_TARGET_MM (Slot 3). Measure all three on the real
// mountain (simulator default ramp, sim/ramp.js, mountain steps measured on the organiser's 3D field model:
// Slot 3 10-61 mm, Slot 2 62-126 mm, decorative tier 127-172 mm, Slot 1 173-234 mm; a ball left on the
// decorative tier scores nothing, an orange there -3;
// the simulator's "Máng nhả" tab gives the ranges and suggested values for any chute design).
constexpr int16_t  APPROACH_SLOT2_MM    = 94;    // release distance for Slot 2
constexpr int16_t  APPROACH_SLOT1_MM    = 204;   // release distance for Slot 1 (past the decorative tier)
constexpr int16_t  APPROACH_STEP_TOL_MM = 10;    // +- for the one-ball steps (the slot bands are narrow)

// ---- Second front distance sensor (HAS_DISTANCE2, with HAS_DISTANCE) -----------
// A second VL53L0X beside the first, both facing forward about 120 mm apart (first =
// left, second = right). The difference of the two readings is how askew the robot
// stands to the mountain face: R3 turns until they match, and releases only then (a
// robot 5 degrees askew drops its balls one slot short). The distance used is the mean.
// Mega: the second sensor's XSHUT on pin 39; ThingBot: expander pin P4 (see firmware/README).
constexpr float    DIST2_KP          = 0.01f;    // turn power per mm of difference
constexpr float    DIST2_MAX_W       = 0.25f;    // turn power cap
constexpr int16_t  DIST2_TOL_MM      = 4;        // +- this difference counts as square (about 2 degrees at 120 mm)
constexpr int16_t  DIST2_MAX_SKEW_MM = 60;       // larger: one sensor looks past the mountain's edge: no turning, nearer reading

// ---- Line sensors (HAS_LINE_SENSORS) -----------------------------------------
// Two digital IR reflective sensors (TCRT5000-type modules) under the front
// corners, about 10 mm above the floor. "Sees the line" = over tape or a zone
// marking that differs from the bare floor; set the module's potentiometer on the field.
constexpr bool     LINE_ACTIVE_LOW       = true;   // module output LOW = sees the line (light tape on a dark floor)
constexpr float    LINE_CREEP            = 0.20f;  // R3 without a distance target: forward power until the line
constexpr uint16_t LINE_SQUARE_MS        = 1500;   // one sensor saw the line: the other must see it within this
constexpr int16_t  LINE_SQUARE_RANGE_MM  = 150;    // with a distance target: square up only this close to the mountain
// Squaring pivots about the sensor that saw the line first. LINE_PIVOT =
// (half wheelbase + half track) / (half the distance between the two sensors).
// Simulator: 198 / 100. Too much: the waiting corner backs off the line; too little: it creeps past.
constexpr float    LINE_PIVOT            = 2.0f;
// Boards without spare pins (ThingBot) read the two modules through a PCF8574
// I2C expander on the I2C port: module OUT -> expander pin, expander at LINE_EXP_ADDR.
constexpr uint8_t  LINE_EXP_ADDR         = 0x20;   // PCF8574 with A0..A2 to GND (PCF8574A: 0x38)
constexpr uint8_t  LINE_EXP_PIN[2]       = {0, 1}; // expander pins P0 = left, P1 = right

// ---- Climb (MG996R 360 winch + MG996R 360 traverse) ------------------------
constexpr float    WINCH_UP        = 1.0f;   // never driven down: ratchet holds
constexpr float    TRAVERSE_SPEED  = 0.8f;
// Drive lock: after LIFT_LOCKOUT_MS of winch time the robot counts as hanging (lifted()): drive
// locked, "hanging" saved, the winch no longer needs the hook switch. It must come BEFORE the
// wheels leave the floor (wheels driven in the air twist the robot on the hook). Measure: hook on
// the bar, tap UP in 50 ms steps and note the winch time when all four wheels are clear (T_OFF);
// set about T_OFF - 100. Simulator: wheels clear at 20 mm = 333 ms of winching.
constexpr uint16_t LIFT_LOCKOUT_MS = 250;    // winch time until the drive locks (just before the wheels leave the floor)
// Lift time: measure on the real robot. Hook on the bar, battery full, hold D-pad UP and time
// from the winch starting until the hook carriage reaches the top stop (T_TOP; video or a
// stopwatch, best of 3). Without the top switch: AUTO_LIFT_MS = T_TOP (shorter leaves the robot
// a little lower, longer stalls the winch at the top). With HAS_LIFT_LIMIT: T_TOP + 500 (only
// the limit if the switch fails). MANUAL_LIFT_CAP_MS follows (+ 1000). Placeholder: 2500, the
// same T_TOP as the simulator (150 mm at 60 mm/s).
constexpr uint16_t AUTO_LIFT_MS    = 2500;   // auto-climb: winch time (with HAS_LIFT_LIMIT: the limit if the switch never closes)
constexpr uint16_t AUTO_TRAVERSE_MS = 3000;  // auto-climb: traverse time (pauses are not counted; HAS_TRAVERSE_END / HAS_BAR_MARK may end it sooner)
// Bar mark (HAS_BAR_MARK): an IR reflective sensor on the hook carriage looks at the bar,
// over a tape mark stuck on the bar just inside Water (about 40 mm past the Land/Water
// line). Traversing towards the bar end, the mark means "hook in Water": auto-climb stops
// there; by hand the controller buzzes once. Tape at least 20 mm wide (one reading every 20 ms).
// Mega: pin 40; ThingBot: expander pin P5.
constexpr bool     BAR_MARK_ACTIVE_LOW = true;   // module output LOW = sees the mark (light tape on a dark bar)
// Auto-climb sensors: SEAT -> LIFT -> SETTLE -> TRAVERSE (see features/climb/climb.h).
// Hook switch (HAS_HOOK_SWITCH): confirms the hook is seated, aborts if it drops off.
constexpr uint16_t AUTO_SEAT_MS         = 150;   // hook switch closed this long in a row = seated, lift starts
constexpr uint16_t AUTO_SEAT_TIMEOUT_MS = 1500;  // not seated by then: abort ("hook not on the bar")
constexpr uint16_t AUTO_HOOK_LOST_MS    = 250;   // switch open this long during the climb: abort (shorter: winch/traverse pause)
// Swing (IMU yaw rate, HAS_IMU): traverse only once the robot hangs still.
constexpr uint16_t AUTO_SETTLE_MS       = 800;   // no IMU: wait this long after the lift
constexpr float    SETTLE_RATE_DPS      = 20.0f; // IMU: below this yaw rate the robot counts as still
constexpr uint16_t SETTLE_STILL_MS      = 300;   // ... for this long in a row
constexpr uint16_t AUTO_SETTLE_MAX_MS   = 2000;  // IMU: never wait longer than this (also the traverse pause limit)
constexpr float    TRAVERSE_PAUSE_DPS   = 60.0f; // IMU: traverse pauses while the robot twists faster than this
// Top-of-lift switch (HAS_LIFT_LIMIT): closes when the hook carriage reaches the top
// stop. The winch stops there (by hand and auto-climb); auto LIFT ends on it. Then set
// AUTO_LIFT_MS about 0.5 s above the measured time to the top: it only matters if the
// switch fails. Mega: LIFT_LIMIT_PIN in boards/mega.cpp. ThingBot: PCF8574 expander pin P2.
// No top switch (HAS_LIFT_LIMIT 0): manual soft cap. D-pad UP held at the top would stall
// the MG996R (about 2.5 A) until the driver lets go. Once the winch has run MANUAL_LIFT_CAP_MS
// in this match (auto-climb time included), UP stops; let go and press again for one more
// MANUAL_LIFT_BURST_MS each time (a robot that slipped can still lift itself back up).
// Never used with the top switch fitted (the switch is the proper stop).
constexpr uint16_t MANUAL_LIFT_CAP_MS   = AUTO_LIFT_MS + 1000;  // total winch time, then bursts only
constexpr uint16_t MANUAL_LIFT_BURST_MS = 300;                  // winch time per press after the cap
// Bar-end switch (HAS_TRAVERSE_END): a lever ahead of the traverse wheel that closes at
// the far (Water) end of the bar. Traversing towards it (RIGHT) stops there, auto TRAVERSE
// ends there (done). Mega: TRAVERSE_END_PIN in boards/mega.cpp. ThingBot: expander pin P3.

// ---- Match -------------------------------------------------------------------
constexpr uint16_t MATCH_S      = 180;  // 3:00
constexpr uint16_t WARN_CLIMB_S = 150;  // rumble at 0:30 left
constexpr uint16_t WARN_END_S   = 175;  // pulses from 0:05 left
constexpr uint16_t RESET_HOLD_MS = 2000; // SELECT+START held: reset the match (once the timer runs; before it START is quick config)
// Timer survives a restart: elapsed seconds are saved to EEPROM once per second
// while the match runs (about 180 one-byte writes per match; EEPROM lasts 100 000).
// After a restart the robot counts saved seconds + 1 s (the part of a second since the last
// write is unknown: count it all) + RESUME_GAP_MS, so it stops 0..1 s early, never late, as long
// as RESUME_GAP_MS is not shorter than the real restart. Measure it: from the moment power is
// cut mid-match to the 3 "resumed" rumble pulses (video), best of 3, take the LONGEST.
constexpr uint16_t RESUME_GAP_MS = 1000 + (HAS_IMU ? IMU_CAL_MS : 0); // board off at a restart (power dip + bootloader + start-up + IMU calibration)
constexpr uint16_t NV_MATCH_ADDR = 0;    // 3 bytes: magic, seconds, check
// "Robot hangs" survives a restart too: written once when the lift lockout is
// reached, erased with the timer. After a resume the drive stays locked.
constexpr uint16_t NV_CLIMB_ADDR = 3;    // 3 bytes: magic, hanging, check
// The driver's settings survive a restart too (profile, target colour, sort at intake):
// written when the match starts and when one changes, restored when the match resumes.
constexpr uint16_t NV_SETTINGS_ADDR = 6; // 3 bytes: magic, settings bits, check
// The hopper count survives a restart too (orange, green, total, intake on, count unknown):
// written while the match runs when it changes (a few dozen 2-byte writes per match, fewer
// than the timer's 180), restored when the match resumes. A missing or damaged record:
// count unknown ("hop ?") until a release finds the hopper empty.
constexpr uint16_t NV_HOPPER_ADDR = 9;   // 6 bytes: magic, orange, green, total, flags, check
// At most one hopper write per HOPPER_SAVE_MS. 0 = at every change: a ball counted just
// before a brown-out is kept (the e2e sower match lost one with 250). Raise it only if the
// EEPROM writes slow the loop down.
constexpr uint16_t HOPPER_SAVE_MS = 0;
// Trims set on the settings menu at the field (release distance, lift time) are kept
// for good, not just for one match: written when changed (before the match only),
// read at every start-up, never erased by match::forget(). Set them back to +0 on the menu.
constexpr uint16_t NV_TUNE_ADDR = 15;    // 4 bytes: magic, distance trim (mm), lift trim (steps), check

// ---- Status display (HAS_DISPLAY) ------------------------------------------------
// Four text rows: time left + match state + profile + target, hopper count, climb,
// IMU / field-oriented / approach. One row is sent every DISPLAY_MS (a full screen
// write would stall the 50 Hz loop), and the driver skips rows that did not change.
constexpr uint16_t DISPLAY_MS = 100;
constexpr uint8_t  DISPLAY_ADDR = 0x3C;  // SSD1306 I2C address (0x3D on some modules)
constexpr uint8_t  DISPLAY_COL_OFFSET = 0;  // 0 = SSD1306 (0.96"), 2 = SH1106 (1.3")

// ---- Settings menu (on-board button, before the match) ---------------------------
// ThingBot: button SW. Mega: MENU_PIN in boards/mega.cpp (none by default).
// Short press = next item (profile, target colour, sort at intake, release distance,
// lift time), long press = change it. Shown on status row 3. Ignored once the match runs.
// Release distance and lift time are trims on the values below, cycled +step ... +max,
// -max ... -step, 0 by long presses, and kept in EEPROM (NV_TUNE_ADDR) until set back to 0.
//   release distance: added to APPROACH_TARGET_MM, APPROACH_SLOT2_MM and APPROACH_SLOT1_MM
//                     (a sensor moved back or forth shifts all three); only with HAS_DISTANCE
//   lift time:        added to AUTO_LIFT_MS and MANUAL_LIFT_CAP_MS (measure T_TOP at the field)
constexpr uint16_t MENU_DEBOUNCE_MS = 40;     // the button must stay pressed / released this long
constexpr uint16_t MENU_LONG_MS     = 700;    // held this long = long press (change the value)
constexpr uint16_t MENU_SHOW_MS     = 15000;  // the menu closes this long after the last press
constexpr int8_t   MENU_DIST_STEP_MM = 5;     // release distance trim: step ...
constexpr int8_t   MENU_DIST_MAX_MM  = 25;    // ... and limit, +-mm
constexpr int16_t  MENU_LIFT_STEP_MS = 250;   // lift time trim: step ...
constexpr int16_t  MENU_LIFT_MAX_MS  = 1500;  // ... and limit, +-ms

// ---- Quick-config profiles ----------------------------------------------------
// Before the match (timer not started), hold START and press a face button:
//   TRIANGLE = 0, CIRCLE = 1, CROSS = 2, SQUARE = 3. Rumble confirms.
// Or with the settings menu (on-board button): long press on the profile item = next profile.
struct Profile { const char* name; float speed; float rampTau; bool targetOrange; bool sortAtIntake; };
constexpr Profile PROFILES[4] = {
  {"balanced",       1.00f, 0.20f, true,  true },   // default
  {"fire runner",    1.00f, 0.15f, true,  true },   // orange only, snappier
  {"mountain sower", 0.85f, 0.22f, false, false},   // collect all, release green
  {"rookie driver",  0.60f, 0.35f, true,  true },   // slower and smoother
};

// ---- Battery -------------------------------------------------------------------
// Measured only with a divider (Mega + HAS_BATTERY_SENSE). Below BATT_WARN_V: a rumble
// every 10 s during the match and "!" after the voltage on the status screen (row 1).
constexpr float BATT_WARN_V = 7.0f;
// The reading drops by up to a volt while the motors and servos pull hard. The robot
// uses a low-passed value (time constant BATT_FILTER_MS) so the screen and the warning
// do not flicker; "low" clears only above BATT_WARN_V + BATT_HYST_V.
constexpr uint16_t BATT_FILTER_MS = 3000;
constexpr float    BATT_HYST_V    = 0.1f;

// ---- Power monitor (HAS_POWER_MONITOR) -------------------------------------------
// INA219 module on the I2C bus, VIN+ / VIN- in series with the battery + lead: battery
// volts (the ThingBot has no battery input; on the Mega it replaces the A0 divider) and
// the robot's total current. Voltage only (VIN- to battery +, nothing in series) also
// works: the current then reads about 0 and the winch stall stop never trips.
constexpr uint8_t  POWER_MON_ADDR  = 0x41;   // A0 bridged: 0x40 is the ThingBot's PCA9685
constexpr float    POWER_SHUNT_OHM = 0.1f;   // R100 shunt on most modules: +-3.2 A
// Winch stall: an MG996R stalled at the top stop draws about 2.5 A and can brown the board
// out. Once the robot hangs (drive locked), total current above WINCH_STALL_A for
// WINCH_STALL_MS while the winch runs = stalled: the winch stops like at the top switch,
// until UP is pressed again (then it stops again if still stalled); auto-climb counts the lift as done.
constexpr float    WINCH_STALL_A   = 2.0f;
constexpr uint16_t WINCH_STALL_MS  = 300;

} // namespace cfg
