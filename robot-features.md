# Robot competition 2026–2027: robot features and peripheral choice

Sources:
- **Official rules**: *Luật thi đấu Bảng Robotics*, latest update 07/11/2026 (linked from the organiser's website). **The rules win over everything else.**
- **Organiser's 3D simulator** ("Robot mẫu mecanum"). Reference design only. Its speed and torque figures are estimates.

Rule IDs (R01, RE03, P13…) refer to the official rules.

---

## 0. Simulator vs. rules: conflicts found

| Topic | Simulator says | Official rules say | Impact |
|---|---|---|---|
| **Max height** | start ≤ 300 × 300 × **850** mm, height ≤ 850 | start ≤ 300 × 300 × **500** mm; during play height ≤ **500** mm, **including the climb hook** (R01, B.2.2.4) | The sample robot's climb mast (top ≈ 720 mm) is **illegal** under the written rules. |
| **Reaching the bar** | mast hook reaches a 650 mm bar from the floor | bar is **650 mm** high, robot ≤ 500 mm | A robot that stays ≤ 500 mm cannot touch a 650 mm bar while its wheels are on the floor. **Ask the organisers (BTC) before designing the climber** (see §6). |
| Autonomy | "PS2 only" | PS2 is the only *controller*, but **autonomous / semi-autonomous code is allowed, even for all 3 minutes** (RE04) | Driver-assist macros and auto-sequences are legal and worth building. |
| Sensors | not specified | **unlimited sensors, switches, extension wires**, as long as they plug into and take power from ThingBot (RE03) | A sensor-heavy design costs no actuator slots. |
| Mountain scoring | only Slot 1 (Rãnh 1) | Slot 1 / 2 / 3 = **5 / 10 / 15** pts per ball; flag **40** if all 3 slots have a seedling | The sample robot leaves most mountain points unscored. |

---

## 1. Game summary (official)

| Item | Rule |
|---|---|
| Match | 10 s setup (robots still, dispenser opened) + **3 min** play. 4 teams cooperate (Red + Blue alliances, 2 teams each) and share one match score. |
| Field | 2400 × 2400 mm, 300 mm fence, EVA foam. Element positions may vary **±25 mm** (R07). |
| Balls | Ø40 table-tennis balls: **100 orange** (fire points), **200 green** (seedlings), released randomly at the start |
| Fire Zone | 2 × (600 × 600 mm) floor squares, no walls. Orange ball on the floor inside, or touching the line = **5 pts**. Green ball inside = **−3**. |
| Green Mountain | 4 mountains, 400 × 400 mm, 160 mm high. Slot 1 at 15 mm (20–25 balls), decorative tier at 50 mm (0 pts), Slot 2 at 95 mm (10–15 balls), Slot 3 at 130 mm (6–10 balls), summit at 160 mm with a Ø45 × 45 mm flag hole. **Any orange ball on a mountain = −3.** Robots may touch a mountain but not climb it. |
| Flag | **20 pts**, or **40 pts** if Slots 1, 2 and 3 of that mountain each hold ≥ 1 green ball (not cumulative). Stands ≤ 45° from vertical. |
| Ladder | 2 bars, 1300 mm long, **650 mm high**, one per alliance, max 2 robots per bar. Land zone ≈ 430 mm (fence side), Water zone ≈ 870 mm. Position is judged **by the gripping mechanism only**. |
| Climb bonus | per robot, best level reached: touch bar with floor contact **+0.05**; hanging in Land **+0.10**; hanging in Water **+0.20**. Must start in Land and traverse. Must hold for **5 s after power-off**. No springs, elastics or pneumatics (RC04). |
| Score | Match score = ⌈mission points × (1.0 + Σ bonuses)⌉, max multiplier 1.8. Penalties are per team and are not multiplied: foul −5, yellow card −10, red card = 0 for that match. |
| Ranking | sum of match scores. Tie-break 1: **sum of multipliers**, so climbing every match matters. |
| Human Player | Robot drops balls in the Starting Zone (700 × 300 mm, shared). The HP sorts them and drops them into the robot when any part of the robot is over the **Loading Zone (375 × 375 mm)**. The HP may not throw balls, use tools, or touch the robot. |
| Self-sorting | a robot that sorts by colour (**colour sensor** or driver eyes) may deliver straight to the Fire Zone or mountain (P09) |

### Robot limits (R01–RE05)

| Area | Limit |
|---|---|
| Size | start 300 × 300 × 500 mm (flag excluded), self-supporting; in play, **one** dimension may extend to 500 mm, the other ≤ 300 mm, height ≤ 500 mm. Soft items (zip ties, wire, cloth) may stick out 10 mm; rigid parts may not. Mass unlimited. |
| Electronics | 1 ThingBot (required at the National Final; local rounds may allow Arduino), 1 PS2 set, **≤ 4 DC TT motors** (any gear ratio, plastic or metal gears), **≤ 5 servos** (SG90 and/or MG996R, 180° or 360°), **exactly 2 × 18650 in series**, plus switches, extension wires and **unlimited sensors** |
| Wiring | motors and battery connect **directly** to ThingBot: no motor driver, no boost or buck converter. Sensors plug into and are powered by ThingBot. Any electronics change must be **approved by the organisers (BTC)** (RE05). |
| Battery | commercial holder or solid clamp; no soldering to the cells, not tape alone; mounted away from other robots and the field; **charging and swapping allowed only in the Pit between matches**; charge in a ventilated area (C08); a power switch is required |
| Materials | plastic, wood, acrylic, metal, 3D-printed and laser-cut parts, generic chassis, mecanum and omni wheels are fine. **No LEGO, VEX, REV, Tetrix, goBILDA or AndyMark parts.** No high-grip or spiked wheels, no sharp edges. Nothing may detach except the flag. Balls must be removable with power off (R10). |
| Inspection | initial inspection plus a check **10 min before each match**. One robot per team. Spare parts are OK if the design doesn't change (R08). |

---

## 2. Peripheral choice

### 2.1 Actuators: 4 motors + 5 servos

| Slot | Choice | Job | Note |
|---|---|---|---|
| M1–M4 | DC TT 1:48 (metal gears preferred) + 65 mm mecanum | drive | Sample top speed ≈ 0.68 m/s. Metal gears survive bumps better. |
| S1 | **MG996R 180°** | flag / ball arm | Must stay within 500 mm extension in one direction |
| S2 | **SG90 360°** | intake roller (in / reverse) | Also used for colour reject (§3.2) |
| S3 | **SG90 180°** | hopper outlet gate | Lets balls out only at the target, at Slot 3 height (that outlet is not designed yet: MEMORY.md, Known issues) |
| S4 | **MG996R 360°** | climb lift / winch | Only if a legal climber design exists (§0). Needs a mechanical ratchet. |
| S5 | **MG996R 360°** | traverse along the bar | Or free it if alliance partners push you across the line (allowed, B.4.3 rule 4) |

Compared with the sample robot: the **flag clip servo is replaced by a passive release**. A cam or detent lets the flag base go when the arm reaches the planting angle and backs off. That frees a slot for the **hopper gate**, which is needed to score Slots 2 and 3 instead of only Slot 1.

### 2.2 Sensors: unlimited, so use them

| # | Sensor | Where | Enables | Priority |
|---|---|---|---|---|
| 1 | **Colour sensor** (TCS34725 / TCS3200-type) | intake throat | Orange/green detection → **self-sorting (P09)**, no Human Player round trip, no −3 placement errors | **Highest** |
| 2 | **IMU / gyro** (MPU6050-type) | chassis centre | Heading hold, field-oriented drive, precise auto-turns | High |
| 3 | **Microswitch** | inside the climb hook | Hook-on-bar detection, winch interlock | High (if climbing) |
| 4 | **IR reflective sensors × 2** | under the front | Detect the Fire Zone and Loading Zone lines for auto-stops and alignment | Medium |
| 5 | **IR break-beam or reflective** | hopper | Ball count | Medium |
| 6 | **Ultrasonic / ToF distance** (HC-SR04 / VL53L0X) | front | Auto-approach the mountain wall at a fixed distance before releasing balls | Medium |
| 7 | **Microswitch** | arm rest stop | Confirms the starting pose fits 500 mm | Low |

**Check with the organisers (BTC) or the ThingBot docs:** how many digital, analog and I²C inputs ThingBot has, and whether it supplies 3.3 V or 5 V to sensors. Colour sensor and IMU choice depends on I²C support. Report every sensor for approval (RE05).

---

## 3. Features (ThingBot firmware)

Autonomy is allowed (RE04), so features range from simple assists to full macros.

### 3.1 Drive

| ID | Feature | Detail |
|---|---|---|
| D1 | Mecanum mixing | `FL = vx + vy + w`, `FR = vx − vy − w`, `RL = vx − vy + w`, `RR = vx + vy − w`, normalised to `max |wheel| ≤ 1` |
| D2 | Deadzone + ramp | 8 % deadzone. Ramp τ ≈ 0.2 s to avoid wheel slip on EVA foam. |
| D3 | **Field-oriented drive** (IMU) | The stick pushes "up-field" whatever way the robot faces. Reset heading at the start position. |
| D4 | Heading hold (IMU) | With no rotation input, hold the current heading. Corrects drift when the robot is bumped (contact between robots is allowed, G16). |
| D5 | Precision mode | Hold L1 for 30 % speed, for alignment at the mountain, flag hole and bar |
| D6 | Line auto-stop | Built inside the R3 macro only (`HAS_LINE_SENSORS`): square up on the mountain-area line, or creep to the first line and release when there is no distance sensor. It stops at any line: the driver aims. |
| D7 | Match timer | Starts on the first stick input. PS2 rumble at 0:30 left to start climbing and at 0:05 left. **All outputs stop at 3:00** (G12: moving late is a warning or penalty). |

### 3.2 Balls (sorting and scoring)

| ID | Feature | Detail |
|---|---|---|
| B1 | **Colour target mode** | SELECT toggles the target between **ORANGE** (→ Fire Zone) and **GREEN** (→ mountain). The colour sensor reads each ball at the intake. |
| B2 | **Auto-reject** | A wrong-colour ball makes the roller reverse for about 0.3 s and spit it back out. The hopper only ever holds the target colour, so there are no −3 placement errors. |
| B3 | Ball counter + full stop | Counted at the colour sensor (touching same-colour balls split by `BALL_PASS_MS`), exact with the optional hopper beam; checked when a release empties the hopper. Stops the intake at hopper capacity and pulses the rumble every second while full. |
| B4 | Gentle release | R2 opens the gate and runs the roller slowly in reverse, because the Fire Zone has no walls. |
| B5 | Mountain release macro | Built (R3 held, `features/approach`): approach to a fixed distance (distance sensor, optionally squared up on a line), then the selective release. Slot steps (R3 + D-pad ↓): one ball from the Slot 1 distance, one from Slot 2, the rest from Slot 3, so one ball in each slot unlocks the **40-point flag**. Needs an outlet above Slot 3 that is not designed yet (MEMORY.md, Known issues). |
| B6 | Orange removal | Optional: pull orange balls off a mountain (each one is −3) |

### 3.3 Flag

| ID | Feature | Detail |
|---|---|---|
| F1 | Arm presets | △ UP / ✕ PLANT / ○ stow, rate-limited so the flag doesn't swing |
| F2 | Fine trim | D-pad ±2° at the PLANT position |
| F3 | Passive release interlock | Release happens only at the PLANT angle, so the flag can't be dropped while driving. (Running over a fallen flag costs a warning, or a 1-match ban if deliberate.) |
| F4 | Plant last | Strategy: fill all 3 slots of one mountain first, then plant for 40 instead of 20 |

### 3.4 Climb (only once the height question in §0 is settled)

| ID | Feature | Detail |
|---|---|---|
| C1 | Climb mode | L2 + R2 to arm it, so it can't start by accident |
| C2 | Hook interlock | Winch runs only while the hook switch is closed |
| C3 | **Auto-climb macro** | Built: START in climb mode = wait for the hook switch → lift (timed) → wait for the swing to settle (IMU, or a fixed time) → traverse (timed) → stop. The robot must start in the Land zone (B.4.3 rule 1). |
| C4 | Hold with power off | A mechanical ratchet holds for **5 s after power-off** (P13). Firmware never drives the winch down during the hold. |
| C5 | Drive lockout | Drive motors off while lifted |

### 3.5 Safety and power

| ID | Feature | Detail |
|---|---|---|
| S1 | PS2 link-loss failsafe | No packet for 100 ms → stop all motors. (Interference between controllers is common, RE04.) |
| S2 | Current sequencing | Never stall several MG996Rs and the drive motors at once. Voltage sag can reset ThingBot, and a mid-match reset can't be repaired (G17) or replayed (G04). |
| S3 | Low-battery warning | Built for the Mega with a divider (`HAS_BATTERY_SENSE`): rumble below `BATT_WARN_V` (7.0 V) and volts on the status screen. ThingBot has no known battery input. |
| S4 | Soft start | Hold outputs for 300 ms at power-up |
| S5 | Match timer survives a restart | Elapsed seconds saved to EEPROM every second; after a brown-out reset the timer resumes, so the robot still stops at 3:00. SELECT+START held 2 s resets the match once the timer has started (before that, holding START is quick config and there is nothing to reset). |

---

## 4. Charging and power budget

The rules: **charge fully before every match**, no swaps during a match, swap or charge only in the Pit, charge in a ventilated area.

| Load | Typical current **(estimate)** |
|---|---|
| 4 × TT motor cruise / stall | 0.6–1.0 A / ≈ 4 A peak |
| MG996R moving / stall | 0.5–0.9 A / ≈ 2.5 A each |
| SG90 moving / stall | 0.2 / ≈ 0.7 A each |
| ThingBot + PS2 + sensors | ≈ 0.15 A |

- One 2 × 18650 pack (2500–3000 mAh) easily covers a 3-minute match. **Peak sag** is the real risk, which is why feature S2 exists.
- A full 2S pack is 8.4 V (< 9 V limit). Check that ThingBot's servo and motor outputs handle this, since converters are banned.

**Pit routine:** a 2S balance charger at about 1 A per cell, in a ventilated spot. Keep two labelled packs and rotate them each match. Pack must read ≥ 8.2 V at the 10-minute check-in. Log voltage before and after each match.

---

## 5. PS2 map

The current, implemented map is in [docs/driver-guide.md](docs/driver-guide.md) §1 (Vietnamese). Differences from the plan above:
- START releases **all** target-colour balls; R3 held is the mountain macro (B5, needs `HAS_DISTANCE` or `HAS_LINE_SENSORS`), R3 + D-pad ↓ the slot steps.
- L2 alone purges wrong-colour balls; D-pad ← toggles sorting at the intake; □ spits a ball.
- Field-oriented drive and heading hold (D3, D4) need `HAS_IMU`: L3 toggles field-oriented drive, D-pad → sets "forward".
- START + △/○/✕/□ before the match selects a quick-config profile; the board's own button (settings menu) does the same without the controller.
- In climb mode START is auto-climb (C3) and D-pad ↑ / ← → drive the winch / traverse by hand.

---

## 6. Ask the organisers (BTC) before building

1. **Height vs. bar:** R01 limits height to 500 mm *including the climb hook*, but the bar is 650 mm high and the CONTACT level (+0.05) requires touching the bar with floor contact. How can a legal robot reach the bar? The simulator's 850 mm figure conflicts with the written rules.
2. ThingBot input ports: partly known from the vendor's code (2 sensor ports IO0 / IO4, one I²C port, see MEMORY.md "ThingBot facts"). Still ask: may we add an I²C hub and extra sensors, and what is the sensor supply voltage?
3. Are ThingBot outputs rated for 8.4 V on servos and TT motors?
4. Does ThingBot expose battery voltage to user code? (None found in the vendor's code.)
5. Bar diameter (not in the rules; the simulator assumes 25 mm). Use the Onshape field model linked in the rules.
