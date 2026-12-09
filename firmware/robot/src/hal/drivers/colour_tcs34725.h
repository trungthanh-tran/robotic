// drivers/colour_tcs34725.h - TCS34725 colour sensor (I2C) -> Ball, using the
// thresholds in config.h (BALL_MIN_CLEAR, ORANGE_R_OVER_G, GREEN_G_OVER_R).
// raw() gives the counts behind the last read() for calibration (LOG_COLOUR_RAW).
#pragma once
#include "../hal.h"
class ColourTcs34725 {
public:
  bool begin();             // false: sensor not found
  Ball read();
  bool raw(ColourRaw& out) const { if (!ok) return false; out = last; return true; }
private:
  bool ok = false;
  ColourRaw last = {0, 0, 0, 0};
};
