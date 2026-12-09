// hal.h - the only interface between robot logic and hardware.
//
// Robot logic (core/, features/) calls these functions and never touches pins.
// Implementations:
//   hal_common.cpp + boards/mega.cpp      Arduino Mega 2560 (pin table)
//   hal_common.cpp + boards/thingbot.cpp  ThingBot (pin table, fill in TODOs)
//   boards/custom.cpp                     any board via its own code (adapter)
//   firmware/test/host_test.cpp           PC tests (fake hardware)
//   sim/index.html                        browser simulator (same names in JS)
#pragma once
#include <stdint.h>

// Gamepad buttons as a bitmask (same layout on PS2 and in the simulator).
enum Btn : uint16_t {
  B_SELECT = 1u << 0,  B_START = 1u << 1,
  B_UP     = 1u << 2,  B_RIGHT = 1u << 3, B_DOWN = 1u << 4, B_LEFT = 1u << 5,
  B_L2     = 1u << 6,  B_R2    = 1u << 7, B_L1   = 1u << 8, B_R1   = 1u << 9,
  B_TRI    = 1u << 10, B_CIR   = 1u << 11, B_CRO = 1u << 12, B_SQU  = 1u << 13,
};

struct Pad {
  float lx, ly, rx;   // -1..1; ly = +1 is stick pushed forward
  uint16_t held;      // Btn bitmask
};

enum Motor   : uint8_t { M_FL, M_FR, M_RL, M_RR };
enum ServoCh : uint8_t { S_ARM, S_INTAKE, S_GATE, S_WINCH, S_TRAVERSE };
enum Ball    : uint8_t { BALL_NONE, BALL_ORANGE, BALL_GREEN, BALL_UNKNOWN };

void     hal_begin();
uint32_t hal_millis();
bool     hal_readPad(Pad& p);            // false: no valid packet this time
void     hal_rumble(uint8_t strength);    // 0 = off, applied on next read
void     hal_motor(Motor m, float power); // -1..1, polarity handled inside
void     hal_servoAngle(ServoCh s, float deg);   // 180-degree servo
void     hal_servoSpeed(ServoCh s, float speed); // 360-degree servo, -1..1
Ball     hal_ballColour();                // what the intake sensor sees now
bool     hal_hookSwitch();                // true = hook seated on the bar
float    hal_batteryVolts();              // < 0 if not measured
void     hal_log(const char* msg);
// Non-volatile storage (EEPROM / flash): survives resets and power-off.
bool     hal_nvRead(uint16_t addr, uint8_t* buf, uint8_t len);        // false: not available
void     hal_nvWrite(uint16_t addr, const uint8_t* buf, uint8_t len); // writes only changed bytes
