#ifdef ARDUINO
#include <Arduino.h>
#include <Wire.h>
#include "pcf8574.h"

bool Pcf8574::begin(uint8_t a) {
  addr = a;
  Wire.beginTransmission(addr);
  out = 0xFF;
  Wire.write(out);                      // every pin high = input
  found = Wire.endTransmission() == 0;
  return found;
}

bool Pcf8574::setPin(uint8_t pin, bool high) {
  if (!found || pin > 7) return false;
  out = high ? (uint8_t)(out | (1 << pin)) : (uint8_t)(out & ~(1 << pin));
  Wire.beginTransmission(addr);
  Wire.write(out);                      // the input pins stay 1
  return Wire.endTransmission() == 0;
}

bool Pcf8574::read(uint8_t& bits) {
  if (!found) return false;
  if (Wire.requestFrom(addr, (uint8_t)1) != 1) return false;
  bits = (uint8_t)Wire.read();
  return true;
}
#endif
