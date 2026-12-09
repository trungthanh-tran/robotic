#ifdef ARDUINO
#include "../../../config.h"
#include "colour_tcs34725.h"
bool ColourTcs34725::healthy() const { return ok && fails < cfg::COLOUR_FAIL_N && !stuck; }
#if HAS_COLOUR_SENSOR
#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_TCS34725.h>
static Adafruit_TCS34725 tcs(TCS34725_INTEGRATIONTIME_2_4MS, TCS34725_GAIN_60X);
static const uint8_t  TCS_ADDR = 0x29;
static const uint16_t MAX_COUNT = 1024;            // 2.4 ms integration: no channel can count higher

bool ColourTcs34725::begin() { ok = tcs.begin(); fails = 0; sameSince = 0; return ok; }

Ball ColourTcs34725::read() {
  uint32_t now = ::millis();
  if (now - checkAt >= cfg::COLOUR_CHECK_MS) {     // health: does the chip still answer on I2C?
    checkAt = now;
    Wire.beginTransmission(TCS_ADDR);
    if (Wire.endTransmission() != 0) { if (fails < 255) fails++; }
    else if (!healthy()) begin();                  // answers (again, or plugged in late): set it up again
  }
  if (!ok || fails >= cfg::COLOUR_FAIL_N) return BALL_NONE;
  uint16_t r, g, b, c;
  tcs.getRawData(&r, &g, &b, &c);
  if (r > MAX_COUNT || g > MAX_COUNT || b > MAX_COUNT || c > MAX_COUNT) {   // failed read (0xFFFF)
    if (fails < 255) fails++;
    return BALL_NONE;
  }
  fails = 0;
  bool same = r == last.r && g == last.g && b == last.b && c == last.c && c < MAX_COUNT;   // saturated is not frozen
  last = ColourRaw{r, g, b, c};                    // for raw(): calibration log
  if (!same) { sameSince = 0; stuck = false; }
  else if (!sameSince) sameSince = now ? now : 1;
  else if (now - sameSince >= cfg::COLOUR_STUCK_MS) stuck = true;
  if (stuck) return BALL_NONE;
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
