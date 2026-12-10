// drivers/power_ina219.h - INA219 current / voltage monitor (I2C), Wire only, no library.
// Battery + lead through VIN+ -> VIN- (shunt); the chip measures the bus voltage at VIN-
// (the battery, less the shunt drop) and the current through the shunt.
// Continuous 12-bit conversions, 32 V range, shunt range +-320 mV (+-3.2 A with 0.1 ohm).
// Readings are cached for READ_MS so several callers per loop share one I2C read.
#pragma once
#include <stdint.h>
class PowerIna219 {
public:
  bool  begin(uint8_t addr, float shuntOhm);   // false: no chip at addr
  float volts();                               // bus voltage, V; -1 if not found / read failed
  float amps();                                // current, A (+ = drawn from the battery); NAN if not found / failed
  bool  ok() const { return found; }
private:
  bool  refresh();
  uint8_t  addr = 0x41;
  float    ohm = 0.1f, lastV = -1, lastA = 0;
  bool     found = false, fresh = false;
  uint32_t readMs = 0;
};
