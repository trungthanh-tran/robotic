#include "match.h"
#include <stdio.h>

namespace match {
static State    st = WAIT;
static uint32_t startMs, resetHeldSince;
static uint8_t  prof;
static uint16_t prevHeldAtCfg;
static int8_t   lastPick = -1;                     // profile picked by the last preMatch() call
static bool     wasResumed;
static uint32_t resumeMs;
static int16_t  savedSec = -1;                     // last second written to storage

// Saved record: {MAGIC, elapsed seconds, check}. Written only while the match runs.
static const uint8_t MAGIC = 0xA5;
static void save(uint8_t sec) {
  uint8_t rec[3] = {MAGIC, sec, (uint8_t)(MAGIC ^ sec ^ 0xFF)};
  hal_nvWrite(cfg::NV_MATCH_ADDR, rec, 3);
  savedSec = sec;
}

void forget() {
  uint8_t rec[3] = {0, 0, 0};
  hal_nvWrite(cfg::NV_MATCH_ADDR, rec, 3);
  hal_nvWrite(cfg::NV_CLIMB_ADDR, rec, 3);         // the "hanging" record belongs to this match (climb::resume)
  hal_nvWrite(cfg::NV_SETTINGS_ADDR, rec, 3);      // ... and so do the driver's settings (core/robot.cpp)
  uint8_t hop[6] = {0, 0, 0, 0, 0, 0};
  hal_nvWrite(cfg::NV_HOPPER_ADDR, hop, 6);        // ... and the hopper count (core/robot.cpp)
  savedSec = -1;
}

void reset() { st = WAIT; resetHeldSince = 0; wasResumed = false; savedSec = -1; }   // the profile survives a reset
bool resumed() { return wasResumed; }

void begin(uint32_t now) {
#if RESUME_MATCH_AFTER_RESET
  uint8_t rec[3];
  if (!hal_nvRead(cfg::NV_MATCH_ADDR, rec, 3)) return;
  if (rec[0] != MAGIC || rec[2] != (uint8_t)(MAGIC ^ rec[1] ^ 0xFF)) return;
  // The record holds whole seconds, written as each second starts: up to 1 s since the
  // last write is unknown. Count all of it (the robot never stops late), plus the time
  // the board was off (RESUME_GAP_MS, measured).
  uint32_t elapsed = rec[1] * 1000UL + 1000UL + cfg::RESUME_GAP_MS;
  char buf[56];
  if (elapsed >= cfg::MATCH_S * 1000UL) {          // the match ended while the board was off
    st = OVER; forget();
    hal_log("restart after the match end: outputs stopped");
    return;
  }
  st = RUN; startMs = now - elapsed; wasResumed = true; resumeMs = now; savedSec = rec[1];
  snprintf(buf, sizeof buf, "match resumed after a restart, %d s left", (int)(cfg::MATCH_S - elapsed / 1000));
  hal_log(buf);
#else
  (void)now;
#endif
}
State state() { return st; }
uint8_t profile() { return prof; }
const cfg::Profile& currentProfile() { return cfg::PROFILES[prof]; }

void setProfile(uint8_t p) {
  if (p >= sizeof cfg::PROFILES / sizeof cfg::PROFILES[0]) return;
  prof = p;
  char buf[48];
  snprintf(buf, sizeof buf, "profile %d: %s", p, cfg::PROFILES[p].name);
  hal_log(buf);
}
int8_t picked() { return lastPick; }

bool preMatch(const Pad& pad, const Cmd& c) {
  // quick config: hold START and press a face button before the match
  lastPick = -1;
  if (st != WAIT || !(pad.held & B_START)) { prevHeldAtCfg = 0; return false; }
  bool sq = (pad.held & B_SQU) && !(prevHeldAtCfg & B_SQU);
  int8_t pick = c.armUp ? 0 : c.armStow ? 1 : c.armPlant ? 2 : sq ? 3 : -1;
  prevHeldAtCfg = pad.held;
  lastPick = pick;
  hal_rumble(pick >= 0 ? 255 : 0);
  return true;                                // config presses never start the timer
}

void update(const Cmd& c, uint32_t now) {
  if (st == WAIT && c.anyInput) { st = RUN; startMs = now; }
  if (st == RUN && now - startMs >= cfg::MATCH_S * 1000UL) {
    st = OVER;
    forget();
    hal_log("match over: outputs stopped");
  }
#if RESUME_MATCH_AFTER_RESET
  if (st == RUN) {
    uint32_t sec = (now - startMs) / 1000;
    if ((int16_t)sec != savedSec) save((uint8_t)sec);
  }
#endif
}

bool resetRequested(const Pad& pad, uint32_t now) {
  bool combo = (pad.held & B_SELECT) && (pad.held & B_START);
  if (!combo) { resetHeldSince = 0; return false; }
  if (!resetHeldSince) resetHeldSince = now;
  return now - resetHeldSince >= cfg::RESET_HOLD_MS;
}

float secondsLeft(uint32_t now) {
  if (st == RUN) return cfg::MATCH_S - (now - startMs) / 1000.0f;
  return st == WAIT ? cfg::MATCH_S : 0;
}

uint8_t rumble(uint32_t now, bool hopperFull, bool battLow) {
  if (st != RUN) return 0;
  if (wasResumed && now - resumeMs < 1500) return (now - resumeMs) % 500 < 250 ? 255 : 0;   // 3 pulses: resumed
  uint32_t s = (now - startMs) / 1000, ms = (now - startMs) % 1000;
  if (s == cfg::WARN_CLIMB_S) return 200;                 // 0:30 left: go climb
  if (s >= cfg::WARN_END_S) return ms < 300 ? 255 : 0;    // last 5 s
  if (hopperFull && ms < 150) return 120;
  if (battLow && (s % 10) == 0 && ms < 200) return 160;   // battery low (filtered, robot.cpp)
  return 0;
}
}
