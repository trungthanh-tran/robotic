// features/intake - roller, hopper gate and colour sorting.
// The colour sensor sits in the throat. Balls pass it coming IN (intake) and
// going OUT (release), so release is selective: feed one ball, read it, push
// it out if wanted, pull it back into the hopper if not.
// Counting: a ball counts when it leaves the throat into the hopper; with
// HAS_HOPPER_BEAM a break-beam gives the exact total and corrects the colours.
// Error handling: jam detection, empty-hopper timeout, count self-correction,
// beam self-check, plain timed release when no sensor is fitted or it is
// lost at run time (hal_colourOk()).
#pragma once
#include "../../core/feature.h"

namespace intake {
void reset(const cfg::Profile& pf);   // target colour and sorting from the profile
void toggleTarget();                  // target colour orange <-> green (SELECT, settings menu)
void toggleSort();                    // sort at intake on/off (D-pad LEFT, settings menu)
void update(const Cmd& c, const Tick& t);
void stop();
bool    targetOrange();
bool    sortAtIntake();
bool    on();
uint8_t nOrange();
uint8_t nGreen();
uint8_t total();
bool    beamOk();          // hopper beam fitted and working
bool    releaseDone();     // a release finished (nothing left to release); cleared when release stops
uint8_t ejected();         // balls pushed out since the release started; 0 when not releasing
int8_t  countOff();        // last count check (hopper found empty, or beam correction): counted - real; 0 = right or never checked
bool    countKnown();      // the robot can count its balls (colour sensor working, or the beam)
bool    colourKnown();     // the colour counts mean something (colour sensor fitted and not lost)
uint16_t sortRejectMs();   // how long an automatic reject reverses the roller: REJECT_MS + the ride down the ball lift
// After a restart mid-match (core/robot.cpp, NV_HOPPER_ADDR record):
void    restoreCount(uint8_t nOrange, uint8_t nGreen, uint8_t total, bool on);   // counts and roller as saved
void    forgetCount();     // no usable record: count unknown ("hop ?") until a release finds the hopper empty
}
