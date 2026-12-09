// drivers/eeprom_store.h - EEPROM storage (AVR EEPROM; flash emulation on ESP32).
#pragma once
#include <stdint.h>
class EepromStore {
public:
  void begin();
  bool read(uint16_t addr, uint8_t* buf, uint8_t len);
  void write(uint16_t addr, const uint8_t* buf, uint8_t len);   // only changed bytes
};
