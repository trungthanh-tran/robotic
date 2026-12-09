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

uint8_t phase() { return ph; }
uint8_t slot() { return active() ? stage + 1 : 0; }
bool active() { return ph == APPROACH || ph == HOLD || ph == RELEASE; }
uint8_t rumble(uint32_t now) { return (ph == DONE && now - doneMs < 300) ? 200 : 0; }

void reset(const cfg::Profile&) { ph = IDLE; latched = false; startMs = phaseMs = doneMs = 0; lostMs = 0; stage = 2; }

// Match over, failsafe, reset: forget the run; R3 must be let go before it starts again.
void stop() { if (active()) ph = IDLE; latched = true; }

void update(const Cmd&, const Tick&) {}  // everything happens in assist()

// Ends the run. The driver's command passes through from now on.
static void finish(uint8_t next, const char* why) { ph = next; latched = true; hal_log(why); }

static bool blocked() { return climb::mode() || climb::lifted() || arm::angle() < cfg::ARM_LOWERED; }

// Release distance and tolerance of the current stage. A ball lands further
// out on the stepped mountain the further away the robot stands.
static int16_t targetMm() {
  return stage == 0 ? cfg::APPROACH_SLOT1_MM : (stage == 1 ? cfg::APPROACH_SLOT2_MM : cfg::APPROACH_TARGET_MM);
}
static int16_t tolMm() { return stage < 2 ? cfg::APPROACH_STEP_TOL_MM : cfg::APPROACH_TOL_MM; }

// Forward power for a distance error (mm, + = too far): proportional, at least
// APPROACH_MIN so the robot really arrives, at most APPROACH_MAX.
static float speedFor(int16_t err) {
  float a = fabsf(cfg::APPROACH_KP * err);
  a = clampf(a, cfg::APPROACH_MIN, cfg::APPROACH_MAX);
  return err > 0 ? a : -a;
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
    int16_t d = HAS_DISTANCE ? hal_distanceMm() : -1;
    if (climb::mode() || climb::lifted()) { finish(IDLE, "approach: blocked in climb mode"); return; }
    if (arm::angle() < cfg::ARM_LOWERED) { finish(IDLE, "approach: blocked, arm is lowered"); return; }
    if (d < 0) { finish(IDLE, "approach: no distance sensor"); return; }
    if (d > cfg::APPROACH_RANGE_MM) { finish(IDLE, "approach: nothing in range"); return; }
    ph = APPROACH; startMs = phaseMs = now; lostMs = 0; stage = 2;
    hal_log("approach: started");
  }
  // R3 held + D-pad DOWN before the release starts: slot steps (flag 40 needs a green in every slot)
  if (c.slotSteps && stage == 2 && ph != RELEASE) {
    stage = 0; ph = APPROACH; startMs = phaseMs = now;
    hal_log("approach: slot steps, one ball each to Slot 1 and Slot 2, the rest to Slot 3");
  }
  float stick = fmaxf(fmaxf(fabsf(c.vx), fabsf(c.vy)), fabsf(c.w));
  if (stick > cfg::APPROACH_OVERRIDE) { finish(IDLE, "approach: driver override"); return; }
  if (blocked()) { finish(IDLE, "approach: cancelled, climb mode or arm lowered"); return; }
  if (ph != RELEASE && now - startMs > cfg::APPROACH_TIMEOUT_MS) { finish(IDLE, "approach: timeout, target not reached"); return; }

  if (ph == RELEASE) {
    // intake says the release finished (no target balls left / hopper empty)
    bool empty = intake::releaseDone() || (!HAS_COLOUR_SENSOR && intake::total() == 0);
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

  int16_t d = hal_distanceMm();
  float v = 0;
  if (d < 0 || d > cfg::APPROACH_RANGE_MM) {           // bad reading: stand still
    if (lostMs < 60000u) lostMs += (uint16_t)t.dtMs;
    if (ph != RELEASE && lostMs >= cfg::APPROACH_LOST_MS) { finish(IDLE, "approach: target lost"); return; }
  } else {
    lostMs = 0;
    int16_t err = d - targetMm(), tol = tolMm();
    bool there = err <= tol && err >= -tol;
    if (ph == APPROACH) {
      if (there) { ph = HOLD; phaseMs = now; }
      else v = speedFor(err);
    }
    if (ph == HOLD || ph == RELEASE) {                 // small corrections only
      if (!there) v = err > 0 ? cfg::APPROACH_MIN : -cfg::APPROACH_MIN;
    }
    if (ph == HOLD) {
      if (!there) phaseMs = now;                       // settle again
      else if (now - phaseMs >= cfg::APPROACH_SETTLE_MS) { ph = RELEASE; phaseMs = now; hal_log("approach: at the mountain, releasing"); }
    }
  }
  // take over the command: straight drive only, own speed (profile and L1 ignored)
  float s = t.profile && t.profile->speed > 0.05f ? t.profile->speed : 1.0f;
  c.vx = clampf(v / s, -1, 1); c.vy = 0; c.w = 0; c.precision = false;
  c.release = ph == RELEASE; c.purge = false; c.spit = false; c.releaseAll = false;
}
}
