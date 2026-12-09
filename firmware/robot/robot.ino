// Competition robot firmware - Arduino Mega 2560 (default) or ThingBot.
//
// Layout (feature-driven):
//   config.h                  QUICK CONFIG: board, fitted parts, all tuning
//   src/core/                 controls (PS2 map), robot loop, safety rules
//   src/features/drive/       mecanum drive
//   src/features/intake/      roller, hopper gate, colour sorting
//   src/features/arm/         flag arm
//   src/features/climb/       ladder climb
//   src/features/match/       timer, profiles, rumble
//   src/hal/hal.h             common hardware interface (11 functions)
//   src/hal/hal_common.cpp    shared drivers: PS2, H-bridge, servos, colour sensor
//   src/hal/boards/           one file per board: a pin table, or an adapter
//                             (custom.cpp) around a board's own code
//
// Libraries (Arduino Library Manager):
//   - PS2X_lib (Bill Porter)        - install from GitHub zip if not listed
//   - Adafruit TCS34725             - only if HAS_COLOUR_SENSOR = 1
//   - VL53L0X (Pololu)              - only if HAS_DISTANCE = 1
#include <stdio.h>
#include "config.h"
#include "src/hal/hal.h"
#include "src/core/robot.h"

static uint32_t lastLoop, lastPrint;

void setup() {
  hal_begin();
  robot_begin();
}

void loop() {
  uint32_t now = hal_millis();
  if (now - lastLoop < cfg::LOOP_MS) return;
  lastLoop = now;

  Pad pad = {};
  bool ok = hal_readPad(pad);
  robot_step(pad, ok, now);

#if DEBUG_SERIAL
  if (now - lastPrint >= 500) {
    lastPrint = now;
    const Status& s = robot_status();
    char buf[112];
    snprintf(buf, sizeof buf, "pad=%d fs=%d t=%d hop=%d(or%d gr%d) tgt=%s sort=%d arm=%d climb=%d lift=%d P%d",
             s.padOk, s.failsafe, (int)s.secondsLeft, s.hopper, s.nOrange, s.nGreen,
             s.targetOrange ? "OR" : "GR", s.sortAtIntake, (int)s.armDeg, s.climbMode, s.lifted, s.profile);
    hal_log(buf);
  }
#endif
}
