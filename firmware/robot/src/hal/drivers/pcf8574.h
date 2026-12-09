// drivers/pcf8574.h - PCF8574 / PCF8574A 8-bit I2C I/O expander, Wire only.
// For boards with no spare GPIO (ThingBot): digital sensors such as the IR
// line modules connect to the expander on the I2C port instead.
// Pins are quasi-bidirectional: write 1 to a pin to use it as an input.
#pragma once
#include <stdint.h>
class Pcf8574 {
public:
  bool begin(uint8_t addr);       // false: no chip at addr; all pins set as inputs
  bool read(uint8_t& bits);       // false: read failed (bits unchanged)
  bool ok() const { return found; }
private:
  uint8_t addr = 0x20;
  bool    found = false;
};
