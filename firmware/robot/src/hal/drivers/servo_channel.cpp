#ifdef ARDUINO
#include <Arduino.h>
#include "servo_channel.h"
// Arduino builds every file in src/, also on boards that never use this driver
// (ThingBot drives its servos through the PCA9685). So the servo library is only
// required when it is present; without it begin() says what to install.
#if defined(ARDUINO_ARCH_ESP32)
#  if __has_include(<ESP32Servo.h>)
#    include <ESP32Servo.h>        // ESP32 pin-table boards: install "ESP32Servo"
#    define SERVO_LIB 1
#  else
#    define SERVO_LIB 0
#  endif
#else
#  include <Servo.h>
#  define SERVO_LIB 1
#endif

#if SERVO_LIB
static Servo   pool[8];            // static: no dynamic allocation on small boards
static uint8_t used;
#endif

void ServoChannel::begin(uint8_t pin) {
#if !SERVO_LIB
  (void)pin;
  Serial.println(F("ServoChannel: install the ESP32Servo library for servos on GPIO pins"));
#else
  if (used >= 8) return;
  Servo* s = &pool[used++];
  s->attach(pin);
  impl = s;
#endif
}

void ServoChannel::angle(float deg) {
#if SERVO_LIB
  if (impl) ((Servo*)impl)->writeMicroseconds(544 + (int)(deg * (2400 - 544) / 180.0f));
#else
  (void)deg;
#endif
}

void ServoChannel::speed(float v) {
#if SERVO_LIB
  if (impl) ((Servo*)impl)->writeMicroseconds(1500 + (int)(v * 500));
#else
  (void)v;
#endif
}
#endif
