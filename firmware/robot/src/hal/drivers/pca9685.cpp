#ifdef ARDUINO
#include <Arduino.h>
#include <Wire.h>
#include "pca9685.h"

static const uint8_t MODE1 = 0x00, MODE2 = 0x01, LED0_ON_L = 0x06, ALL_LED_ON_L = 0xFA, PRESCALE = 0xFE;

static bool writeReg(uint8_t addr, uint8_t reg, uint8_t v) {
  Wire.beginTransmission(addr);
  Wire.write(reg);
  Wire.write(v);
  return Wire.endTransmission() == 0;
}

bool Pca9685::begin(uint8_t a, uint32_t oscHz, uint16_t pwmHz) {
  addr = a; fails = 0;
  for (uint8_t i = 0; i < 16; i++) last[i] = 0xFFFF;
  // prescale = round(osc / (4096 * f)) - 1; the chip must sleep while it changes
  uint8_t pre = (uint8_t)((oscHz + 2048UL * pwmHz) / (4096UL * pwmHz) - 1);
  found = writeReg(addr, MODE1, 0x10)       // sleep
       && writeReg(addr, PRESCALE, pre)
       && writeReg(addr, MODE2, 0x04)       // totem-pole outputs
       && writeReg(addr, MODE1, 0x20);      // wake, register auto-increment
  if (!found) return false;
  delay(1);                                 // oscillator start-up (500 us)
  usPerCount = 1e6f * (pre + 1) / (float)oscHz;
  for (uint8_t i = 0; i < 16; i++) duty(i, 0);   // everything off until told otherwise
  return true;
}

bool Pca9685::write(uint8_t ch, uint16_t on, uint16_t off) {
  Wire.beginTransmission(addr);
  Wire.write((uint8_t)(ch == 0xFF ? ALL_LED_ON_L : LED0_ON_L + 4 * ch));
  Wire.write((uint8_t)on); Wire.write((uint8_t)(on >> 8));
  Wire.write((uint8_t)off); Wire.write((uint8_t)(off >> 8));
  bool ok = Wire.endTransmission() == 0;
  if (ok) fails = 0; else if (fails < 255) fails++;
  return ok;
}

bool Pca9685::allOff() {
  if (!found) return false;
  if (!write(0xFF, 0, 0x1000)) return false;        // ALL_LED: full off
  for (uint8_t i = 0; i < 16; i++) last[i] = 0;
  return true;
}

void Pca9685::duty(uint8_t ch, uint16_t counts) {
  if (!found || ch > 15) return;
  if (counts > 4096) counts = 4096;
  if (last[ch] == counts) return;           // unchanged: no bus traffic
  bool ok;
  if (counts == 0) ok = write(ch, 0, 0x1000);            // full off
  else if (counts >= 4096) ok = write(ch, 0x1000, 0);    // full on
  else ok = write(ch, 0, counts);
  last[ch] = ok ? counts : 0xFFFF;                       // failed: write again next time
}

void Pca9685::pulseUs(uint8_t ch, uint16_t us) {
  float c = us / usPerCount + 0.5f;
  duty(ch, c > 4095 ? 4095 : (uint16_t)c);
}
#endif
