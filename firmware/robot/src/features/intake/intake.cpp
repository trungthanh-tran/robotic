#include "intake.h"
#include "../chute/chute.h"

// Ball path (docs/layout.md section 5): roller at the floor -> ball lift (a belt
// the roller servo drives) -> throat at the top with the colour sensor -> raised
// hopper behind it, gate + flap at the front -> fixed chute. Roller forward: up
// the lift, into the hopper. Roller reversed, gate closed: back down the lift and
// out of the mouth (sortRejectMs() covers the ride down). Roller reversed, gate
// open: the flap closes the way down, the ball in the throat goes out on the chute.
// Ball counting. The colour sensor sits in the throat; the hopper is behind it.
//  - A ball is counted when it LEAVES the throat towards the hopper (roller
//    pulling in), not when it is first seen: spat or rejected balls never count.
//  - A colour change at the sensor is a new ball (two touching balls).
//  - Two touching balls of the SAME colour show no gap at the sensor. While
//    the roller pulls in, one ball passes in about BALL_PASS_MS; if the colour
//    stays 1.5x that long, the ball in front has gone in and the next one is
//    there (a "split"). A jam means it was one stuck ball: the splits are undone.
//  - With HAS_HOPPER_BEAM, an IR break-beam between throat and hopper counts
//    every crossing (direction from the roller), which gives the exact total;
//    the colour counts are corrected to match it while the intake is idle.
//  - Count check: when a release finds the hopper empty, every ball in it has
//    been pushed out, so the balls ejected (per colour) are the truth; the
//    difference to the counts at the start of the release is logged once
//    ("count was N off (or+1 gr+0)", + = counted too many) and the counts are
//    corrected. A beam correction logs its difference the same way.
//  - Without a colour sensor (HAS_COLOUR_SENSOR 0) nothing can be read or
//    sorted: every ball is collected, counted by the beam if fitted, and a
//    release (R2, L2, START, approach) pushes out everything on a timer:
//    until the beam count is 0 (plus one ball time for the last ball to clear
//    the throat), or, with no count at all, for HOPPER_CAP x
//    RELEASE_MS_PER_BALL (a full hopper).
//  - Colour sensor lost at run time (hal_colourOk() false: I2C errors or frozen
//    values, also "not found" at start-up): the same as no sensor, from that
//    tick on, with one log line; counts made before stay until a release.
//    Hysteresis: sorting comes back only when the sensor has been OK for
//    COLOUR_RECOVER_MS in a row AND the hopper is known empty (a timed release
//    finished, or a reset) with no ball pulled in since, while no release runs.
//    A sensor that flickers therefore never switches modes mid-release, and
//    balls collected while it was lost are never mixed into colour counts.
//  - Restart mid-match (brown-out): core/robot.cpp saves the counts and the
//    roller state in EEPROM and gives them back with restoreCount(). With no
//    usable record it calls forgetCount(): the count is unknown ("unsure",
//    countKnown() false, "hop ?"), so a release never trusts the counts: a
//    sorting release runs until the hopper is found empty (FEED_TIMEOUT_MS) or
//    HOPPER_CAP + 1 balls were kept in a row, a timed release runs for a full
//    hopper, the beam does not correct the colours; START works. Known again
//    when a release finds the hopper empty, or at a reset.
#include <stdio.h>
#include <stdlib.h>
namespace intake {
static bool     isOn, tgtOrange = true, releasingAll, sortIn = cfg::SORT_AT_INTAKE;
static uint8_t  nOr, nGr;                       // believed colours in the hopper
static uint32_t rejectUntil, releaseAcc, ballSince, jamUntil, phaseSince;
static Ball     lastBall = BALL_NONE, ejectCol = BALL_NONE, lastSeen = BALL_ORANGE;
enum RelPhase : uint8_t { R_FEED, R_EJECT, R_KEEP };
static RelPhase relPhase;
static uint8_t  keepStreak;
static bool     relDone;                        // latched until the button is let go
static uint8_t  nOut;                           // balls pushed out in this release
static float    lastRoller;                     // roller command of the previous tick
// hopper beam
static uint8_t  inHopper;                       // beam count
static bool     beamWas, beamSeen, beamFailed;
static int8_t   beamDir;                        // roller direction when the ball started crossing
static uint8_t  sensorEntries;                  // entries counted by the sensor, for the beam self-check
static uint32_t idleSince, beamSince;
static uint16_t visMs;                          // same colour seen this long while pulling in (since the last split)
static uint8_t  splitN;                         // balls added by splits in this unbroken sighting
// count check
static bool     relStarted;                     // a sensor release is running (counts below are valid)
static uint8_t  relOr, relGr;                   // believed colours when the release started
static uint8_t  ejOr, ejGr;                     // balls pushed out in this release, by colour read
static int8_t   lastOff;                        // last count check: counted - real (all colours), 0 = right
// colour sensor health
static bool     colourLost;                     // sensor lost: no sorting, timed release (kept across resets)
static bool     emptied = true;                 // hopper known empty since the loss, no ball pulled in since
static bool     unsure;                         // count lost at a restart: unknown until the hopper is found empty
#if HAS_COLOUR_SENSOR
static uint16_t okMs;                           // sensor OK this long in a row while lost
#endif
enum Want : uint8_t { W_NONE, W_TARGET, W_WRONG };

static bool useBeam() { return HAS_HOPPER_BEAM && !beamFailed; }
static bool useColour() { return HAS_COLOUR_SENSOR && !colourLost; }
static Ball targetBall() { return tgtOrange ? BALL_ORANGE : BALL_GREEN; }
static bool matches(Ball b, Want w) { return w == W_TARGET ? b == targetBall() : b != targetBall(); }
static uint8_t remaining(Want w) {
  if (w == W_TARGET) return tgtOrange ? nOr : nGr;
  return tgtOrange ? nGr : nOr;
}
static void countUp(Ball b) { if (b == BALL_GREEN) nGr++; else nOr++; }   // UNKNOWN counts as orange
static void countDown(Ball b) {
  if (b == BALL_ORANGE && nOr) nOr--;
  else if (b == BALL_GREEN && nGr) nGr--;
  else if (b == BALL_UNKNOWN) { if (nOr) nOr--; else if (nGr) nGr--; }
  else if (nOr) nOr--; else if (nGr) nGr--;       // colour already at 0: count was low
}

uint8_t total() { return useBeam() ? inHopper : nOr + nGr; }
// The robot knows how many balls it holds: colour counting, or the beam.
bool countKnown() { return (useColour() || useBeam()) && !unsure; }
bool colourKnown() { return useColour(); }
// The ball lift: a rejected ball is read at the top and must ride the whole belt back down to the mouth.
uint16_t sortRejectMs() {
  if (!cfg::BALL_LIFT_MM) return cfg::REJECT_MS;
  float down = cfg::BALL_LIFT_MM * 1000.0f / (cfg::BALL_LIFT_MM_S * -cfg::INTAKE_SORT_REJECT);
  return (uint16_t)(cfg::REJECT_MS + down + 0.5f);
}
bool targetOrange() { return tgtOrange; }
bool sortAtIntake() { return sortIn; }
bool on() { return isOn; }
uint8_t nOrange() { return nOr; }
uint8_t nGreen() { return nGr; }
bool beamOk() { return useBeam(); }
bool releaseDone() { return relDone; }
uint8_t ejected() { return nOut; }
int8_t  countOff() { return lastOff; }

void restoreCount(uint8_t o, uint8_t g, uint8_t tot, bool onNow) {
  nOr = o; nGr = g; inHopper = tot; isOn = onNow; unsure = false;
  emptied = tot == 0;
}
void forgetCount() { unsure = true; emptied = false; }

// Count check: keep the difference (counted - real) for the status, log it once if not 0.
static void countCheck(int dOr, int dGr) {
  int d = dOr + dGr;
  lastOff = (int8_t)(d < -127 ? -127 : (d > 127 ? 127 : d));
  if (!dOr && !dGr) return;
  char buf[40];
  snprintf(buf, sizeof buf, "count was %d off (or%+d gr%+d)", abs(d), dOr, dGr);
  hal_log(buf);
}

#if LOG_BALL_PASS
// Measuring BALL_PASS_MS: how long each lone ball is seen at the sensor while
// the roller pulls in (gap before and after, no colour change, idle intake the
// whole time), logged with the median / min / max of the last BALL_PASS_LOG_N.
// The samples are kept across match resets (they measure the hardware).
static uint16_t passMs;                         // the current sighting so far
static bool     passOk;                         // ... is a lone ball pulled in the whole time
static uint16_t passBuf[cfg::BALL_PASS_LOG_N];  // last samples (ring)
static uint8_t  passN, passAt;
static void passLog(Ball b, Ball last, bool colourChange, bool pulling, uint32_t dtMs) {
  if (b == BALL_NONE) {
    if (last != BALL_NONE && passOk && pulling) {           // went into the hopper, gap behind it
      passBuf[passAt] = passMs; passAt = (passAt + 1) % cfg::BALL_PASS_LOG_N;
      if (passN < cfg::BALL_PASS_LOG_N) passN++;
      uint16_t s[cfg::BALL_PASS_LOG_N];
      for (uint8_t i = 0; i < passN; i++) {                 // insertion sort
        uint16_t v = passBuf[i]; uint8_t j = i;
        while (j && s[j - 1] > v) { s[j] = s[j - 1]; j--; }
        s[j] = v;
      }
      char buf[64];
      snprintf(buf, sizeof buf, "ball pass %u ms (last %u: median %u min %u max %u)",
               (unsigned)passMs, (unsigned)passN, (unsigned)s[passN / 2], (unsigned)s[0], (unsigned)s[passN - 1]);
      hal_log(buf);
    }
    passOk = false; passMs = 0;
  } else if (last == BALL_NONE) {                           // a ball appears after a gap
    passOk = pulling; passMs = (uint16_t)dtMs;
  } else {
    if (colourChange || !pulling) passOk = false;           // touching another ball, or not pulled in
    if (passMs < 60000u) passMs += (uint16_t)dtMs;
  }
}
#endif

#if LOG_COLOUR_RAW
// Colour calibration: the raw sensor values behind the classification, the
// ratios the thresholds compare and the result, every COLOUR_LOG_MS.
static uint32_t rawAt;
static uint16_t ratio100(uint16_t a, uint16_t b) {           // a / b in hundredths, capped
  uint32_t q = (uint32_t)a * 100u / (b ? b : 1u);
  return q > 9999u ? 9999u : (uint16_t)q;
}
static void rawLog(Ball b, uint32_t now) {
  if (rawAt && now - rawAt < cfg::COLOUR_LOG_MS) return;
  ColourRaw r;
  if (!hal_colourRaw(r)) return;
  rawAt = now ? now : 1;
  static const char* const NAME[] = {"none", "orange", "green", "unknown"};
  uint16_t rg = ratio100(r.r, r.g), gr = ratio100(r.g, r.r);
  char buf[72];
  snprintf(buf, sizeof buf, "colour r%u g%u b%u c%u r/g %u.%02u g/r %u.%02u %s",
           (unsigned)r.r, (unsigned)r.g, (unsigned)r.b, (unsigned)r.c,
           (unsigned)(rg / 100), (unsigned)(rg % 100), (unsigned)(gr / 100), (unsigned)(gr % 100), b < 4 ? NAME[b] : "?");
  hal_log(buf);
}
#endif

void reset(const cfg::Profile& pf) {
  isOn = false; tgtOrange = pf.targetOrange; sortIn = pf.sortAtIntake; releasingAll = false;
  nOr = nGr = 0; rejectUntil = releaseAcc = ballSince = jamUntil = phaseSince = 0;
  lastBall = ejectCol = BALL_NONE; lastSeen = BALL_ORANGE; relPhase = R_FEED; keepStreak = 0; relDone = false;
  lastRoller = 0; inHopper = 0; beamWas = beamSeen = beamFailed = false; beamDir = 0; sensorEntries = 0; idleSince = beamSince = 0;
  visMs = 0; splitN = 0; nOut = 0;
  relStarted = false; relOr = relGr = ejOr = ejGr = 0; lastOff = 0;
  emptied = true; unsure = false;               // new match: hopper empty (colourLost and okMs are kept)
}

void stop() { hal_servoSpeed(S_INTAKE, 0); }

// Beam edge: a ball finished crossing between throat and hopper.
static void beamUpdate(uint32_t now) {
#if HAS_HOPPER_BEAM
  bool blocked = hal_hopperBeam();
  if (blocked && !beamWas) {                     // a ball starts crossing: the roller says which way
    beamSince = now;
    beamDir = lastRoller > 0.1f ? 1 : (lastRoller < -0.1f ? -1 : 0);
  }
  if (!blocked && beamWas) {                     // ball finished crossing
    beamSeen = true;
    if (beamDir > 0) { if (inHopper < 255) inHopper++; }
    else if (beamDir < 0) { if (inHopper) inHopper--; }
  }
  if (blocked && now - beamSince > cfg::JAM_MS && beamSince) {
    beamSince = 0; hal_log("hopper beam blocked: ball stuck at the hopper entrance");
  }
  beamWas = blocked;
  // self-check: the sensor saw balls go in but the beam never fired
  if (!beamSeen && !beamFailed && sensorEntries >= 3) {
    beamFailed = true; hal_log("hopper beam never triggered: counting with the colour sensor only");
  }
#else
  (void)now;
#endif
}

// While idle, make the colour counts add up to the beam total.
static void reconcile(uint32_t now, bool idle) {
  if (!useBeam() || !idle || unsure) { idleSince = 0; return; }   // unsure: the beam count is not known either
  if (!idleSince) { idleSince = now; return; }
  if (now - idleSince < 300) return;
  uint8_t sum = nOr + nGr;
  if (sum == inHopper) return;
  uint8_t o = nOr, g = nGr;
  while (nOr + nGr < inHopper) countUp(lastSeen);
  while (nOr + nGr > inHopper) countDown(lastSeen);
  hal_log("ball count corrected by the hopper beam");
  countCheck((int)o - nOr, (int)g - nGr);
}

// Colour sensor health: lost -> timed release of everything; back only with hysteresis.
static void colourHealth(bool idle, uint32_t dtMs) {
#if HAS_COLOUR_SENSOR
  bool ok = hal_colourOk();
  if (!colourLost) {
    if (ok) return;
    colourLost = true; okMs = 0; emptied = total() == 0 && !unsure;
    lastBall = BALL_NONE; ballSince = 0; splitN = 0;           // nothing more is read
    relPhase = R_FEED; phaseSince = 0; keepStreak = 0; relStarted = false;   // a running release goes on timed
    hal_log("colour sensor lost: no sorting, timed release of everything");
    return;
  }
  okMs = ok ? (uint16_t)(okMs + dtMs > 60000u ? 60000u : okMs + dtMs) : 0;
  if (okMs >= cfg::COLOUR_RECOVER_MS && emptied && idle) {
    colourLost = false; nOr = nGr = 0;
    hal_log("colour sensor back: sorting on");
  }
#else
  (void)idle; (void)dtMs;
#endif
}

void toggleTarget() { tgtOrange = !tgtOrange; }
void toggleSort() { sortIn = !sortIn; hal_log(sortIn ? "sort at intake ON" : "sort at intake OFF: collect all"); }

void update(const Cmd& c, const Tick& t) {
  uint32_t now = t.now, dtMs = t.dtMs;
  if (c.targetToggle) toggleTarget();
  if (c.intakeToggle) isOn = !isOn;
  if (c.sortToggle) toggleSort();
  colourHealth(!c.release && !c.purge && !c.releaseAll && !releasingAll, dtMs);
  if (c.releaseAll && (total() > 0 || !countKnown())) releasingAll = true;

  Ball b = useColour() ? hal_ballColour() : BALL_NONE;   // not fitted or lost: never trust the board
#if LOG_COLOUR_RAW
  rawLog(b, now);
#endif
  // a new ball: something appears, or the colour changes (two touching balls)
  bool colourChange = b != BALL_NONE && lastBall != BALL_NONE && b != lastBall &&
                      b != BALL_UNKNOWN && lastBall != BALL_UNKNOWN;
  bool newBall = (b != BALL_NONE && lastBall == BALL_NONE) || colourChange;
  bool gone = (b == BALL_NONE && lastBall != BALL_NONE) || colourChange;   // lastBall left the throat
  if (b != BALL_NONE && b != BALL_UNKNOWN) lastSeen = b;
  if (b == BALL_NONE || newBall) splitN = 0;     // a new sighting
  beamUpdate(now);

  // error: a ball sitting in the throat too long = jam -> reverse pulse
  if (b == BALL_NONE) ballSince = 0; else if (!ballSince || colourChange) ballSince = now;
  if (useColour() && ballSince && now - ballSince > cfg::JAM_MS && relPhase != R_KEEP) {
    jamUntil = now + 400; ballSince = now; hal_log("intake jam: reversing");
    if (splitN) hal_log("intake jam: split balls not counted");
    while (splitN) { countDown(b); splitN--; }    // it was one stuck ball, not a row of touching balls
  }

  Want want = c.purge ? W_WRONG : ((c.release || releasingAll) ? W_TARGET : W_NONE);
  float roller = 0, gate = cfg::GATE_CLOSED;
  bool counting = false;                                    // idle: balls may go into the hopper

  if ((int32_t)(jamUntil - now) > 0) {
    roller = cfg::INTAKE_REJECT;
  } else if (want != W_NONE && relDone) {
    // finished: hold everything closed until the button is released
  } else if (want != W_NONE && !useColour()) {
    // no sensor (or lost): plain timed release of everything (colours cannot be told apart)
    gate = chute::openAngle(); roller = cfg::INTAKE_RELEASE;
    releaseAcc += dtMs;
    while (releaseAcc >= cfg::RELEASE_MS_PER_BALL) {
      releaseAcc -= cfg::RELEASE_MS_PER_BALL; countDown(BALL_UNKNOWN);
      if (nOut < 255) nOut++;
    }
    bool empty;
    if (useBeam() && !unsure) {                             // beam count 0, then one ball time to clear the throat
      if (total()) phaseSince = 0; else if (!phaseSince) phaseSince = now ? now : 1;
      empty = phaseSince && now - phaseSince >= cfg::RELEASE_MS_PER_BALL;
    } else {
      empty = nOut >= cfg::HOPPER_CAP;                      // no count: long enough to empty a full hopper
    }
    if (empty) {
      nOr = nGr = 0; inHopper = 0; releasingAll = false; relDone = true; emptied = true; unsure = false;
      gate = cfg::GATE_CLOSED; roller = 0;
      hal_log("release: timed release done (no colour sensor)");
    }
  } else if (want != W_NONE) {
    gate = chute::openAngle();                              // open, at the chute's aim (features/chute)
    if (!relStarted) { relStarted = true; relOr = nOr; relGr = nGr; ejOr = ejGr = 0; }
    if (relPhase == R_FEED) {
      roller = cfg::INTAKE_RELEASE;                         // nudge the next ball to the sensor
      // a ball already waiting at the sensor when the release starts is read like a new one
      bool waiting = !phaseSince && b != BALL_NONE;
      if (!phaseSince) phaseSince = now;
      if (newBall || waiting) {
        phaseSince = now;
        if (b == BALL_ORANGE && !nOr) nOr++;                // a ball we never counted:
        if (b == BALL_GREEN && !nGr) nGr++;                 // correct the belief
        if (matches(b, want)) { relPhase = R_EJECT; ejectCol = b; }
        else { relPhase = R_KEEP; roller = cfg::INTAKE_KEEP; }   // pull it back at once, never push it out
      } else if (now - phaseSince > cfg::FEED_TIMEOUT_MS) {
        if (useBeam() && inHopper && !unsure) hal_log("release: no ball came but the beam counts some: check the gate");
        nOr = nGr = 0; inHopper = 0; releasingAll = false; relDone = true;   // hopper is empty
        hal_log("release: hopper empty");
        if (!unsure) countCheck((int)relOr - ejOr, (int)relGr - ejGr);  // empty: what came out is what was in
        unsure = false;                                     // the count is known again (0)
      }
    } else if (relPhase == R_EJECT) {
      roller = cfg::INTAKE_RELEASE;
      if (gone) {
        countDown(ejectCol); keepStreak = 0; relPhase = R_FEED; phaseSince = now;
        if (nOut < 255) nOut++;
        if (ejectCol == BALL_GREEN) { if (ejGr < 255) ejGr++; } else if (ejOr < 255) ejOr++;
      }
    } else {                                                // R_KEEP: pull it back in gently
      roller = cfg::INTAKE_KEEP;
      if (now - phaseSince >= cfg::KEEP_MS) { keepStreak++; relPhase = R_FEED; phaseSince = now; }
    }
    // done: every ball was kept once in a row, or (target release only) none of
    // the target colour is left. Purge ignores counts: strays must still go.
    // Count unknown (unsure): only "hopper empty" above, or a full hopper kept in a row.
    bool countsAgree = !useBeam() || nOr + nGr == inHopper;
    uint8_t keepAll = unsure ? cfg::HOPPER_CAP : total();
    if (relPhase == R_FEED && ((want == W_TARGET && !unsure && countsAgree && remaining(want) == 0) || keepStreak > keepAll)) {
      releasingAll = false; keepStreak = 0; relDone = true;
      gate = cfg::GATE_CLOSED; roller = 0;
    }
  } else {
    relPhase = R_FEED; phaseSince = 0; keepStreak = 0; releaseAcc = 0; relDone = false; nOut = 0;
    relStarted = false;
    counting = true;
    if (gone && lastRoller > 0.1f) {                        // the ball went into the hopper
      countUp(lastBall);
      if (sensorEntries < 255) sensorEntries++;
    }
    // split: same colour for too long while pulling in = the next touching ball
    if (b == BALL_NONE || newBall || lastRoller <= 0.1f || !cfg::BALL_PASS_MS) visMs = 0;
    else {
      if (visMs < 60000u) visMs += (uint16_t)dtMs;
      if (visMs >= cfg::BALL_PASS_MS * 3u / 2u && total() + 1 < cfg::HOPPER_CAP) {
        visMs -= cfg::BALL_PASS_MS;
        countUp(b); splitN++;
        if (sensorEntries < 255) sensorEntries++;
      }
    }
    if (newBall && isOn) {                                  // a new ball coming in
      bool wanted = b == targetBall() || !sortIn;
      if (!wanted || total() >= cfg::HOPPER_CAP) rejectUntil = now + sortRejectMs();   // wrong colour or full: back down the lift and out
    }
    if (total() >= cfg::HOPPER_CAP) isOn = false;
    if ((int32_t)(rejectUntil - now) > 0) roller = cfg::INTAKE_SORT_REJECT;
    else if (c.spit) roller = cfg::INTAKE_REJECT;
    else if (isOn) roller = cfg::INTAKE_IN;
  }
  if (!counting) visMs = 0;
#if LOG_BALL_PASS
  passLog(b, lastBall, colourChange, counting && lastRoller > 0.1f, dtMs);
#endif
  reconcile(now, want == W_NONE && b == BALL_NONE && !beamWas);
  lastBall = b;
  lastRoller = roller;
  if (roller > 0.1f) emptied = false;             // a ball may have come in
  hal_servoSpeed(S_INTAKE, roller);
  hal_servoAngle(S_GATE, gate);
}
}
