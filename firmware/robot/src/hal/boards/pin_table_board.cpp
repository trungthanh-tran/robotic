#ifdef ARDUINO
#include <Arduino.h>
#include "../../../config.h"
#include "pin_table_board.h"

void PinTableBoard::begin() {
  Serial.begin(115200);
  Serial.print(F("robot firmware " FW_VERSION ", board: ")); Serial.println(P.name);
  beginExtra();
  store.begin();
  for (uint8_t i = 0; i < 4; i++) motors[i].begin(P.motor[i], P.pwmMax);
  for (uint8_t e : P.motorEnable) if (e != NO_PIN) { pinMode(e, OUTPUT); digitalWrite(e, HIGH); }
  for (uint8_t i = 0; i < 5; i++) servos[i].begin(P.servo[i]);
  servos[S_ARM].angle(cfg::ARM_UP);              // safe start-up pose
  servos[S_GATE].angle(cfg::GATE_CLOSED);
  servos[S_INTAKE].speed(0); servos[S_WINCH].speed(0); servos[S_TRAVERSE].speed(0);
  if (P.hook != NO_PIN) pinMode(P.hook, INPUT_PULLUP);
  if (P.hopperBeam != NO_PIN) pinMode(P.hopperBeam, INPUT_PULLUP);
#if HAS_COLOUR_SENSOR
  if (!colour.begin()) Serial.println(F("TCS34725 not found: no colour sorting, timed release"));
#endif
  pad.begin(P.ps2Clk, P.ps2Cmd, P.ps2Att, P.ps2Dat);
}

uint32_t PinTableBoard::millis() { return ::millis(); }

bool PinTableBoard::hookSwitch() { return P.hook != NO_PIN && digitalRead(P.hook) == LOW; }

bool PinTableBoard::hopperBeam() {
  if (P.hopperBeam == NO_PIN) return false;
  bool low = digitalRead(P.hopperBeam) == LOW;
  return cfg::HOPPER_BEAM_ACTIVE_LOW ? low : !low;
}

float PinTableBoard::batteryVolts() {
#if HAS_BATTERY_SENSE
  if (P.battery != NO_PIN) return analogRead(P.battery) * P.batteryScale;
#endif
  return -1;
}

void PinTableBoard::log(const char* msg) { Serial.println(msg); }
#endif
