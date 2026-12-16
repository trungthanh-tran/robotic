// hal.h - the hardware functions robot logic (core/, features/) may call.
//
// They forward to the selected Board (board.h), so feature code never knows
// which board it runs on. The simulator offers the same names in JavaScript.
#pragma once
#include <stdint.h>

// Gamepad buttons as a bitmask (same layout on PS2 and in the simulator).
enum Btn : uint16_t {
  B_SELECT = 1u << 0,  B_START = 1u << 1,
  B_UP     = 1u << 2,  B_RIGHT = 1u << 3, B_DOWN = 1u << 4, B_LEFT = 1u << 5,
  B_L2     = 1u << 6,  B_R2    = 1u << 7, B_L1   = 1u << 8, B_R1   = 1u << 9,
  B_TRI    = 1u << 10, B_CIR   = 1u << 11, B_CRO = 1u << 12, B_SQU  = 1u << 13,
  B_L3     = 1u << 14, B_R3    = 1u << 15,          // stick buttons (press the stick down)
};

struct Pad {
  float lx, ly, rx;   // -1..1; ly = +1 is stick pushed forward
  uint16_t held;      // Btn bitmask
  float ry;           // right stick Y, -1..1, +1 = pushed up (last, so Pad{lx, ly, rx, held} still works)
};

enum Motor   : uint8_t { M_FL, M_FR, M_RL, M_RR };
enum ServoCh : uint8_t { S_ARM, S_INTAKE, S_GATE, S_WINCH, S_TRAVERSE };
enum Ball    : uint8_t { BALL_NONE, BALL_ORANGE, BALL_GREEN, BALL_UNKNOWN };
struct ColourRaw { uint16_t r, g, b, c; };   // colour sensor raw counts: red, green, blue, clear

void     hal_begin();
uint32_t hal_millis();
bool     hal_readPad(Pad& p);            // false: no valid packet this time
void     hal_rumble(uint8_t strength);    // 0 = off, applied on next read
void     hal_motor(Motor m, float power); // -1..1, polarity handled inside
void     hal_servoAngle(ServoCh s, float deg);   // 180-degree servo
void     hal_servoSpeed(ServoCh s, float speed); // 360-degree servo, -1..1
Ball     hal_ballColour();                // what the intake sensor sees now
bool     hal_colourRaw(ColourRaw& out);   // raw values behind the last hal_ballColour(); false if the board has none (calibration)
bool     hal_colourOk();                  // colour sensor answering and giving live readings; true if the board cannot tell
bool     hal_hookSwitch();                // true = hook seated on the bar
bool     hal_hopperBeam();                // true = a ball is breaking the hopper-entrance beam
float    hal_batteryVolts();              // < 0 if not measured (divider or power monitor)
float    hal_headingDeg();                // IMU yaw: degrees, + = clockwise, -180..180; NAN if no IMU
int16_t  hal_distanceMm();                // front distance sensor in mm; -1 if none, DIST_MAX_MM if nothing in range
uint8_t  hal_lineSensors();               // front line sensors: bit0 = left sees the line, bit1 = right; 0 if not fitted
int16_t  hal_distance2Mm();               // second front distance sensor (right of the first) in mm; -1 if none
float    hal_currentA();                  // robot's total current in A (power monitor); NAN if not fitted
bool     hal_barMark();                   // hook sensor sees the tape mark on the bar; false if not fitted
void     hal_log(const char* msg);
void     hal_display(uint8_t row, const char* text);   // status screen, row 0..3, up to 21 chars; no-op without one
bool     hal_menuButton();                // on-board settings button held (ThingBot SW); false if the board has none
bool     hal_liftLimit();                 // top-of-lift switch closed (winch at the top); false if not fitted
bool     hal_traverseEnd();               // bar-end switch closed (traverse at the far end of the bar); false if not fitted
// Non-volatile storage (EEPROM / flash): survives resets and power-off.
bool     hal_nvRead(uint16_t addr, uint8_t* buf, uint8_t len);        // false: not available
void     hal_nvWrite(uint16_t addr, const uint8_t* buf, uint8_t len); // writes only changed bytes
