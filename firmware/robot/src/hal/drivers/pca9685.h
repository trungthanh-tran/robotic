// drivers/pca9685.h - PCA9685 16-channel PWM chip (I2C), Wire only, no library.
// Used by boards whose motor and servo ports hang off a PCA9685 (ThingBot).
// All 16 channels share one frequency (50 Hz here, for the servos), so DC
// motors on the same chip are also PWMed at 50 Hz. A channel is written only
// when its value changes: the I2C bus stays quiet in the 50 Hz loop.
//
// Error handling: the chip keeps its last PWM if the bus fails, so a failed
// write is remembered (the channel is written again next time) and counted.
// failing() tells the board to recover the bus and call begin() again.
#pragma once
#include <stdint.h>
class Pca9685 {
public:
  bool begin(uint8_t addr, uint32_t oscHz, uint16_t pwmHz);  // false: chip not found
  void duty(uint8_t ch, uint16_t counts);   // 0..4095; 4096 = fully on, 0 = fully off
  void pulseUs(uint8_t ch, uint16_t us);    // servo pulse width in microseconds
  bool ok() const { return found; }
  bool failing() const { return fails >= 3; }   // 3 writes in a row failed
  bool allOff();                              // every channel off in one write (stop)
private:
  bool write(uint8_t ch, uint16_t on, uint16_t off);
  uint8_t  fails = 0;
  uint8_t  addr = 0x40;
  bool     found = false;
  float    usPerCount = 4.88f;            // 1e6 / pwmHz / 4096
  uint16_t last[16];                      // last value per channel (0xFFFF = unknown)
};
