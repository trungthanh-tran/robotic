#include "climb.h"
#include "../../../config.h"

namespace climb {
static bool     climbMode, autoClimb;
static uint32_t winchMs, autoMs;

void reset(const cfg::Profile&) { climbMode = autoClimb = false; winchMs = autoMs = 0; }
bool mode() { return climbMode; }
bool lifted() { return winchMs >= cfg::LIFT_LOCKOUT_MS; }

void stop() {
  hal_servoSpeed(S_WINCH, 0);       // ratchet keeps the robot on the bar
  hal_servoSpeed(S_TRAVERSE, 0);
}

void update(const Cmd& c, const Tick& t) {
  uint32_t dtMs = t.dtMs;
  if (c.climbToggle) { climbMode = !climbMode; autoClimb = false; }
  bool hook = HAS_HOOK_SWITCH ? hal_hookSwitch() : true;
  float winch = 0, trav = 0;
  if (climbMode) {
    if (c.autoClimb) { autoClimb = true; autoMs = 0; }
    if (c.winchUp || c.traverse) autoClimb = false;       // manual input cancels
    if (autoClimb) {
      autoMs += dtMs;
      if (!hook && !lifted()) { autoClimb = false; hal_log("auto-climb: hook not on the bar"); }
      else if (winchMs < cfg::AUTO_LIFT_MS) winch = cfg::WINCH_UP;
      else if (autoMs < cfg::AUTO_LIFT_MS + cfg::AUTO_TRAVERSE_MS) trav = cfg::TRAVERSE_SPEED;
      else autoClimb = false;
    } else {
      if (c.winchUp && (hook || lifted())) winch = cfg::WINCH_UP;
      trav = c.traverse * cfg::TRAVERSE_SPEED;
    }
  }
  if (winch > 0) winchMs += dtMs;
  hal_servoSpeed(S_WINCH, winch);
  hal_servoSpeed(S_TRAVERSE, trav);
}
}
