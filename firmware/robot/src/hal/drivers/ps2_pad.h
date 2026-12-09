// drivers/ps2_pad.h - PS2 receiver (PS2X_lib) -> Pad. Retries every second if absent.
#pragma once
#include "../hal.h"
class Ps2Pad {
public:
  void begin(uint8_t clk, uint8_t cmd, uint8_t att, uint8_t dat);
  bool read(Pad& p);
  void rumble(uint8_t s) { strength = s; }
private:
  void config();
  uint8_t clk = 0, cmd = 0, att = 0, dat = 0, strength = 0;
  bool ready = false;
  uint32_t lastTry = 0;
};
