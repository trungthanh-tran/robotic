// boards/custom.cpp - template for a board driven by its own code: a vendor
// library, a sample sketch, or another team's program for that board.
//
// 1. Set  #define BOARD BOARD_CUSTOM  in config.h (or copy this file, rename the
//    class and give it its own number, e.g. #define BOARD_THINGBOT_V2 10).
// 2. Paste or #include the other code's driver part. Leave its setup() and
//    loop() out: robot.ino owns those.
// 3. Fill each function with one or two calls into it. Keep the units in board.h.
//    Reuse the drivers in ../drivers/ for parts on plain pins (PS2, servos, EEPROM).
// 4. Bench-check every function alone: the whole robot only moves through them.
#include "../../../config.h"
#if BOARD == BOARD_CUSTOM
#include <Arduino.h>
#include "../board.h"
#include "../drivers/ps2_pad.h"
#include "../drivers/eeprom_store.h"
// #include "thingbot.h"            // the other code's library / driver file

class CustomBoard : public Board {
public:
  const char* name() const override { return "custom"; }

  void begin() override {
    Serial.begin(115200);
    Serial.println(F("robot firmware " FW_VERSION ", board: custom"));
    store.begin();
    // thingbot_init();                          // its start-up part
    // pad.begin(clk, cmd, att, dat);            // PS2 on plain pins: reuse the driver
  }

  uint32_t millis() override { return ::millis(); }

  bool readPad(Pad& p) override {
    // return pad.read(p);                       // PS2 on plain pins
    // or map the other code's gamepad read onto Pad: sticks -1..1 (lx, ly, rx, ry), ly and ry +1 = pushed up,
    // one line per button: if (gp.r1) p.held |= B_R1;
    (void)p;
    return false;                               // no packet: the robot stays stopped (failsafe)
  }

  void motor(Motor m, float power) override {
    // thingbot_motor(m + 1, (int)(power * 255));   // ports M1..M4 = FL FR RL RR
    (void)m; (void)power;
  }

  void servoAngle(ServoCh s, float deg) override {
    // thingbot_servo(s + 1, (int)deg);             // ports S1..S5 = ARM INTAKE GATE WINCH TRAVERSE
    (void)s; (void)deg;
  }

  void servoSpeed(ServoCh s, float speed) override {
    // 360-degree servo: 90 = stop. thingbot_servo(s + 1, 90 + (int)(speed * 90));
    (void)s; (void)speed;
  }

  void log(const char* msg) override { Serial.println(msg); }

  // Optional parts: delete the ones the board does not have (the defaults mean "not fitted").
  void rumble(uint8_t s) override { pad.rumble(s); }
  bool nvRead(uint16_t a, uint8_t* b, uint8_t n) override { return store.read(a, b, n); }
  void nvWrite(uint16_t a, const uint8_t* b, uint8_t n) override { store.write(a, b, n); }
  // Ball ballColour() override { ... }  bool hookSwitch() override { ... }
  // bool colourRaw(ColourRaw& o) override { ... }   // r, g, b, clear behind ballColour(): LOG_COLOUR_RAW calibration
  // bool colourOk() override { ... }   // false = colour sensor lost (I2C errors, frozen values): intake uses the timed release
  // bool hopperBeam() override { ... }  float batteryVolts() override { ... }
  // uint8_t lineSensors() override { ... }   // bit0 = left front IR sensor sees a line, bit1 = right
  // bool menuButton() override { ... }       // on-board push button held: settings menu before the match
  // bool liftLimit() override { ... }        // top-of-lift switch closed (HAS_LIFT_LIMIT)
  // bool traverseEnd() override { ... }      // bar-end switch closed (HAS_TRAVERSE_END)
  // int16_t distance2Mm() override { ... }   // second front distance sensor, mm (HAS_DISTANCE2)
  // float currentA() override { ... }        // total current, A (HAS_POWER_MONITOR); also batteryVolts()
  // bool barMark() override { ... }          // hook sensor over the tape mark on the bar (HAS_BAR_MARK)

private:
  Ps2Pad pad;
  EepromStore store;
};

static CustomBoard theBoard;
Board& board() { return theBoard; }
#endif // BOARD_CUSTOM
