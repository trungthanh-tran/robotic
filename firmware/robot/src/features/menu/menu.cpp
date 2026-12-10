#include "menu.h"

namespace menu {
static uint8_t  it = CLOSED;
static uint32_t lastMs;                       // last press

void reset() { it = CLOSED; lastMs = 0; }
void stop() { it = CLOSED; }
uint8_t item() { return it; }

bool update(MenuPress p, uint32_t now) {
  if (p == PRESS_SHORT) {
    it = (it == CLOSED || it == LIFT) ? PROFILE : it + 1;   // the first press only opens the menu
    if (it == DIST && !HAS_DISTANCE) it = LIFT;              // no distance sensor: no release distance
    lastMs = now;
    return false;
  }
  if (p == PRESS_LONG) {
    lastMs = now;
    if (it == CLOSED) { it = PROFILE; return false; }       // never change a value the driver cannot see
    return true;
  }
  if (it != CLOSED && now - lastMs >= cfg::MENU_SHOW_MS) it = CLOSED;
  return false;
}
}
