// drivers/hbridge_motor.h - DC motor on an H-bridge: PWM + 1 or 2 direction pins
// (TB6612FNG, L298N, DRV8833-style inputs, most on-board motor ports).
#pragma once
#include <stdint.h>
static const uint8_t NO_PIN = 255;
struct MotorPins {
  uint8_t pwm;   // speed (PWM)
  uint8_t in1;   // direction A
  uint8_t in2;   // direction B, or NO_PIN for drivers with a single DIR pin
};
class HBridgeMotor {
public:
  void begin(const MotorPins& p, uint16_t pwmMax);
  void write(float power);                 // -1..1
private:
  MotorPins pins = {NO_PIN, NO_PIN, NO_PIN};
  uint16_t max = 255;
};
