// drivers/tof_vl53l0x.h - VL53L0X time-of-flight distance sensor (I2C), read
// without blocking the 50 Hz loop (continuous mode, poll for a new result).
// Library: "VL53L0X" by Pololu (Arduino Library Manager), only if HAS_DISTANCE = 1.
//
// I2C address: the VL53L0X and the TCS34725 colour sensor both start at 0x29.
// begin() moves the VL53L0X to 0x30 with one write before anything else talks
// on the bus (the TCS34725 also receives that write, into an unused register).
// Call it before the colour sensor starts. If both sensors still clash, wire
// the VL53L0X XSHUT pin or use an I2C multiplexer (TCA9548A).
#pragma once
#include <stdint.h>
class TofVl53l0x {
public:
  bool    begin();          // false: sensor not found
  int16_t read();           // mm; -1 = not found or no fresh reading; 0x7FFF = nothing in range
private:
  bool     ok = false;
  int16_t  last = -1;
  uint32_t lastMs = 0;
};
