#include "match.h"
#include <stdio.h>

namespace match {
static State    st = WAIT;
static uint32_t startMs, resetHeldSince;
static uint8_t  prof;
static uint16_t prevHeldAtCfg;

void reset() { st = WAIT; resetHeldSince = 0; }   // the profile survives a reset
State state() { return st; }
uint8_t profile() { return prof; }
const cfg::Profile& currentProfile() { return cfg::PROFILES[prof]; }

bool preMatch(const Pad& pad, const Cmd& c) {
  // quick config: hold START and press a face button before the match
  if (st != WAIT || !(pad.held & B_START)) { prevHeldAtCfg = 0; return false; }
  bool sq = (pad.held & B_SQU) && !(prevHeldAtCfg & B_SQU);
  int8_t pick = c.armUp ? 0 : c.armStow ? 1 : c.armPlant ? 2 : sq ? 3 : -1;
  prevHeldAtCfg = pad.held;
  if (pick >= 0) {
    prof = pick;
    char buf[48];
    snprintf(buf, sizeof buf, "profile %d: %s", pick, cfg::PROFILES[pick].name);
    hal_log(buf);
  }
  hal_rumble(pick >= 0 ? 255 : 0);
  return true;                                // config presses never start the timer
}

void update(const Cmd& c, uint32_t now) {
  if (st == WAIT && c.anyInput) { st = RUN; startMs = now; }
  if (st == RUN && now - startMs >= cfg::MATCH_S * 1000UL) {
    st = OVER;
    hal_log("match over: outputs stopped");
  }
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

uint8_t rumble(uint32_t now, bool hopperFull) {
  if (st != RUN) return 0;
  uint32_t s = (now - startMs) / 1000, ms = (now - startMs) % 1000;
  if (s == cfg::WARN_CLIMB_S) return 200;                 // 0:30 left: go climb
  if (s >= cfg::WARN_END_S) return ms < 300 ? 255 : 0;    // last 5 s
  if (hopperFull && ms < 150) return 120;
  float v = hal_batteryVolts();
  if (v > 0 && v < cfg::BATT_WARN_V && (s % 10) == 0 && ms < 200) return 160;
  return 0;
}
}
