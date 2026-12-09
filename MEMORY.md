# Project memory

Facts and decisions that are not obvious from the code. Newest first inside each section. Update when something is decided or learned.

## Decisions
- 2026-12-09: Status screen (`HAS_DISPLAY`, off by default): `Board::display(row, text)` / `hal_display()`, default no-op, so any board can add a screen. `core/robot.cpp` formats 4 rows (`statusLine()`: time/state/profile/target, hopper, climb, IMU/approach) and sends ONE row every `DISPLAY_MS` (a full SSD1306 frame is about 25 ms of I2C and would stall the loop); the driver (`drivers/oled_ssd1306.*`, Wire only, 5x7 font, no frame buffer) skips unchanged rows. Works on Mega and ThingBot. The ThingBot has no screen on board: it is the kit's external I2C OLED. Simulator shows the same rows (`HAS_DISPLAY: true`).
- 2026-12-09: ThingBot board file written (`boards/thingbot.cpp`, `drivers/pca9685.*`): ESP32-C3 + PCA9685 at 0x40 (Wire only, no Adafruit library, writes a channel only when it changes). M1..M4 = FL FR RL RR, S1..S5 = ARM INTAKE GATE WINCH TRAVERSE, hook switch on sensor port IO4, hopper beam on IO0 (strapping pin), no battery input. Servo pulses 544..2400 us like the Mega (vendor uses 500..2500). `#error` removed: every pin comes from the vendor's code; what is unconfirmed is listed in the file header and under open questions.
- 2026-12-09: Closed-loop auto-climb (`features/climb`): SEAT (hook switch closed `AUTO_SEAT_MS` in a row, timeout `AUTO_SEAT_TIMEOUT_MS`) -> LIFT (timed winch, pauses while the switch is open, abort after `AUTO_HOOK_LOST_MS`) -> SETTLE (IMU yaw rate < `SETTLE_RATE_DPS` for `SETTLE_STILL_MS`, max `AUTO_SETTLE_MAX_MS`; no IMU: `AUTO_SETTLE_MS`) -> TRAVERSE (timed, paused time not counted) -> DONE. Done = short rumble, abort = long strong rumble. Failsafe / match end cancel it (no auto-resume after the pad comes back); START again continues (SEAT skipped when already hanging). Lift and traverse stay timed: no height or bar-position sensor. Yaw only sees twisting on the hook, not fore/aft swing. Simulator: twist model on the hook (damped, kicked when the winch stops) so the IMU path can be tried.
- 2026-12-09: Approach macro (`features/approach`, R3 held): straight forward/back only, P-control on the front distance (min/max power, cap 0.45), HOLD 300 ms in +-20 mm of `APPROACH_TARGET_MM` (50), then sets `c.release` so the intake's selective release does the work; ends on `intake::releaseDone()`. Latched after done/abort until R3 is let go. Simulator: `HAS_DISTANCE` true (it models the sensor; release lands on the mountain when the front face is <= 85 mm away); `config.h` stays 0.
- 2026-12-09: Heading feature (`HAS_IMU`, off by default; first in the registry). Field-oriented drive off at start (L3 toggles); "forward" = heading at the first driver input after a reset, or D-pad RIGHT. Heading hold only while translating with w == 0, captured 300 ms after the last turn; never with the stick centred, in climb mode, hanging or with R3 held. IMU lost (NAN) = robot-oriented and latched until D-pad RIGHT. Mega reads an MPU6050 (gyro Z integration, bias measured for `IMU_CAL_MS` at power-up, which is added to `RESUME_GAP_MS`). The simulator keeps `HAS_IMU: false` like config.h; its IMU is ideal (no drift).
- 2026-12-09: Feature interface: every feature is `reset(profile) / update(cmd, tick) / stop()`, optional `assist(cmd, tick)` (driver aids run first and may change the command). Registry `core/features.cpp`, order climb, arm, intake, drive; match stays in core. New sensors are optional `Board` methods with "not fitted" defaults: `hal_headingDeg()` NAN, `hal_distanceMm()` -1.
- 2026-12-09: Board interface: `class Board` (`hal/board.h`); `hal_*` forward to `board()`. Pin-table boards subclass `PinTableBoard`; part drivers in `hal/drivers/`. Replaces `hal_common.cpp`.
- 2026-12-09: Hopper break-beam (`HAS_HOPPER_BEAM`, off by default) gives the exact ball total; colour counts are reconciled to it. Falls back to colour counting if the beam misses 3 balls.
- 2026-12-09: Stick buttons: L3 pressed = field-oriented drive on/off, R3 held = mountain approach macro (dead-man), D-pad RIGHT (normal mode) = heading zero.
- 2026-12-09 (0.2.0): Match timer survives a board restart: elapsed seconds in EEPROM (3-byte record at `NV_MATCH_ADDR`), resumed in `robot_begin()`. We cannot tell a brown-out from a deliberate power-cycle (the Mega bootloader clears MCUSR), so a power-cycle also resumes; SELECT+START held 2 s now resets at any time and erases the record. Pit routine depends on this.
- 2026-12-09: Docs in Vietnamese; code, settings and logs in English; simulator UI in Vietnamese.
- 2026-12-09: No competition name or logo anywhere. Simulator and docs stay local (no hosted copies).
- 2026-12-09: Hardware layer = `hal.h` interface + shared drivers (`hal_common.cpp`) + one file per board. Board with only a pinout: pin table. Board with existing code (vendor library, another team's ThingBot program): `BOARD_CUSTOM` adapter in `boards/custom.cpp`.
- 2026-12-09: Code organised by feature (`drive`, `intake`, `arm`, `climb`, `match`), mirrored one-to-one in the simulator's JS program.
- Colour sensor sits in the intake throat, which every ball passes going in and out. Release is selective: feed one ball, read it, push it out (wanted) or pull it back into the hopper (kept, goes to the back of the queue).
- The flag clip servo was replaced by a passive release (cam) to free a servo slot for the hopper gate.
- Arduino Mega + TB6612 + PS2 for local rounds; ThingBot is required at the National Final.

## Open questions (ask the organisers)
- Height limit 500 mm including the climb hook vs. bar at 650 mm: how can a legal robot reach the bar?
- ThingBot: is the PCA9685 output-enable (OE) pin wired to a GPIO? If not, an I2C bus hang leaves the motors running.
- ThingBot (pinout now known from vendor code, see ThingBot facts): may we fit an I2C hub / extra sensors on the I2C port and a microswitch on a sensor port? Which PS2X_lib copy is allowed? Motor driver current limit and servo 5 V supply rating (an MG996R stall is about 2.5 A; two at once?). Is there any battery-voltage input?
- Are ThingBot outputs rated for 8.4 V (full 2S pack) on servos and TT motors? How to power servos on the Mega build?
- Bar diameter (the simulator assumes 25 mm).
- Are extra sensors allowed (IMU, time-of-flight distance sensor, IR break-beam)? The rules limit motors, servos, battery and controller only; confirm before fitting them. All are optional (`HAS_*` flags off by default).
- Are driver-triggered macros (auto approach + release while a button is held) allowed?

## Known issues
- Hopper ball count can drift from the real contents in collect-all mode (seen in the simulator: counted 1+1, held 2+5). Release and purge still end correctly because they rely on the sensor.
- `boards/thingbot.cpp` is written from vendor code only, never run on a ThingBot. Bench-check per firmware/README.md. TT motors are PWMed at 50 Hz (shared PCA9685 frequency): low-speed control may be rough.
- VL53L0X and TCS34725 share I2C address 0x29. `drivers/tof_vl53l0x.cpp` moves the VL53L0X to 0x30 with one write at start-up (the TCS34725 also receives it, into an unused register). Untested on hardware; fallback: VL53L0X XSHUT on a pin, or a TCA9548A.
- Never compiled in the real Arduino IDE or run on hardware; checked only with g++ against stub headers.
- Not built yet: IR line sensors, settings menu on the display (only a status screen so far). In progress: distance-based mountain release macro. IMU heading feature: tested on host and in the simulator only; MPU6050 driver never run on hardware (gains, drift and sign need a real check).

## Proposals (climb, boards, robot output; not built)
- Remember "hanging" across a board restart: today `winchMs` starts at 0 after a brown-out, so `lifted()` is false and the drive is not locked while the robot hangs. Save one flag byte next to the match record when `lifted()` becomes true, restore it in `climb` when the match resumes. Small; the most useful item here.
- Top-of-lift limit switch: stop the winch on a switch instead of `AUTO_LIFT_MS`. A stalled MG996R at the top draws about 2.5 A and can brown out the board. Needs one input (ThingBot: only IO0 is left after the hook switch on IO4).
- Traverse end: the traverse is timed (`AUTO_TRAVERSE_MS`); a wheel-turn counter or a side distance sensor could stop it at the Water zone or before the bar end. Needs an input or a second VL53L0X (XSHUT pin).
- ThingBot I2C safety: motors and servos run through the PCA9685, which keeps its last PWM if the I2C bus hangs; the PS2 failsafe then cannot stop the wheels. Proposal: check `Wire.endTransmission()` results in `Pca9685`, log `PCA9685 write failed`, and re-init the bus; ask whether the PCA9685 OE pin reaches an ESP32 GPIO (then pull it HIGH to stop everything).
- Battery voltage on the status screen when `hal_batteryVolts() > 0` (Mega with divider only; ThingBot has no input).
- Settings menu on the display (SW button on GPIO 3): pick profile / target without the PS2 combos.

## ThingBot facts (sources, confidence)
- ThingBot = ThingEdu "ThingBot Core" (ESP32-C3, 3.3 V, USB-C) on "ThingBot Shield". Product page https://thingedges.com/products/mach-thingbot-meo (ports: 4 motor, 5 servo GND-5V-S, 6-pin PS2, 4-pin I2C, 2 sensor ports, buzzer, button, power switch; input 5-9 V). Confirmed.
- Pin map from the vendor's block-IDE code generator: https://github.com/ThingEdu/thingblock-editor `packages/thingblock-resource/src/extensions/peripheral/thingbot-core/generator.ts` (PCA9685 channels M1 2/3, M2 4/5, M3 7/6, M4 1/0, servos 12/11/10/9/8, buzzer 14, LED 15/13, SW GPIO 3; forward = A off, B PWM; 50 Hz, osc 27 MHz) and `.../peripheral/ps2/generator.ts` (PS2 DAT 7, CMD 2, SEL 10, CLK 6). I2C SDA 8 / SCL 9, PCA9685 0x40, OLED 0x3C: `.../phoneControl/libs/ThingBotTelemetrix/src/core/config.h`. Confirmed in vendor code (checked 2026-12-09).
- Board FQBN `esp32:esp32:esp32c3`, CDC on boot (vendor manifest). Lessons https://github.com/ThingEdu/thingbot-sim (sensor ports IO0/IO4, 2x18650 about 8.4 V, external 0.96" SSD1306 OLED). A third-party sketch with the same map: https://github.com/vinhforky/Plasma-Bots-Project. Confirmed by two independent sources.
- Unknown: motor driver chip and current limit, 5 V servo regulator rating, which bottom port is M1 vs M2, exact header pin order, any battery-voltage input (none found). The display is NOT on the board: an external I2C OLED module.

## Strategy conclusions (docs/strategy.md)
- Travel between field areas is 1–4 s; trips are limited by collecting and releasing, about 20–25 s each.
- Climbing in Water (+0.20 × mission points) is the best action once mission points exceed about 300; every robot should climb. Start at 0:35.
- Green into Slot 3/2 is worth about 6 pts/s; orange into a Fire Zone about 3 pts/s. Not yet verified: whether a robot can choose which slot a ball lands in.
- Next features by value: IR ball counter in the hopper, distance-based mountain release macro, IMU field-oriented drive. (Timer across restarts: done in 0.2.0.)

## Field and scoring facts used in the code
- Field 2400 mm; balls Ø40: 100 orange, 200 green.
- Orange in a Fire Zone = 5. Green on mountain Slot 1/2/3 = 5/10/15. Wrong place = −3.
- Flag = 20, or 40 if all three slots of that mountain hold a green ball.
- Climb multiplier: +0.05 contact, +0.10 Land, +0.20 Water. Match score = ⌈points × multiplier⌉.
- Match = 10 s setup + 3:00; robots must stop at 3:00.
