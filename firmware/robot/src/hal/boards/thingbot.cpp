// boards/thingbot.cpp - ThingBot pin table for the shared HAL (hal_common.cpp).
//
// To switch: set  #define BOARD BOARD_THINGBOT  in config.h and fill in every
// TODO below from the board's pinout. No other file changes.
//
// If ThingBot instead comes with its own library or with working code from
// another team (functions like thingbot.motor(1, speed)), use BOARD_CUSTOM
// and boards/custom.cpp: it wraps that code behind the same hal.h interface.
#include "../board.h"
#if BOARD == BOARD_THINGBOT
#include <Arduino.h>

#error "Fill in the ThingBot pin table in src/hal/boards/thingbot.cpp, then delete this line."

const BoardPins BOARD_PINS = {
  "ThingBot",
  /* TODO PS2 DAT CMD ATT CLK */ 0, 0, 0, 0,
  { // TODO motor ports M1..M4 -> FL, FR, RL, RR. {pwm, in1, in2 or NO_PIN}
    {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0},
  },
  /* TODO driver enable pins */ {NO_PIN, NO_PIN},
  /* TODO servo ports S1..S5 -> ARM INTAKE GATE WINCH TRAVERSE */ {0, 0, 0, 0, 0},
  /* TODO hook switch */ NO_PIN,
  /* battery: ESP32 is 3.3 V / 4095 counts; set the divider ratio */ NO_PIN, 3.3f / 4095.0f * 3.0f,
  /* PWM full scale */ 255,
};

void board_begin() {}

#endif // BOARD_THINGBOT
