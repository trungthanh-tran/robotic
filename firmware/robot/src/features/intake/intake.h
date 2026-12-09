// features/intake - roller, hopper gate and colour sorting.
// The colour sensor sits in the throat. Balls pass it coming IN (intake) and
// going OUT (release), so release is selective: feed one ball, read it, push
// it out if wanted, pull it back into the hopper if not.
// Error handling: jam detection, empty-hopper timeout, count self-correction,
// plain timed release when no sensor is fitted.
#pragma once
#include "../../core/robot.h"
#include "../../../config.h"

namespace intake {
void reset(bool targetOrange, bool sortAtIntake);
void update(const Cmd& c, uint32_t now, uint32_t dtMs);
void stop();
bool    targetOrange();
bool    sortAtIntake();
bool    on();
uint8_t nOrange();
uint8_t nGreen();
uint8_t total();
}
