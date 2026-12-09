// boards/thingbot.cpp - ThingBot as a pin-table board.
//
// Fill in every TODO from the board's pinout, delete the #error line, set
// #define BOARD BOARD_THINGBOT in config.h. No other file changes.
//
// If some ThingBot ports are driven by its own library instead of plain pins,
// keep the table for the rest and override only those parts, for example:
//
//   class ThingBotBoard : public PinTableBoard {
//   public:
//     ThingBotBoard() : PinTableBoard(PINS) {}
//     void motor(Motor m, float p) override { thingbot.motor(m + 1, (int)(p * 255)); }
//   };
//
// Whole board driven by its own library or another team's code: see custom.cpp.
#include "../../../config.h"
#if BOARD == BOARD_THINGBOT
#include <Arduino.h>
#include "pin_table_board.h"

#error "Fill in the ThingBot pin table in src/hal/boards/thingbot.cpp, then delete this line."

static const BoardPins PINS = {
  "ThingBot",
  /* TODO PS2 DAT CMD ATT CLK */ 0, 0, 0, 0,
  { // TODO motor ports M1..M4 -> FL, FR, RL, RR. {pwm, in1, in2 or NO_PIN}
    {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0},
  },
  /* TODO driver enable pins */ {NO_PIN, NO_PIN},
  /* TODO servo ports S1..S5 -> ARM INTAKE GATE WINCH TRAVERSE */ {0, 0, 0, 0, 0},
  /* TODO hook switch */ NO_PIN,
  /* TODO hopper beam */ NO_PIN,
  /* battery: ESP32 is 3.3 V / 4095 counts; set the divider ratio */ NO_PIN, 3.3f / 4095.0f * 3.0f,
  /* PWM full scale */ 255,
};

static PinTableBoard theBoard(PINS);
Board& board() { return theBoard; }
#endif // BOARD_THINGBOT
