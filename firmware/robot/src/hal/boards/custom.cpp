// boards/custom.cpp - adapter for a board that already has its own code.
//
// Use this when you get working code for the board (a vendor library, a
// sample sketch, another team's ThingBot program) instead of a pin list.
// Set  #define BOARD BOARD_CUSTOM  in config.h, then make each hal_*
// function below call that code. Robot logic (core/, features/) never changes.
//
// Recipe:
//  1. Paste or #include the other code's driver part (motor, servo, PS2, sensor
//     functions). Leave its loop() and setup() out: robot.ino owns those.
//  2. Fill each function below with one or two calls into it. Keep the units:
//     motors -1..1, servo angle 0..180, servo speed -1..1, ly = +1 forward.
//  3. Run the bench check: every feature only moves through these 11 functions,
//     so if each one works alone, the whole robot works.
#include "../board.h"
#if BOARD == BOARD_CUSTOM
#include <Arduino.h>
#include "../hal.h"

// #include "thingbot.h"            // 1. the other code's library / driver file

void hal_begin() {
  Serial.begin(115200);
  Serial.println(F("robot firmware " FW_VERSION ", board: custom"));
  // thingbot_init();              // its setup part: motors, servos, PS2, sensors
}

uint32_t hal_millis() { return millis(); }

bool hal_readPad(Pad& p) {
  // Map the other code's gamepad read onto Pad. Example with PS2X_lib:
  //   if (!ps2.read_gamepad(false, 0)) return false;
  //   p.lx = (ps2.Analog(PSS_LX) - 128) / 127.0f;  p.ly = (128 - ps2.Analog(PSS_LY)) / 127.0f;
  //   p.rx = (ps2.Analog(PSS_RX) - 128) / 127.0f;  p.held = 0;
  //   if (ps2.Button(PSB_R1)) p.held |= B_R1;  ... one line per button in hal.h
  (void)p;
  return false;                    // false = no packet: the robot stays stopped (failsafe)
}

void hal_rumble(uint8_t) {}

void hal_motor(Motor m, float power) {
  if (cfg::MOTOR_INVERT[m]) power = -power;
  // Example: thingbot_motor(m + 1, (int)(power * 255));   // ports M1..M4 = FL FR RL RR
  (void)m; (void)power;
}

void hal_servoAngle(ServoCh s, float deg) {
  // Example: thingbot_servo(s + 1, (int)deg);              // ports S1..S5 = ARM INTAKE GATE WINCH TRAVERSE
  (void)s; (void)deg;
}

void hal_servoSpeed(ServoCh s, float speed) {
  // 360-degree servo: 90 = stop. Example: thingbot_servo(s + 1, 90 + (int)(speed * 90));
  (void)s; (void)speed;
}

Ball hal_ballColour() { return BALL_NONE; }   // map its colour read: see hal_common.cpp
bool hal_hookSwitch() { return false; }
float hal_batteryVolts() { return -1; }
void hal_log(const char* msg) { Serial.println(msg); }
// Storage for the match timer. Return false if the board has none: the timer
// then restarts from 3:00 after a reset. On AVR boards EEPROM.h works as in hal_common.cpp.
bool hal_nvRead(uint16_t, uint8_t*, uint8_t) { return false; }
void hal_nvWrite(uint16_t, const uint8_t*, uint8_t) {}

#endif // BOARD_CUSTOM
