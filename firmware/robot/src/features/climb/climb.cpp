#include "climb.h"
#include "../../../config.h"
#include <math.h>
#include <stdio.h>

namespace climb {
static bool     climbMode;
static uint8_t  ph = IDLE;
static uint32_t winchMs;                     // total winch time: how high the robot is, roughly
static uint32_t phaseMs, travMs;             // time in this phase, traverse time done
static uint16_t hookClosedMs, hookOpenMs;    // hook switch closed / open, ms in a row
static uint16_t stillMs;                     // IMU: yaw rate low, ms in a row
static float    lastDeg = NAN;               // IMU yaw last tick (NAN: none)
static uint32_t endMs;                       // when auto-climb last ended (0: not yet)
static bool     aborted;                     // ... and whether it failed
static bool     savedHang;                   // the "hanging" record is in storage (written once per match)
static bool     top;                         // top-of-lift switch closed (HAS_LIFT_LIMIT), trusted reading
static bool     topStuck;                    // ... read closed while on the floor: ignored until it opens
static bool     barEnd, endStuck;            // bar-end switch (HAS_TRAVERSE_END): the same two
// manual soft cap (no top switch): D-pad UP stops at MANUAL_LIFT_CAP_MS of winch time,
// then one MANUAL_LIFT_BURST_MS burst per new press
static bool     upHeld;                      // D-pad UP held last tick (edge detection)
static bool     burstOk;                     // this press started after the cap: one burst allowed
static uint16_t burstMs;                     // winch time of this burst
static bool     capLogged;                   // "lift time cap" logged (once per match)
static bool     winchOn, travOn;             // winch up / traverse towards the bar end last tick (the switch logs)
static bool     travBack;                    // traverse towards the Land end last tick
// power monitor (HAS_POWER_MONITOR): winch stall = total current high while winching, robot hanging
static uint16_t stallMs;                     // over WINCH_STALL_A, ms in a row
static bool     stall;                       // stalled: winch stopped until UP is pressed again / auto-climb starts
// bar mark (HAS_BAR_MARK): the hook sensor over the tape mark just inside Water
static bool     markOn;                      // sees the mark (last tick)
static bool     water;                       // crossed the mark towards the bar end (and not back)
static uint32_t markMs;                      // when the mark was reached (buzz), 0 = not yet
static int16_t  liftTrimMs;                  // settings menu: lift time trim (not cleared by reset)

static_assert(cfg::AUTO_LIFT_MS - cfg::MENU_LIFT_MAX_MS >= cfg::LIFT_LOCKOUT_MS, "menu lift trim must keep the lift past the drive lock");

void setLiftTrim(int16_t ms) {
  liftTrimMs = ms > cfg::MENU_LIFT_MAX_MS ? cfg::MENU_LIFT_MAX_MS : (ms < -cfg::MENU_LIFT_MAX_MS ? -cfg::MENU_LIFT_MAX_MS : ms);
}
int16_t liftTrim() { return liftTrimMs; }
uint16_t liftMs() { return (uint16_t)(cfg::AUTO_LIFT_MS + liftTrimMs); }

// Saved record, next to the match timer: {HANG_MAGIC, 1, check}. Written once,
// when the robot first hangs; erased together with the timer (match::forget()).
// After a restart mid-match (brown-out) resume() restores "hanging", so the drive
// stays locked while the robot is still on the bar.
static const uint8_t HANG_MAGIC = 0x5A;
static uint8_t hangCheck() { return (uint8_t)(HANG_MAGIC ^ 1 ^ 0xFF); }

void reset(const cfg::Profile&) {
  climbMode = false; ph = IDLE; winchMs = phaseMs = travMs = 0;
  hookClosedMs = hookOpenMs = stillMs = 0; lastDeg = NAN; endMs = 0; aborted = false; savedHang = false;
  top = topStuck = false; barEnd = endStuck = false;
  upHeld = burstOk = capLogged = false; burstMs = 0;
  winchOn = travOn = travBack = false;
  stallMs = 0; stall = false; markOn = water = false; markMs = 0;
}
bool mode() { return climbMode; }
bool capped() { return !HAS_LIFT_LIMIT && winchMs >= (uint32_t)(cfg::MANUAL_LIFT_CAP_MS + liftTrimMs); }
bool lifted() { return winchMs >= cfg::LIFT_LOCKOUT_MS; }
uint8_t phase() { return ph; }
bool atTop() { return top; }
bool atEnd() { return barEnd; }
bool stalled() { return stall; }
bool inWater() { return water; }

bool resume() {
  uint8_t rec[3];
  if (!hal_nvRead(cfg::NV_CLIMB_ADDR, rec, 3)) return false;
  if (rec[0] != HANG_MAGIC || rec[1] != 1 || rec[2] != hangCheck()) return false;
  // How high the robot hangs is not saved. Without a top switch: count the lift as
  // done, so auto-climb never winches on into the top stop (D-pad UP still lifts by
  // hand). With one (HAS_LIFT_LIMIT): count only the lockout, so auto-climb finishes
  // the lift up to the switch (at once if it is already closed).
  climbMode = true; savedHang = true;
  winchMs = HAS_LIFT_LIMIT ? cfg::LIFT_LOCKOUT_MS
          : (liftMs() > cfg::LIFT_LOCKOUT_MS ? liftMs() : cfg::LIFT_LOCKOUT_MS);
  hal_log("climb: still hanging after a restart, drive locked");
  return true;
}

static void saveHang() {
#if RESUME_MATCH_AFTER_RESET
  uint8_t rec[3] = {HANG_MAGIC, 1, hangCheck()};
  hal_nvWrite(cfg::NV_CLIMB_ADDR, rec, 3);
#endif
  savedHang = true;
}
bool running() { return ph != IDLE && ph != DONE; }

uint8_t rumble(uint32_t now) {
  if (markMs && now - markMs < 200) return 150;     // bar mark reached by hand: hook in Water
  if (endMs == 0) return 0;
  uint32_t since = now - endMs;
  if (aborted) return since < 600 ? 255 : 0;
  return since < 300 ? 200 : 0;
}

void stop() {
  hal_servoSpeed(S_WINCH, 0);       // ratchet keeps the robot on the bar
  hal_servoSpeed(S_TRAVERSE, 0);
  winchOn = travOn = travBack = false;
  if (running()) { ph = IDLE; hal_log("auto-climb: stopped"); }   // failsafe / match over
}

static float wrap180(float d) {
  while (d > 180) d -= 360;
  while (d < -180) d += 360;
  return d;
}
static uint16_t addMs(uint16_t v, uint32_t dt) { uint32_t s = v + dt; return s > 60000u ? 60000u : (uint16_t)s; }

static void go(uint8_t next) { ph = next; phaseMs = 0; stillMs = 0; }

static void finish(bool ok, const char* why, uint32_t now) {
  ph = ok ? DONE : IDLE; aborted = !ok; endMs = now ? now : 1; hal_log(why);
}

// One auto-climb tick: sets the winch and traverse outputs.
static void autoStep(bool hook, float rate, bool haveRate, const Tick& t, float& winch, float& trav) {
  uint32_t dtMs = t.dtMs;
  phaseMs += dtMs;
  hookClosedMs = hook ? addMs(hookClosedMs, dtMs) : 0;
  hookOpenMs = hook ? 0 : addMs(hookOpenMs, dtMs);
  stillMs = (haveRate && fabsf(rate) < cfg::SETTLE_RATE_DPS) ? addMs(stillMs, dtMs) : 0;

  if (ph == SEAT) {
    if (lifted()) go(LIFT);                                       // already hanging
    else if (hookClosedMs >= cfg::AUTO_SEAT_MS) { go(LIFT); hal_log("auto-climb: hook seated, lifting"); }
    else {
      if (phaseMs >= cfg::AUTO_SEAT_TIMEOUT_MS) finish(false, "auto-climb: hook not on the bar", t.now);
      return;
    }
  }
  if (hookOpenMs >= cfg::AUTO_HOOK_LOST_MS) {
    finish(false, lifted() ? "auto-climb: hook switch open while hanging" : "auto-climb: hook slipped off the bar", t.now);
    return;
  }
  if (ph == LIFT) {
    if (top) { go(SETTLE); hal_log("auto-climb: top switch, lift done"); }
    else if (stall) { go(SETTLE); hal_log("auto-climb: winch stalled, lift done"); }
    else if (winchMs < liftMs()) { if (hook) winch = cfg::WINCH_UP; return; }   // pauses while the switch is open (AUTO_LIFT_MS + menu trim)
    else {                                                        // timer: fallback and limit
      go(SETTLE);
      if (HAS_LIFT_LIMIT) hal_log("auto-climb: top switch not reached, lift stopped by time");
    }
  }
  if (ph == SETTLE) {
    bool settled = haveRate ? (stillMs >= cfg::SETTLE_STILL_MS || phaseMs >= cfg::AUTO_SETTLE_MAX_MS)
                            : phaseMs >= cfg::AUTO_SETTLE_MS;    // no IMU (or lost): wait a fixed time
    if (!settled) return;
    go(TRAVERSE); hal_log("auto-climb: settled, traversing");
  }
  if (ph == TRAVERSE) {
    if (barEnd) { finish(true, "auto-climb: done, end of the bar", t.now); return; }   // as far as it goes: surely in Water
    if (water) { finish(true, "auto-climb: done, in Water (bar mark)", t.now); return; }
    // twisting hard: wait, but never more than AUTO_SETTLE_MAX_MS of waiting in total
    bool twisting = haveRate && fabsf(rate) > cfg::TRAVERSE_PAUSE_DPS && phaseMs < travMs + cfg::AUTO_SETTLE_MAX_MS;
    if (hook && !twisting) { trav = cfg::TRAVERSE_SPEED; travMs += dtMs; }
    if (travMs >= cfg::AUTO_TRAVERSE_MS) { trav = 0; finish(true, "auto-climb: done", t.now); }
  }
}

// A limit switch can only close once the robot hangs. Closed while the wheels are
// still on the floor = stuck or miswired: log once, ignore it until it opens again
// (the timers then work as without the switch).
static bool limitClosed(bool closed, bool& stuck, const char* why) {
  if (!closed) { stuck = false; return false; }
  if (!lifted() && !stuck) { stuck = true; hal_log(why); }
  return !stuck;
}

// Manual soft cap, only without a top switch: past MANUAL_LIFT_CAP_MS of winch time
// D-pad UP stops (the robot is surely at the top stop, where the MG996R would stall);
// each new press after that gets one MANUAL_LIFT_BURST_MS burst. Logged once per match.
static bool softCapped() {
  if (!capped() || (burstOk && burstMs < cfg::MANUAL_LIFT_BURST_MS)) return false;
  if (!capLogged) { capLogged = true; hal_log("climb: lift time cap, winch stopped (no top switch); press UP again for a short burst"); }
  return true;
}

void update(const Cmd& c, const Tick& t) {
  uint32_t dtMs = t.dtMs;
  if (c.climbToggle) {
    climbMode = !climbMode;
    if (running()) hal_log("auto-climb: cancelled");
    ph = IDLE;
  }
  bool hook = HAS_HOOK_SWITCH ? hal_hookSwitch() : true;
  float deg = HAS_IMU ? hal_headingDeg() : NAN;
  bool haveRate = !isnan(deg) && !isnan(lastDeg) && t.dt > 0;
  float rate = haveRate ? wrap180(deg - lastDeg) / t.dt : 0;     // yaw rate, deg/s
  lastDeg = deg;
  // top of the lift (HAS_LIFT_LIMIT): the winch never drives into the top stop
  // (a stalled MG996R draws about 2.5 A and can brown the board out). Logged only when
  // the switch stops a running winch: after a restart at the top it is simply closed.
  bool wasTop = top;
  top = HAS_LIFT_LIMIT && climbMode &&
        limitClosed(hal_liftLimit(), topStuck, "climb: top switch closed on the floor, ignored (check it)");
  if (top && !wasTop && winchOn) hal_log("climb: top of the lift, winch stopped");
  // end of the bar (HAS_TRAVERSE_END): never traverse further towards it (same logging rule)
  bool wasEnd = barEnd;
  barEnd = HAS_TRAVERSE_END && climbMode &&
           limitClosed(hal_traverseEnd(), endStuck, "climb: bar-end switch closed on the floor, ignored (check it)");
  if (barEnd && !wasEnd && travOn) hal_log("climb: end of the bar, traverse stopped");

  // winch stall (HAS_POWER_MONITOR): only once the robot hangs (drive locked), so the current
  // is mostly the winch's. Stops the winch like the top switch; a new UP press tries again.
  if (HAS_POWER_MONITOR) {
    float amps = hal_currentA();
    if (winchOn && lifted() && !isnan(amps) && amps > cfg::WINCH_STALL_A) {
      stallMs = addMs(stallMs, dtMs);
      if (stallMs >= cfg::WINCH_STALL_MS && !stall) {
        stall = true;
        int da = (int)(amps * 10 + 0.5f);
        char buf[48];
        snprintf(buf, sizeof buf, "climb: winch stalled (%d.%d A), stopped", da / 10, da % 10);
        hal_log(buf);
      }
    } else stallMs = 0;
  }
  // bar mark (HAS_BAR_MARK): reached while traversing towards the end = hook in Water;
  // reached while backing off = back in Land
  bool mark = HAS_BAR_MARK && climbMode && lifted() && hal_barMark();
  if (mark && !markOn) {
    if (travOn) { water = true; markMs = t.now ? t.now : 1; hal_log("climb: bar mark, hook in Water"); }
    else if (travBack) { water = false; hal_log("climb: bar mark, hook back in Land"); }
  }
  markOn = mark;

  if (c.winchUp && !upHeld) { burstOk = capped(); burstMs = 0; stall = false; stallMs = 0; }   // a new UP press: one burst if past the cap, stall retried
  upHeld = c.winchUp;

  float winch = 0, trav = 0;
  if (climbMode) {
    if (c.autoClimb) {
      go(SEAT); travMs = 0; hookClosedMs = hookOpenMs = 0; endMs = 0; stall = false; stallMs = 0;
      hal_log("auto-climb: started");
    }
    if ((c.winchUp || c.traverse) && running()) { ph = IDLE; hal_log("auto-climb: cancelled, manual input"); }
    if (running()) autoStep(hook, rate, haveRate, t, winch, trav);
    else {
      if (c.winchUp && (hook || lifted()) && !softCapped()) winch = cfg::WINCH_UP;
      trav = c.traverse * cfg::TRAVERSE_SPEED;
    }
  }
  if (winch > 0 && burstOk) burstMs = addMs(burstMs, dtMs);
  if (top || stall) winch = 0;                    // manual and auto: stop at the top (or stalled)
  if (barEnd && trav > 0) trav = 0;               // ... and at the bar end (backing off is allowed)
  if (winch > 0) winchMs += dtMs;
  if (!savedHang && lifted()) saveHang();         // once per match: survives a brown-out
  winchOn = winch > 0; travOn = trav > 0; travBack = trav < 0;
  hal_servoSpeed(S_WINCH, winch);
  hal_servoSpeed(S_TRAVERSE, trav);
}
}
