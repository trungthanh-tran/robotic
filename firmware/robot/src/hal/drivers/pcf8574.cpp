#ifdef ARDUINO
#include <Arduino.h>
#include <Wire.h>
#include "pcf8574.h"

bool Pcf8574::begin(uint8_t a) {
  addr = a;
  Wire.beginTransmission(addr);
  Wire.write((uint8_t)0xFF);            // every pin high = input
  found = Wire.endTransmission() == 0;
  return found;
}

bool Pcf8574::read(uint8_t& bits) {
  if (!found) return false;
  if (Wire.requestFrom(addr, (uint8_t)1) != 1) return false;
  bits = (uint8_t)Wire.read();
  return true;
}
#endif
