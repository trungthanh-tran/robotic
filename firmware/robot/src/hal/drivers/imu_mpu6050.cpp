#ifdef ARDUINO
#include "../../../config.h"
#include "imu_mpu6050.h"
#include <math.h>
#if HAS_IMU
#include <Arduino.h>
#include <Wire.h>

static const uint8_t ADDR = 0x68;           // AD0 open / to GND
static const float   LSB_PER_DPS = 65.5f;   // gyro range +-500 deg/s

static bool writeReg(uint8_t reg, uint8_t v) {
  Wire.beginTransmission(ADDR);
  Wire.write(reg);
  Wire.write(v);
  return Wire.endTransmission() == 0;
}

bool ImuMpu6050::readGz(int16_t& gz) {
  Wire.beginTransmission(ADDR);
  Wire.write((uint8_t)0x47);                // GYRO_ZOUT_H
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(ADDR, (uint8_t)2) != 2) return false;
  uint8_t hi = Wire.read();
  uint8_t lo = Wire.read();
  gz = (int16_t)((hi << 8) | lo);
  return true;
}

bool ImuMpu6050::begin(uint16_t calMs) {
  Wire.begin();
#if defined(WIRE_HAS_TIMEOUT)
  Wire.setWireTimeout(3000, true);          // a stuck bus must not freeze the robot
#endif
  ok = writeReg(0x6B, 0x01)                 // wake up, clock from the X gyro PLL
    && writeReg(0x1A, 0x03)                 // digital low-pass about 44 Hz
    && writeReg(0x1B, 0x08);                // gyro +-500 deg/s
  if (!ok) return false;
  delay(50);
  int32_t sum = 0;
  uint16_t n = 0;
  uint32_t start = millis();
  while (millis() - start < calMs) {        // bias: average rate while standing still
    int16_t gz;
    if (readGz(gz)) { sum += gz; n++; }
    delay(2);
  }
  if (n == 0) { ok = false; return false; }
  bias = (float)sum / n;
  yaw = 0;
  fails = 0;
  lastUs = micros();
  return true;
}

float ImuMpu6050::headingDeg() {
  if (!ok) return NAN;
  int16_t gz;
  uint32_t us = micros();
  if (!readGz(gz)) {
    if (++fails >= 5) ok = false;           // lost: the robot falls back to robot-oriented drive
    return ok ? yaw : NAN;
  }
  fails = 0;
  float dt = (us - lastUs) * 1e-6f;
  lastUs = us;
  float dps = (gz - bias) / LSB_PER_DPS;    // Z up: + = anticlockwise seen from above
  yaw += (cfg::IMU_INVERT ? dps : -dps) * dt;
  return yaw;
}
#else
bool  ImuMpu6050::begin(uint16_t) { return false; }
float ImuMpu6050::headingDeg() { return NAN; }
bool  ImuMpu6050::readGz(int16_t&) { return false; }
#endif
#endif
