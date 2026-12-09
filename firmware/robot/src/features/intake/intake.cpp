#include "intake.h"

namespace intake {
static bool     isOn, tgtOrange = true, releasingAll, sortIn = cfg::SORT_AT_INTAKE;
static uint8_t  nOr, nGr;                       // believed hopper contents
static uint32_t rejectUntil, releaseAcc, ballSince, jamUntil, phaseSince;
static Ball     lastBall = BALL_NONE, ejectCol = BALL_NONE;
enum RelPhase : uint8_t { R_FEED, R_EJECT, R_KEEP };
static RelPhase relPhase;
static uint8_t  keepStreak;
static bool     relDone;                        // latched until the button is let go
enum Want : uint8_t { W_NONE, W_TARGET, W_WRONG };

static Ball targetBall() { return tgtOrange ? BALL_ORANGE : BALL_GREEN; }
static bool matches(Ball b, Want w) { return w == W_TARGET ? b == targetBall() : b != targetBall(); }
static uint8_t remaining(Want w) {
  if (w == W_TARGET) return tgtOrange ? nOr : nGr;
  return tgtOrange ? nGr : nOr;
}
static void countDown(Ball b) {
  if (b == BALL_ORANGE && nOr) nOr--;
  else if (b == BALL_GREEN && nGr) nGr--;
  else if (b == BALL_UNKNOWN) { if (nOr) nOr--; else if (nGr) nGr--; }
}

uint8_t total() { return nOr + nGr; }
bool targetOrange() { return tgtOrange; }
bool sortAtIntake() { return sortIn; }
bool on() { return isOn; }
uint8_t nOrange() { return nOr; }
uint8_t nGreen() { return nGr; }

void reset(bool targetOrange_, bool sortAtIntake_) {
  isOn = false; tgtOrange = targetOrange_; sortIn = sortAtIntake_; releasingAll = false;
  nOr = nGr = 0; rejectUntil = releaseAcc = ballSince = jamUntil = phaseSince = 0;
  lastBall = ejectCol = BALL_NONE; relPhase = R_FEED; keepStreak = 0; relDone = false;
}

void stop() { hal_servoSpeed(S_INTAKE, 0); }

void update(const Cmd& c, uint32_t now, uint32_t dtMs) {
  if (c.targetToggle) tgtOrange = !tgtOrange;
  if (c.intakeToggle) isOn = !isOn;
  if (c.sortToggle) { sortIn = !sortIn; hal_log(sortIn ? "sort at intake ON" : "sort at intake OFF: collect all"); }
  if (c.releaseAll && total() > 0) releasingAll = true;

  Ball b = hal_ballColour();
  bool newBall = b != BALL_NONE && lastBall == BALL_NONE;
  bool gone = b == BALL_NONE && lastBall != BALL_NONE;
  // error: a ball sitting in the throat too long = jam -> reverse pulse
  if (b == BALL_NONE) ballSince = 0; else if (!ballSince) ballSince = now;
  if (HAS_COLOUR_SENSOR && ballSince && now - ballSince > cfg::JAM_MS && relPhase != R_KEEP) {
    jamUntil = now + 400; ballSince = now; hal_log("intake jam: reversing");
  }

  Want want = c.purge ? W_WRONG : ((c.release || releasingAll) ? W_TARGET : W_NONE);
  float roller = 0, gate = cfg::GATE_CLOSED;

  if ((int32_t)(jamUntil - now) > 0) {
    roller = cfg::INTAKE_REJECT;
  } else if (want != W_NONE && !HAS_COLOUR_SENSOR) {
    // no sensor: plain timed release of everything
    gate = cfg::GATE_OPEN; roller = cfg::INTAKE_RELEASE;
    releaseAcc += dtMs;
    while (releaseAcc >= cfg::RELEASE_MS_PER_BALL) { releaseAcc -= cfg::RELEASE_MS_PER_BALL; countDown(BALL_UNKNOWN); }
    if (!total()) releasingAll = false;
  } else if (want != W_NONE && relDone) {
    // finished: hold everything closed until the button is released
  } else if (want != W_NONE) {
    gate = cfg::GATE_OPEN;
    if (relPhase == R_FEED) {
      roller = cfg::INTAKE_RELEASE;                         // nudge the next ball to the sensor
      if (!phaseSince) phaseSince = now;
      if (newBall) {
        phaseSince = now;
        if (b == BALL_ORANGE && !nOr) nOr++;                // a ball we never counted:
        if (b == BALL_GREEN && !nGr) nGr++;                 // correct the belief
        if (matches(b, want)) { relPhase = R_EJECT; ejectCol = b; }
        else relPhase = R_KEEP;
      } else if (now - phaseSince > cfg::FEED_TIMEOUT_MS) {
        nOr = nGr = 0; releasingAll = false; relDone = true;  // nothing came: hopper is empty
        hal_log("release: hopper empty");
      }
    } else if (relPhase == R_EJECT) {
      roller = cfg::INTAKE_RELEASE;
      if (gone) { countDown(ejectCol); keepStreak = 0; relPhase = R_FEED; phaseSince = now; }
    } else {                                                // R_KEEP: pull it back in gently
      roller = cfg::INTAKE_KEEP;
      if (now - phaseSince >= cfg::KEEP_MS) { keepStreak++; relPhase = R_FEED; phaseSince = now; }
    }
    // done: every ball was kept once in a row, or (target release only) none of
    // the target colour is left. Purge ignores counts: strays must still go.
    if (relPhase == R_FEED && ((want == W_TARGET && remaining(want) == 0) || keepStreak > total())) {
      releasingAll = false; keepStreak = 0; relDone = true;
      gate = cfg::GATE_CLOSED; roller = 0;
    }
  } else {
    relPhase = R_FEED; phaseSince = 0; keepStreak = 0; releaseAcc = 0; relDone = false;
    if (newBall && isOn) {                                  // a new ball coming in
      bool wanted = b == targetBall() || !sortIn;
      if (wanted && total() < cfg::HOPPER_CAP) {
        if (b == BALL_GREEN) nGr++; else nOr++;
      } else rejectUntil = now + cfg::REJECT_MS;           // wrong colour or full
    }
    if (total() >= cfg::HOPPER_CAP) isOn = false;
    if ((int32_t)(rejectUntil - now) > 0) roller = cfg::INTAKE_REJECT;
    else if (c.spit) roller = cfg::INTAKE_REJECT;
    else if (isOn) roller = cfg::INTAKE_IN;
  }
  lastBall = b;
  hal_servoSpeed(S_INTAKE, roller);
  hal_servoAngle(S_GATE, gate);
}
}
