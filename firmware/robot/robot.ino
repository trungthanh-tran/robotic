// Competition robot firmware - Arduino Mega 2560 (default) or ThingBot (ESP32-C3).
//
// Layout (feature-driven):
//   config.h                  QUICK CONFIG: board, fitted parts, all tuning
//   src/core/                 controls (PS2 map), robot loop, safety rules, status screen text
//   src/features/heading/     IMU: field-oriented drive, heading hold (HAS_IMU)
//   src/features/approach/    R3 held: drive to the mountain and release (HAS_DISTANCE)
//   src/features/climb/       ladder climb, closed-loop auto-climb
//   src/features/arm/         flag arm
//   src/features/intake/      roller, hopper gate, colour sorting, ball count
//   src/features/drive/       mecanum drive
//   src/features/match/       timer (survives a restart), profiles, rumble
//   src/features/menu/        settings menu on the status screen (board button, before the match)
//   src/hal/hal.h             hardware interface the features use
//   src/hal/board.h           Board interface; hal_* forward to the selected board
//   src/hal/drivers/          part drivers: PS2, H-bridge, servo, TCS34725, MPU6050,
//                             VL53L0X, PCA9685, SSD1306 OLED, EEPROM
//   src/hal/boards/           one file per board: mega.cpp, thingbot.cpp, custom.cpp
//
// Libraries (Arduino Library Manager):
//   - PS2X_lib (Bill Porter)        - install from GitHub zip if not listed
//                                     (ThingBot / ESP32: a copy with ESP32 timing, see firmware/README.md)
//   - Adafruit TCS34725             - only if HAS_COLOUR_SENSOR = 1
//   - VL53L0X (Pololu)              - only if HAS_DISTANCE = 1
//   - ESP32Servo                    - only for ESP32 boards that drive servos from pins (not ThingBot)
//
// DEBUG_SERIAL prints one status line every 500 ms (115200 baud), e.g.
//   pad=1 fs=0 t=142 hop=5(or3 gr2) off=0 tgt=OR sort=1 arm=90 climb=1/3 lift=1 P0 imu=1 fo=0 hold=0 ap=0 bat=7.4 menu=0
// climb = climb mode / auto-climb phase (0 idle, 1 seat, 2 lift, 3 settle, 4 traverse, 5 done),
// imu = IMU working, fo = field-oriented drive, hold = heading hold correcting,
// ap = approach phase (0 idle, 1 approach, 2 hold, 3 release, 4 done),
// hop = ? when the robot cannot count (no colour sensor or it was lost, no beam), N(or? gr?) when
// only the beam total is known,
// off = last count check, counted - real (0 = right or not checked yet; see "count was N off"),
// bat = battery volts ("-" = not measured, "!" = below BATT_WARN_V),
// menu = settings menu item shown (0 closed, 1 profile, 2 target colour, 3 sort at intake).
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
    char buf[160], bat[16] = "-", hop[16] = "?";       // hop=? : the robot cannot count (no colour sensor / lost, no beam)
    if (!s.countUnknown) {
      if (s.colourUnknown) snprintf(hop, sizeof hop, "%d(or? gr?)", s.hopper);
      else snprintf(hop, sizeof hop, "%d(or%d gr%d)", s.hopper, s.nOrange, s.nGreen);
    }
    if (s.battVolts > 0) { int dv = (int)(s.battVolts * 10 + 0.5f); snprintf(bat, sizeof bat, "%d.%d%s", dv / 10, dv % 10, s.battLow ? "!" : ""); }
    snprintf(buf, sizeof buf, "pad=%d fs=%d t=%d hop=%s off=%d tgt=%s sort=%d arm=%d climb=%d/%d lift=%d P%d imu=%d fo=%d hold=%d ap=%d bat=%s menu=%d",
             s.padOk, s.failsafe, (int)s.secondsLeft, hop, s.countOff,
             s.targetOrange ? "OR" : "GR", s.sortAtIntake, (int)s.armDeg, s.climbMode, s.climbPhase, s.lifted, s.profile,
             s.imuOk, s.fieldOriented, s.headingHold, s.approachPhase, bat, s.menuItem);
    hal_log(buf);
  }
#endif
}
