#ifdef ARDUINO
#include <Arduino.h>
#include "hbridge_motor.h"

void HBridgeMotor::begin(const MotorPins& p, uint16_t pwmMax) {
  pins = p; max = pwmMax;
  pinMode(p.pwm, OUTPUT); pinMode(p.in1, OUTPUT);
  if (p.in2 != NO_PIN) pinMode(p.in2, OUTPUT);
  analogWrite(p.pwm, 0);
}

void HBridgeMotor::write(float power) {
  if (pins.pwm == NO_PIN) return;
  digitalWrite(pins.in1, power > 0 ? HIGH : LOW);
  if (pins.in2 != NO_PIN) digitalWrite(pins.in2, power < 0 ? HIGH : LOW);
  analogWrite(pins.pwm, (int)(fabs(power) * max));
}
#endif
