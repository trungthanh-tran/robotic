#include "approach.h"
#include "../arm/arm.h"
#include "../climb/climb.h"
#include "../intake/intake.h"
#include <math.h>

namespace approach {
static uint8_t  ph = IDLE;
static bool     latched;                 // finished or cancelled: nothing until R3 is let go
static uint32_t startMs, phaseMs, doneMs;
static uint16_t lostMs;                  // bad readings in a row, ms
static uint8_t  stage = 2;               // slot steps: 0 = one ball to Slot 1, 1 = one to Slot 2, 2 = the rest to Slot 3
// line sensors (HAS_LINE_SENSORS)
static bool     lineMode;                // no distance target: creep to the line instead
static bool     seenL, seenR, squared;   // each front sensor has seen the line; squaring finished
static uint32_t sideMs;                  // when the first sensor saw the line
static int8_t   trim;                    // settings menu: release distance trim, mm (not cleared by reset)

static_assert(cfg::APPROACH_TARGET_MM - cfg::MENU_DIST_MAX_MM > 0, "menu distance trim must keep the release distance above 0");

void setDistTrim(int8_t mm) {
  trim = mm > cfg::MENU_DIST_MAX_MM ? cfg::MENU_DIST_MAX_MM : (mm < -cfg::MENU_DIST_MAX_MM ? -cfg::MENU_DIST_MAX_MM : mm);
}
int8_t distTrim() { return trim; }
int16_t releaseMm() { return cfg::APPROACH_TARGET_MM + trim; }

uint8_t phase() { return ph; }
uint8_t slot() { return active() ? stage + 1 : 0; }
bool active() { return ph == APPROACH || ph == HOLD || ph == RELEASE; }
uint8_t rumble(uint32_t now) { return (ph == DONE && now - doneMs < 300) ? 200 : 0; }

void reset(const cfg::Profile&) {
  ph = IDLE; latched = false; startMs = phaseMs = doneMs = 0; lostMs = 0; stage = 2;
  lineMode = seenL = seenR = squared = false; sideMs = 0;
}
bool onLine() { return active() && lineMode; }

// Match over, failsafe, reset: forget the run; R3 must be let go before it starts again.
void stop() { if (active()) ph = IDLE; latched = true; }

void update(const Cmd&, const Tick&) {}  // everything happens in assist()

// Ends the run. The driver's command passes through from now on.
static void finish(uint8_t next, const char* why) { ph = next; latched = true; hal_log(why); }

static bool blocked() { return climb::mode() || climb::lifted() || arm::angle() < cfg::ARM_LOWERED; }

// Release distance and tolerance of the current stage. A ball lands further
// out on the stepped mountain the further away the robot stands. The menu trim
// shifts all three (the sensor sits a little further back or forth than planned).
static int16_t targetMm() {
  return (stage == 0 ? cfg::APPROACH_SLOT1_MM : (stage == 1 ? cfg::APPROACH_SLOT2_MM : cfg::APPROACH_TARGET_MM)) + trim;
}
static int16_t tolMm() { return stage < 2 ? cfg::APPROACH_STEP_TOL_MM : cfg::APPROACH_TOL_MM; }

// Forward power for a distance error (mm, + = too far): proportional, at least
// APPROACH_MIN so the robot really arrives, at most APPROACH_MAX.
static float speedFor(int16_t err) {
  float a = fabsf(cfg::APPROACH_KP * err);
  a = clampf(a, cfg::APPROACH_MIN, cfg::APPROACH_MAX);
  return err > 0 ? a : -a;
}

// Line sensors under the front corners: the sensor that has seen the line stays
// on it, the other one drives on until it sees it too, so the robot ends square
// to the line. A mecanum robot turning with w also moves its "stopped" side, so
// the turn is LINE_PIVOT x vx: the robot pivots about the waiting sensor.
static void lookAtLine(uint32_t now) {
  uint8_t s = HAS_LINE_SENSORS ? hal_lineSensors() : 0;
  if (s & 1) seenL = true;
  if (s & 2) seenR = true;
  if ((seenL || seenR) && !sideMs) sideMs = now;
}
static void squareUp(float v, float& vx, float& w) {
  if (seenL && !seenR)      { vx = v / 2; w = -v / 2 * cfg::LINE_PIVOT; }   // left sensor waits
  else if (seenR && !seenL) { vx = v / 2; w = v / 2 * cfg::LINE_PIVOT; }    // right sensor waits
  else                        vx = v;
}
static void startLine() { seenL = seenR = squared = false; sideMs = 0; }

// Front distance. With the second sensor (HAS_DISTANCE2): the mean of both and how
// askew the robot stands (skew = left - right, mm; + = turn clockwise). One reading
// bad, or the two too far apart (one sensor looks past the mountain's edge): the
// nearer good reading and no turning (pair = false).
static int16_t frontMm(int16_t& skew, bool& pair) {
  int16_t d = hal_distanceMm();
  skew = 0; pair = false;
  if (!(HAS_DISTANCE && HAS_DISTANCE2)) return d;
  int16_t d2 = hal_distance2Mm();
  bool ok1 = d >= 0 && d <= cfg::APPROACH_RANGE_MM, ok2 = d2 >= 0 && d2 <= cfg::APPROACH_RANGE_MM;
  if (ok1 && ok2) {
    int16_t k = d - d2;
    if (k <= cfg::DIST2_MAX_SKEW_MM && k >= -cfg::DIST2_MAX_SKEW_MM) { skew = k; pair = true; return (int16_t)((d + d2) / 2); }
    return d < d2 ? d : d2;
  }
  return ok1 ? d : (ok2 ? d2 : d);
}
// Turn towards square: proportional, at least APPROACH_MIN (TT motors), at most DIST2_MAX_W.
static float turnFor(int16_t skew) {
  float a = clampf(fabsf(cfg::DIST2_KP * skew), cfg::APPROACH_MIN, cfg::DIST2_MAX_W);
  return skew > 0 ? a : -a;
}

void assist(Cmd& c, const Tick& t) {
  uint32_t now = t.now;
  if (!c.approach) {                                   // dead-man let go: driver has control
    if (active()) hal_log("approach: cancelled, R3 released");
    ph = IDLE; latched = false;
    return;
  }
  if (latched) return;
  if (ph == IDLE) {                                    // R3 just pressed: may we start?
    int16_t skew0; bool pair0;
    int16_t d = HAS_DISTANCE ? frontMm(skew0, pair0) : -1;
    if (climb::mode() || climb::lifted()) { finish(IDLE, "approach: blocked in climb mode"); return; }
    if (arm::angle() < cfg::ARM_LOWERED) { finish(IDLE, "approach: blocked, arm is lowered"); return; }
    lineMode = d < 0 || d > cfg::APPROACH_RANGE_MM;   // nothing to measure: line sensors only
    if (lineMode && !HAS_LINE_SENSORS) {
      finish(IDLE, d < 0 ? "approach: no distance sensor" : "approach: nothing in range");
      return;
    }
    ph = APPROACH; startMs = phaseMs = now; lostMs = 0; stage = 2; startLine();
    hal_log(lineMode ? "approach: started, creeping to the line" : "approach: started");
  }
  if (c.slotSteps && lineMode) hal_log("approach: slot steps need the distance sensor");
  // R3 held + D-pad DOWN before the release starts: slot steps (flag 40 needs a green in every slot)
  if (c.slotSteps && !lineMode && stage == 2 && ph != RELEASE) {
    stage = 0; ph = APPROACH; startMs = phaseMs = now;
    hal_log("approach: slot steps, one ball each to Slot 1 and Slot 2, the rest to Slot 3");
  }
  float stick = fmaxf(fmaxf(fabsf(c.vx), fabsf(c.vy)), fabsf(c.w));
  if (stick > cfg::APPROACH_OVERRIDE) { finish(IDLE, "approach: driver override"); return; }
  if (blocked()) { finish(IDLE, "approach: cancelled, climb mode or arm lowered"); return; }
  if (ph != RELEASE && now - startMs > cfg::APPROACH_TIMEOUT_MS) { finish(IDLE, "approach: timeout, target not reached"); return; }

  if (ph == RELEASE) {
    // intake says the release finished (no target balls left / hopper empty;
    // no colour sensor: the timed release has run its full time)
    bool empty = intake::releaseDone();
    if (empty || now - phaseMs > cfg::APPROACH_RELEASE_MS) {
      finish(DONE, empty ? "approach: done" : "approach: release timeout");
      doneMs = now;
      return;
    }
    if (stage < 2 && intake::ejected() > 0) {        // one ball out: on to the next slot (closer)
      stage++; ph = APPROACH; startMs = phaseMs = now;
      hal_log(stage == 1 ? "approach: Slot 1 done, moving to Slot 2" : "approach: Slot 2 done, moving to Slot 3");
    }
  }

  float v = 0, w = 0;
  if (lineMode) {                                      // creep forward, square up on the line, release
    lookAtLine(now);
    if (ph == APPROACH) {
      if (seenL && seenR) { ph = HOLD; phaseMs = now; hal_log("approach: square on the line"); }
      else if (sideMs && now - sideMs > cfg::LINE_SQUARE_MS) { finish(IDLE, "approach: only one line sensor found the line"); return; }
      else squareUp(cfg::LINE_CREEP, v, w);
    }
    if (ph == HOLD && now - phaseMs >= cfg::APPROACH_SETTLE_MS) { ph = RELEASE; phaseMs = now; hal_log("approach: at the line, releasing"); }
    float s = t.profile && t.profile->speed > 0.05f ? t.profile->speed : 1.0f;
    c.vx = clampf(v / s, -1, 1); c.vy = 0; c.w = clampf(w / s, -1, 1); c.precision = false;
    c.release = ph == RELEASE; c.purge = false; c.spit = false; c.releaseAll = false;
    return;
  }
  int16_t skew; bool pair;
  int16_t d = frontMm(skew, pair);
  if (d < 0 || d > cfg::APPROACH_RANGE_MM) {           // bad reading: stand still
    if (lostMs < 60000u) lostMs += (uint16_t)t.dtMs;
    if (ph != RELEASE && lostMs >= cfg::APPROACH_LOST_MS) { finish(IDLE, "approach: target lost"); return; }
  } else {
    lostMs = 0;
    int16_t err = d - targetMm(), tol = tolMm();
    bool inDist = err <= tol && err >= -tol;
    bool square = !pair || (skew <= cfg::DIST2_TOL_MM && skew >= -cfg::DIST2_TOL_MM);   // HAS_DISTANCE2: facing the face
    bool there = inDist && square;
    bool squaring = false;
    if (ph == APPROACH) {
      // line sensors near the mountain: once one side has crossed the line, finish squaring up first
      bool nearLine = false;
      if (HAS_LINE_SENSORS && !squared && d <= cfg::LINE_SQUARE_RANGE_MM) {
        lookAtLine(now);
        if (seenL && seenR) { squared = true; hal_log("approach: square on the line"); }
        else if (sideMs && now - sideMs > cfg::LINE_SQUARE_MS) { squared = true; hal_log("approach: could not square on the line"); }
        else { squaring = seenL || seenR; nearLine = true; }
      }
      // near the line: no faster than LINE_CREEP (the drive ramps down slowly: arriving faster, the
      // first sensor runs past the line before the robot stops, and it ends askew)
      float s = speedFor(err);
      if (nearLine) { float cap = fmaxf(cfg::LINE_CREEP, cfg::APPROACH_MIN); s = s > cap ? cap : (s < -cap ? -cap : s); }
      if (squaring) { float vx = 0; squareUp(fmaxf(s, cfg::APPROACH_MIN), vx, w); v = vx; }
      else if (there) { ph = HOLD; phaseMs = now; }
      else if (!inDist) v = s;                         // (at the distance but askew: turn on the spot)
    }
    if (ph == HOLD || ph == RELEASE) {                 // small corrections only
      if (!inDist) v = err > 0 ? cfg::APPROACH_MIN : -cfg::APPROACH_MIN;
    }
    if (!square && !squaring) w = turnFor(skew);       // second sensor: turn until both read the same
    if (ph == HOLD) {
      if (!there) phaseMs = now;                       // settle again
      else if (now - phaseMs >= cfg::APPROACH_SETTLE_MS) { ph = RELEASE; phaseMs = now; hal_log("approach: at the mountain, releasing"); }
    }
  }
  // take over the command: straight drive only, own speed (profile and L1 ignored)
  float s = t.profile && t.profile->speed > 0.05f ? t.profile->speed : 1.0f;
  c.vx = clampf(v / s, -1, 1); c.vy = 0; c.w = clampf(w / s, -1, 1); c.precision = false;
  c.release = ph == RELEASE; c.purge = false; c.spit = false; c.releaseAll = false;
}
}
