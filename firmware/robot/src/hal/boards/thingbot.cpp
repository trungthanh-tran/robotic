// boards/thingbot.cpp - ThingBot (ThingEdu): ThingBot Core (ESP32-C3) on the
// ThingBot Shield. Set  #define BOARD BOARD_THINGBOT  in config.h.
//
// What the board is (sources: see MEMORY.md, "ThingBot facts"):
//   MCU        ESP32-C3, 3.3 V logic. Arduino-ESP32 core, board "ESP32C3 Dev Module"
//              (FQBN esp32:esp32:esp32c3), USB CDC On Boot: Enabled (Serial over USB-C).
//   I2C        SDA GPIO 8, SCL GPIO 9 (never use them as plain pins: the bus stops).
//   PCA9685    at 0x40 on that bus, 27 MHz oscillator, 50 Hz. It drives EVERYTHING:
//                motor ports M1..M4: two channels each (A, B) into the shield's motor
//                chips; forward = A off, B PWM (vendor code). M1 2/3, M2 4/5, M3 7/6, M4 1/0
//                servo ports S1..S5: channels 12, 11, 10, 9, 8 (GND - 5V - signal)
//                buzzer 14, LED_1 15, LED_2 13 (not used here)
//   PS2 port   DAT GPIO 7, CMD GPIO 2, ATT/SEL GPIO 10, CLK GPIO 6.
//   Button SW  GPIO 3, active LOW: the settings menu before the match (features/menu).
//   Sensor ports: two 4-pin ports with GPIO 0 and GPIO 4.
//   Power      2x 18650 (about 8.4 V full, 9 V max) with an ON/OFF switch. Motors and
//              servos only get power with the switch ON; USB powers the logic only.
//   No battery voltage input was found: batteryVolts() reports "not measured".
//
// Our wiring on it:
//   motors   M1 = FL, M2 = FR, M3 = RL, M4 = RR (fix spin with MOTOR_INVERT in config.h;
//            if a wheel at the wrong corner turns, swap the plugs or edit MOTOR_CH below)
//   servos   S1 ARM, S2 INTAKE, S3 GATE, S4 WINCH, S5 TRAVERSE (same labels as on the Mega)
//   hook switch   sensor port GPIO 4 to GND (INPUT_PULLUP)
//   hopper beam   (HAS_HOPPER_BEAM) sensor port GPIO 0. GPIO 0 is a boot strapping pin:
//                 it must be HIGH at power-up, so the beam receiver must not pull it LOW
//                 then (no ball in the beam while switching on).
//   I2C port      TCS34725 colour sensor, optional MPU6050 / VL53L0X / OLED status screen,
//                 and (HAS_LINE_SENSORS) a PCF8574 expander for the 2 IR line modules
//                 (both sensor ports are taken: no spare GPIO), pins LINE_EXP_PIN at LINE_EXP_ADDR
//                 (HAS_DISPLAY: the vendor's 0.96" SSD1306 at 0x3C; a 1.3" SH1106 needs DISPLAY_COL_OFFSET 2)
//   top-of-lift switch (HAS_LIFT_LIMIT): to GND on the same PCF8574 expander, pin P2
//                 (EXP_LIFT_LIMIT). Not on GPIO 0 even without the hopper beam: GPIO 0
//                 is a strapping pin, and a switch held closed at the top during a
//                 brown-out would keep the board in its download mode, robot dead on the bar.
//   bar-end switch (HAS_TRAVERSE_END): to GND on the expander, pin P3 (EXP_TRAVERSE_END).
//   second VL53L0X (HAS_DISTANCE2): on the I2C port; its XSHUT to expander pin P4
//                 (EXP_DIST2_XSHUT, an output: low = off while the first sensor moves to 0x30).
//   bar-mark IR sensor on the hook (HAS_BAR_MARK): module output to expander pin P5.
//   INA219 power monitor (HAS_POWER_MONITOR): I2C port, address POWER_MON_ADDR (0x41:
//                 0x40 is the PCA9685), battery + through VIN+ -> VIN-: battery volts and current.
//                 Use 3.3 V parts or modules with a regulator: the ESP32-C3 pins are not
//                 5 V tolerant.
//
// Libraries: PS2X_lib with ESP32 support. The stock Bill Porter PS2X_lib is timed for
// AVR; use the copy shipped with the vendor's block IDE (ESP32 branch: CTRL_CLK 5,
// CTRL_BYTE_DELAY 18) or another ESP32 fork. No servo or PCA9685 library is needed.
//
// NOT confirmed on a real board (bench-check before the first match):
//   which bottom port is M1 and which is M2, the motor driver chip and its current
//   limit, the servo 5 V regulator rating (an MG996R stall draws about 2.5 A), and that
//   a 50 Hz PWM drives the TT motors smoothly (the vendor's own code does this).
#include "../../../config.h"
#if BOARD == BOARD_THINGBOT
#include <Arduino.h>
#include <Wire.h>
#include "../board.h"
#include "../drivers/pca9685.h"
#include "../drivers/ps2_pad.h"
#include "../drivers/colour_tcs34725.h"
#include "../drivers/eeprom_store.h"
#include "../drivers/imu_mpu6050.h"
#include "../drivers/tof_vl53l0x.h"
#include "../drivers/oled_ssd1306.h"
#include "../drivers/pcf8574.h"
#include "../drivers/power_ina219.h"
#if defined(ARDUINO_ARCH_ESP32)
#include <esp_system.h>
#endif

namespace {
const uint8_t  I2C_SDA = 8, I2C_SCL = 9;
const uint8_t  PCA_ADDR = 0x40;
const uint32_t PCA_OSC_HZ = 27000000UL;     // the vendor's calibration
const uint16_t PCA_HZ = 50;                 // servos need 50 Hz; the motors share it
const uint8_t  PS2_DAT = 7, PS2_CMD = 2, PS2_ATT = 10, PS2_CLK = 6;
const uint8_t  HOOK_PIN = 4;                // sensor port, switch to GND
const uint8_t  BEAM_PIN = 0;                // sensor port (strapping pin, see above)
const uint8_t  SW_PIN = 3;                  // on-board button SW, active LOW: settings menu
// PCF8574 expander (LINE_EXP_ADDR) pins: P0/P1 line sensors (LINE_EXP_PIN), switches to GND below
const uint8_t  EXP_LIFT_LIMIT = 2;          // top-of-lift switch (HAS_LIFT_LIMIT)
const uint8_t  EXP_TRAVERSE_END = 3;        // bar-end switch (HAS_TRAVERSE_END)
const uint8_t  EXP_DIST2_XSHUT = 4;         // output: XSHUT of the second VL53L0X (HAS_DISTANCE2)
const uint8_t  EXP_BAR_MARK = 5;            // bar-mark IR sensor on the hook (HAS_BAR_MARK)
const bool     USE_EXPANDER = HAS_LINE_SENSORS || HAS_LIFT_LIMIT || HAS_TRAVERSE_END || HAS_DISTANCE2 || HAS_BAR_MARK;
// motor ports -> PCA channels {A, B}; order FL, FR, RL, RR = M1, M2, M3, M4
const uint8_t  MOTOR_CH[4][2] = { {2, 3}, {4, 5}, {7, 6}, {1, 0} };
// servo ports -> PCA channels; order ARM, INTAKE, GATE, WINCH, TRAVERSE = S1..S5
const uint8_t  SERVO_CH[5] = { 12, 11, 10, 9, 8 };
}

class ThingBotBoard : public Board {
public:
  const char* name() const override { return "ThingBot"; }

  void begin() override {
    Serial.begin(115200);
    Serial.print(F("robot firmware " FW_VERSION ", board: ")); Serial.println(name());
    printResetCause();
    startI2c();
    if (USE_EXPANDER && !lineExp.begin(cfg::LINE_EXP_ADDR))
      Serial.println(F("PCF8574 not found: line sensors / climb switches / second distance sensor / bar mark off"));
#if HAS_DISTANCE2
    lineExp.setPin(EXP_DIST2_XSHUT, false); // second VL53L0X off while the first takes its address
#endif
#if HAS_DISTANCE
    if (!tof.begin()) Serial.println(F("VL53L0X not found: approach macro off"));   // before the colour sensor (0x29)
#endif
#if HAS_DISTANCE2
    lineExp.setPin(EXP_DIST2_XSHUT, true); delay(2);   // on, at 0x29: move it to 0x31
    if (!tof2.begin()) Serial.println(F("second VL53L0X not found: R3 does not square up"));
#endif
    if (!pca.begin(PCA_ADDR, PCA_OSC_HZ, PCA_HZ)) Serial.println(F("PCA9685 not found: no motors, no servos"));
    store.begin();
    for (uint8_t m = 0; m < 4; m++) motor((Motor)m, 0);
    servoAngle(S_ARM, cfg::ARM_UP);         // safe start-up pose
    servoAngle(S_GATE, cfg::GATE_CLOSED);
    servoSpeed(S_INTAKE, 0); servoSpeed(S_WINCH, 0); servoSpeed(S_TRAVERSE, 0);
    pinMode(HOOK_PIN, INPUT_PULLUP);
    pinMode(SW_PIN, INPUT_PULLUP);
#if HAS_HOPPER_BEAM
    pinMode(BEAM_PIN, INPUT_PULLUP);
#endif
#if HAS_DISPLAY
    if (!oled.begin(cfg::DISPLAY_ADDR, cfg::DISPLAY_COL_OFFSET)) Serial.println(F("OLED not found: no status screen"));
#endif
#if HAS_COLOUR_SENSOR
    if (!colour.begin()) Serial.println(F("TCS34725 not found: no colour sorting, timed release"));
#endif
#if HAS_IMU
    if (!imu.begin(cfg::IMU_CAL_MS)) Serial.println(F("MPU6050 not found: field-oriented drive and heading hold off"));
#endif
#if HAS_POWER_MONITOR
    if (!power.begin(cfg::POWER_MON_ADDR, cfg::POWER_SHUNT_OHM)) Serial.println(F("INA219 not found: no battery reading, no stall stop"));
#endif
    pad.begin(PS2_CLK, PS2_CMD, PS2_ATT, PS2_DAT);
  }

  uint32_t millis() override { return ::millis(); }
  bool readPad(Pad& p) override { checkPca(); return pad.read(p); }   // once per loop
  void rumble(uint8_t s) override { pad.rumble(s); }

  // power -1..1 -> one channel PWM, the other off (vendor: forward = A off, B PWM)
  void motor(Motor m, float power) override {
    uint16_t d = (uint16_t)(fabsf(power) * 4095.0f + 0.5f);
    pca.duty(MOTOR_CH[m][0], power < 0 ? d : 0);
    pca.duty(MOTOR_CH[m][1], power > 0 ? d : 0);
  }
  // same pulse range as the Mega's Servo driver (544..2400 us), so the angles in config.h carry over
  void servoAngle(ServoCh s, float deg) override { pca.pulseUs(SERVO_CH[s], (uint16_t)(544 + deg * (2400 - 544) / 180.0f)); }
  void servoSpeed(ServoCh s, float v) override { pca.pulseUs(SERVO_CH[s], (uint16_t)(1500 + v * 500)); }

  void log(const char* msg) override { Serial.println(msg); }
  Ball ballColour() override { return colour.read(); }
  bool colourRaw(ColourRaw& o) override { return colour.raw(o); }
  bool colourOk() override { return colour.healthy(); }
  bool hookSwitch() override { return digitalRead(HOOK_PIN) == LOW; }
  bool menuButton() override { return digitalRead(SW_PIN) == LOW; }
  bool hopperBeam() override {
#if HAS_HOPPER_BEAM
    bool low = digitalRead(BEAM_PIN) == LOW;
    return cfg::HOPPER_BEAM_ACTIVE_LOW ? low : !low;
#else
    return false;
#endif
  }
  // batteryVolts(): no battery input on the shield; only with the power monitor
#if HAS_POWER_MONITOR
  float batteryVolts() override { return power.volts(); }
  float currentA() override { return power.amps(); }
#endif
#if HAS_DISTANCE2
  int16_t distance2Mm() override { return tof2.read(); }
#endif
#if HAS_BAR_MARK
  bool barMark() override {                 // bus error: "no mark" (the timer ends the traverse)
    uint8_t raw;
    if (!expRead(raw)) return false;
    bool low = !(raw & (1 << EXP_BAR_MARK));
    return cfg::BAR_MARK_ACTIVE_LOW ? low : !low;
  }
#endif
#if HAS_IMU
  float headingDeg() override { return imu.headingDeg(); }
#endif
#if HAS_DISTANCE
  int16_t distanceMm() override { return tof.read(); }
#endif
  bool nvRead(uint16_t a, uint8_t* b, uint8_t n) override { return store.read(a, b, n); }
  void nvWrite(uint16_t a, const uint8_t* b, uint8_t n) override { store.write(a, b, n); }
#if HAS_DISPLAY
  void display(uint8_t row, const char* text) override { oled.line(row, text); }   // OLED on the I2C port
#endif
#if HAS_LIFT_LIMIT
  bool liftLimit() override {               // switch to GND: pin reads 0 when closed
    uint8_t raw;
    return expRead(raw) && !(raw & (1 << EXP_LIFT_LIMIT));   // bus error: "open" (the timer limits the lift)
  }
#endif
#if HAS_TRAVERSE_END
  bool traverseEnd() override {
    uint8_t raw;
    return expRead(raw) && !(raw & (1 << EXP_TRAVERSE_END)); // bus error: "open" (the timer limits the traverse)
  }
#endif
#if HAS_LINE_SENSORS
  uint8_t lineSensors() override {          // bit0 = left, bit1 = right sees the line
    uint8_t raw;
    if (!expRead(raw)) return 0;            // no expander / bus error: "no line"
    uint8_t bits = 0;
    for (uint8_t i = 0; i < 2; i++) {
      bool low = !(raw & (1 << cfg::LINE_EXP_PIN[i]));
      if (cfg::LINE_ACTIVE_LOW ? low : !low) bits |= 1 << i;
    }
    return bits;
  }
#endif

private:
  // Expander pins, read at most once per millisecond (several inputs per loop share one I2C read).
  bool expRead(uint8_t& raw) {
    uint32_t now = ::millis();
    if (!expOk || now != expMs) { expOk = lineExp.read(expBits); expMs = now; }
    raw = expBits;
    return expOk;
  }
  void startI2c() {
    Wire.begin(I2C_SDA, I2C_SCL);
    Wire.setClock(400000);                  // PCA9685 and the sensors all take 400 kHz
#if defined(ARDUINO_ARCH_ESP32)
    Wire.setTimeOut(10);                    // a stuck bus fails a write in 10 ms instead of hanging the loop
#endif
  }
  // Error handling: every motor and servo goes through the PCA9685, which keeps
  // its last PWM if the I2C bus fails. After 3 failed writes in a row: restart the
  // bus and the chip (everything off; the next loop writes the outputs again).
  void checkPca() {
    if (!pca.failing()) return;
    uint32_t now = ::millis();
    if (now - lastRecover < 200) return;    // at most 5 tries a second
    lastRecover = now;
    Serial.println(F("PCA9685 write failed: I2C bus reset"));
#if defined(ARDUINO_ARCH_ESP32)
    Wire.end();
#endif
    startI2c();
    if (!pca.begin(PCA_ADDR, PCA_OSC_HZ, PCA_HZ)) Serial.println(F("PCA9685 not found after bus reset: no motors, no servos"));
  }
  // Error handling: why did the board restart? A brown-out = battery sag (weak
  // pack, or several MG996Rs stalled at once); a panic/watchdog = a firmware bug.
  void printResetCause() {
#if defined(ARDUINO_ARCH_ESP32)
    switch (esp_reset_reason()) {
      case ESP_RST_BROWNOUT: Serial.println(F("RESET CAUSE: brown-out (battery sag!)")); break;
      case ESP_RST_PANIC:    Serial.println(F("RESET CAUSE: firmware crash (panic)")); break;
      case ESP_RST_INT_WDT: case ESP_RST_TASK_WDT: case ESP_RST_WDT:
                             Serial.println(F("RESET CAUSE: watchdog")); break;
      case ESP_RST_EXT:      Serial.println(F("RESET CAUSE: reset button")); break;
      default: break;
    }
#endif
  }
  uint32_t       lastRecover = 0;
  Pca9685        pca;
  Ps2Pad         pad;
  ColourTcs34725 colour;
  EepromStore    store;
  ImuMpu6050     imu;
  TofVl53l0x     tof;
  TofVl53l0x     tof2{1};
  OledSsd1306    oled;
  PowerIna219    power;
  Pcf8574        lineExp;
  uint8_t        expBits = 0xFF;
  uint32_t       expMs = 0;
  bool           expOk = false;
};

static ThingBotBoard theBoard;
Board& board() { return theBoard; }
#endif // BOARD_THINGBOT
