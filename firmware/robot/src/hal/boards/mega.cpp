// boards/mega.cpp - Arduino Mega 2560 + 2x TB6612FNG + PS2 receiver.
// A pin-table board plus extras: it reports why the board restarted, and reads
// the front VL53L0X distance sensor (HAS_DISTANCE, I2C on SDA 20 / SCL 21).
#include "../../../config.h"
#if BOARD == BOARD_MEGA
#include <Arduino.h>
#include "pin_table_board.h"
#include "../drivers/tof_vl53l0x.h"

static const BoardPins PINS = {
  "Arduino Mega 2560",
  /* PS2 DAT CMD ATT CLK (power the receiver from 3.3 V!) */ 50, 51, 53, 52,
  { // PWM pins avoid timer5 (used by Servo)
    {2, 22, 23},   // FL  driver 1, channel A
    {3, 24, 25},   // FR  driver 1, channel B
    {5, 27, 28},   // RL  driver 2, channel A
    {6, 29, 30},   // RR  driver 2, channel B
  },
  /* TB6612 STBY */ {26, 31},
  /* servos ARM INTAKE GATE WINCH TRAVERSE */ {9, 10, 11, 12, 13},
  /* hook switch */ 32,
  /* hopper beam (HAS_HOPPER_BEAM) */ 33,
  /* battery: A0 through a 20k/10k divider */ A0, 5.0f / 1023.0f * 3.0f,
  /* PWM full scale */ 255,
};

class MegaBoard : public PinTableBoard {
public:
  MegaBoard() : PinTableBoard(PINS) {}
#if HAS_DISTANCE
  int16_t distanceMm() override { return tof.read(); }
#endif
protected:
  TofVl53l0x tof;
  void beginExtra() override {
    // Error handling: report why the board restarted (the Mega bootloader may
    // clear MCUSR first; then nothing prints). A brown-out means the battery
    // sagged (weak pack, or several MG996Rs stalled at once).
    uint8_t why = MCUSR; MCUSR = 0;
    if (why & (1 << BORF)) Serial.println(F("RESET CAUSE: brown-out (battery sag!)"));
    else if (why & (1 << WDRF)) Serial.println(F("RESET CAUSE: watchdog"));
    else if (why & (1 << EXTRF)) Serial.println(F("RESET CAUSE: reset button"));
#if HAS_DISTANCE
    // before the colour sensor starts: the VL53L0X must leave address 0x29 first
    if (!tof.begin()) Serial.println(F("VL53L0X not found: approach macro off"));
#endif
  }
};

static MegaBoard theBoard;
Board& board() { return theBoard; }
#endif // BOARD_MEGA
