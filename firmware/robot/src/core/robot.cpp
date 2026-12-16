// core/robot.cpp - runs every feature in core/features.cpp once per tick, and
// owns the safety rules that apply to all of them:
//   soft start, PS2 failsafe, match-over stop, drive lockout while hanging
//   (also after a restart mid-match: timer, "hanging", the driver's settings and the
//   hopper count are restored from EEPROM).
// It also writes the status screen (HAS_DISPLAY) at a low rate.
#include "robot.h"
#include "feature.h"
#include "../../config.h"
#include <math.h>
#include "../features/drive/drive.h"
#include "../features/intake/intake.h"
#include "../features/arm/arm.h"
#include "../features/climb/climb.h"
#include "../features/match/match.h"
#include "../features/heading/heading.h"
#include "../features/approach/approach.h"
#include "../features/menu/menu.h"
#include "../features/chute/chute.h"
#include <stdio.h>
#include <string.h>
#include <math.h>

static Status   st;
static uint16_t prevHeld;
static uint32_t lastPadOk, lastTick, bootMs;
static bool     booted;
static uint32_t lastDisplay;
static uint8_t  displayRow;
static uint32_t battMs;                     // last battery reading
static int16_t  savedSettings = -1;         // settings bits last saved (-1: not yet this match), see saveSettings()
static uint8_t  savedHop[6];                // hopper record last saved, see saveHopper()
static bool     hopSaved;                   // ... valid (false: not yet this match)
static uint32_t hopSavedAt;
static void step(const Pad& pad, bool padOk, uint32_t now);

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
  st.countOff = intake::countOff();
  st.countUnknown = !intake::countKnown(); st.colourUnknown = !intake::colourKnown();
  st.armDeg = arm::angle();
  st.chuteAim = chute::aim();
  st.approachPhase = approach::phase();
  st.approachSlot = approach::slot();
  st.climbPhase = climb::phase();
  st.liftTop = climb::atTop();
  st.barEnd = climb::atEnd();
  st.liftCap = climb::capped();
  st.winchStall = climb::stalled();
  st.inWater = climb::inWater();
  st.amps = HAS_POWER_MONITOR ? hal_currentA() : NAN;
  for (uint8_t i = 0; i < 4; i++) st.wheel[i] = drive::wheel(i);
  st.fieldOriented = heading::fieldOriented(); st.headingHold = heading::holding(); st.imuOk = heading::ok();
  st.menuItem = menu::item();
  st.releaseMm = approach::releaseMm(); st.distTrim = approach::distTrim();
  st.liftMs = climb::liftMs(); st.liftTrim = climb::liftTrim();
}

// Battery voltage, once per tick (also in the failsafe): the raw reading sags under
// load, so it is low-passed (BATT_FILTER_MS) and "low" has a hysteresis (BATT_HYST_V).
// Status.battVolts < 0: not measured.
static void batteryStep(uint32_t now) {
  float v = hal_batteryVolts();
  uint32_t dtMs = now - battMs;
  battMs = now;
  if (!(v > 0)) st.battVolts = -1;                               // no divider / board without an input
  else if (!(st.battVolts > 0)) st.battVolts = v;                // first reading: start there
  else st.battVolts += (v - st.battVolts) * dtMs / (float)(cfg::BATT_FILTER_MS + dtMs);
  bool measured = st.battVolts > 0;
  st.battLow = measured && st.battVolts < cfg::BATT_WARN_V + (st.battLow ? cfg::BATT_HYST_V : 0);
}

void robot_reset() {
  const cfg::Profile& pf = match::currentProfile();
  for (uint8_t i = 0; i < FEATURE_COUNT; i++) FEATURES[i].reset(pf);
  match::reset();
  menu::reset();
  savedSettings = -1; hopSaved = false;
}

// Profile chosen before the match (PS2 quick config or settings menu): the
// profile's target colour and sorting replace the current ones.
static void applyProfile(uint8_t p) {
  match::setProfile(p);
  intake::reset(match::currentProfile());
}

// The driver's settings survive a restart mid-match (brown-out), like the timer: profile,
// target colour and sort at intake (quick config before the match, SELECT / D-pad LEFT
// during it). Record {SET_MAGIC, bits, check} at NV_SETTINGS_ADDR, written while the
// match runs and only when the bits change (once at the start, then per toggle);
// match::forget() erases it. Restored in robot_begin() only when the match resumes.
// Without it a restart fell back to profile 0: a "collect all, release green" robot
// came back sorting for orange and put oranges on the mountain.
static const uint8_t SET_MAGIC = 0xC3;
static uint8_t settingsBits() {
  return (uint8_t)((match::profile() & 3) | (intake::targetOrange() ? 4 : 0) | (intake::sortAtIntake() ? 8 : 0));
}
static void saveSettings() {
#if RESUME_MATCH_AFTER_RESET
  if (match::state() != match::RUN) return;
  uint8_t b = settingsBits();
  if (savedSettings == b) return;
  uint8_t rec[3] = {SET_MAGIC, b, (uint8_t)(SET_MAGIC ^ b ^ 0xFF)};
  hal_nvWrite(cfg::NV_SETTINGS_ADDR, rec, 3);
  savedSettings = b;
#endif
}
static void restoreSettings() {
  uint8_t rec[3];
  if (!hal_nvRead(cfg::NV_SETTINGS_ADDR, rec, 3)) return;
  uint8_t b = rec[1];
  if (rec[0] != SET_MAGIC || rec[2] != (uint8_t)(SET_MAGIC ^ b ^ 0xFF) || b > 15) return;
  if ((b & 3) < sizeof cfg::PROFILES / sizeof cfg::PROFILES[0]) applyProfile(b & 3);
  if (intake::targetOrange() != ((b & 4) != 0)) intake::toggleTarget();
  if (intake::sortAtIntake() != ((b & 8) != 0)) intake::toggleSort();
  savedSettings = b;
  char buf[48];
  snprintf(buf, sizeof buf, "settings restored: P%u target %s sort %s", (unsigned)(b & 3), (b & 4) ? "OR" : "GR", (b & 8) ? "ON" : "off");
  hal_log(buf);
}

// The hopper count survives a restart mid-match too: without it a brown-out with balls on
// board left the robot counting 0, so R2 / R3 ended at once and START did nothing (e2e sower:
// 3 greens stayed on board at the next mountain). Record {HOP_MAGIC, orange, green, total,
// flags, check} at NV_HOPPER_ADDR, flags bit 0 = intake on, bit 1 = count unknown. Written
// while the match runs when it changes, at most every HOPPER_SAVE_MS (a ball counted in
// that window is lost; the release's own count corrections catch it); match::forget()
// erases it. When the match resumes: restored, or with no usable record (damaged, a
// brown-out in the middle of the write) the count is unknown ("hop ?") and a release
// runs until the hopper is found empty, never ending early on a count of 0.
static const uint8_t HOP_MAGIC = 0x69;
static void hopperRecord(uint8_t* r) {
  r[0] = HOP_MAGIC; r[1] = intake::nOrange(); r[2] = intake::nGreen(); r[3] = intake::total();
  r[4] = (uint8_t)((intake::on() ? 1 : 0) | (intake::countKnown() ? 0 : 2));
  r[5] = (uint8_t)(r[0] ^ r[1] ^ r[2] ^ r[3] ^ r[4] ^ 0xFF);
}
static void saveHopper(uint32_t now) {
#if RESUME_MATCH_AFTER_RESET
  if (match::state() != match::RUN) return;
  uint8_t r[6];
  hopperRecord(r);
  if (hopSaved && (memcmp(r, savedHop, 6) == 0 || now - hopSavedAt < cfg::HOPPER_SAVE_MS)) return;
  hal_nvWrite(cfg::NV_HOPPER_ADDR, r, 6);
  memcpy(savedHop, r, 6); hopSaved = true; hopSavedAt = now;
#else
  (void)now;
#endif
}
static void restoreHopper(uint32_t now) {
  uint8_t r[6];
  bool ok = hal_nvRead(cfg::NV_HOPPER_ADDR, r, 6) && r[0] == HOP_MAGIC &&
            r[5] == (uint8_t)(r[0] ^ r[1] ^ r[2] ^ r[3] ^ r[4] ^ 0xFF) && r[4] <= 3 &&
            r[3] <= 2 * cfg::HOPPER_CAP && r[1] + r[2] <= 2 * cfg::HOPPER_CAP;   // sane numbers
  if (ok) {
    intake::restoreCount(r[1], r[2], r[3], r[4] & 1);
    memcpy(savedHop, r, 6); hopSaved = true; hopSavedAt = now;   // already in EEPROM: no write back
  }                                         // else: written back as "unknown" at the first save
  if (!ok || (r[4] & 2)) {
    intake::forgetCount();
    hal_log("hopper count lost at the restart: releases run until the hopper is empty");
    return;
  }
  char buf[56];
  snprintf(buf, sizeof buf, "hopper restored: %u balls (or%u gr%u), intake %s", (unsigned)r[3], (unsigned)r[1], (unsigned)r[2], (r[4] & 1) ? "on" : "off");
  hal_log(buf);
}

// Trims set on the settings menu (release distance, lift time) are kept for good:
// record {TUNE_MAGIC, distance trim mm, lift trim in MENU_LIFT_STEP_MS steps, check}
// at NV_TUNE_ADDR, written when one changes on the menu (before the match only, so a
// handful of writes per field visit), read at every start-up, never erased by
// match::forget(). A missing, damaged or out-of-range record (settings changed in
// config.h) means no trim.
static const uint8_t TUNE_MAGIC = 0x7E;
static uint8_t tuneCheck(const uint8_t* r) { return (uint8_t)(r[0] ^ r[1] ^ r[2] ^ 0xFF); }
static void logTune(const char* what) {
  // "menu: release 55 mm (+5), lift 2.75 s (+0.25)": no %f on AVR, whole numbers only
  int16_t lt = climb::liftTrim(); uint16_t lm = climb::liftMs(), alt = (uint16_t)(lt < 0 ? -lt : lt);
  char buf[64];
  snprintf(buf, sizeof buf, "%s: release %d mm (%+d), lift %u.%02u s (%c%u.%02u)", what,
           (int)approach::releaseMm(), (int)approach::distTrim(), lm / 1000, (lm % 1000) / 10,
           lt < 0 ? '-' : '+', alt / 1000, (alt % 1000) / 10);
  hal_log(buf);
}
static void saveTune() {
  uint8_t r[4] = {TUNE_MAGIC, (uint8_t)approach::distTrim(), (uint8_t)(int8_t)(climb::liftTrim() / cfg::MENU_LIFT_STEP_MS), 0};
  r[3] = tuneCheck(r);
  hal_nvWrite(cfg::NV_TUNE_ADDR, r, 4);
}
static void loadTune() {
  approach::setDistTrim(0); climb::setLiftTrim(0);   // what the EEPROM says, nothing else
  uint8_t r[4];
  if (!hal_nvRead(cfg::NV_TUNE_ADDR, r, 4) || r[0] != TUNE_MAGIC || r[3] != tuneCheck(r)) return;
  int8_t d = (int8_t)r[1], l = (int8_t)r[2];
  if (d > cfg::MENU_DIST_MAX_MM || d < -cfg::MENU_DIST_MAX_MM || d % cfg::MENU_DIST_STEP_MM) return;
  if (l * cfg::MENU_LIFT_STEP_MS > cfg::MENU_LIFT_MAX_MS || l * cfg::MENU_LIFT_STEP_MS < -cfg::MENU_LIFT_MAX_MS) return;
  if (d == 0 && l == 0) return;
  approach::setDistTrim(d);
  climb::setLiftTrim((int16_t)(l * cfg::MENU_LIFT_STEP_MS));
  logTune("menu trims loaded");
}
// One long press: next trim value, +step ... +max, -max ... -step, 0, +step ...
static int16_t nextTrim(int16_t v, int16_t step, int16_t max) { v += step; return v > max ? -max : v; }

// Settings menu on the board's own button (features/menu): before the match only,
// and it also works with no controller connected (nothing moves, values only).
static void menuStep(uint32_t now) {
  bool before = match::state() == match::WAIT;
  MenuPress p = decodeMenuButton(hal_menuButton(), before, now);
  if (!before) { menu::stop(); return; }
  if (!menu::update(p, now)) return;
  uint8_t item = menu::item();
  if (item == menu::PROFILE) applyProfile((match::profile() + 1) % (sizeof cfg::PROFILES / sizeof cfg::PROFILES[0]));
  else if (item == menu::TARGET) intake::toggleTarget();
  else if (item == menu::SORT) intake::toggleSort();
  else if (item == menu::DIST || item == menu::LIFT) {
    if (item == menu::DIST) approach::setDistTrim((int8_t)nextTrim(approach::distTrim(), cfg::MENU_DIST_STEP_MM, cfg::MENU_DIST_MAX_MM));
    else climb::setLiftTrim(nextTrim(climb::liftTrim(), cfg::MENU_LIFT_STEP_MS, cfg::MENU_LIFT_MAX_MS));
    saveTune();
    logTune("menu");
  }
}

void robot_begin() {
  robot_reset();
  bootMs = lastTick = lastPadOk = hal_millis();
  loadTune();                               // menu trims (release distance, lift time): kept for good
  match::begin(bootMs);                     // resume the timer after a mid-match restart
  if (match::resumed()) {
    restoreSettings();                      // ... the driver's profile, target colour and sorting (resets intake)
    restoreHopper(bootMs);                  // ... then the hopper count and the roller
    climb::resume();                        // ... and "hanging": the drive stays locked on the bar
  }
  booted = true;
}

// Status screen text, one row (at most 21 characters + NUL):
//   0  "2:31 RUN  P0 OR sort"   time left, WAIT/RUN/OVER/FAIL (failsafe), profile, target, sorting
//   1  "hop 5 or3 gr2 7.4V +1"  what the robot believes is in the hopper; battery if measured
//                               ("6.8V!" = below BATT_WARN_V); last count check if it was
//                               off (counted - real, intake::countOff()) and still fits
//      "hop ?" / "hop 4 or? gr?"   cannot count (no colour sensor or lost, no beam) /
//                               beam total only, colours unknown
//   2  "climb ON SETTLE hang"   climb mode, auto-climb phase, hanging ("top": at the top switch, "end": at the bar end,
//                               "cap": no top switch and the manual lift time cap is reached, UP in bursts)
//   3  "imu ok FO H ap HOLD"    IMU, field-oriented, heading hold, approach phase; " c+10" chute aim (HAS_CHUTE_TILT, if it fits)
//      "> P1 fire runner"       ... or, while the settings menu is open, its item:
//      "> target GR" / "> sort ON"   (long press changes it)
//      "> dist 55mm (+5)" / "> lift 2.75s (+0.25)"   menu trims
void statusLine(const Status& s, uint8_t row, char* out, uint8_t size) {
  static const char* const CLIMB[] = {"-", "SEAT", "LIFT", "SETTLE", "TRAV", "DONE"};
  static const char* const APPR[] = {"-", "GO", "HOLD", "REL", "DONE"};
  if (row == 0) {
    int left = (int)ceilf(s.secondsLeft); if (left < 0) left = 0;
    const char* state = s.failsafe ? "FAIL" : (s.matchOver ? "OVER" : (s.matchRunning ? "RUN" : "WAIT"));
    snprintf(out, size, "%d:%02d %-4s P%u %s %s", left / 60, left % 60, state, s.profile,
             s.targetOrange ? "OR" : "GR", s.sortAtIntake ? "sort" : "all");
  } else if (row == 1) {
    int n = s.countUnknown ? snprintf(out, size, "hop ?")
          : s.colourUnknown ? snprintf(out, size, "hop %u or? gr?", s.hopper)
          : snprintf(out, size, "hop %u or%u gr%u", s.hopper, s.nOrange, s.nGreen);
    if (s.battVolts > 0 && n > 0 && n < size) {   // no %f: avr-libc snprintf has no float support
      int dv = (int)(s.battVolts * 10 + 0.5f);
      snprintf(out + n, size - n, " %d.%dV%s", dv / 10, dv % 10, s.battLow ? "!" : "");
    }
    if (s.countOff) {                              // count error last, only if it fits whole
      char off[6]; size_t m = strlen(out);
      int k = snprintf(off, sizeof off, " %+d", s.countOff);
      if (k > 0 && m + k < size) memcpy(out + m, off, k + 1);
    }
  } else if (row == 2) {
    snprintf(out, size, "climb %s %s%s%s", s.climbMode ? "ON" : "off", s.climbPhase < 6 ? CLIMB[s.climbPhase] : "?",
             s.barEnd ? " end" : (s.liftTop ? " top" : (s.winchStall ? " stl" : (s.liftCap ? " cap" : (s.lifted ? " hang" : "")))),
             s.inWater ? " W" : "");
  } else if (s.menuItem == menu::PROFILE) {
    snprintf(out, size, "> P%u %s", s.profile, s.profile < sizeof cfg::PROFILES / sizeof cfg::PROFILES[0] ? cfg::PROFILES[s.profile].name : "?");
  } else if (s.menuItem == menu::TARGET) {
    snprintf(out, size, "> target %s", s.targetOrange ? "OR" : "GR");
  } else if (s.menuItem == menu::SORT) {
    snprintf(out, size, "> sort %s", s.sortAtIntake ? "ON" : "off");
  } else if (s.menuItem == menu::DIST) {
    snprintf(out, size, "> dist %dmm (%+d)", (int)s.releaseMm, (int)s.distTrim);
  } else if (s.menuItem == menu::LIFT) {
    unsigned a = (unsigned)(s.liftTrim < 0 ? -s.liftTrim : s.liftTrim);
    snprintf(out, size, "> lift %u.%02us (%c%u.%02u)", s.liftMs / 1000, (s.liftMs % 1000) / 10,
             s.liftTrim < 0 ? '-' : '+', a / 1000, (a % 1000) / 10);
  } else {
    snprintf(out, size, "imu %s %s %s ap %s", s.imuOk ? "ok" : "--", s.fieldOriented ? "FO" : "--",
             s.headingHold ? "H" : "-", s.approachPhase < 5 ? APPR[s.approachPhase] : "?");
    if (HAS_CHUTE_TILT) {                          // chute aim last, only if it fits whole: " c+10" = gate 10 deg past GATE_OPEN
      char aim[8]; size_t m = strlen(out);
      int k = snprintf(aim, sizeof aim, " c%+d", (int)lroundf(s.chuteAim - cfg::GATE_OPEN));
      if (k > 0 && m + k < size) memcpy(out + m, aim, k + 1);
    }
  }
}

// One screen row every DISPLAY_MS (the board skips unchanged rows).
static void showStatus(uint32_t now) {
  if (!HAS_DISPLAY || now - lastDisplay < cfg::DISPLAY_MS) return;
  lastDisplay = now;
  updateStatus(now);
  char line[22];
  statusLine(st, displayRow, line, sizeof line);
  hal_display(displayRow, line);
  displayRow = (displayRow + 1) & 3;
}

void robot_step(const Pad& pad, bool padOk, uint32_t now) {
  batteryStep(now);
  step(pad, padOk, now);
  showStatus(now);
}

static void step(const Pad& pad, bool padOk, uint32_t now) {
  if (!booted) robot_begin();
  uint32_t dtMs = now - lastTick;
  lastTick = now;
  float dt = dtMs / 1000.0f;
  if (padOk) lastPadOk = now;

  // safety: soft start and controller-loss failsafe
  st.padOk = padOk;
  st.failsafe = (now - lastPadOk) > cfg::PAD_TIMEOUT_MS;
  menuStep(now);                            // settings menu (board button), before the match only
  if (now - bootMs < cfg::SOFT_START_MS || st.failsafe) { stopAll(); return; }
  if (!padOk) return;                       // keep last outputs until the timeout

  Cmd c = decodePad(pad, prevHeld, climb::mode());
  prevHeld = pad.held;

  if (match::preMatch(pad, c)) {            // quick config before the match
    if (match::picked() >= 0) applyProfile(match::picked());   // target colour / sorting from the profile
    return;
  }
  if (match::resetRequested(pad, now)) {    // SELECT+START held: reset (once the timer runs: before it, preMatch() owns START)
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
    saveSettings();                                  // profile / target / sorting: survive a restart
    saveHopper(now);                                 // hopper count and roller: survive a restart
  }
  uint8_t buzz = match::rumble(now, intake::total() >= cfg::HOPPER_CAP && !intake::on(), st.battLow);
  uint8_t done = approach::rumble(now);                       // macro finished
  if (done > buzz) buzz = done;
  done = climb::rumble(now);                                  // auto-climb done / aborted
  hal_rumble(buzz > done ? buzz : done);

  updateStatus(now);
}

const Status& robot_status() { return st; }
