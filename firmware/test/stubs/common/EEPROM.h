#pragma once
// Stand-in header for the compile check (firmware/test/compile_boards.sh): only the
// types and calls the firmware uses, no real code. Not the real library.
#include <stdint.h>
struct EEPROMClass { uint8_t read(int) { return 0; } void write(int, uint8_t) {} bool begin(int) { return true; } bool commit() { return true; } };
static EEPROMClass EEPROM;
