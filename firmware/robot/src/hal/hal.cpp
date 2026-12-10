// hal.cpp - hal_* functions forward to the selected board.
#include "board.h"
#include "../../config.h"

void     hal_begin() { board().begin(); }
uint32_t hal_millis() { return board().millis(); }
bool     hal_readPad(Pad& p) { return board().readPad(p); }
void     hal_rumble(uint8_t s) { board().rumble(s); }
void     hal_motor(Motor m, float p) {               // clamp, then MOTOR_INVERT for every board
  p = p < -1 ? -1 : (p > 1 ? 1 : p);
  board().motor(m, cfg::MOTOR_INVERT[m] ? -p : p);
}
void     hal_servoAngle(ServoCh s, float d) { board().servoAngle(s, d < 0 ? 0 : (d > 180 ? 180 : d)); }
void     hal_servoSpeed(ServoCh s, float v) { board().servoSpeed(s, v < -1 ? -1 : (v > 1 ? 1 : v)); }
Ball     hal_ballColour() { return board().ballColour(); }
bool     hal_colourRaw(ColourRaw& o) { return board().colourRaw(o); }
bool     hal_colourOk() { return board().colourOk(); }
bool     hal_hookSwitch() { return board().hookSwitch(); }
bool     hal_hopperBeam() { return board().hopperBeam(); }
float    hal_batteryVolts() { return board().batteryVolts(); }
float    hal_headingDeg() {                                   // wrapped to -180..180
  float d = board().headingDeg();
  if (d != d) return d;                                       // NAN: no IMU
  d = fmodf(d, 360.0f);
  if (d > 180) d -= 360; else if (d < -180) d += 360;
  return d;
}
int16_t  hal_distanceMm() {
  int16_t d = board().distanceMm();
  return (d < 0) ? -1 : (d > cfg::DIST_MAX_MM ? cfg::DIST_MAX_MM : d);
}
uint8_t  hal_lineSensors() { return board().lineSensors() & 3; }
int16_t  hal_distance2Mm() {
  int16_t d = board().distance2Mm();
  return (d < 0) ? -1 : (d > cfg::DIST_MAX_MM ? cfg::DIST_MAX_MM : d);
}
float    hal_currentA() { return board().currentA(); }
bool     hal_barMark() { return board().barMark(); }
void     hal_log(const char* m) { board().log(m); }
void     hal_display(uint8_t r, const char* t) { board().display(r, t); }
bool     hal_menuButton() { return board().menuButton(); }
bool     hal_liftLimit() { return board().liftLimit(); }
bool     hal_traverseEnd() { return board().traverseEnd(); }
bool     hal_nvRead(uint16_t a, uint8_t* b, uint8_t n) { return board().nvRead(a, b, n); }
void     hal_nvWrite(uint16_t a, const uint8_t* b, uint8_t n) { board().nvWrite(a, b, n); }
