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
//
// Two sensors (HAS_DISTANCE2): both start at 0x29 too. The board holds the second
// one off with its XSHUT pin while the first moves to 0x30, then lets it start and
// moves it to 0x31 (slot 1). Each object drives its own sensor.
class TofVl53l0x {
public:
  explicit TofVl53l0x(uint8_t which = 0) : slot(which) {}   // 0: first sensor (0x30), 1: second (0x31)
  bool    begin();          // false: sensor not found
  int16_t read();           // mm; -1 = not found or no fresh reading; 0x7FFF = nothing in range
private:
  uint8_t  slot;
  bool     ok = false;
  int16_t  last = -1;
  uint32_t lastMs = 0;
};
