// drivers/colour_tcs34725.h - TCS34725 colour sensor (I2C) -> Ball, using the
// thresholds in config.h (BALL_MIN_CLEAR, ORANGE_R_OVER_G, GREEN_G_OVER_R).
// raw() gives the counts behind the last read() for calibration (LOG_COLOUR_RAW).
// healthy() is false while the sensor is lost: no I2C answer or an impossible
// reading COLOUR_FAIL_N times in a row, or the same raw values for COLOUR_STUCK_MS
// (a live sensor always flickers a little). A lost sensor reads BALL_NONE and is
// set up again whenever it answers (loose plug, chip reset by a voltage dip).
#pragma once
#include "../hal.h"
class ColourTcs34725 {
public:
  bool begin();             // false: sensor not found
  Ball read();
  bool raw(ColourRaw& out) const { if (!ok) return false; out = last; return true; }
  bool healthy() const;
private:
  bool ok = false;          // set up (begin() worked)
  bool stuck = false;       // same raw values for COLOUR_STUCK_MS; cleared only by a different reading
  uint8_t fails = 0;        // I2C failures / impossible readings in a row
  uint32_t checkAt = 0, sameSince = 0;
  ColourRaw last = {0, 0, 0, 0};
};
