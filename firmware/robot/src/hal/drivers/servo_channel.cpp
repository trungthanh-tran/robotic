#ifdef ARDUINO
#include <Arduino.h>
#if defined(ARDUINO_ARCH_ESP32)
#include <ESP32Servo.h>            // ESP32 boards: install "ESP32Servo"
#else
#include <Servo.h>
#endif
#include "servo_channel.h"

static Servo   pool[8];            // static: no dynamic allocation on small boards
static uint8_t used;

void ServoChannel::begin(uint8_t pin) {
  if (used >= 8) return;
  Servo* s = &pool[used++];
  s->attach(pin);
  impl = s;
}

void ServoChannel::angle(float deg) {
  if (impl) ((Servo*)impl)->writeMicroseconds(544 + (int)(deg * (2400 - 544) / 180.0f));
}

void ServoChannel::speed(float v) {
  if (impl) ((Servo*)impl)->writeMicroseconds(1500 + (int)(v * 500));
}
#endif
