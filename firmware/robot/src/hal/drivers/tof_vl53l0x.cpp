#ifdef ARDUINO
#include "../../../config.h"
#include "tof_vl53l0x.h"
#if HAS_DISTANCE || HAS_DISTANCE2
#include <Arduino.h>
#include <Wire.h>
#include <VL53L0X.h>
static VL53L0X tofs[2];                      // one per slot
static const uint8_t  TOF_ADDR[2]  = {0x30, 0x31};   // moved away from 0x29 (TCS34725), one each
static const uint16_t TOF_STALE_MS = 200;    // no new result this long = reading lost

bool TofVl53l0x::begin() {
  if (slot > 1) return false;
  VL53L0X& tof = tofs[slot];
  Wire.begin();
  tof.setAddress(TOF_ADDR[slot]);            // first write to 0x29, see the header
  tof.setTimeout(50);
  ok = tof.init();
  if (!ok) return false;
  tof.setMeasurementTimingBudget(33000);     // 33 ms per measurement (about 30 Hz)
  tof.startContinuous(0);                    // back-to-back measurements
  lastMs = millis();
  return true;
}

int16_t TofVl53l0x::read() {
  if (!ok) return -1;
  VL53L0X& tof = tofs[slot];
  uint32_t now = millis();
  if (tof.readReg(VL53L0X::RESULT_INTERRUPT_STATUS) & 0x07) {   // a new result is ready
    uint16_t mm = tof.readReg16Bit(VL53L0X::RESULT_RANGE_STATUS + 10);
    tof.writeReg(VL53L0X::SYSTEM_INTERRUPT_CLEAR, 0x01);
    last = mm >= 8190 ? 0x7FFF : (int16_t)mm;                    // 8190/8191: no target
    lastMs = now;
  }
  if (now - lastMs > TOF_STALE_MS) return -1;
  return last;
}
#else
bool TofVl53l0x::begin() { return false; }
int16_t TofVl53l0x::read() { return -1; }
#endif
#endif
