// drivers/imu_mpu6050.h - MPU6050 (GY-521) yaw from the Z gyro, Wire only, no
// library. begin() measures the gyro bias while the robot stands still
// (IMU_CAL_MS); headingDeg() integrates the Z rate at every call.
// Yaw drifts slowly after calibration (typically around 1 deg/min): the person
// driving re-zeroes with D-pad RIGHT when needed. After 5 failed reads in a row
// the sensor counts as lost (NAN) until the next power-up.
// IMU_INVERT in config.h if it is mounted upside down.
// Wiring: VCC 5 V (GY-521 has a regulator), GND, SDA 20, SCL 21 on the Mega, AD0 open (0x68).
#pragma once
#include <stdint.h>
class ImuMpu6050 {
public:
  bool  begin(uint16_t calMs);   // robot must be still; false: sensor not found
  float headingDeg();            // degrees, + = clockwise, not wrapped; NAN if not found or lost
private:
  bool     readGz(int16_t& gz);
  bool     ok = false;
  uint8_t  fails = 0;            // I2C errors in a row: 5 -> lost
  float    yaw = 0, bias = 0;    // degrees, raw counts
  uint32_t lastUs = 0;
};
