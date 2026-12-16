// core/robot.h - the controller's commands and the robot's status, shared by
// every feature, plus the entry points the sketch calls.
#pragma once
#include "../hal/hal.h"

// What the driver asked for this tick, decoded from the gamepad (controls.cpp).
// The simulator builds the same struct from keyboard / gamepad input.
struct Cmd {
  float vx, vy, w;          // drive, -1..1 (vx forward, vy right, w clockwise)
  bool precision;           // L1
  bool intakeToggle;        // R1 pressed
  bool release;             // R2 held: release TARGET-colour balls only
  bool purge;               // L2 held alone: release WRONG-colour balls only
  bool releaseAll;          // START pressed (normal mode): all target balls
  bool spit;                // SQUARE held: reverse roller, no sorting
  bool targetToggle;        // SELECT pressed (normal mode)
  bool sortToggle;          // D-pad LEFT pressed: sort at intake on/off
  bool armUp, armPlant, armStow;  // TRIANGLE / CROSS / CIRCLE pressed
  int8_t armTrim;           // D-pad up/down pressed: +1 / -1 (normal mode)
  bool climbToggle;         // L2+R2 together, or SELECT in climb mode
  bool winchUp;             // D-pad up held (climb mode)
  int8_t traverse;          // D-pad right/left held: +1 / -1 (climb mode)
  bool autoClimb;           // START pressed (climb mode)
  bool fieldToggle;         // L3 pressed: field-oriented drive on/off (heading feature)
  bool headingZero;         // D-pad RIGHT pressed (normal mode): "robot now faces forward"
  bool approach;            // R3 held: auto-approach the mountain and release (approach feature)
  bool slotSteps;           // D-pad DOWN pressed while R3 is held: one ball each to Slot 1, 2, the rest to 3
  float aim;                // right stick Y while the left stick is centred (robot still), normal mode: chute aim -1..1
  bool anyInput;            // any stick or button: starts the match timer
};

struct Status {
  bool  padOk, failsafe, matchRunning, matchOver, resumed, climbMode, lifted, targetOrange, sortAtIntake;
  uint8_t hopper, nOrange, nGreen, profile;   // what the robot believes is in the hopper
  int8_t countOff;                            // last count check at release / beam: counted - real (0 = right)
  bool  countUnknown;                         // the robot cannot count (no colour sensor or lost, no beam): "hop ?"
  bool  colourUnknown;                        // the total is known (beam) but not the colours: "or? gr?"
  float armDeg, secondsLeft;
  float chuteAim;                             // gate angle the chute is aimed at (features/chute; GATE_OPEN = as designed)
  uint8_t approachPhase;                      // approach::Phase (0 = idle)
  uint8_t approachSlot;                       // mountain slot the approach aims at (1..3), 0 = idle
  uint8_t climbPhase;                         // climb::Phase: auto-climb (0 = idle)
  bool  liftTop;                              // top-of-lift switch closed (HAS_LIFT_LIMIT)
  bool  barEnd;                               // bar-end switch closed (HAS_TRAVERSE_END)
  bool  liftCap;                              // no top switch: manual lift time cap reached (UP in bursts)
  bool  winchStall;                           // power monitor: winch stalled, stopped (HAS_POWER_MONITOR)
  bool  inWater;                              // bar mark crossed: hook in Water (HAS_BAR_MARK)
  float amps;                                 // total current, A (power monitor); NAN if not fitted
  float wheel[4];
  bool  fieldOriented, headingHold;           // heading feature (IMU)
  bool  imuOk;                                // IMU fitted and giving readings
  uint8_t menuItem;                           // settings menu item shown (menu::Item, 0 = closed)
  int16_t releaseMm;                          // Slot 3 release distance with the menu trim (approach::releaseMm)
  int8_t  distTrim;                           // ... the trim, mm
  uint16_t liftMs;                            // auto-climb lift time with the menu trim (climb::liftMs)
  int16_t liftTrim;                           // ... the trim, ms
  float battVolts;                            // battery voltage, < 0 if not measured (no divider / board without input)
  bool  battLow;                              // measured and below BATT_WARN_V
};

Cmd  decodePad(const Pad& pad, uint16_t prevHeld, bool climbMode);   // controls.cpp
// On-board menu button (hal_menuButton), debounced: short press on release, long press once while held.
enum MenuPress : uint8_t { PRESS_NONE, PRESS_SHORT, PRESS_LONG };
MenuPress decodeMenuButton(bool down, bool enabled, uint32_t now);   // controls.cpp
void robot_begin();
void robot_step(const Pad& pad, bool padOk, uint32_t now);
const Status& robot_status();
void statusLine(const Status& s, uint8_t row, char* out, uint8_t size);   // status screen text (robot.cpp)
void robot_reset();   // new match

// small shared helpers
inline float clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }
