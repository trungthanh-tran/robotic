#pragma once
// Stand-in header for the compile check (firmware/test/compile_boards.sh): only the
// types and calls the firmware uses, no real code. Not the real library.
#include <stdint.h>
// stub of the Pololu VL53L0X library API used by the driver
class VL53L0X {
public:
  enum regAddr { SYSTEM_INTERRUPT_CLEAR = 0x0B, RESULT_INTERRUPT_STATUS = 0x13, RESULT_RANGE_STATUS = 0x14 };
  void setAddress(uint8_t);
  void setTimeout(uint16_t);
  bool init(bool io_2v8 = true);
  bool setMeasurementTimingBudget(uint32_t);
  void startContinuous(uint32_t period_ms = 0);
  uint8_t readReg(uint8_t);
  uint16_t readReg16Bit(uint8_t);
  void writeReg(uint8_t, uint8_t);
};
