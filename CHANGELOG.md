# Changelog

Version = `VERSION` file = `FW_VERSION` in `firmware/robot/config.h`. The robot prints it at boot
(Serial 115200) and the simulator prints it in its serial monitor. Bump all three together and tag `vX.Y.Z`.

- MAJOR: control map or wiring changes the drivers/builders must relearn.
- MINOR: new feature or setting.
- PATCH: fix or tuning.

## 0.3.0 (2026-12-09)

- Board interface: `class Board` (`hal/board.h`) with optional parts; pin-table boards subclass `PinTableBoard`; reusable part drivers in `hal/drivers/` (PS2, H-bridge motor, servo, TCS34725, EEPROM, MPU6050, VL53L0X). Replaces `hal_common.cpp`.
- Feature interface: every feature has `reset / update / stop` (+ optional `assist` for driver aids), listed once in `core/features.cpp` (`FEATURES` in the simulator).
- Hopper ball count: a colour change counts a new ball; optional IR break-beam at the hopper entrance (`HAS_HOPPER_BEAM`) gives the exact total, with a fallback if the beam fails.
- Heading (`HAS_IMU`, MPU6050): field-oriented drive (L3 toggles), heading zero (D-pad RIGHT), heading hold while translating. `RESUME_GAP_MS` includes the IMU calibration time.
- Approach macro (`HAS_DISTANCE`, VL53L0X): hold R3 to drive to the mountain, stop at `APPROACH_TARGET_MM`, release the target colour; release R3 or push the stick to abort.
- New HAL: `hal_headingDeg()`, `hal_distanceMm()`; buttons L3 / R3. Simulator: distance raycast, L3/R3 on keys Z / X and touch buttons.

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
