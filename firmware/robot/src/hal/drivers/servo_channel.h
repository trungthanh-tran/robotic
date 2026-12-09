// drivers/servo_channel.h - one hobby servo: 180-degree (angle) or 360-degree (speed).
#pragma once
#include <stdint.h>
class ServoChannel {
public:
  void begin(uint8_t pin);
  void angle(float deg);    // 0..180
  void speed(float speed);  // -1..1, 0 = stop
private:
  void* impl = nullptr;     // Servo object (Servo.h or ESP32Servo.h)
};
