#ifdef ARDUINO
#include <Arduino.h>
#include <PS2X_lib.h>
#include "ps2_pad.h"

static PS2X ps2;   // PS2X_lib keeps its own state: one receiver per robot

void Ps2Pad::config() {
  lastTry = millis();
  int err = ps2.config_gamepad(clk, cmd, att, dat, false, true);
  ready = (err == 0 || err == 3);          // 3 = pressures off, which is fine
  if (!ready) { Serial.print(F("PS2 not found, error ")); Serial.println(err); }
}

void Ps2Pad::begin(uint8_t clk_, uint8_t cmd_, uint8_t att_, uint8_t dat_) {
  clk = clk_; cmd = cmd_; att = att_; dat = dat_;
  delay(300);                              // receiver needs time after power-up
  config();
}

static float axis(uint8_t v) {             // 0..255, centre 128 -> -1..1
  float f = ((int)v - 128) / 127.0f;
  return f < -1 ? -1 : (f > 1 ? 1 : f);
}

bool Ps2Pad::read(Pad& p) {
  if (!ready) {
    if (millis() - lastTry > 1000) config();
    return false;
  }
  if (!ps2.read_gamepad(false, strength)) return false;
  p.lx = axis(ps2.Analog(PSS_LX));
  p.ly = -axis(ps2.Analog(PSS_LY));        // stick up = forward
  p.rx = axis(ps2.Analog(PSS_RX));
  p.ry = -axis(ps2.Analog(PSS_RY));        // stick up = +1
  struct { uint16_t lib; uint16_t bit; } map[] = {
    {PSB_SELECT, B_SELECT}, {PSB_START, B_START}, {PSB_PAD_UP, B_UP}, {PSB_PAD_RIGHT, B_RIGHT},
    {PSB_PAD_DOWN, B_DOWN}, {PSB_PAD_LEFT, B_LEFT}, {PSB_L2, B_L2}, {PSB_R2, B_R2},
    {PSB_L1, B_L1}, {PSB_R1, B_R1}, {PSB_TRIANGLE, B_TRI}, {PSB_CIRCLE, B_CIR},
    {PSB_CROSS, B_CRO}, {PSB_SQUARE, B_SQU}, {PSB_L3, B_L3}, {PSB_R3, B_R3},
  };
  p.held = 0;
  for (auto& m : map) if (ps2.Button(m.lib)) p.held |= m.bit;
  return true;
}
#endif
