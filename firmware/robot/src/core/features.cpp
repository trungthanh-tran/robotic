// core/features.cpp - the feature registry. Order matters:
//   assists run top to bottom, then updates run top to bottom.
//   climb before drive (drive locks while hanging), arm before drive (speed cap).
#include "feature.h"
#include "../features/climb/climb.h"
#include "../features/arm/arm.h"
#include "../features/intake/intake.h"
#include "../features/drive/drive.h"
#include "../features/heading/heading.h"
#include "../features/approach/approach.h"
#include "../features/chute/chute.h"
// new features: include here

const Feature FEATURES[] = {
  // assists (driver aids) go first:
  FEATURE_ASSIST(heading),           // IMU field-oriented drive + heading hold (L3, D-pad RIGHT)
  FEATURE_ASSIST(approach),          // distance-sensor mountain release macro (R3 held)
  FEATURE(climb),
  FEATURE(arm),
  FEATURE(chute),                    // chute aim (HAS_CHUTE_TILT): before the intake, which opens the gate to it
  FEATURE(intake),
  FEATURE(drive),
};
const uint8_t FEATURE_COUNT = sizeof FEATURES / sizeof FEATURES[0];
