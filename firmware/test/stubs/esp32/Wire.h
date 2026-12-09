#pragma once
// Stand-in header for the compile check (firmware/test/compile_boards.sh): only the
// types and calls the firmware uses, no real code. Not the real library.
#include <stdint.h>
#include <stddef.h>
struct WireT {
  void begin(); bool begin(int sda, int scl); bool end(); void setClock(uint32_t); void setTimeOut(uint16_t);
  void beginTransmission(uint8_t); uint8_t endTransmission(bool = true);
  size_t write(uint8_t); uint8_t requestFrom(uint8_t, uint8_t, bool = true);
  int available(); int read();
};
extern WireT Wire;
