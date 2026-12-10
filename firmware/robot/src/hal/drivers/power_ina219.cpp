#ifdef ARDUINO
#include <Arduino.h>
#include <Wire.h>
#include <math.h>
#include "power_ina219.h"

static const uint8_t  REG_CONFIG = 0x00, REG_SHUNT = 0x01, REG_BUS = 0x02;
static const uint16_t CONFIG = 0x399F;     // 32 V, PGA /8 (+-320 mV), 12-bit bus and shunt, continuous
static const uint16_t READ_MS = 20;        // one I2C read per loop at most

static bool writeReg(uint8_t a, uint8_t reg, uint16_t v) {
  Wire.beginTransmission(a);
  Wire.write(reg); Wire.write((uint8_t)(v >> 8)); Wire.write((uint8_t)(v & 0xFF));
  return Wire.endTransmission() == 0;
}
static bool readReg(uint8_t a, uint8_t reg, uint16_t& v) {
  Wire.beginTransmission(a);
  Wire.write(reg);
  if (Wire.endTransmission() != 0) return false;
  if (Wire.requestFrom(a, (uint8_t)2) != 2) return false;
  v = (uint16_t)((uint16_t)Wire.read() << 8);
  v |= (uint16_t)Wire.read();
  return true;
}

bool PowerIna219::begin(uint8_t a, float shuntOhm) {
  addr = a; ohm = shuntOhm > 0 ? shuntOhm : 0.1f;
  found = writeReg(addr, REG_CONFIG, CONFIG);
  return found;
}

bool PowerIna219::refresh() {
  if (!found) return false;
  uint32_t now = millis();
  if (now - readMs < READ_MS && readMs) return fresh;
  readMs = now ? now : 1;
  uint16_t sh, bus;
  fresh = readReg(addr, REG_SHUNT, sh) && readReg(addr, REG_BUS, bus);
  if (fresh) {
    lastA = (int16_t)sh * 10e-6f / ohm;       // shunt LSB 10 uV
    lastV = (bus >> 3) * 0.004f;              // bus LSB 4 mV
  }
  return fresh;
}

float PowerIna219::volts() { return refresh() ? lastV : -1; }
float PowerIna219::amps() { return refresh() ? lastA : NAN; }
#endif
