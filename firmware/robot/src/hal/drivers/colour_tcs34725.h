// drivers/colour_tcs34725.h - TCS34725 colour sensor (I2C) -> Ball, using the
// thresholds in config.h (BALL_MIN_CLEAR, ORANGE_R_OVER_G, GREEN_G_OVER_R).
#pragma once
#include "../hal.h"
class ColourTcs34725 {
public:
  bool begin();             // false: sensor not found
  Ball read();
private:
  bool ok = false;
};
