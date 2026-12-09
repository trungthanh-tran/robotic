#ifdef ARDUINO
#include "../../../config.h"
#include "colour_tcs34725.h"
#if HAS_COLOUR_SENSOR
#include <Wire.h>
#include <Adafruit_TCS34725.h>
static Adafruit_TCS34725 tcs(TCS34725_INTEGRATIONTIME_2_4MS, TCS34725_GAIN_60X);

bool ColourTcs34725::begin() { ok = tcs.begin(); return ok; }

Ball ColourTcs34725::read() {
  if (!ok) return BALL_NONE;
  uint16_t r, g, b, c;
  tcs.getRawData(&r, &g, &b, &c);
  last = ColourRaw{r, g, b, c};                      // for raw(): calibration log
  if (c < cfg::BALL_MIN_CLEAR) return BALL_NONE;
  if (r > g * cfg::ORANGE_R_OVER_G) return BALL_ORANGE;
  if (g > r * cfg::GREEN_G_OVER_R) return BALL_GREEN;
  return BALL_UNKNOWN;
}
#else
bool ColourTcs34725::begin() { return false; }
Ball ColourTcs34725::read() { return BALL_NONE; }
#endif
#endif
