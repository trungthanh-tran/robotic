#ifdef ARDUINO
#include <Arduino.h>
#include <EEPROM.h>
#include "eeprom_store.h"

void EepromStore::begin() {
#if defined(ARDUINO_ARCH_ESP32)
  EEPROM.begin(64);
#endif
}

bool EepromStore::read(uint16_t addr, uint8_t* buf, uint8_t len) {
  for (uint8_t i = 0; i < len; i++) buf[i] = EEPROM.read(addr + i);
  return true;
}

void EepromStore::write(uint16_t addr, const uint8_t* buf, uint8_t len) {
  bool changed = false;
  for (uint8_t i = 0; i < len; i++) {
    if (EEPROM.read(addr + i) == buf[i]) continue;   // saves wear and time
    EEPROM.write(addr + i, buf[i]);
    changed = true;
  }
#if defined(ARDUINO_ARCH_ESP32)
  if (changed) EEPROM.commit();
#else
  (void)changed;
#endif
}
#endif
