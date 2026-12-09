// hal_common.cpp - the shared HAL: implements hal.h for any board that is
// described by a pin table (board.h). Device drivers live here once:
//   PS2 receiver (PS2X_lib), H-bridge DC motors, servos (180 and 360 degree),
//   TCS34725 colour sensor, hook switch, battery divider, EEPROM storage.
#include "board.h"
#if BOARD_USES_PIN_TABLE
#include <Arduino.h>
#include <PS2X_lib.h>
#include <EEPROM.h>
#if defined(ARDUINO_ARCH_ESP32)
#include <ESP32Servo.h>            // ESP32 boards: install "ESP32Servo"
#else
#include <Servo.h>
#endif
#include "hal.h"
#if HAS_COLOUR_SENSOR
#include <Wire.h>
#include <Adafruit_TCS34725.h>
#endif

static const BoardPins& P = BOARD_PINS;
static PS2X    ps2;
static bool    ps2Ready;
static uint8_t rumble;
static uint32_t lastConfigTry;
static Servo   servo[5];
#if HAS_COLOUR_SENSOR
static Adafruit_TCS34725 tcs(TCS34725_INTEGRATIONTIME_2_4MS, TCS34725_GAIN_60X);
static bool tcsReady;
#endif

static void configPs2() {
  lastConfigTry = millis();
  int err = ps2.config_gamepad(P.ps2Clk, P.ps2Cmd, P.ps2Att, P.ps2Dat, false, true);
  ps2Ready = (err == 0 || err == 3);   // 3 = pressures off, which is fine
  if (!ps2Ready) { Serial.print(F("PS2 not found, error ")); Serial.println(err); }
}

void hal_begin() {
  Serial.begin(115200);
  Serial.print(F("robot firmware " FW_VERSION ", board: ")); Serial.println(P.name);
  board_begin();
#if defined(ARDUINO_ARCH_ESP32)
  EEPROM.begin(64);                  // ESP32: EEPROM is emulated in flash
#endif
  for (uint8_t i = 0; i < 4; i++) {
    pinMode(P.motor[i].pwm, OUTPUT); pinMode(P.motor[i].in1, OUTPUT);
    if (P.motor[i].in2 != NO_PIN) pinMode(P.motor[i].in2, OUTPUT);
    analogWrite(P.motor[i].pwm, 0);
  }
  for (uint8_t e : P.motorEnable) if (e != NO_PIN) { pinMode(e, OUTPUT); digitalWrite(e, HIGH); }
  for (uint8_t i = 0; i < 5; i++) servo[i].attach(P.servo[i]);
  hal_servoAngle(S_ARM, cfg::ARM_UP);
  hal_servoAngle(S_GATE, cfg::GATE_CLOSED);
  hal_servoSpeed(S_INTAKE, 0); hal_servoSpeed(S_WINCH, 0); hal_servoSpeed(S_TRAVERSE, 0);
  if (P.hook != NO_PIN) pinMode(P.hook, INPUT_PULLUP);
#if HAS_COLOUR_SENSOR
  tcsReady = tcs.begin();
  if (!tcsReady) Serial.println(F("TCS34725 not found: colour sorting off"));
#endif
  delay(300);            // PS2 receiver needs time after power-up
  configPs2();
}

uint32_t hal_millis() { return millis(); }

static float axis(uint8_t v) {            // 0..255, centre 128 -> -1..1
  float f = ((int)v - 128) / 127.0f;
  return f < -1 ? -1 : (f > 1 ? 1 : f);
}

bool hal_readPad(Pad& p) {
  if (!ps2Ready) {
    if (millis() - lastConfigTry > 1000) configPs2();
    return false;
  }
  if (!ps2.read_gamepad(false, rumble)) return false;
  p.lx = axis(ps2.Analog(PSS_LX));
  p.ly = -axis(ps2.Analog(PSS_LY));      // stick up = forward
  p.rx = axis(ps2.Analog(PSS_RX));
  struct { uint16_t lib; uint16_t bit; } map[] = {
    {PSB_SELECT, B_SELECT}, {PSB_START, B_START}, {PSB_PAD_UP, B_UP}, {PSB_PAD_RIGHT, B_RIGHT},
    {PSB_PAD_DOWN, B_DOWN}, {PSB_PAD_LEFT, B_LEFT}, {PSB_L2, B_L2}, {PSB_R2, B_R2},
    {PSB_L1, B_L1}, {PSB_R1, B_R1}, {PSB_TRIANGLE, B_TRI}, {PSB_CIRCLE, B_CIR},
    {PSB_CROSS, B_CRO}, {PSB_SQUARE, B_SQU},
  };
  p.held = 0;
  for (auto& m : map) if (ps2.Button(m.lib)) p.held |= m.bit;
  return true;
}

void hal_rumble(uint8_t strength) { rumble = strength; }

void hal_motor(Motor m, float power) {
  if (cfg::MOTOR_INVERT[m]) power = -power;
  power = power < -1 ? -1 : (power > 1 ? 1 : power);
  const MotorPins& p = P.motor[m];
  digitalWrite(p.in1, power > 0 ? HIGH : LOW);
  if (p.in2 != NO_PIN) digitalWrite(p.in2, power < 0 ? HIGH : LOW);
  analogWrite(p.pwm, (int)(fabs(power) * P.pwmMax));
}

void hal_servoAngle(ServoCh s, float deg) {
  deg = deg < 0 ? 0 : (deg > 180 ? 180 : deg);
  servo[s].writeMicroseconds(544 + (int)(deg * (2400 - 544) / 180.0f));
}

void hal_servoSpeed(ServoCh s, float speed) {
  speed = speed < -1 ? -1 : (speed > 1 ? 1 : speed);
  servo[s].writeMicroseconds(1500 + (int)(speed * 500));
}

Ball hal_ballColour() {
#if HAS_COLOUR_SENSOR
  if (!tcsReady) return BALL_NONE;
  uint16_t r, g, b, c;
  tcs.getRawData(&r, &g, &b, &c);
  if (c < cfg::BALL_MIN_CLEAR) return BALL_NONE;
  if (r > g * cfg::ORANGE_R_OVER_G) return BALL_ORANGE;
  if (g > r * cfg::GREEN_G_OVER_R) return BALL_GREEN;
  return BALL_UNKNOWN;
#else
  return BALL_NONE;   // no sensor: no counting, no auto-reject
#endif
}

bool hal_hookSwitch() { return P.hook != NO_PIN && digitalRead(P.hook) == LOW; }

float hal_batteryVolts() {
#if HAS_BATTERY_SENSE
  if (P.battery != NO_PIN) return analogRead(P.battery) * P.batteryScale;
#endif
  return -1;
}

void hal_log(const char* msg) { Serial.println(msg); }

bool hal_nvRead(uint16_t addr, uint8_t* buf, uint8_t len) {
  for (uint8_t i = 0; i < len; i++) buf[i] = EEPROM.read(addr + i);
  return true;
}

void hal_nvWrite(uint16_t addr, const uint8_t* buf, uint8_t len) {
  bool changed = false;
  for (uint8_t i = 0; i < len; i++) {
    if (EEPROM.read(addr + i) == buf[i]) continue;   // skip unchanged bytes: saves wear and time
    EEPROM.write(addr + i, buf[i]);
    changed = true;
  }
#if defined(ARDUINO_ARCH_ESP32)
  if (changed) EEPROM.commit();
#else
  (void)changed;
#endif
}

#endif // BOARD_USES_PIN_TABLE
