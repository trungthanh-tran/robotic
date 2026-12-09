// core/feature.h - the Feature interface. Every feature is a namespace with
// the same four functions, listed once in core/features.cpp.
//
//   reset(profile)  new match: back to the start state (profile = quick-config choice)
//   assist(cmd, t)  optional: change the driver's command before any feature runs
//                   (driver aids: field-oriented drive, auto-approach macros, ...)
//   update(cmd, t)  every 20 ms tick while the match runs: read sensors, drive outputs
//   stop()          match over / failsafe: outputs safe (off, or hold position)
//
// To add a feature: make src/features/<name>/<name>.h/.cpp with these functions,
// add one FEATURE(<name>) line in core/features.cpp, its settings in config.h,
// its buttons in core/controls.cpp (Cmd field in robot.h).
#pragma once
#include "robot.h"
#include "../../config.h"

struct Tick {
  uint32_t now;                  // ms since boot
  uint32_t dtMs;                 // since the last tick
  float    dt;                   // the same in seconds
  const cfg::Profile* profile;   // quick-config profile
};

struct Feature {
  const char* name;
  void (*reset)(const cfg::Profile& pf);
  void (*assist)(Cmd& c, const Tick& t);        // nullptr if the feature has none
  void (*update)(const Cmd& c, const Tick& t);
  void (*stop)();
};

#define FEATURE(ns)        { #ns, ns::reset, nullptr, ns::update, ns::stop }
#define FEATURE_ASSIST(ns) { #ns, ns::reset, ns::assist, ns::update, ns::stop }

extern const Feature FEATURES[];
extern const uint8_t FEATURE_COUNT;
