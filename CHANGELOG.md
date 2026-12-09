# Changelog

Version = `VERSION` file = `FW_VERSION` in `firmware/robot/config.h`. The robot prints it at boot
(Serial 115200) and the simulator prints it in its serial monitor. Bump all three together and tag `vX.Y.Z`.

- MAJOR: control map or wiring changes the drivers/builders must relearn.
- MINOR: new feature or setting.
- PATCH: fix or tuning.

## 0.2.0 (2026-12-09)

- The match timer survives a board restart (brown-out): elapsed seconds are saved to EEPROM once per second and resumed at boot, so the robot still stops at 3:00. Three rumble pulses signal a resume.
- SELECT+START held 2 s resets the match at any time (before: only after 3:00). Use it in the Pit after a test run: a power-cycle alone now resumes the old timer.
- `hal.h`: `hal_nvRead` / `hal_nvWrite` (EEPROM; ESP32 uses flash emulation). New settings `RESUME_MATCH_AFTER_RESET`, `RESUME_GAP_MS`, `NV_MATCH_ADDR`.
- Simulator: "Sụt áp" button restarts the board mid-match; the climb chip shows a resumed timer.

## 0.1.0 (2026-12-09)

First version.

- Firmware for Arduino Mega 2560 + PS2, organised by feature (`drive`, `intake`, `arm`, `climb`, `match`).
- Common hardware interface (`hal.h`) with shared drivers; boards are a pin table (Mega, ThingBot) or an adapter (`BOARD_CUSTOM`).
- Colour sorting at the intake, target-only release (R2), wrong-colour purge (L2), jam and empty-hopper handling.
- Quick-config profiles (START + △/○/✕/□), PS2 failsafe, soft start, stop at 3:00, reset after the match.
- Browser simulator (`sim/index.html`, Vietnamese UI): edit and flash the program, ask Claude to change it, export Arduino C++.
- Host tests (`firmware/test`) and simulator tests (`sim/test`).
- Vietnamese docs in `docs/`.

Known issues:
- ThingBot pin table not filled in (`src/hal/boards/thingbot.cpp`).
- Hopper ball count can drift from the real contents.
- Not yet compiled in the Arduino IDE or run on hardware.
