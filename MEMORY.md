# Project memory

Facts and decisions that are not obvious from the code. Newest first inside each section. Update when something is decided or learned.

## Decisions
- 2026-12-09: Mountain slot choice. A ball's slot is decided only by where it comes to rest: slots are grooves ringing the stepped mountain (Slot 1 at 15 mm on the outer edge, Slot 2 at 95 mm, Slot 3 at 130 mm nearest the summit; rules facts in robot-features.md). The robot's only lever is the drop point, i.e. its distance from the mountain wall, and only if the outlet sits above Slot 3 and reaches over the edge. Implemented "slot steps" in the approach macro: R3 held + D-pad DOWN (before the release starts) = one ball from `APPROACH_SLOT1_MM` (155), one from `APPROACH_SLOT2_MM` (102), the rest from `APPROACH_TARGET_MM` (50), tolerance `APPROACH_STEP_TOL_MM` (10) for the one-ball steps. Purpose: a green in every slot of the flag mountain on the first trip (flag 40 instead of 20) without ~20 balls of overflow first. New `intake::ejected()` counts balls pushed out per release. Simulator landing model: the ball lands `LAND_REACH` (190 mm) in front of the front face; depth inside the edge >= 105 mm = Slot 3 (summit rolls to 3), 70–105 = Slot 2, < 70 = Slot 1 (the 50 mm decorative tier rolls down); a full slot overflows outwards. So Slot 3 up to 85 mm away (same as before), Slot 2 85–120, Slot 1 120–190. Before, every released ball near a mountain went to the top free slot regardless of distance.
- 2026-12-09: Release fix found with slot steps: a ball already waiting at the sensor when a release starts was pushed out unread (a wrong colour onto the mountain = −3). It is now read like a new ball, and a kept ball gets the pull-back roller in the same tick.
- 2026-12-09: Ball count drift (collect-all, no beam) root cause: two touching balls of the SAME colour show no gap at the colour sensor (the simulator moves the next ball into the throat in the same 4 ms step; a real sensor on the ball centre line sees little or no gap either), so `gone` never fires between them and only one is counted. Colour changes were already split. Fix: while idle and the roller pulls in, the same colour seen >= 1.5 x `BALL_PASS_MS` (130 ms, simulator throat time 120 ms) counts the ball in front and keeps timing the next ("split"). Guards: only in the idle branch (release KEEP phase also pulls in), never splits to `HOPPER_CAP` (the last ball must be seen to go in), a jam undoes the splits of that sighting. Headless simulator, 8 pile pickups: before 0/8 exact (1–6 balls short), after 7/8 exact, 1 one short near full. The "two greens fed but not counted" report: `__sim.feed()` ignores a ball while the throat is occupied, and a ball fed with the intake off is spat out by the jam reverse; both behave as designed.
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
- ThingBot pinout, input ports (digital / analog / I²C), sensor supply voltage, whether it reports battery voltage.
- Are ThingBot outputs rated for 8.4 V (full 2S pack) on servos and TT motors? How to power servos on the Mega build?
- Bar diameter (the simulator assumes 25 mm).
- Are extra sensors allowed (IMU, time-of-flight distance sensor, IR break-beam)? The rules limit motors, servos, battery and controller only; confirm before fitting them. All are optional (`HAS_*` flags off by default).
- Are driver-triggered macros (auto approach + release while a button is held) allowed?
- Mountain: exact slot groove widths / ring positions, and does a ball resting on top of a full slot count for that slot, or must it be inside the groove? Does a ball on the 50 mm decorative tier count for anything if it stays there?

## Known issues
- Outlet height: layout.md shows balls leaving through the floor-level intake roller, which can reach the floor or at most Slot 1. Slots 2/3 (and the strategy's ~6 pts/s for greens) need an outlet above Slot 3 that reaches about 120 mm over the mountain edge (robot-features.md assumes the gate is "at Slot 3 height"). Not designed yet; the simulator assumes it exists.
- Ball count without the beam: same-colour trains are split by time (`BALL_PASS_MS`), which must be measured on the real robot. A count can still be one short when a touching pair fills the last hopper slot, and a ball slower than 1.5 x `BALL_PASS_MS` is counted twice. The beam (`HAS_HOPPER_BEAM`) stays the exact fix.
- `boards/thingbot.cpp` has TODO pins and an `#error` on purpose.
- VL53L0X and TCS34725 share I2C address 0x29. `drivers/tof_vl53l0x.cpp` moves the VL53L0X to 0x30 with one write at start-up (the TCS34725 also receives it, into an unused register). Untested on hardware; fallback: VL53L0X XSHUT on a pin, or a TCA9548A.
- Never compiled in the real Arduino IDE or run on hardware; checked only with g++ against stub headers.
- Not built yet: IR line sensors, settings on the ThingBot display. In progress: distance-based mountain release macro. IMU heading feature: tested on host and in the simulator only; MPU6050 driver never run on hardware (gains, drift and sign need a real check).

## Strategy conclusions (docs/strategy.md)
- Travel between field areas is 1–4 s; trips are limited by collecting and releasing, about 20–25 s each.
- Climbing in Water (+0.20 × mission points) is the best action once mission points exceed about 300; every robot should climb. Start at 0:35.
- Green into Slot 3/2 is worth about 6 pts/s; orange into a Fire Zone about 3 pts/s. Slot choice = release distance (needs an outlet above Slot 3); whether balls stay in the groove they hit and overflow downwards is not verified on a real mountain.
- Next features by value: IR ball counter in the hopper, distance-based mountain release macro, IMU field-oriented drive. (Timer across restarts: done in 0.2.0.)

## Field and scoring facts used in the code
- Field 2400 mm; balls Ø40: 100 orange, 200 green.
- Orange in a Fire Zone = 5. Green on mountain Slot 1/2/3 = 5/10/15. Wrong place = −3.
- Flag = 20, or 40 if all three slots of that mountain hold a green ball.
- Climb multiplier: +0.05 contact, +0.10 Land, +0.20 Water. Match score = ⌈points × multiplier⌉.
- Match = 10 s setup + 3:00; robots must stop at 3:00.
