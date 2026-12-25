// core/controls.cpp - the PS2 control map: gamepad buttons -> Cmd.
// Change a button here and every feature follows.
#include "robot.h"
#include "../../config.h"
#include <math.h>

static float deadzone(float v) {
  float a = fabsf(v);
  if (a < cfg::DEADZONE) return 0;
  return (v > 0 ? 1 : -1) * (a - cfg::DEADZONE) / (1 - cfg::DEADZONE);
}

Cmd decodePad(const Pad& p, uint16_t prevHeld, bool climb) {
  uint16_t h = p.held, pr = h & ~prevHeld;   // held now / pressed this tick
  Cmd c = {};
  c.vx = deadzone(p.ly);
#if HAS_MECANUM
  c.vy = deadzone(p.lx);
  c.w  = deadzone(p.rx);
#else
  c.vy = 0;                                  // plain wheels cannot drive sideways:
  c.w  = deadzone(p.rx);                     // left stick X turns too (one-stick driving),
  if (c.w == 0) c.w = deadzone(p.lx);        // the right stick wins when both are used
#endif
  c.precision = h & B_L1;
  bool both = (h & B_L2) && (h & B_R2);
  c.climbToggle = both && (pr & (B_L2 | B_R2));
  c.intakeToggle = pr & B_R1;
  c.spit = h & B_SQU;
  c.armUp = pr & B_TRI;
  c.armPlant = pr & B_CRO;
  c.armStow = pr & B_CIR;
  c.fieldToggle = pr & B_L3;
  c.approach = h & B_R3;                     // dead-man: the macro runs only while held
  if (climb) {
    c.winchUp = h & B_UP;
    c.traverse = (h & B_RIGHT) ? 1 : ((h & B_LEFT) ? -1 : 0);
    c.autoClimb = pr & B_START;
    if (pr & B_SELECT) c.climbToggle = true;   // SELECT leaves climb mode
  } else {
    c.release = (h & B_R2) && !(h & B_L2);
    c.purge = (h & B_L2) && !(h & B_R2);
    c.sortToggle = pr & B_LEFT;
    c.releaseAll = pr & B_START;
    c.targetToggle = pr & B_SELECT;
    c.armTrim = (h & B_R3) ? 0 : ((pr & B_UP) ? 1 : ((pr & B_DOWN) ? -1 : 0));
    c.slotSteps = (h & B_R3) && (pr & B_DOWN);   // approach: one ball per slot
    c.headingZero = pr & B_RIGHT;
    if (c.vx == 0 && c.vy == 0) c.aim = deadzone(p.ry);   // standing still: the right stick's Y aims the chute
  }
  c.anyInput = h || c.vx || c.vy || c.w || c.aim;
  return c;
}

// The board's own push button (settings menu). Debounced over MENU_DEBOUNCE_MS.
// Let go before MENU_LONG_MS = PRESS_SHORT; held MENU_LONG_MS = PRESS_LONG, once,
// while still held (letting go afterwards does nothing). Not enabled (match running):
// nothing, and a button still held when it is enabled again must be let go first.
MenuPress decodeMenuButton(bool down, bool enabled, uint32_t now) {
  static bool raw, stable, used = true;
  static uint32_t rawSince, downSince;
  if (down != raw) { raw = down; rawSince = now; }
  if (!enabled) { stable = raw; used = true; return PRESS_NONE; }
  if (raw != stable && now - rawSince >= cfg::MENU_DEBOUNCE_MS) {
    stable = raw;
    if (stable) { downSince = now; used = false; }
    else if (!used) { used = true; return PRESS_SHORT; }
  }
  if (stable && !used && now - downSince >= cfg::MENU_LONG_MS) { used = true; return PRESS_LONG; }
  return PRESS_NONE;
}
