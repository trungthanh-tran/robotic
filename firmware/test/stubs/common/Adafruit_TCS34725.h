#pragma once
// Stand-in header for the compile check (firmware/test/compile_boards.sh): only the
// types and calls the firmware uses, no real code. Not the real library.
#include <stdint.h>
#define TCS34725_INTEGRATIONTIME_2_4MS 0xFF
#define TCS34725_GAIN_60X 0x03
struct Adafruit_TCS34725{ Adafruit_TCS34725(uint8_t,uint8_t){} bool begin(){return true;} void getRawData(uint16_t*,uint16_t*,uint16_t*,uint16_t*){} };
