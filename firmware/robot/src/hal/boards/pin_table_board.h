// boards/pin_table_board.h - a complete Board for any board whose parts sit on
// plain Arduino pins: PS2 receiver, H-bridge motors, servos, TCS34725, switches.
// Give it a pin table (BoardPins) and it does the rest. Subclass it to change
// one part (override motor(), readPad(), ...) and keep the others.
#pragma once
#include "../board.h"
#include "../drivers/ps2_pad.h"
#include "../drivers/hbridge_motor.h"
#include "../drivers/servo_channel.h"
#include "../drivers/colour_tcs34725.h"
#include "../drivers/eeprom_store.h"

struct BoardPins {
  const char* name;
  uint8_t   ps2Dat, ps2Cmd, ps2Att, ps2Clk;
  MotorPins motor[4];          // FL, FR, RL, RR
  uint8_t   motorEnable[2];    // TB6612 STBY / driver enable pins, NO_PIN if none
  uint8_t   servo[5];          // ARM, INTAKE, GATE, WINCH, TRAVERSE
  uint8_t   hook;              // hook microswitch to GND (INPUT_PULLUP), NO_PIN if none
  uint8_t   hopperBeam;        // IR break-beam receiver at the hopper entrance, NO_PIN if none
  uint8_t   battery;           // analog pin, NO_PIN if not wired
  float     batteryScale;      // volts per ADC count (reference / max count * divider)
  uint16_t  pwmMax;            // analogWrite full scale (255 on AVR and ESP32 core 3)
};

class PinTableBoard : public Board {
public:
  explicit PinTableBoard(const BoardPins& pins) : P(pins) {}
  const char* name() const override { return P.name; }
  void     begin() override;
  uint32_t millis() override;
  bool     readPad(Pad& p) override { return pad.read(p); }
  void     rumble(uint8_t s) override { pad.rumble(s); }
  void     motor(Motor m, float power) override { motors[m].write(power); }
  void     servoAngle(ServoCh s, float deg) override { servos[s].angle(deg); }
  void     servoSpeed(ServoCh s, float v) override { servos[s].speed(v); }
  Ball     ballColour() override { return colour.read(); }
  bool     colourRaw(ColourRaw& o) override { return colour.raw(o); }
  bool     colourOk() override { return colour.healthy(); }
  bool     hookSwitch() override;
  bool     hopperBeam() override;
  float    batteryVolts() override;
  void     log(const char* msg) override;
  bool     nvRead(uint16_t a, uint8_t* b, uint8_t n) override { return store.read(a, b, n); }
  void     nvWrite(uint16_t a, const uint8_t* b, uint8_t n) override { store.write(a, b, n); }
protected:
  virtual void beginExtra() {}   // board-specific start-up: reset cause, power enable, ...
  const BoardPins& P;
  Ps2Pad         pad;
  HBridgeMotor   motors[4];
  ServoChannel   servos[5];
  ColourTcs34725 colour;
  EepromStore    store;
};
