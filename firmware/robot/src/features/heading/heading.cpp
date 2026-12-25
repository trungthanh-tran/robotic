#include "heading.h"
#include "../climb/climb.h"
#include <math.h>

namespace heading {
static bool     fieldOn, imuOk, lost, zeroPending, hold, haveLast;
static float    zero, target, lastDeg, rel;
static uint32_t settleMs;   // time since the driver last gave rotation

static float wrap180(float d) {
  while (d > 180) d -= 360;
  while (d < -180) d += 360;
  return d;
}

static float readDeg() { return HAS_IMU ? hal_headingDeg() : NAN; }

void reset(const cfg::Profile&) {
  fieldOn = cfg::FIELD_ORIENTED_AT_START && HAS_MECANUM;   // plain wheels: never (cannot drive sideways)
  lost = hold = haveLast = false;
  zeroPending = true;                        // re-zero at the first driver input (match start)
  float d = readDeg();
  imuOk = d == d;
  zero = target = lastDeg = imuOk ? d : 0;
  rel = 0;
  settleMs = cfg::HOLD_SETTLE_MS;
}

void stop() { hold = false; }

void update(const Cmd&, const Tick&) {}

bool  ok() { return imuOk && !lost; }
bool  fieldOriented() { return fieldOn && ok(); }
bool  holding() { return hold; }
float relDeg() { return rel; }

void assist(Cmd& c, const Tick& t) {
  if (!HAS_MECANUM && c.fieldToggle) {                   // plain wheels cannot drive sideways: no field-oriented drive
    hal_log("field-oriented drive: plain wheels (HAS_MECANUM 0)");
    c.fieldToggle = false;
  }
  float d = readDeg();
  if (d != d) {                                          // no IMU, or it stopped answering
    if (imuOk && !lost) { lost = true; hal_log("IMU lost: robot-oriented drive, heading hold off"); }
    imuOk = hold = haveLast = false;
    if (c.fieldToggle) hal_log(HAS_IMU ? "field-oriented drive: IMU not working" : "field-oriented drive: no IMU (HAS_IMU 0)");
    return;                                              // command passes through unchanged
  }
  imuOk = true;
  if (lost) {                                            // readings are back, but the angle may be wrong
    if (!c.headingZero) {
      if (c.fieldToggle) hal_log("field-oriented drive: IMU was lost, press D-pad RIGHT to re-zero");
      haveLast = false;
      return;
    }
    lost = false;
    hal_log("IMU back");
  }
  if (c.headingZero || (zeroPending && c.anyInput)) {
    zero = d;
    zeroPending = false;
    if (c.headingZero) hal_log("heading zero: robot faces forward");
  }
  if (c.fieldToggle) {
    fieldOn = !fieldOn;
    hal_log(fieldOn ? "field-oriented drive ON" : "field-oriented drive OFF");
  }
  float rate = (haveLast && t.dt > 0) ? wrap180(d - lastDeg) / t.dt : 0;   // deg/s, + = clockwise
  lastDeg = d;
  haveLast = true;
  rel = wrap180(d - zero);

  bool moving = c.vx != 0 || c.vy != 0;
  if (fieldOn) {                       // stick is field-relative: rotate it by -(heading - zero)
    float a = rel * 0.017453293f, cs = cosf(a), sn = sinf(a);
    float fx = c.vx, fy = c.vy;        // forward / right on the field
    c.vx = fx * cs + fy * sn;
    c.vy = fy * cs - fx * sn;
  }

  // heading hold
  if (c.w != 0) { settleMs = 0; hold = false; return; }        // the driver turns: never fight
  if (settleMs < cfg::HOLD_SETTLE_MS) settleMs += t.dtMs;
  bool allowed = cfg::HEADING_HOLD && moving && !c.approach && !climb::mode() && !climb::lifted();
  if (!allowed) { hold = false; return; }                     // stick centred: no creep
  if (!hold) {
    if (settleMs < cfg::HOLD_SETTLE_MS) return;                // still turning from momentum
    hold = true;
    target = d;
  }
  float e = wrap180(target - d);                               // + = must turn clockwise
  float p = fabsf(e) < cfg::HOLD_DEADBAND_DEG ? 0 : cfg::HOLD_KP * e;
  c.w = clampf(p - cfg::HOLD_KD * rate, -cfg::HOLD_MAX_W, cfg::HOLD_MAX_W);
}
}
