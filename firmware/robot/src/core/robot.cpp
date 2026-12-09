// core/robot.cpp - runs every feature in core/features.cpp once per tick, and
// owns the safety rules that apply to all of them:
//   soft start, PS2 failsafe, match-over stop, drive lockout while hanging.
#include "robot.h"
#include "feature.h"
#include "../../config.h"
#include "../features/drive/drive.h"
#include "../features/intake/intake.h"
#include "../features/arm/arm.h"
#include "../features/climb/climb.h"
#include "../features/match/match.h"
#include "../features/heading/heading.h"
#include "../features/approach/approach.h"

static Status   st;
static uint16_t prevHeld;
static uint32_t lastPadOk, lastTick, bootMs;
static bool     booted;

static void stopAll() {
  for (uint8_t i = 0; i < FEATURE_COUNT; i++) FEATURES[i].stop();
}

static void updateStatus(uint32_t now) {
  st.matchRunning = match::state() == match::RUN;
  st.matchOver = match::state() == match::OVER;
  st.resumed = match::resumed();
  st.secondsLeft = match::secondsLeft(now);
  st.climbMode = climb::mode();
  st.lifted = climb::lifted();
  st.targetOrange = intake::targetOrange();
  st.sortAtIntake = intake::sortAtIntake();
  st.profile = match::profile();
  st.hopper = intake::total(); st.nOrange = intake::nOrange(); st.nGreen = intake::nGreen();
  st.armDeg = arm::angle();
  st.approachPhase = approach::phase();
  st.climbPhase = climb::phase();
  for (uint8_t i = 0; i < 4; i++) st.wheel[i] = drive::wheel(i);
  st.fieldOriented = heading::fieldOriented(); st.headingHold = heading::holding();
}

void robot_reset() {
  const cfg::Profile& pf = match::currentProfile();
  for (uint8_t i = 0; i < FEATURE_COUNT; i++) FEATURES[i].reset(pf);
  match::reset();
}

void robot_begin() {
  robot_reset();
  bootMs = lastTick = lastPadOk = hal_millis();
  match::begin(bootMs);                     // resume the timer after a mid-match restart
  booted = true;
}

void robot_step(const Pad& pad, bool padOk, uint32_t now) {
  if (!booted) robot_begin();
  uint32_t dtMs = now - lastTick;
  lastTick = now;
  float dt = dtMs / 1000.0f;
  if (padOk) lastPadOk = now;

  // safety: soft start and controller-loss failsafe
  st.padOk = padOk;
  st.failsafe = (now - lastPadOk) > cfg::PAD_TIMEOUT_MS;
  if (now - bootMs < cfg::SOFT_START_MS || st.failsafe) { stopAll(); return; }
  if (!padOk) return;                       // keep last outputs until the timeout

  Cmd c = decodePad(pad, prevHeld, climb::mode());
  prevHeld = pad.held;

  if (match::preMatch(pad, c)) {            // quick config before the match
    intake::reset(match::currentProfile());   // target colour / sorting may have changed
    return;
  }
  if (match::resetRequested(pad, now)) {    // SELECT+START held: reset, at any time
    robot_reset();
    match::forget();
    stopAll();
    hal_log("reset");
    updateStatus(now);
    return;
  }
  match::update(c, now);
  if (match::state() == match::OVER) {
    stopAll();
  } else {
    Tick t = { now, dtMs, dt, &match::currentProfile() };
    for (uint8_t i = 0; i < FEATURE_COUNT; i++)      // driver aids first
      if (FEATURES[i].assist) FEATURES[i].assist(c, t);
    for (uint8_t i = 0; i < FEATURE_COUNT; i++) FEATURES[i].update(c, t);
  }
  uint8_t buzz = match::rumble(now, intake::total() >= cfg::HOPPER_CAP && !intake::on());
  uint8_t done = approach::rumble(now);                       // macro finished
  if (done > buzz) buzz = done;
  done = climb::rumble(now);                                  // auto-climb done / aborted
  hal_rumble(buzz > done ? buzz : done);

  updateStatus(now);
}

const Status& robot_status() { return st; }
