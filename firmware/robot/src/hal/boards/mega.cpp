// boards/mega.cpp - Arduino Mega 2560 + 2x TB6612FNG + PS2 receiver.
// A pin-table board plus extras: it reports why the board restarted, reads an
// MPU6050 yaw sensor (HAS_IMU) and a front VL53L0X distance sensor
// (HAS_DISTANCE) and drives a status OLED (HAS_DISPLAY), all on I2C SDA 20 / SCL 21,
// and reads two IR line sensors under the front corners (HAS_LINE_SENSORS) on LINE_PINS
// and the top-of-lift / bar-end switches (HAS_LIFT_LIMIT / HAS_TRAVERSE_END).
// Suggested extras: a second front VL53L0X (HAS_DISTANCE2, its XSHUT on DIST2_XSHUT_PIN),
// an INA219 power monitor on I2C (HAS_POWER_MONITOR) and the bar-mark IR sensor on the
// hook (HAS_BAR_MARK, BAR_MARK_PIN).
#include "../../../config.h"
#if BOARD == BOARD_MEGA
#include <Arduino.h>
#include "pin_table_board.h"
#include "../drivers/tof_vl53l0x.h"
#include "../drivers/imu_mpu6050.h"
#include "../drivers/oled_ssd1306.h"
#include "../drivers/power_ina219.h"
#include <Wire.h>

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
// IR line sensors (HAS_LINE_SENSORS): digital outputs, left and right front corner
static const uint8_t LINE_PINS[2] = {34, 35};
// Optional push button to GND for the settings menu on the status screen (before
// the match). NO_PIN = none fitted; e.g. 36 if you add one.
static const uint8_t MENU_PIN = NO_PIN;
// Top-of-lift microswitch to GND (HAS_LIFT_LIMIT): closed = the winch is at the top.
static const uint8_t LIFT_LIMIT_PIN = 37;
// Bar-end lever switch to GND (HAS_TRAVERSE_END): closed = the traverse is at the far end.
static const uint8_t TRAVERSE_END_PIN = 38;
// Second front VL53L0X (HAS_DISTANCE2): its XSHUT pin, held low while the first sensor
// takes its address, then released (input: the module's own pull-up starts it; XSHUT is 2.8 V).
static const uint8_t DIST2_XSHUT_PIN = 39;
// Bar-mark IR sensor on the hook (HAS_BAR_MARK): module output.
static const uint8_t BAR_MARK_PIN = 40;

class MegaBoard : public PinTableBoard {
public:
  MegaBoard() : PinTableBoard(PINS) {}
#if HAS_DISTANCE
  int16_t distanceMm() override { return tof.read(); }
#endif
#if HAS_DISTANCE2
  int16_t distance2Mm() override { return tof2.read(); }
#endif
#if HAS_POWER_MONITOR
  float batteryVolts() override { return power.volts(); }    // instead of the A0 divider
  float currentA() override { return power.amps(); }
#endif
#if HAS_BAR_MARK
  bool barMark() override {
    bool low = digitalRead(BAR_MARK_PIN) == LOW;
    return cfg::BAR_MARK_ACTIVE_LOW ? low : !low;
  }
#endif
#if HAS_LINE_SENSORS
  uint8_t lineSensors() override {
    uint8_t bits = 0;
    for (uint8_t i = 0; i < 2; i++) {
      bool low = digitalRead(LINE_PINS[i]) == LOW;
      if (cfg::LINE_ACTIVE_LOW ? low : !low) bits |= 1 << i;
    }
    return bits;
  }
#endif
#if HAS_IMU
  void begin() override {
    PinTableBoard::begin();                     // outputs safe first, then calibrate (robot still)
    if (!imu.begin(cfg::IMU_CAL_MS)) Serial.println(F("MPU6050 not found: field-oriented drive and heading hold off"));
  }
  float headingDeg() override { return imu.headingDeg(); }
private:
  ImuMpu6050 imu;
#endif
#if HAS_DISPLAY
  void display(uint8_t row, const char* text) override { oled.line(row, text); }
#endif
  bool menuButton() override { return MENU_PIN != NO_PIN && digitalRead(MENU_PIN) == LOW; }
#if HAS_LIFT_LIMIT
  bool liftLimit() override { return digitalRead(LIFT_LIMIT_PIN) == LOW; }
#endif
#if HAS_TRAVERSE_END
  bool traverseEnd() override { return digitalRead(TRAVERSE_END_PIN) == LOW; }
#endif
protected:
  TofVl53l0x tof;
  TofVl53l0x tof2{1};
  OledSsd1306 oled;
  PowerIna219 power;
  void beginExtra() override {
    // Error handling: report why the board restarted (the Mega bootloader may
    // clear MCUSR first; then nothing prints). A brown-out means the battery
    // sagged (weak pack, or several MG996Rs stalled at once).
#if HAS_LINE_SENSORS
    for (uint8_t i = 0; i < 2; i++) pinMode(LINE_PINS[i], INPUT);   // modules drive the pin themselves
#endif
    if (MENU_PIN != NO_PIN) pinMode(MENU_PIN, INPUT_PULLUP);
#if HAS_LIFT_LIMIT
    pinMode(LIFT_LIMIT_PIN, INPUT_PULLUP);
#endif
#if HAS_TRAVERSE_END
    pinMode(TRAVERSE_END_PIN, INPUT_PULLUP);
#endif
    uint8_t why = MCUSR; MCUSR = 0;
    if (why & (1 << BORF)) Serial.println(F("RESET CAUSE: brown-out (battery sag!)"));
    else if (why & (1 << WDRF)) Serial.println(F("RESET CAUSE: watchdog"));
    else if (why & (1 << EXTRF)) Serial.println(F("RESET CAUSE: reset button"));
#if HAS_BAR_MARK
    pinMode(BAR_MARK_PIN, INPUT);                // the module drives the pin itself
#endif
#if HAS_DISTANCE2
    pinMode(DIST2_XSHUT_PIN, OUTPUT); digitalWrite(DIST2_XSHUT_PIN, LOW);   // second sensor off
#endif
#if HAS_DISTANCE
    // before the colour sensor starts: the VL53L0X must leave address 0x29 first
    if (!tof.begin()) Serial.println(F("VL53L0X not found: approach macro off"));
#endif
#if HAS_DISTANCE2
    pinMode(DIST2_XSHUT_PIN, INPUT); delay(2);  // second sensor on, at 0x29: move it to 0x31
    if (!tof2.begin()) Serial.println(F("second VL53L0X not found: R3 does not square up"));
#endif
#if HAS_POWER_MONITOR
    Wire.begin();
    if (!power.begin(cfg::POWER_MON_ADDR, cfg::POWER_SHUNT_OHM)) Serial.println(F("INA219 not found: no current, no stall stop"));
#endif
#if HAS_DISPLAY
    Wire.begin();
    if (!oled.begin(cfg::DISPLAY_ADDR, cfg::DISPLAY_COL_OFFSET)) Serial.println(F("OLED not found: no status screen"));
#endif
  }
};

static MegaBoard theBoard;
Board& board() { return theBoard; }
#endif // BOARD_MEGA
