// features/menu - settings menu on the status screen, driven by the board's own
// push button (ThingBot SW on GPIO 3; any board through hal_menuButton()).
// Only BEFORE the match (match state WAIT); closed and ignored once it runs.
//
//   short press   open the menu / select the next item: profile -> target colour -> sort at intake
//   long press    change the selected item's value (MENU_LONG_MS, fires once while held)
//
// The button is decoded in core/controls.cpp (decodeMenuButton). The value changes
// themselves are applied in core/robot.cpp through the same code paths as the PS2
// quick config (match::setProfile, intake::toggleTarget / toggleSort).
// The menu closes MENU_SHOW_MS after the last press; status row 3 shows it while open.
#pragma once
#include "../../core/robot.h"
#include "../../../config.h"

namespace menu {
enum Item : uint8_t { CLOSED, PROFILE, TARGET, SORT };
void reset();                                 // closed
bool update(MenuPress p, uint32_t now);       // true: change the shown item's value now
void stop();                                  // close (the match started)
uint8_t item();                               // Item shown, CLOSED when the menu is not open
}
