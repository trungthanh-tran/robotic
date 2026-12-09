// board.h - what a board must describe so the shared HAL (hal_common.cpp) can
// drive it. A board file in boards/ fills in BOARD_PINS and board_begin().
//
//   Board with plain pins (Mega, ThingBot) -> one pin table, nothing else.
//   Board with its own library / existing code -> BOARD_CUSTOM, see boards/custom.cpp.
#pragma once
#include <stdint.h>
#include "../../config.h"

#define BOARD_USES_PIN_TABLE (BOARD == BOARD_MEGA || BOARD == BOARD_THINGBOT)

static const uint8_t NO_PIN = 255;

struct MotorPins {
  uint8_t pwm;   // speed (PWM)
  uint8_t in1;   // direction A
  uint8_t in2;   // direction B, or NO_PIN for drivers with a single DIR pin
};

struct BoardPins {
  const char* name;
  uint8_t ps2Dat, ps2Cmd, ps2Att, ps2Clk;
  MotorPins motor[4];          // FL, FR, RL, RR
  uint8_t motorEnable[2];      // TB6612 STBY / driver enable pins, NO_PIN if none
  uint8_t servo[5];            // ARM, INTAKE, GATE, WINCH, TRAVERSE
  uint8_t hook;                // hook microswitch to GND (INPUT_PULLUP)
  uint8_t battery;             // analog pin, NO_PIN if not wired
  float   batteryScale;        // volts per ADC count (reference / max count * divider)
  uint16_t pwmMax;             // analogWrite full scale (255 on AVR and ESP32 core 3)
};

extern const BoardPins BOARD_PINS;
void board_begin();            // board-specific start-up (reset cause, power enable…)
