// drivers/oled_ssd1306.h - 128x64 I2C OLED (SSD1306; SH1106 with DISPLAY_COL_OFFSET 2)
// as a 4-row text screen, Wire only, no library, no frame buffer (RAM: 88 bytes).
// Row r is drawn on display page 2r with a 5x7 font, 21 characters. A row that
// did not change is not sent; a changed row costs about 3 ms of I2C at 400 kHz.
// Wiring: VCC (3.3-5 V module), GND, SDA, SCL on the I2C bus; address DISPLAY_ADDR.
#pragma once
#include <stdint.h>
class OledSsd1306 {
public:
  bool begin(uint8_t addr, uint8_t colOffset);   // false: no display found
  void line(uint8_t row, const char* text);      // row 0..3, up to 21 characters
private:
  bool    cmd(const uint8_t* c, uint8_t n);
  void    page(uint8_t p, uint8_t col);
  bool    ok = false;
  uint8_t addr = 0x3C, colOff = 0;
  char    shown[4][22];                          // what each row shows now
};
