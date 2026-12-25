// Host unit tests for the robot logic (every feature), using a fake HAL.
// Every build option + the simulator test:  bash firmware/test/run_all.sh
// One build, from firmware/test:
//   g++ -std=c++11 -Wall -Wextra host_test.cpp ../robot/src/hal/hal.cpp $(find ../robot/src/core ../robot/src/features -name '*.cpp') -o host_test && ./host_test
#include <cstdio>
#include <cmath>
#include <cstring>
#include "../robot/src/core/robot.h"
#include "../robot/src/hal/board.h"
#include "../robot/config.h"
#include "../robot/src/core/feature.h"
#include "../robot/src/features/approach/approach.h"
#include "../robot/src/features/climb/climb.h"
#include "../robot/src/features/intake/intake.h"
#include "../robot/src/features/chute/chute.h"
#include "../robot/src/features/menu/menu.h"

// ---- fake HAL ----------------------------------------------------------
static uint32_t now_ms;
static float motor[4], servoA[5], servoS[5];
static Ball ball = BALL_NONE;      // what the throat sensor sees
static bool hook, mechOn;          // mechOn: simulate the hopper below
// tiny hopper model: gate open + roller reversed feeds the front ball to the
// sensor; after 60 ms a reversed roller pushes it out, a forward roller pulls
// it back to the end of the queue. Every hopper crossing breaks the beam for
// 40 ms (before the ball reaches the sensor when feeding, after it leaves
// when going in).
static Ball queue[16]; static int qn, outOr, outGr, throatMs, feedMs = -1, beamMs;
static bool beam;                  // hopper-entrance beam blocked
static float heading = NAN;        // IMU yaw, degrees (NAN = no IMU)
static int16_t dist = -1;          // front distance, mm (-1 = no sensor)
static uint8_t lineBits;           // front line sensors: bit0 left, bit1 right
static int16_t dist2 = -1;         // second front distance sensor (right), mm (-1 = none)
static float amps = NAN;           // power monitor current, A (NAN = not fitted)
static bool markV;                 // bar-mark sensor sees the tape mark
static ColourRaw raw;              // colour sensor raw counts (LOG_COLOUR_RAW)
static bool rawOk;                 // false: the board gives no raw values
static bool colourHealthy = true;  // colour sensor answering (false: lost at run time)
static void mech() {
  if (beamMs > 0) { beamMs -= cfg::LOOP_MS; beam = beamMs > 0; }
  if (!mechOn) return;
  if (ball == BALL_NONE) {
    if (feedMs >= 0) {
      feedMs += cfg::LOOP_MS;
      if (feedMs >= 40) { beam = false; feedMs = -1; ball = queue[0]; for (int i = 1; i < qn; i++) queue[i-1] = queue[i]; qn--; throatMs = 0; }
    } else if (servoA[S_GATE] > 35 && servoS[S_INTAKE] < -0.1f && qn) { feedMs = 0; beam = true; }
    return;
  }
  throatMs += cfg::LOOP_MS;
  if (throatMs < 60) return;
  if (servoS[S_INTAKE] < -0.1f) { (ball == BALL_ORANGE ? outOr : outGr)++; ball = BALL_NONE; }
  else if (servoS[S_INTAKE] > 0.1f) { queue[qn++] = ball; ball = BALL_NONE; beam = true; beamMs = 60; }
}
static void run(const Pad& p, int ms, bool ok = true);
#if HAS_HOPPER_BEAM && HAS_COLOUR_SENSOR
// a ball rolls in from the floor: seen by the sensor for `ms`, then into the hopper (beam pulse)
static void ballIn(Ball b, int ms = 60) {
  ball = b; run(Pad{0, 0, 0, 0, 0}, ms); ball = BALL_NONE; beam = true; beamMs = 60; run(Pad{0, 0, 0, 0, 0}, 80);
}
#endif
// The test board: implements the Board interface (src/hal/board.h) with
// variables, so the tests also exercise hal.cpp (clamping, MOTOR_INVERT).
static uint8_t nv[64];             // fake EEPROM: survives robot_begin()
static int nvWrites;
static int nvCalls[64];            // hal_nvWrite calls per start address
static float battV = -1;           // battery volts (-1 = not measured)
static uint8_t rumbleV;            // last rumble strength
static bool menuBtn;               // on-board settings button held
static bool liftTop;               // top-of-lift switch closed (HAS_LIFT_LIMIT)
static bool barEndSw;              // bar-end switch closed (HAS_TRAVERSE_END)
static char logBuf[4096]; static size_t logLen;   // recent log lines, for logHas()
static inline bool logHas(const char* s) { return strstr(logBuf, s) != nullptr; }
static char screen[4][22];         // fake status screen (HAS_DISPLAY)
static int screenWrites;
static char logText[8192];         // every log line since logClear(), '\n'-separated
static void logKeep(const char* m) {
  size_t n = strlen(logText), k = strlen(m);
  if (n + k + 2 < sizeof logText) { memcpy(logText + n, m, k); logText[n + k] = '\n'; logText[n + k + 1] = 0; }
}
static void logClear() { logText[0] = 0; logLen = 0; logBuf[0] = 0; }
static int logCount(const char* s) {   // how many log lines contain s
  int n = 0;
  for (const char* p = strstr(logText, s); p; p = strstr(p + 1, s)) n++;
  return n;
}
class TestBoard : public Board {
public:
  const char* name() const override { return "test"; }
  void     begin() override {}
  uint32_t millis() override { return now_ms; }
  bool     readPad(Pad&) override { return true; }
  void     motor(Motor m, float p) override { ::motor[m] = cfg::MOTOR_INVERT[m] ? -p : p; }   // undo inversion: logical wheel power
  void     servoAngle(ServoCh s, float d) override { servoA[s] = d; }
  void     servoSpeed(ServoCh s, float v) override { servoS[s] = v; }
  void     log(const char* m) override {
    printf("    [log] %s\n", m);
    logKeep(m);
    size_t n = strlen(m);
    if (logLen + n + 2 < sizeof logBuf) { memcpy(logBuf + logLen, m, n); logLen += n; logBuf[logLen++] = '\n'; logBuf[logLen] = 0; }
  }
  Ball     ballColour() override { return ball; }
  bool     colourRaw(ColourRaw& o) override { if (!rawOk) return false; o = raw; return true; }
  bool     colourOk() override { return colourHealthy; }
  bool     hookSwitch() override { return hook; }
  bool     hopperBeam() override { return beam; }
  float    batteryVolts() override { return battV; }
  bool     menuButton() override { return menuBtn; }
  bool     liftLimit() override { return liftTop; }
  bool     traverseEnd() override { return barEndSw; }
  void     rumble(uint8_t s) override { rumbleV = s; }
  float    headingDeg() override { return heading; }
  int16_t  distanceMm() override { return dist; }
  uint8_t  lineSensors() override { return lineBits; }
  int16_t  distance2Mm() override { return dist2; }
  float    currentA() override { return amps; }
  bool     barMark() override { return markV; }
  void     display(uint8_t r, const char* t) override { if (r < 4) { strncpy(screen[r], t, 21); screen[r][21] = 0; screenWrites++; } }
  bool     nvRead(uint16_t a, uint8_t* b, uint8_t n) override { memcpy(b, nv + a, n); return true; }
  void     nvWrite(uint16_t a, const uint8_t* b, uint8_t n) override { nvCalls[a]++; for (int i = 0; i < n; i++) if (nv[a + i] != b[i]) { nv[a + i] = b[i]; nvWrites++; } }
};
static TestBoard testBoard;
Board& board() { return testBoard; }

static int fails;
#define CHECK(c) do { if (!(c)) { printf("  FAIL line %d: %s\n", __LINE__, #c); fails++; } } while (0)

static Pad pad(float lx = 0, float ly = 0, float rx = 0, uint16_t held = 0, float ry = 0) { return Pad{lx, ly, rx, held, ry}; }
static void run(const Pad& p, int ms, bool ok) {
  for (int t = 0; t < ms; t += cfg::LOOP_MS) { now_ms += cfg::LOOP_MS; robot_step(p, ok, now_ms); mech(); }
}
static void tap(uint16_t b) { run(pad(0, 0, 0, b), 40); run(pad(), 40); }
// R3 with no distance target: does nothing, or (line sensors fitted) creeps forward to find a line
#define NO_TARGET_OK() (HAS_LINE_SENSORS ?   (robot_status().approachPhase == approach::APPROACH && motor[M_FL] > 0.05f) :   (robot_status().approachPhase == approach::IDLE && fabsf(motor[M_FL]) < 0.02f))

int main() {
  puts("feature registry: every feature has reset/update/stop, drive runs last");
  CHECK(FEATURE_COUNT >= 4);
  for (uint8_t i = 0; i < FEATURE_COUNT; i++)
    CHECK(FEATURES[i].name && FEATURES[i].reset && FEATURES[i].update && FEATURES[i].stop);
  CHECK(strcmp(FEATURES[FEATURE_COUNT - 1].name, "drive") == 0);

  robot_begin();
  run(pad(), 400);                                   // past soft start

  puts("quick config: START + CIRCLE picks profile 1, timer not started");
  run(pad(0, 0, 0, B_START), 40); run(pad(0, 0, 0, B_START | B_CIR), 40); run(pad(), 40);
  CHECK(robot_status().profile == 1 && !robot_status().matchRunning);
  run(pad(0, 0, 0, B_START), 40); run(pad(0, 0, 0, B_START | B_TRI), 40); run(pad(), 40);
  CHECK(robot_status().profile == 0);

  puts("drive: forward and strafe");
  run(pad(0, 1), 1000);
  for (int i = 0; i < 4; i++) CHECK(motor[i] > 0.9f);
#if HAS_MECANUM
  run(pad(1, 0), 1000);                              // strafe right
  CHECK(motor[M_FL] > 0.9f && motor[M_FR] < -0.9f && motor[M_RL] < -0.9f && motor[M_RR] > 0.9f);
#else
  puts("drive: plain wheels (HAS_MECANUM 0): left stick X turns, no sideways drive");
  run(pad(1, 0), 1000);                              // left stick right: turn clockwise on the spot
  CHECK(motor[M_FL] > 0.9f && motor[M_RL] > 0.9f && motor[M_FR] < -0.9f && motor[M_RR] < -0.9f);
  run(pad(0, 0, 1), 1000);                           // right stick X: the same turn
  CHECK(motor[M_FL] > 0.9f && motor[M_RL] > 0.9f && motor[M_FR] < -0.9f && motor[M_RR] < -0.9f);
  run(pad(1, 0, -1), 1000);                          // both sticks: the right stick wins
  CHECK(motor[M_FL] < -0.9f && motor[M_RL] < -0.9f && motor[M_FR] > 0.9f && motor[M_RR] > 0.9f);
  run(pad(0, 1, 0.5f), 1000);                        // forward and turning: each side as one
  CHECK(fabsf(motor[M_FL] - motor[M_RL]) < 0.01f && fabsf(motor[M_FR] - motor[M_RR]) < 0.01f && motor[M_FL] > motor[M_FR]);
  logClear(); tap(B_L3);                             // field-oriented drive needs sideways drive
  CHECK(logHas("field-oriented drive: plain wheels"));
#endif
  run(pad(0, 1, 0, B_L1), 1000);                     // precision
  CHECK(fabsf(motor[M_FL] - cfg::PRECISION) < 0.05f);
  run(pad(0.05f, 0.05f), 1500);                      // inside deadzone
  CHECK(fabsf(motor[M_FL]) < 0.01f);

  puts("failsafe: controller lost");
  run(pad(0, 1), 1000);
  run(pad(0, 1), 200, false);
  for (int i = 0; i < 4; i++) CHECK(motor[i] == 0);
  CHECK(robot_status().failsafe);
  run(pad(), 100);
  CHECK(!robot_status().failsafe);

  {
    puts("chute: right stick Y aims it while the robot stands still (HAS_CHUTE_TILT)");
    CHECK(robot_status().chuteAim == cfg::GATE_OPEN);
    run(pad(0, 0, 0, 0, 1), 250);                       // still, stick up 0.25 s
    const float up = cfg::GATE_OPEN - cfg::CHUTE_AIM_DPS * 0.25f;   // stick up: gate angle down, chute flatter
    CHECK(HAS_CHUTE_TILT ? fabsf(robot_status().chuteAim - up) < 2 : robot_status().chuteAim == cfg::GATE_OPEN);
    float a = robot_status().chuteAim;
    run(pad(0, 1, 0, 0, 1), 300);                       // driving: the right stick does not aim
    CHECK(robot_status().chuteAim == a);
    run(pad(0, 0, 0, B_L2), 100);                       // a release (purge: runs with an empty hopper too) opens the gate at the aim
    CHECK(servoA[S_GATE] == (HAS_CHUTE_TILT ? a : cfg::GATE_OPEN));
    run(pad(), 100);
    CHECK(servoA[S_GATE] == cfg::GATE_CLOSED);
    run(pad(0, 0, 0, 0, -1), 4000);                     // clamped at the ends
    CHECK(robot_status().chuteAim == (HAS_CHUTE_TILT ? cfg::CHUTE_AIM_MAX : cfg::GATE_OPEN));
    run(pad(0, 0, 0, 0, 1), 4000);
    CHECK(robot_status().chuteAim == (HAS_CHUTE_TILT ? cfg::CHUTE_AIM_MIN : cfg::GATE_OPEN));
    chute::reset(cfg::PROFILES[0]); run(pad(), 40);     // back to the chute as designed for the tests below
    CHECK(robot_status().chuteAim == cfg::GATE_OPEN);
  }

#if HAS_COLOUR_SENSOR && !HAS_HOPPER_BEAM
  puts("intake: colour sorting at the intake");
  tap(B_R1);                                         // intake on, target orange
  CHECK(servoS[S_INTAKE] == cfg::INTAKE_IN);
  ball = BALL_ORANGE; run(pad(), 60); ball = BALL_NONE; run(pad(), 60);
  CHECK(robot_status().hopper == 1 && robot_status().nOrange == 1);
  ball = BALL_GREEN; run(pad(), 60);
  CHECK(servoS[S_INTAKE] == cfg::INTAKE_SORT_REJECT);   // spit wrong colour (its own reverse power)
  ball = BALL_NONE;
  {
    puts("intake: the reject lasts the ride back down the ball lift");
    const uint16_t R = intake::sortRejectMs();
    const float down = cfg::BALL_LIFT_MM * 1000.0f / (cfg::BALL_LIFT_MM_S * -cfg::INTAKE_SORT_REJECT);
    CHECK(R == (uint16_t)(cfg::REJECT_MS + (cfg::BALL_LIFT_MM ? down : 0.0f) + 0.5f));
    CHECK(cfg::BALL_LIFT_MM == 0 || R > cfg::REJECT_MS);
    run(pad(), R - 120);
    CHECK(servoS[S_INTAKE] == cfg::INTAKE_SORT_REJECT);  // the green is still riding down
    run(pad(), 200);
  }
  CHECK(robot_status().hopper == 1 && servoS[S_INTAKE] == cfg::INTAKE_IN);

  puts("intake: collect-all mode, then release by colour");
  tap(B_LEFT);                                       // sort at intake OFF
  CHECK(!robot_status().sortAtIntake);
  ball = BALL_GREEN;  run(pad(), 60); ball = BALL_NONE; run(pad(), 60);
  ball = BALL_ORANGE; run(pad(), 60); ball = BALL_NONE; run(pad(), 60);
  ball = BALL_GREEN;  run(pad(), 60); ball = BALL_NONE; run(pad(), 60);
  CHECK(robot_status().nOrange == 2 && robot_status().nGreen == 2);
  tap(B_R1);                                         // intake off
  // physical hopper order matches what went in
  qn = 0; queue[qn++] = BALL_ORANGE; queue[qn++] = BALL_GREEN; queue[qn++] = BALL_ORANGE; queue[qn++] = BALL_GREEN;
  mechOn = true; outOr = outGr = 0;
  run(pad(0, 0, 0, B_R2), 3000);                     // release target (orange) only
  CHECK(outOr == 2 && outGr == 0 && qn == 2);
  CHECK(robot_status().nOrange == 0 && robot_status().nGreen == 2);
  CHECK(servoA[S_GATE] == cfg::GATE_CLOSED);         // stops by itself when done
  run(pad(), 100);
  tap(B_SELECT);                                     // target green
  queue[qn++] = BALL_ORANGE; robot_status();         // a stray orange the robot missed
  run(pad(0, 0, 0, B_L2), 3000);                     // purge wrong colour (orange) only
  CHECK(outGr == 0 && outOr == 3);
  run(pad(), 100);
  run(pad(0, 0, 0, B_R2), 3000);                     // now release the greens
  CHECK(outGr == 2 && qn == 0 && robot_status().hopper == 0);
  run(pad(), 100);

  puts("intake: release with an empty hopper times out");
  run(pad(0, 0, 0, B_R2), 1500);
  CHECK(servoA[S_GATE] == cfg::GATE_CLOSED);
  run(pad(), 100);

  puts("intake: jam in the throat is cleared");
  mechOn = false; tap(B_LEFT); tap(B_R1);            // sort on again, intake on
  ball = BALL_ORANGE; run(pad(), 1700);              // ball never leaves the sensor
  CHECK(servoS[S_INTAKE] == cfg::INTAKE_REJECT);
  ball = BALL_NONE; run(pad(), 600); tap(B_R1);

  puts("counting: a spat ball is not counted");
  tap(B_LEFT); tap(B_R1);                            // collect all, intake on
  { uint8_t before = robot_status().hopper;
    ball = BALL_GREEN; run(pad(), 40); run(pad(0, 0, 0, B_SQU), 100); ball = BALL_NONE; run(pad(), 60);
    CHECK(robot_status().hopper == before); }
  puts("counting: two touching balls of different colours count as two");
  { uint8_t o = robot_status().nOrange, g = robot_status().nGreen;
    ball = BALL_GREEN; run(pad(), 60); ball = BALL_ORANGE; run(pad(), 60); ball = BALL_NONE; run(pad(), 60);
    CHECK(robot_status().nOrange == o + 1 && robot_status().nGreen == g + 1); }
  tap(B_R1); tap(B_LEFT);
  run(pad(0, 0, 0, B_SELECT | B_START), cfg::RESET_HOLD_MS + 100); run(pad(), 400);   // clean slate
#elif HAS_COLOUR_SENSOR
  puts("beam: balls going in are counted by the beam");
  tap(B_LEFT); tap(B_R1);                            // collect all, intake on
  ballIn(BALL_ORANGE); ballIn(BALL_GREEN);
  CHECK(robot_status().hopper == 2 && robot_status().nOrange == 1 && robot_status().nGreen == 1);
  puts("beam: two touching oranges (sensor sees one) count as two");
  ball = BALL_ORANGE; run(pad(), 60);
  beam = true; beamMs = 60; run(pad(), 80);          // first one crosses while the second sits at the sensor
  ball = BALL_NONE; beam = true; beamMs = 60; run(pad(), 500);
  CHECK(robot_status().hopper == 4 && robot_status().nOrange == 3 && robot_status().nGreen == 1);
  puts("beam: selective release keeps the beam count right");
  tap(B_R1);
  qn = 0; queue[qn++] = BALL_ORANGE; queue[qn++] = BALL_GREEN; queue[qn++] = BALL_ORANGE; queue[qn++] = BALL_ORANGE;
  mechOn = true; outOr = outGr = 0;
  run(pad(0, 0, 0, B_R2), 4000);                     // release orange only
  CHECK(outOr == 3 && outGr == 0 && qn == 1);
  run(pad(), 500);
  CHECK(robot_status().hopper == 1 && robot_status().nGreen == 1 && robot_status().nOrange == 0);
  mechOn = false; tap(B_LEFT);
  puts("beam: a dead beam falls back to the colour sensor");
  run(pad(0, 0, 0, B_SELECT | B_START), cfg::RESET_HOLD_MS + 100); run(pad(), 400);
  tap(B_LEFT); tap(B_R1);
  for (int i = 0; i < 3; i++) { ball = BALL_ORANGE; run(pad(), 60); ball = BALL_NONE; run(pad(), 60); }
  run(pad(), 100);
  CHECK(robot_status().hopper == 3 && robot_status().nOrange == 3);
  tap(B_R1); tap(B_LEFT);
  run(pad(0, 0, 0, B_SELECT | B_START), cfg::RESET_HOLD_MS + 100); run(pad(), 400);
#endif

  puts("arm: presets, rate limit, trim");
  tap(B_CRO);
  run(pad(), 300);
  CHECK(robot_status().armDeg > cfg::ARM_PLANT + 5);  // still moving (60 deg/s)
  run(pad(), 1500);
  CHECK(fabsf(robot_status().armDeg - cfg::ARM_PLANT) < 0.5f);
  tap(B_UP);
  run(pad(), 200);
  CHECK(fabsf(robot_status().armDeg - (cfg::ARM_PLANT + cfg::ARM_TRIM_DEG)) < 0.5f);
  run(pad(0, 1), 1000);                               // arm low -> speed cap
  CHECK(motor[M_FL] <= cfg::ARM_DOWN_CAP + 0.01f);
  tap(B_TRI); run(pad(), 2000);

  puts("climb: interlock and lockout");
  run(pad(0, 0, 0, B_L2 | B_R2), 40); run(pad(), 40);
  CHECK(robot_status().climbMode);
  hook = false;
  run(pad(0, 0, 0, B_UP), 500);
  CHECK(servoS[S_WINCH] == 0 || !HAS_HOOK_SWITCH);   // not on the bar (interlock needs the switch)
  hook = true;
  run(pad(0, 0, 0, B_UP), 600);
  CHECK(servoS[S_WINCH] == cfg::WINCH_UP && robot_status().lifted);
  run(pad(0, 1, 0, B_RIGHT), 200);
  CHECK(motor[M_FL] == 0 && servoS[S_TRAVERSE] == cfg::TRAVERSE_SPEED);
  tap(B_SELECT);
  CHECK(!robot_status().climbMode);

  puts("match: stop at 3:00, reset with SELECT+START");
  run(pad(0, 0), (cfg::MATCH_S + 1) * 1000);
  CHECK(robot_status().matchOver);
  run(pad(0, 1), 200);
  CHECK(motor[M_FL] == 0);
  run(pad(0, 0, 0, B_SELECT | B_START), cfg::RESET_HOLD_MS + 100);
  CHECK(!robot_status().matchOver && !robot_status().lifted);

  puts("restart mid-match: the timer resumes");
  nvWrites = 0;
  run(pad(0, 1), 500);                               // match starts
  CHECK(robot_status().matchRunning);
  run(pad(0, 1), 50000);                             // 50.5 s in
  now_ms += cfg::RESUME_GAP_MS;                      // board restarts (brown-out)
  robot_begin();
  run(pad(), 400);
  CHECK(robot_status().matchRunning && robot_status().resumed);
  CHECK(fabsf(robot_status().secondsLeft - (cfg::MATCH_S - 52.4f)) < 1.2f);
  run(pad(0, 1), (cfg::MATCH_S - 53) * 1000);        // about 1 s before the real end
  CHECK(robot_status().matchRunning);
  run(pad(0, 1), 1500);                              // past the real 3:00
  CHECK(robot_status().matchOver && motor[M_FL] == 0);
  CHECK(nv[cfg::NV_MATCH_ADDR] == 0);                // record erased at the end
  CHECK(nvWrites <= 2 * cfg::MATCH_S + 16);          // 2 changed bytes per second, + settings and hopper records written and erased once

  puts("restart after the match: nothing to resume");
  robot_begin(); run(pad(), 400);
  CHECK(!robot_status().matchRunning && !robot_status().matchOver);

  puts("SELECT+START during a match resets it and erases the saved timer");
  run(pad(0, 1), 5000);
  CHECK(robot_status().matchRunning && nv[cfg::NV_MATCH_ADDR] == 0xA5);
  run(pad(0, 0, 0, B_SELECT | B_START), cfg::RESET_HOLD_MS + 100); run(pad(), 100);
  CHECK(!robot_status().matchRunning && nv[cfg::NV_MATCH_ADDR] == 0);
  robot_begin(); run(pad(), 400);
  CHECK(!robot_status().matchRunning);

  puts("restart when the match ended while the board was off: stays stopped");
  run(pad(0, 1), cfg::MATCH_S * 1000 - 500);         // 179.5 s in
  now_ms += cfg::RESUME_GAP_MS;
  robot_begin(); run(pad(0, 1), 400);
  CHECK(robot_status().matchOver && motor[M_FL] == 0);

  puts("sensor hooks and stick buttons");
  CHECK(isnan(hal_headingDeg()) && hal_distanceMm() == -1);     // not fitted
  heading = 370; CHECK(fabsf(hal_headingDeg() - 10) < 0.01f);
  heading = -190; CHECK(fabsf(hal_headingDeg() - 170) < 0.01f);
  dist = 9000; CHECK(hal_distanceMm() == cfg::DIST_MAX_MM);
  heading = NAN; dist = -1;
  {
    Cmd c = decodePad(pad(0, 0, 0, B_L3 | B_R3 | B_RIGHT), 0, false);
    CHECK(c.fieldToggle && c.approach && c.headingZero);
    c = decodePad(pad(0, 0, 0, B_L3 | B_R3), B_L3 | B_R3, false);
    CHECK(!c.fieldToggle && c.approach);                       // L3 is a press, R3 is held
    c = decodePad(pad(0, 0, 0, B_RIGHT), 0, true);
    CHECK(!c.headingZero && c.traverse == 1);                  // climb mode: RIGHT = traverse
  }

  // ---- heading feature tests (field-oriented drive + heading hold) go here ----
#if HAS_IMU && !HAS_MECANUM
  {
    puts("heading: plain wheels, L3 refused, heading hold still works");
    robot_reset(); run(pad(), 100);
    heading = 0; logClear(); tap(B_L3);
    CHECK(!robot_status().fieldOriented && logHas("field-oriented drive: plain wheels"));
    run(pad(0, 1), 1000);                                       // straight on: heading captured at 0
    heading = -10; run(pad(0, 1), 300);                         // knocked 10 deg anticlockwise
    CHECK(robot_status().headingHold && motor[M_FL] + motor[M_RL] - motor[M_FR] - motor[M_RR] > 0.1f);   // turns clockwise back
    heading = NAN;
    run(pad(0, 0, 0, B_SELECT | B_START), cfg::RESET_HOLD_MS + 100); run(pad(), 400);
  }
#endif
#if HAS_IMU && HAS_MECANUM
  {
    run(pad(0, 0, 0, B_SELECT | B_START), cfg::RESET_HOLD_MS + 100); run(pad(), 400);   // fresh match
    const cfg::Profile& pf = cfg::PROFILES[0];
    Tick tk = { now_ms, cfg::LOOP_MS, cfg::LOOP_MS / 1000.0f, &pf };
    Cmd c = {};
    puts("heading: registered first, with an assist");
    const Feature* hf = &FEATURES[0];             // (the test's `heading` variable hides the namespace)
    CHECK(strcmp(hf->name, "heading") == 0 && hf->assist);
    // one assist tick with the given stick; leaves the rewritten command in c
    auto step = [&](float vx, float vy, float w, bool toggle, bool zero) {
      c = Cmd(); c.vx = vx; c.vy = vy; c.w = w; c.fieldToggle = toggle; c.headingZero = zero;
      c.anyInput = vx != 0 || vy != 0 || w != 0 || toggle || zero;
      tk.now += cfg::LOOP_MS; hf->assist(c, tk);
    };
    auto drv = [&](float vx, float vy, float w) { step(vx, vy, w, false, false); };
    auto near = [](float a, float b) { return fabsf(a - b) < 0.02f; };

    puts("heading: zero at the first input, L3 toggles field-oriented drive");
    heading = 30; hf->reset(pf);
    drv(1, 0, 0); CHECK(c.vx == 1 && c.vy == 0);                // field-oriented is off at the start
    step(0, 0, 0, true, false);                                 // first input: zero = 30, field ON
    heading = 40; drv(1, 0, 0.5f); CHECK(near(c.vx, cosf(0.17453f)) && near(c.vy, -sinf(0.17453f)));   // 10 deg
    puts("heading: field-oriented stick at 90 deg (robot faces right)");
    heading = 120;
    drv(1, 0, 0.5f);                                            // stick forward -> robot strafes left
    CHECK(near(c.vx, 0) && near(c.vy, -1) && c.w == 0.5f);
    drv(0, 1, 0.5f);                                            // stick right -> robot drives forward
    CHECK(near(c.vx, 1) && near(c.vy, 0));
    heading = -150;                                             // 180 deg: everything reversed
    drv(1, 0, 0.5f);
    CHECK(near(c.vx, -1) && near(c.vy, 0));
    puts("heading: D-pad RIGHT re-zeroes, L3 turns it off");
    heading = 120; step(0, 0, 0, false, true);
    drv(1, 0, 0.5f);
    CHECK(near(c.vx, 1) && near(c.vy, 0));
    heading = -150; step(0, 0, 0, true, false);                 // off: robot-oriented again
    drv(1, 0, 0.5f);
    CHECK(c.vx == 1 && c.vy == 0);

    puts("heading: hold corrects towards the captured heading");
    heading = 100; drv(0, 0, 0.5f);                             // turning
    drv(1, 0, 0);
    CHECK(c.w == 0);                     // settling after the turn
    for (int i = 0; i < 20; i++) drv(1, 0, 0);                  // 400 ms: heading captured at 100
    CHECK(c.w == 0);
    heading = 90; drv(1, 0, 0); drv(1, 0, 0);                   // pushed 10 deg anticlockwise
    CHECK(c.w > 0.1f && c.w <= cfg::HOLD_MAX_W);                // turns clockwise back
    heading = 110; drv(1, 0, 0); drv(1, 0, 0);
    CHECK(c.w < -0.1f && c.w >= -cfg::HOLD_MAX_W);
    heading = 160; drv(0, 1, 0); drv(0, 1, 0);                  // big error: clamped
    CHECK(c.w == -cfg::HOLD_MAX_W);
    heading = 100.5f; drv(1, 0, 0); drv(1, 0, 0);               // inside the deadband
    CHECK(c.w == 0);
    puts("heading: driver rotation releases the hold");
    heading = 140; drv(1, 0, 0.3f);
    CHECK(c.w == 0.3f);
    drv(1, 0, 0);
    CHECK(c.w == 0);                                            // no snap back to 100
    puts("heading: no creep with the stick centred");
    for (int i = 0; i < 20; i++) drv(1, 0, 0);
    heading = 120; drv(0, 0, 0); drv(0, 0, 0);
    CHECK(c.vx == 0 && c.vy == 0 && c.w == 0);

    puts("heading: through the robot loop (L3, wheels, no creep)");
    robot_reset(); run(pad(), 100);                             // new match (SELECT+START before the match is quick config)
    heading = 0; tap(B_L3);                                     // match starts: zero = 0, field ON
    CHECK(robot_status().fieldOriented);
    heading = 90; run(pad(0, 1), 1000);                         // stick forward, robot faces right
    CHECK(motor[M_FL] < -0.5f && motor[M_FR] > 0.5f && motor[M_RL] > 0.5f && motor[M_RR] < -0.5f);
    heading = 60; run(pad(), 1500);                             // heading error, but no input
    for (int i = 0; i < 4; i++) CHECK(fabsf(motor[i]) < 0.001f);
    tap(B_RIGHT);                                               // D-pad RIGHT: forward = 60
    run(pad(0, 1), 1000);
    CHECK(motor[M_FL] > 0.9f && motor[M_FR] > 0.9f && robot_status().headingHold);
    heading = 45; run(pad(0, 1), 300);                          // knocked 15 deg anticlockwise
    CHECK(motor[M_FL] + motor[M_RL] - motor[M_FR] - motor[M_RR] > 0.3f);   // wheels turn it clockwise
    puts("heading: no hold in climb mode");
    run(pad(0, 0, 0, B_L2 | B_R2), 40); run(pad(), 40);
    CHECK(robot_status().climbMode);
    run(pad(0, 1), 500); heading = 40; run(pad(0, 1), 200);
    CHECK(!robot_status().headingHold);
    tap(B_SELECT);
    CHECK(!robot_status().climbMode);

    puts("heading: IMU lost mid-match -> robot-oriented, stays off until re-zero");
    CHECK(robot_status().fieldOriented);
    heading = NAN; run(pad(0, 1), 1000);
    CHECK(!robot_status().fieldOriented && !robot_status().headingHold);
    for (int i = 0; i < 4; i++) CHECK(motor[i] > 0.9f);         // plain forward
    heading = 90; run(pad(0, 1), 500);                          // back, but not trusted
    CHECK(!robot_status().fieldOriented);
    for (int i = 0; i < 4; i++) CHECK(motor[i] > 0.9f);
    tap(B_RIGHT);                                               // re-zero: trusted again
    CHECK(robot_status().fieldOriented);
    heading = NAN;
    run(pad(0, 0, 0, B_SELECT | B_START), cfg::RESET_HOLD_MS + 100); run(pad(), 400);
  }
#endif

  run(pad(), 100);   // (separator: keeps the two feature test blocks apart for merging)

  // ---- approach feature tests (mountain release macro) go here ----
  run(pad(0, 0, 0, B_SELECT | B_START), cfg::RESET_HOLD_MS + 100); run(pad(), 400);   // new match
#if HAS_DISTANCE
  {
    // fake world: a wall `wall` mm in front of the sensor; the robot moves 680 mm/s at full power
    float wall = -1; bool frozen = false;
    auto runD = [&](const Pad& p, int ms) {
      for (int t = 0; t < ms; t += cfg::LOOP_MS) {
        dist = wall < 0 ? -1 : (wall > cfg::DIST_MAX_MM ? cfg::DIST_MAX_MM : (int16_t)wall);
        now_ms += cfg::LOOP_MS; robot_step(p, true, now_ms); mech();
        if (!frozen && wall >= 0) {
          wall -= (motor[0] + motor[1] + motor[2] + motor[3]) / 4 * 680 * cfg::LOOP_MS / 1000.0f;
          if (wall < 5) wall = 5;                    // touching the mountain
        }
      }
    };
    const Pad r3 = pad(0, 0, 0, B_R3);
#if HAS_COLOUR_SENSOR
    // three counted balls in the hopper: orange, green, orange (collect-all, target orange)
    tap(B_LEFT); tap(B_R1);
    for (int i = 0; i < 3; i++) { ball = i == 1 ? BALL_GREEN : BALL_ORANGE; run(pad(), 60); ball = BALL_NONE; run(pad(), 60); }
    tap(B_R1); tap(B_LEFT);
    CHECK(robot_status().nOrange == 2 && robot_status().nGreen == 1);
    qn = 0; queue[qn++] = BALL_ORANGE; queue[qn++] = BALL_GREEN; queue[qn++] = BALL_ORANGE;
    mechOn = true; outOr = outGr = 0;

    puts("approach: drives forward when far, speed capped");
    wall = 500;
    runD(r3, 400);
    CHECK(robot_status().approachPhase == approach::APPROACH);
    CHECK(motor[M_FL] > 0.2f && motor[M_FR] > 0.2f && motor[M_RL] > 0.2f && motor[M_RR] > 0.2f);
    float maxP = 0, nearP = 1;
    for (int i = 0; i < 150 && robot_status().approachPhase == approach::APPROACH; i++) {
      runD(r3, 20);
      if (motor[M_FL] > maxP) maxP = motor[M_FL];
      if (wall < 110 && robot_status().approachPhase == approach::APPROACH) nearP = motor[M_FL];
    }
    CHECK(maxP <= cfg::APPROACH_MAX + 0.01f);
    puts("approach: slows down near the target and holds there");
    CHECK(nearP < 0.3f && nearP > 0.05f);
    CHECK(robot_status().approachPhase == approach::HOLD);
    runD(r3, 200);
    CHECK(fabsf(wall - cfg::APPROACH_TARGET_MM) <= cfg::APPROACH_TOL_MM + 10);
    puts("approach: releases the target colour only, then stops");
    runD(r3, 5000);
    CHECK(outOr == 2 && outGr == 0 && qn == 1);
    CHECK(robot_status().approachPhase == approach::DONE);
    CHECK(servoA[S_GATE] == cfg::GATE_CLOSED && fabsf(motor[M_FL]) < 0.05f);
    CHECK(fabsf(wall - cfg::APPROACH_TARGET_MM) <= cfg::APPROACH_TOL_MM + 10);
    runD(r3, 500);                                   // still held: does not start again
    CHECK(robot_status().approachPhase == approach::DONE && outGr == 0);
    runD(pad(), 100);
    CHECK(robot_status().approachPhase == approach::IDLE);
    mechOn = false;
#endif

    puts("approach: too close backs off");
    wall = 10; runD(r3, 200);
    CHECK(motor[M_FL] < 0);
    runD(pad(), 1000);

    puts("approach: letting go of R3 aborts at once");
    wall = 400; runD(r3, 300);
    CHECK(robot_status().approachPhase == approach::APPROACH && motor[M_FL] > 0.1f);
    runD(pad(), 40);
    CHECK(robot_status().approachPhase == approach::IDLE);
    runD(pad(), 1000);
    CHECK(fabsf(motor[M_FL]) < 0.02f);

    puts("approach: a hard stick move gives control back to the driver");
    wall = 400; runD(r3, 300);
    runD(pad(1, 0, 0, B_R3), 1000);                  // strafe right while still holding R3
    CHECK(robot_status().approachPhase == approach::IDLE);
    CHECK(motor[M_FL] > 0.4f && motor[M_FR] < -0.4f);
    runD(r3, 1000);                                  // stick back to centre, R3 still held
    CHECK(robot_status().approachPhase == approach::IDLE && fabsf(motor[M_FL]) < 0.02f);
    runD(pad(), 100);

    puts("approach: no sensor reading, or nothing in range: does nothing");
    wall = -1; runD(r3, 500);
    CHECK(NO_TARGET_OK());
    runD(pad(), 100);
    wall = 1500; runD(r3, 500);
    CHECK(NO_TARGET_OK());
    runD(pad(), 100);
    wall = 5000; runD(r3, 500);                      // nothing at all: DIST_MAX_MM
    CHECK(NO_TARGET_OK());
    runD(pad(), 100);

    puts("approach: reading lost on the way aborts");
    wall = 400; runD(r3, 300);
    wall = -1; runD(r3, cfg::APPROACH_LOST_MS + 100);
    CHECK(robot_status().approachPhase == approach::IDLE);
    runD(r3, 1000);
    CHECK(fabsf(motor[M_FL]) < 0.02f);
    runD(pad(), 100);

    puts("approach: times out if the target is never reached");
    wall = 400; frozen = true;                       // robot pushed against something
    runD(r3, cfg::APPROACH_TIMEOUT_MS - 200);
    CHECK(robot_status().approachPhase == approach::APPROACH);
    runD(r3, 500);
    CHECK(robot_status().approachPhase == approach::IDLE);
    runD(r3, 1000);
    CHECK(fabsf(motor[M_FL]) < 0.02f);
    frozen = false; runD(pad(), 100);

    puts("approach: blocked in climb mode and with the arm lowered");
    run(pad(0, 0, 0, B_L2 | B_R2), 40); run(pad(), 40);
    CHECK(robot_status().climbMode);
    wall = 400; runD(r3, 500);
    CHECK(robot_status().approachPhase == approach::IDLE && fabsf(motor[M_FL]) < 0.02f);
    runD(pad(), 100); tap(B_SELECT);
    CHECK(!robot_status().climbMode);
    tap(B_CRO); run(pad(), 1500);                    // arm at PLANT
    wall = 400; runD(r3, 500);
    CHECK(robot_status().approachPhase == approach::IDLE && fabsf(motor[M_FL]) < 0.02f);
    runD(pad(), 100); tap(B_TRI); run(pad(), 2000);
    dist = -1;
  }
#else
  puts("approach: without HAS_DISTANCE, R3 does nothing");
  dist = 300;
  run(pad(0, 0, 0, B_R3), 500);
  CHECK(NO_TARGET_OK());
  run(pad(), 100);
  dist = -1;
#endif

  // ---- ball count tests (touching balls of the same colour) ----
#if HAS_COLOUR_SENSOR && !HAS_HOPPER_BEAM
  {
    run(pad(0, 0, 0, B_SELECT | B_START), cfg::RESET_HOLD_MS + 100); run(pad(), 400);   // new match
    mechOn = false; tap(B_LEFT); tap(B_R1);          // collect all, intake on
    CHECK(robot_status().hopper == 0 && servoS[S_INTAKE] == cfg::INTAKE_IN);
    puts("count: one ball passing slowly is still one ball");
    ball = BALL_GREEN; run(pad(), cfg::BALL_PASS_MS + 20); ball = BALL_NONE; run(pad(), 60);
    CHECK(robot_status().nGreen == 1 && robot_status().hopper == 1);
    puts("count: two touching greens (no gap at the sensor) count as two");
    ball = BALL_GREEN; run(pad(), 2 * cfg::BALL_PASS_MS); ball = BALL_NONE; run(pad(), 60);
    CHECK(robot_status().nGreen == 3 && robot_status().hopper == 3);
    puts("count: three touching oranges count as three");
    ball = BALL_ORANGE; run(pad(), 3 * cfg::BALL_PASS_MS); ball = BALL_NONE; run(pad(), 60);
    CHECK(robot_status().nOrange == 3 && robot_status().hopper == 6);
    puts("count: a stuck ball is one ball: the jam undoes the splits");
    ball = BALL_GREEN; run(pad(), cfg::JAM_MS + 100);
    CHECK(servoS[S_INTAKE] == cfg::INTAKE_REJECT && robot_status().hopper == 6);
    ball = BALL_NONE; run(pad(), 600);
    CHECK(robot_status().hopper == 6 && robot_status().nGreen == 3 && servoS[S_INTAKE] == cfg::INTAKE_IN);
    puts("count: no split while the roller is not pulling in");
    tap(B_R1); ball = BALL_ORANGE; run(pad(), 3 * cfg::BALL_PASS_MS); ball = BALL_NONE; run(pad(), 60);
    CHECK(robot_status().hopper == 6);
    puts("count: splits never fill the hopper (the last ball must be seen to go in)");
    tap(B_R1);
    for (int i = 0; i < 5; i++) { ball = BALL_ORANGE; run(pad(), 60); ball = BALL_NONE; run(pad(), 60); }
    CHECK(robot_status().hopper == cfg::HOPPER_CAP - 1);
    ball = BALL_GREEN; run(pad(), 3 * cfg::BALL_PASS_MS);
    CHECK(robot_status().hopper == cfg::HOPPER_CAP - 1);
    ball = BALL_NONE; run(pad(), 60);
    CHECK(robot_status().hopper == cfg::HOPPER_CAP && servoS[S_INTAKE] == 0);
    puts("release: a wrong ball already waiting at the sensor is pulled back, not pushed out");
    ball = BALL_GREEN; run(pad(), 200);              // target is orange; a green rolled down to the sensor
    run(pad(0, 0, 0, B_R2), 20);
    CHECK(servoS[S_INTAKE] == cfg::INTAKE_KEEP && servoA[S_GATE] == cfg::GATE_OPEN);
    ball = BALL_NONE; run(pad(), 100);
    run(pad(0, 0, 0, B_SELECT | B_START), cfg::RESET_HOLD_MS + 100); run(pad(), 400);
  }
#endif

  // ---- approach slot steps tests (one ball each to Slot 1 and Slot 2) ----
  {
    Cmd c = decodePad(pad(0, 0, 0, B_R3 | B_DOWN), B_R3, false);
    CHECK(c.slotSteps && c.approach && c.armTrim == 0);           // R3 + D-pad DOWN: slot steps, no arm trim
    c = decodePad(pad(0, 0, 0, B_DOWN), 0, false);
    CHECK(!c.slotSteps && c.armTrim == -1);
  }
#if HAS_DISTANCE && HAS_COLOUR_SENSOR
  {
    puts("approach slot steps: Slot 1, Slot 2, then the rest to Slot 3");
    run(pad(0, 0, 0, B_SELECT | B_START), cfg::RESET_HOLD_MS + 100); run(pad(), 400);   // new match
    tap(B_SELECT);                                   // target green
    tap(B_LEFT); tap(B_R1);                          // collect all, intake on
    const Ball in[5] = {BALL_GREEN, BALL_ORANGE, BALL_GREEN, BALL_GREEN, BALL_GREEN};
    for (int i = 0; i < 5; i++) { ball = in[i]; run(pad(), 60); ball = BALL_NONE; run(pad(), 60); }
    tap(B_R1); tap(B_LEFT);
    CHECK(robot_status().nGreen == 4 && robot_status().nOrange == 1 && !robot_status().targetOrange);
    qn = 0; for (int i = 0; i < 5; i++) queue[qn++] = in[i];
    mechOn = true; outOr = outGr = 0;
    float wall = 400, at[8] = {0}; uint8_t slotAt[8] = {0}; int nAt = 0;
    auto runS = [&](const Pad& p, int ms) {
      for (int t = 0; t < ms; t += cfg::LOOP_MS) {
        dist = (int16_t)wall;
        now_ms += cfg::LOOP_MS; robot_step(p, true, now_ms);
        int before = outGr; mech();
        if (outGr > before && nAt < 8) { at[nAt] = wall; slotAt[nAt] = robot_status().approachSlot; nAt++; }
        wall -= (motor[0] + motor[1] + motor[2] + motor[3]) / 4 * 680 * cfg::LOOP_MS / 1000.0f;
        if (wall < 5) wall = 5;
      }
    };
    const Pad r3 = pad(0, 0, 0, B_R3);
    runS(r3, 100);
    CHECK(robot_status().approachPhase == approach::APPROACH && robot_status().approachSlot == 3);
    runS(pad(0, 0, 0, B_R3 | B_DOWN), 40);
    CHECK(robot_status().approachSlot == 1);
    runS(r3, 12000);
    CHECK(nAt == 4 && outOr == 0 && qn == 1);
    // simulator landing bands (default ramp, 3D-model mountain): Slot 1 173-234 mm (127-172 is the decorative tier), Slot 2 62-126 mm, Slot 3 <= 61 mm
    CHECK(at[0] >= 173 && at[0] <= 234 && slotAt[0] == 1);
    CHECK(at[1] >= 62 && at[1] <= 126 && slotAt[1] == 2);
    CHECK(at[2] <= 61 && at[3] <= 61 && slotAt[2] == 3 && slotAt[3] == 3);
    CHECK(robot_status().approachPhase == approach::DONE && servoA[S_GATE] == cfg::GATE_CLOSED);
    runS(pad(), 100);
    CHECK(robot_status().approachPhase == approach::IDLE && robot_status().approachSlot == 0);

    puts("approach slot steps: only one ball left -> done after Slot 1");
    qn = 0; queue[qn++] = BALL_GREEN;
    tap(B_LEFT); tap(B_R1); mechOn = false;
    ball = BALL_GREEN; run(pad(), 60); ball = BALL_NONE; run(pad(), 60);
    tap(B_R1); tap(B_LEFT); mechOn = true;
    CHECK(robot_status().nGreen == 1);
    wall = 400; nAt = 0; outGr = 0;
    runS(pad(0, 0, 0, B_R3 | B_DOWN), 40); runS(r3, 6000);
    CHECK(nAt == 1 && at[0] >= 173 && at[0] <= 234 && robot_status().approachPhase == approach::DONE);
    runS(pad(), 100);

    puts("approach slot steps: D-pad DOWN after the release started is ignored");
    qn = 0; queue[qn++] = BALL_GREEN; queue[qn++] = BALL_GREEN;
    tap(B_LEFT); tap(B_R1); mechOn = false;
    for (int i = 0; i < 2; i++) { ball = BALL_GREEN; run(pad(), 60); ball = BALL_NONE; run(pad(), 60); }
    tap(B_R1); tap(B_LEFT); mechOn = true;
    wall = 300; nAt = 0; outGr = 0;
    for (int i = 0; i < 400 && robot_status().approachPhase != approach::RELEASE; i++) runS(r3, 20);
    runS(pad(0, 0, 0, B_R3 | B_DOWN), 40); runS(r3, 5000);
    CHECK(nAt == 2 && at[0] <= 61 && at[1] <= 61 && robot_status().approachPhase == approach::DONE);
    runS(pad(), 100);
    mechOn = false; dist = -1;
    run(pad(0, 0, 0, B_SELECT | B_START), cfg::RESET_HOLD_MS + 100); run(pad(), 400);
  }
#endif

  // ---- line sensor tests (square up on a line) ----
  CHECK(hal_lineSensors() == 0);                     // nothing under the sensors
  lineBits = 7; CHECK(hal_lineSensors() == 3); lineBits = 0;   // only two bits
#if HAS_LINE_SENSORS && HAS_COLOUR_SENSOR
  {
    run(pad(0, 0, 0, B_SELECT | B_START), cfg::RESET_HOLD_MS + 100); run(pad(), 400);   // new match
    // fake world: the line (14 mm tape) is yL / yR mm ahead of the left / right sensor.
    // Mecanum kinematics as in the simulator: sensors 100 mm left/right of the centre,
    // (half wheelbase + half track) = 198 mm, full power = 680 mm/s.
    float yL = 0, yR = 0; bool rightDead = false, useDist = false;
    auto runL = [&](const Pad& p, int ms) {
      for (int t = 0; t < ms; t += cfg::LOOP_MS) {
        lineBits = (yL <= 0 && yL > -14 ? 1 : 0) | (!rightDead && yR <= 0 && yR > -14 ? 2 : 0);
        dist = useDist ? (int16_t)((yL + yR) / 2 + 70) : -1;   // line 70 mm in front of the mountain
        now_ms += cfg::LOOP_MS; robot_step(p, true, now_ms); mech();
        float vf = (motor[M_FL] + motor[M_FR] + motor[M_RL] + motor[M_RR]) / 4 * 680;
        float om = (motor[M_FL] - motor[M_FR] + motor[M_RL] - motor[M_RR]) / 4 * 680 / 198;   // rad/s clockwise
        yL -= (vf + om * 100) * cfg::LOOP_MS / 1000.0f;
        yR -= (vf - om * 100) * cfg::LOOP_MS / 1000.0f;
      }
    };
    auto load2 = [&]() {                               // two oranges in the hopper (target orange)
      mechOn = false; tap(B_R1);
#if HAS_HOPPER_BEAM
      ballIn(BALL_ORANGE); ballIn(BALL_ORANGE);
#else
      for (int i = 0; i < 2; i++) { ball = BALL_ORANGE; run(pad(), 60); ball = BALL_NONE; run(pad(), 60); }
#endif
      tap(B_R1);
      qn = 0; queue[qn++] = BALL_ORANGE; queue[qn++] = BALL_ORANGE; mechOn = true; outOr = outGr = 0;
    };
    const Pad r3 = pad(0, 0, 0, B_R3);

    puts("line: no distance target -> creep to the line, square up, release");
    load2();
    CHECK(robot_status().nOrange == 2);
    yL = 60; yR = 110;                                 // robot skewed: left corner nearer the line
    runL(r3, 200);
    CHECK(approach::onLine() && motor[M_FL] > 0.05f && motor[M_FR] > 0.05f);
    runL(pad(0, 0, 0, B_R3 | B_DOWN), 40);             // slot steps need the distance sensor: ignored
    CHECK(robot_status().approachSlot == 3);
    for (int i = 0; i < 300 && yL > 0; i++) runL(r3, 20);
    runL(r3, 200);                                     // pivot about the left sensor (wheels still ramping)
    CHECK(motor[M_FL] < 0.05f && motor[M_RL] < 0.05f && motor[M_FR] > motor[M_FL] + 0.2f);
    runL(r3, 5000);
    CHECK(outOr == 2 && robot_status().approachPhase == approach::DONE);
    CHECK(fabsf(yL - yR) < 12 && yL <= 0 && yR <= 0 && yL > -45 && yR > -45);
    runL(pad(), 100);
    CHECK(robot_status().approachPhase == approach::IDLE);

    puts("line: only one sensor ever sees the line -> abort, nothing released");
    load2(); rightDead = true;
    yL = 60; yR = 60;
    runL(r3, 3000 + cfg::LINE_SQUARE_MS);
    CHECK(robot_status().approachPhase == approach::IDLE && outOr == 0 && fabsf(motor[M_FL]) < 0.05f);
    runL(r3, 500);
    CHECK(fabsf(motor[M_FR]) < 0.05f);                 // latched until R3 is let go
    runL(pad(), 100); rightDead = false;
    mechOn = false; qn = 0;

#if HAS_DISTANCE
    puts("line: distance approach squares up on the line, then goes on to the release distance");
    run(pad(0, 0, 0, B_SELECT | B_START), cfg::RESET_HOLD_MS + 100); run(pad(), 400);
    load2(); useDist = true;
    yL = 180; yR = 240;
    runL(r3, 200);
    CHECK(!approach::onLine() && robot_status().approachPhase == approach::APPROACH);
    runL(r3, 6000);
    CHECK(outOr == 2 && robot_status().approachPhase == approach::DONE);
    CHECK(fabsf(yL - yR) < 12);                        // needs the LINE_CREEP cap near the line (askew ~15 mm without it)
    CHECK(fabsf((yL + yR) / 2 + 70 - cfg::APPROACH_TARGET_MM) <= cfg::APPROACH_TOL_MM + 10);
    runL(pad(), 100);
    useDist = false; mechOn = false; qn = 0;
#endif
    lineBits = 0; dist = -1;
    run(pad(0, 0, 0, B_SELECT | B_START), cfg::RESET_HOLD_MS + 100); run(pad(), 400);
  }
#endif
  // ---- climb tests (closed-loop auto-climb: hook switch, swing) ----
  {
    run(pad(0, 0, 0, B_SELECT | B_START), cfg::RESET_HOLD_MS + 100); run(pad(), 400);   // new match
    heading = NAN; hook = false;
    const Pad none = pad();
    auto ph = []() { return climb::phase(); };
    auto enterClimb = []() { run(pad(0, 0, 0, B_L2 | B_R2), 40); run(pad(), 40); };
    enterClimb();
    CHECK(robot_status().climbMode && robot_status().matchRunning);
#if HAS_HOOK_SWITCH
    puts("auto-climb: waits for the hook to seat, aborts if it never does");
    tap(B_START);
    CHECK(ph() == climb::SEAT && servoS[S_WINCH] == 0);
    run(none, cfg::AUTO_SEAT_TIMEOUT_MS);
    CHECK(ph() == climb::IDLE && servoS[S_WINCH] == 0 && !robot_status().lifted);
    CHECK(climb::rumble(now_ms) == 255);                       // abort: long strong buzz
    run(none, 700);
    CHECK(climb::rumble(now_ms) == 0);

    puts("auto-climb: the driver seats the hook, lift starts after AUTO_SEAT_MS");
    tap(B_START); run(none, 200);
    hook = true;
    run(none, cfg::AUTO_SEAT_MS - 40);
    CHECK(ph() == climb::SEAT && servoS[S_WINCH] == 0);
    hook = false; run(none, 20); hook = true;                  // bounce: count again
    run(none, cfg::AUTO_SEAT_MS - 40);
    CHECK(ph() == climb::SEAT);
    run(none, 60);
    CHECK(ph() == climb::LIFT && servoS[S_WINCH] == cfg::WINCH_UP);

    puts("auto-climb: hook slips off during the lift -> winch pauses, then abort");
    run(none, 100);
    hook = false; run(none, 40);
    CHECK(ph() == climb::LIFT && servoS[S_WINCH] == 0);       // paused at once
    hook = true; run(none, 40);
    CHECK(ph() == climb::LIFT && servoS[S_WINCH] == cfg::WINCH_UP);   // short bounce: continues
    hook = false; run(none, cfg::AUTO_HOOK_LOST_MS + 20);
    CHECK(ph() == climb::IDLE && servoS[S_WINCH] == 0 && !robot_status().lifted);

    puts("auto-climb: manual input cancels, failsafe stops");
    hook = true; tap(B_START); run(none, 300);
    CHECK(ph() == climb::LIFT);
    run(pad(0, 0, 0, B_UP), 40);
    CHECK(ph() == climb::IDLE && servoS[S_WINCH] == cfg::WINCH_UP);   // manual winch now
    run(none, 40);
    tap(B_START); run(none, 200);
    run(none, 200, false);
    CHECK(ph() == climb::IDLE && servoS[S_WINCH] == 0 && robot_status().failsafe);
    run(none, 100);
    run(pad(0, 0, 0, B_SELECT | B_START), cfg::RESET_HOLD_MS + 100); run(pad(), 400);   // new match: robot on the floor
    enterClimb();
    CHECK(!robot_status().lifted && robot_status().climbMode);
#endif
    puts("auto-climb: full run lift -> settle -> traverse -> done");
    hook = true;
    tap(B_START);
    run(none, cfg::AUTO_LIFT_MS + cfg::AUTO_SEAT_MS + 40);
    CHECK(robot_status().climbPhase == climb::SETTLE);            // status mirrors the phase
    CHECK(robot_status().lifted && ph() == climb::SETTLE && servoS[S_WINCH] == 0 && servoS[S_TRAVERSE] == 0);
    run(pad(0, 1), 100);
    CHECK(motor[M_FL] == 0);                                   // drive locked while hanging
#if HAS_IMU
    // swinging: yaw rate far above SETTLE_RATE_DPS -> keep waiting
    for (int i = 0; i < 40; i++) { heading = (i & 1) ? 5.0f : -5.0f; run(none, 20); }
    CHECK(ph() == climb::SETTLE && servoS[S_TRAVERSE] == 0);
    heading = 0; run(none, cfg::SETTLE_STILL_MS + 40);
    CHECK(ph() == climb::TRAVERSE && servoS[S_TRAVERSE] == cfg::TRAVERSE_SPEED);
    puts("auto-climb (IMU): twisting pauses the traverse");
    for (int i = 0; i < 10; i++) { heading = (i & 1) ? 3.0f : -3.0f; run(none, 20); }
    CHECK(ph() == climb::TRAVERSE && servoS[S_TRAVERSE] == 0);
    heading = 0; run(none, 40);
    CHECK(servoS[S_TRAVERSE] == cfg::TRAVERSE_SPEED);
    run(none, cfg::AUTO_TRAVERSE_MS - 300);
    CHECK(ph() == climb::TRAVERSE);
    run(none, 400);
#else
    run(none, cfg::AUTO_SETTLE_MS - 400);
    CHECK(ph() == climb::SETTLE && servoS[S_TRAVERSE] == 0);
    run(none, 300);
    CHECK(ph() == climb::TRAVERSE && servoS[S_TRAVERSE] == cfg::TRAVERSE_SPEED);
#if HAS_HOOK_SWITCH
    hook = false; run(none, 40);
    CHECK(ph() == climb::TRAVERSE && servoS[S_TRAVERSE] == 0);  // hook switch open: pause
    hook = true;
#endif
    run(none, cfg::AUTO_TRAVERSE_MS);
#endif
    CHECK(ph() == climb::DONE && servoS[S_TRAVERSE] == 0 && servoS[S_WINCH] == 0);
    CHECK(climb::rumble(now_ms) == 200);                       // done: short buzz
    CHECK(robot_status().lifted);
#if HAS_HOOK_SWITCH
    puts("auto-climb: START again while hanging skips the seat check; switch open while hanging aborts");
    tap(B_START);
    CHECK(ph() != climb::SEAT && ph() != climb::IDLE);
    hook = false; run(none, cfg::AUTO_HOOK_LOST_MS + 40);
    CHECK(ph() == climb::IDLE && servoS[S_TRAVERSE] == 0 && servoS[S_WINCH] == 0);
    run(pad(0, 0, 0, B_RIGHT), 100);
    CHECK(servoS[S_TRAVERSE] == cfg::TRAVERSE_SPEED);          // manual traverse still works
    run(none, 40); hook = true;
#endif
    puts("auto-climb: match end stops it");
    run(none, (int)((robot_status().secondsLeft - 1) * 1000)); tap(B_START);
    run(none, 2000);
    CHECK(robot_status().matchOver && !climb::running() && servoS[S_WINCH] == 0 && servoS[S_TRAVERSE] == 0);
    run(pad(0, 0, 0, B_SELECT | B_START), cfg::RESET_HOLD_MS + 100); run(pad(), 400);
    hook = false; heading = NAN;
  }

  // ---- status display tests (HAS_DISPLAY) ----
  {
    puts("status screen: row texts");
    Status s = {};
    s.secondsLeft = 151.2f; s.matchRunning = true; s.profile = 2; s.targetOrange = false; s.sortAtIntake = false;
    s.hopper = 5; s.nOrange = 3; s.nGreen = 2; s.climbMode = true; s.climbPhase = climb::SETTLE; s.lifted = true;
    s.imuOk = true; s.fieldOriented = true; s.headingHold = false; s.approachPhase = approach::HOLD;
    char l[22];
    statusLine(s, 0, l, sizeof l); CHECK(strcmp(l, "2:32 RUN  P2 GR all") == 0);
    statusLine(s, 1, l, sizeof l); CHECK(strcmp(l, "hop 5 or3 gr2") == 0);
    statusLine(s, 2, l, sizeof l); CHECK(strcmp(l, "climb ON SETTLE hang") == 0);
    statusLine(s, 3, l, sizeof l); CHECK(strcmp(l, "imu ok FO - ap HOLD") == 0);
    s.failsafe = true; s.secondsLeft = 0; s.climbMode = false; s.climbPhase = 0; s.lifted = false; s.imuOk = false; s.fieldOriented = false;
    statusLine(s, 0, l, sizeof l); CHECK(strcmp(l, "0:00 FAIL P2 GR all") == 0);
    statusLine(s, 2, l, sizeof l); CHECK(strcmp(l, "climb off -") == 0);
    statusLine(s, 3, l, sizeof l); CHECK(strcmp(l, "imu -- -- - ap HOLD") == 0);
    s.approachPhase = 0; s.chuteAim = cfg::GATE_OPEN + 10;   // chute aim at the end of row 3 when it fits (HAS_CHUTE_TILT)
    statusLine(s, 3, l, sizeof l); CHECK(strcmp(l, HAS_CHUTE_TILT ? "imu -- -- - ap - c+10" : "imu -- -- - ap -") == 0);
    s.approachPhase = approach::HOLD;
    for (uint8_t r = 0; r < 4; r++) { statusLine(s, r, l, sizeof l); CHECK(strlen(l) <= 21); }
#if HAS_DISPLAY
    puts("status screen: one row per DISPLAY_MS, all four rows refreshed");
    run(pad(0, 0, 0, B_SELECT | B_START), cfg::RESET_HOLD_MS + 100); run(pad(), 400);
    memset(screen, 0, sizeof screen); screenWrites = 0;
    run(pad(), 1000);
    CHECK(screenWrites >= 1000 / cfg::DISPLAY_MS - 1 && screenWrites <= 1000 / cfg::DISPLAY_MS + 1);
    CHECK(strcmp(screen[0], "3:00 WAIT P0 OR sort") == 0);
    CHECK(strcmp(screen[1], "hop 0 or0 gr0") == 0 && strcmp(screen[2], "climb off -") == 0);
    run(pad(0, 1), 2000);                          // match runs
    CHECK(strncmp(screen[0], "2:5", 3) == 0 && strstr(screen[0], "RUN") != nullptr);
    run(pad(0, 1), 500, false);                    // controller lost: the screen still updates
    CHECK(strstr(screen[0], "FAIL") != nullptr);
    run(pad(), 200);
    run(pad(0, 0, 0, B_SELECT | B_START), cfg::RESET_HOLD_MS + 100); run(pad(), 400);
#else
    puts("status screen: off without HAS_DISPLAY");
    screenWrites = 0; run(pad(), 500);
    CHECK(screenWrites == 0);
#endif
  }

  // ---- hanging across a restart tests (brown-out on the bar) ----
  {
    puts("hanging: saved once when lifted, restored after a restart, drive stays locked");
    run(pad(0, 0, 0, B_SELECT | B_START), cfg::RESET_HOLD_MS + 100); run(pad(), 400);   // fresh match
    CHECK(nv[cfg::NV_CLIMB_ADDR] == 0 && !robot_status().lifted);
    run(pad(0, 1), 500);                                   // match starts
    tap(B_L2 | B_R2);                                      // climb mode
    hook = true;
    memset(nvCalls, 0, sizeof nvCalls);
    run(pad(0, 0, 0, B_UP), cfg::LIFT_LOCKOUT_MS + 200);   // wheels leave the floor
    CHECK(robot_status().lifted && nv[cfg::NV_CLIMB_ADDR] == 0x5A && nvCalls[cfg::NV_CLIMB_ADDR] == 1);
    run(pad(0, 0, 0, B_UP), 1500); run(pad(), 1000);       // more winching, more seconds: no second write
    CHECK(nvCalls[cfg::NV_CLIMB_ADDR] == 1);
    now_ms += cfg::RESUME_GAP_MS;                          // brown-out while hanging
    robot_begin();
    run(pad(), 400);
    CHECK(robot_status().matchRunning && robot_status().resumed);
    CHECK(robot_status().lifted && robot_status().climbMode);
    run(pad(0, 1, 0.5f), 300);                             // driver pushes the sticks: drive stays locked
    for (int i = 0; i < 4; i++) CHECK(motor[i] == 0);
    CHECK(nvCalls[cfg::NV_CLIMB_ADDR] == 1);               // restore does not write again
    hook = false;
    run(pad(0, 0, 0, B_UP), 200);                          // hanging: the winch still lifts by hand (ratchet, up only)
    CHECK(servoS[S_WINCH] == cfg::WINCH_UP);
    run(pad(), 100);
    CHECK(servoS[S_WINCH] == 0);
#if HAS_HOOK_SWITCH
    hook = true;
#endif
#if HAS_LIFT_LIMIT
    tap(B_START);                                          // auto-climb: lifts on, up to the top switch
    run(pad(), 100);
    CHECK(robot_status().climbPhase == climb::LIFT && servoS[S_WINCH] == cfg::WINCH_UP);
    liftTop = true; run(pad(), 40);
    CHECK(robot_status().climbPhase == climb::SETTLE && servoS[S_WINCH] == 0);
    liftTop = false;
#else
    tap(B_START);                                          // auto-climb: lift counted as done, no more winching
    run(pad(), 100);
    CHECK(robot_status().climbPhase == climb::SETTLE && servoS[S_WINCH] == 0);
#endif
    run(pad(), cfg::AUTO_SETTLE_MAX_MS + cfg::AUTO_TRAVERSE_MS + 2000);
    CHECK(robot_status().climbPhase == climb::DONE && robot_status().lifted);

    puts("hanging: SELECT+START erases the record, the next restart is on the floor");
    run(pad(0, 0, 0, B_SELECT | B_START), cfg::RESET_HOLD_MS + 100); run(pad(), 100);
    CHECK(nv[cfg::NV_CLIMB_ADDR] == 0 && !robot_status().lifted && !robot_status().climbMode);
    robot_begin(); run(pad(), 400);
    CHECK(!robot_status().lifted && !robot_status().climbMode);

    puts("hanging: the match end erases the record");
    run(pad(0, 1), 500); tap(B_L2 | B_R2); hook = true;
    run(pad(0, 0, 0, B_UP), cfg::LIFT_LOCKOUT_MS + 200);
    CHECK(nv[cfg::NV_CLIMB_ADDR] == 0x5A);
    run(pad(), cfg::MATCH_S * 1000);
    CHECK(robot_status().matchOver && nv[cfg::NV_CLIMB_ADDR] == 0 && nv[cfg::NV_MATCH_ADDR] == 0);
    robot_begin(); run(pad(), 400);
    CHECK(!robot_status().lifted && !robot_status().matchRunning);

    puts("hanging: a damaged record is ignored");
    run(pad(0, 1), 500);
    nv[cfg::NV_CLIMB_ADDR] = 0x5A; nv[cfg::NV_CLIMB_ADDR + 1] = 1; nv[cfg::NV_CLIMB_ADDR + 2] = 0;   // bad check byte
    now_ms += cfg::RESUME_GAP_MS; robot_begin(); run(pad(), 400);
    CHECK(robot_status().resumed && !robot_status().lifted && !robot_status().climbMode);
    hook = false;
    run(pad(0, 0, 0, B_SELECT | B_START), cfg::RESET_HOLD_MS + 100); run(pad(), 400);
  }

  // ---- driver settings across a restart tests (brown-out) ----
  {
    puts("settings: saved when the match starts and when they change, not every tick");
    run(pad(0, 0, 0, B_SELECT | B_START), cfg::RESET_HOLD_MS + 100); run(pad(), 400);   // fresh match
    CHECK(nv[cfg::NV_SETTINGS_ADDR] == 0);
    run(pad(0, 0, 0, B_START), 40); run(pad(0, 0, 0, B_START | B_CRO), 40); run(pad(), 40);   // profile 2: green, collect all
    CHECK(robot_status().profile == 2 && !robot_status().targetOrange && !robot_status().sortAtIntake);
    memset(nvCalls, 0, sizeof nvCalls);
    run(pad(0, 1), 300);                                     // match starts
    CHECK(nv[cfg::NV_SETTINGS_ADDR] == 0xC3 && nv[cfg::NV_SETTINGS_ADDR + 1] == 2 && nvCalls[cfg::NV_SETTINGS_ADDR] == 1);
    tap(B_LEFT);                                             // sort at intake on
    CHECK(nv[cfg::NV_SETTINGS_ADDR + 1] == (2 | 8) && nvCalls[cfg::NV_SETTINGS_ADDR] == 2);
    run(pad(), 1500);
    CHECK(nvCalls[cfg::NV_SETTINGS_ADDR] == 2);
    puts("settings: restored after a restart mid-match");
    now_ms += cfg::RESUME_GAP_MS; logClear();
    robot_begin(); run(pad(), 400);
    CHECK(robot_status().resumed && robot_status().profile == 2 && !robot_status().targetOrange && robot_status().sortAtIntake);
    CHECK(logHas("settings restored: P2 target GR sort ON") && nvCalls[cfg::NV_SETTINGS_ADDR] == 2);   // no write back
    puts("settings: a saved record of another profile is applied (P3, sort off)");
    { uint8_t b = 3 | 4; nv[cfg::NV_SETTINGS_ADDR + 1] = b; nv[cfg::NV_SETTINGS_ADDR + 2] = (uint8_t)(0xC3 ^ b ^ 0xFF); }
    now_ms += cfg::RESUME_GAP_MS; robot_begin(); run(pad(), 400);
    CHECK(robot_status().resumed && robot_status().profile == 3 && robot_status().targetOrange && !robot_status().sortAtIntake);
    puts("settings: a damaged record is ignored");
    nv[cfg::NV_SETTINGS_ADDR + 2] ^= 0x55;
    now_ms += cfg::RESUME_GAP_MS; logClear(); robot_begin(); run(pad(), 400);
    CHECK(robot_status().resumed && !logHas("settings restored"));
    puts("settings: SELECT+START erases the record");
    run(pad(0, 0, 0, B_SELECT | B_START), cfg::RESET_HOLD_MS + 100); run(pad(), 400);
    CHECK(nv[cfg::NV_SETTINGS_ADDR] == 0 && !robot_status().matchRunning);
    run(pad(0, 0, 0, B_START), 40); run(pad(0, 0, 0, B_START | B_TRI), 40); run(pad(), 40);   // back to profile 0
    CHECK(robot_status().profile == 0 && robot_status().targetOrange);
  }

  // ---- battery on the status screen tests ----
  {
    puts("battery: voltage and low marker on screen row 1, only when measured");
    Status s = {};
    s.hopper = 5; s.nOrange = 3; s.nGreen = 2;
    char l[22];
    s.battVolts = -1; statusLine(s, 1, l, sizeof l); CHECK(strcmp(l, "hop 5 or3 gr2") == 0);
    s.battVolts = 7.36f; statusLine(s, 1, l, sizeof l); CHECK(strcmp(l, "hop 5 or3 gr2 7.4V") == 0);
    s.battVolts = 6.84f; s.battLow = true; statusLine(s, 1, l, sizeof l); CHECK(strcmp(l, "hop 5 or3 gr2 6.8V!") == 0);
    s.hopper = 12; s.nOrange = 12; s.nGreen = 0; s.battVolts = 10.06f;
    statusLine(s, 1, l, sizeof l); CHECK(strlen(l) <= 21 && strncmp(l, "hop 12 or12 gr0 10.1V", 21) == 0);
    run(pad(0, 0, 0, B_SELECT | B_START), cfg::RESET_HOLD_MS + 100); run(pad(), 400);
    run(pad(), 100);
    CHECK(robot_status().battVolts < 0 && !robot_status().battLow);
    battV = 8.1f; run(pad(), 100);
    CHECK(fabsf(robot_status().battVolts - 8.1f) < 0.01f && !robot_status().battLow);
    battV = cfg::BATT_WARN_V - 0.2f; run(pad(), 4 * cfg::BATT_FILTER_MS);   // low-passed: takes a few seconds
    CHECK(robot_status().battLow);
#if HAS_DISPLAY
    run(pad(), 4 * cfg::DISPLAY_MS);
    CHECK(strstr(screen[1], "6.8V!") != nullptr);
#endif
    puts("battery: low battery rumbles every 10 s during the match");
    run(pad(0, 1), 500);                                   // match starts
    int buzz = 0;
    for (int t = 0; t < 10000; t += cfg::LOOP_MS) { run(pad(0, 1), cfg::LOOP_MS); if (rumbleV == 160) buzz++; }
    CHECK(buzz >= 150 / cfg::LOOP_MS && buzz <= 250 / cfg::LOOP_MS);
    battV = 8.0f; run(pad(0, 1), 4 * cfg::BATT_FILTER_MS); buzz = 0;
    for (int t = 0; t < 10000; t += cfg::LOOP_MS) { run(pad(0, 1), cfg::LOOP_MS); if (rumbleV == 160) buzz++; }
    CHECK(buzz == 0);
    battV = -1;
    run(pad(0, 0, 0, B_SELECT | B_START), cfg::RESET_HOLD_MS + 100); run(pad(), 400);
  }

  // ---- battery smoothing tests ----
  {
    puts("battery: load sags are smoothed: no low warning, steady screen value");
    run(pad(0, 0, 0, B_SELECT | B_START), cfg::RESET_HOLD_MS + 100); run(pad(), 400);
    battV = -1; run(pad(), 40);
    CHECK(robot_status().battVolts < 0 && !robot_status().battLow);   // not measured: shown as nothing at once
    battV = 7.6f; run(pad(), 40);
    CHECK(fabsf(robot_status().battVolts - 7.6f) < 0.01f);             // first reading: no ramp from 0
    float lo = 99, hi = 0; bool low = false;
    for (int t = 0; t < 10000; t += cfg::LOOP_MS) {                   // 300 ms sag to 6.4 V every second (motors + winch)
      battV = (t % 1000) < 300 ? 6.4f : 7.6f; run(pad(), cfg::LOOP_MS);
      float v = robot_status().battVolts;
      if (t >= 5000) { if (v < lo) lo = v; if (v > hi) hi = v; }     // ripple once settled (raw: 1.2 V)
      low = low || robot_status().battLow;
    }
    CHECK(!low && lo > 7.1f && hi - lo < 0.15f);
    puts("battery: a real drop is reported after a few seconds; low clears only above BATT_WARN_V + BATT_HYST_V");
    battV = 6.6f; run(pad(), cfg::BATT_FILTER_MS / 2);
    CHECK(!robot_status().battLow);
    run(pad(), 4 * cfg::BATT_FILTER_MS);
    CHECK(robot_status().battLow && fabsf(robot_status().battVolts - 6.6f) < 0.05f);
    battV = cfg::BATT_WARN_V + cfg::BATT_HYST_V / 2; run(pad(), 6 * cfg::BATT_FILTER_MS);
    CHECK(robot_status().battLow);                                       // inside the hysteresis band: stays low
    int flips = 0; bool was = robot_status().battLow;
    for (int t = 0; t < 10000; t += cfg::LOOP_MS) {                   // noise around the threshold
      battV = cfg::BATT_WARN_V + ((t / 200) % 2 ? 0.06f : -0.04f); run(pad(), cfg::LOOP_MS);
      if (robot_status().battLow != was) { flips++; was = robot_status().battLow; }
    }
    CHECK(flips == 0);
    battV = cfg::BATT_WARN_V + 3 * cfg::BATT_HYST_V; run(pad(), 6 * cfg::BATT_FILTER_MS);
    CHECK(!robot_status().battLow);
    battV = -1; run(pad(), 40);
    CHECK(robot_status().battVolts < 0 && !robot_status().battLow);
  }

  // ---- settings menu tests (board button, before the match) ----
  {
    puts("settings menu: row 3 texts");
    Status s = {};
    s.imuOk = true; s.approachPhase = approach::IDLE;
    char l[22];
    s.menuItem = menu::CLOSED; statusLine(s, 3, l, sizeof l); CHECK(strncmp(l, "imu ok", 6) == 0);
    s.menuItem = menu::PROFILE; s.profile = 2; statusLine(s, 3, l, sizeof l); CHECK(strcmp(l, "> P2 mountain sower") == 0);
    s.menuItem = menu::TARGET; s.targetOrange = false; statusLine(s, 3, l, sizeof l); CHECK(strcmp(l, "> target GR") == 0);
    s.menuItem = menu::SORT; s.sortAtIntake = true; statusLine(s, 3, l, sizeof l); CHECK(strcmp(l, "> sort ON") == 0);

    puts("settings menu: short press = next item, long press = change it");
    run(pad(0, 0, 0, B_SELECT | B_START), cfg::RESET_HOLD_MS + 100); run(pad(), 400);   // fresh match, profile 0
    CHECK(robot_status().profile == 0 && robot_status().menuItem == menu::CLOSED);
    #define MENU_PRESS(ms) do { menuBtn = true; run(pad(), (ms)); menuBtn = false; run(pad(), 100); } while (0)
    MENU_PRESS(cfg::MENU_DEBOUNCE_MS / 2);                          // bounce: ignored
    CHECK(robot_status().menuItem == menu::CLOSED);
    MENU_PRESS(200);                                                // opens on the profile item, changes nothing
    CHECK(robot_status().menuItem == menu::PROFILE && robot_status().profile == 0);
    MENU_PRESS(cfg::MENU_LONG_MS + 200);                            // next profile
    CHECK(robot_status().profile == 1 && robot_status().targetOrange && robot_status().sortAtIntake);
    MENU_PRESS(cfg::MENU_LONG_MS + 200);
    CHECK(robot_status().profile == 2 && !robot_status().targetOrange && !robot_status().sortAtIntake);   // profile's target and sorting
    CHECK(!robot_status().matchRunning);                            // the menu never starts the timer
    MENU_PRESS(200);
    CHECK(robot_status().menuItem == menu::TARGET);
    MENU_PRESS(cfg::MENU_LONG_MS + 200);
    CHECK(robot_status().targetOrange && robot_status().profile == 2);
    MENU_PRESS(200);
    CHECK(robot_status().menuItem == menu::SORT);
    MENU_PRESS(cfg::MENU_LONG_MS + 200);
    CHECK(robot_status().sortAtIntake);
    menuBtn = true; run(pad(), 3 * cfg::MENU_LONG_MS); menuBtn = false; run(pad(), 100);   // held long: one change only
    CHECK(!robot_status().sortAtIntake);
#if HAS_DISTANCE
    MENU_PRESS(200);
    CHECK(robot_status().menuItem == menu::DIST);                   // release distance trim
#endif
    MENU_PRESS(200);
    CHECK(robot_status().menuItem == menu::LIFT);                   // lift time trim (no distance sensor: right after sort)
    MENU_PRESS(200);
    CHECK(robot_status().menuItem == menu::PROFILE);                // wraps round
#if HAS_DISPLAY
    run(pad(), 4 * cfg::DISPLAY_MS);
    CHECK(strcmp(screen[3], "> P2 mountain sower") == 0);
#endif
    run(pad(), cfg::MENU_SHOW_MS);
    CHECK(robot_status().menuItem == menu::CLOSED);                 // closes by itself

    puts("settings menu: works without a controller, the PS2 quick config still works");
    run(pad(), 200, false);                                         // failsafe, no controller
    menuBtn = true; run(pad(), 200, false); menuBtn = false; run(pad(), 100, false);              // open
    menuBtn = true; run(pad(), cfg::MENU_LONG_MS + 200, false); menuBtn = false; run(pad(), 100, false);   // profile 3
    run(pad(), 200);
    CHECK(robot_status().profile == 3 && robot_status().menuItem == menu::PROFILE);
    run(pad(0, 0, 0, B_START), 40); run(pad(0, 0, 0, B_START | B_CIR), 40); run(pad(), 40);   // START + CIRCLE
    CHECK(robot_status().profile == 1 && robot_status().targetOrange && robot_status().sortAtIntake);

    puts("settings menu: choices carry into the match; the button does nothing during the match");
    MENU_PRESS(200); CHECK(robot_status().menuItem == menu::TARGET);
    MENU_PRESS(cfg::MENU_LONG_MS + 200); CHECK(!robot_status().targetOrange);
    run(pad(0, 1), 500);                                            // match starts
    CHECK(robot_status().matchRunning && !robot_status().targetOrange && robot_status().menuItem == menu::CLOSED);
    MENU_PRESS(200); MENU_PRESS(cfg::MENU_LONG_MS + 200); MENU_PRESS(cfg::MENU_LONG_MS + 200);
    CHECK(robot_status().menuItem == menu::CLOSED && robot_status().profile == 1 && !robot_status().targetOrange);

    puts("settings menu: a button held through a reset must be let go first");
    menuBtn = true;
    run(pad(0, 0, 0, B_SELECT | B_START), cfg::RESET_HOLD_MS + 100); run(pad(), cfg::MENU_LONG_MS + 400);
    CHECK(!robot_status().matchRunning && robot_status().menuItem == menu::CLOSED);
    menuBtn = false; run(pad(), 100);
    CHECK(robot_status().menuItem == menu::CLOSED);
    MENU_PRESS(200); CHECK(robot_status().menuItem == menu::PROFILE);
    #undef MENU_PRESS
    run(pad(0, 0, 0, B_START), 40); run(pad(0, 0, 0, B_START | B_TRI), 40); run(pad(), 40);   // back to profile 0
    run(pad(), cfg::MENU_SHOW_MS);
  }

  // ---- count check tests (release finds the hopper empty, beam correction) ----
  {
    run(pad(0, 0, 0, B_SELECT | B_START), cfg::RESET_HOLD_MS + 100); run(pad(), 400);   // new match
    mechOn = false; hook = false; tap(B_LEFT); tap(B_R1);   // collect all, intake on
#if HAS_COLOUR_SENSOR && !HAS_HOPPER_BEAM
    for (int i = 0; i < 3; i++) { ball = BALL_ORANGE; run(pad(), 60); ball = BALL_NONE; run(pad(), 60); }
    tap(B_R1);
    CHECK(robot_status().nOrange == 3 && robot_status().countOff == 0);
    puts("count check: 3 oranges counted, 2 in the hopper -> 1 off, logged once, counts corrected");
    qn = 0; queue[qn++] = BALL_ORANGE; queue[qn++] = BALL_ORANGE;
    mechOn = true; outOr = outGr = 0; logClear();
    run(pad(0, 0, 0, B_R2), 3000);
    CHECK(outOr == 2 && qn == 0 && robot_status().hopper == 0 && robot_status().countOff == 1);
    CHECK(logCount("count was 1 off (or+1 gr+0)") == 1 && logCount("count was") == 1);
    run(pad(), 100);
    puts("count check: oranges missed, a purge empties the hopper -> or-2 gr+1");
    tap(B_SELECT);                                   // target green: orange is the wrong colour
    mechOn = false; tap(B_R1);
    ball = BALL_ORANGE; run(pad(), 60); ball = BALL_NONE; run(pad(), 60);
    ball = BALL_GREEN;  run(pad(), 60); ball = BALL_NONE; run(pad(), 60);
    tap(B_R1);
    qn = 0; for (int i = 0; i < 3; i++) queue[qn++] = BALL_ORANGE;   // really 3 oranges, no green
    mechOn = true; outOr = outGr = 0; logClear();
    run(pad(0, 0, 0, B_L2), 4000);
    CHECK(outOr == 3 && outGr == 0 && qn == 0 && robot_status().hopper == 0);
    CHECK(logCount("count was 1 off (or-2 gr+1)") == 1 && robot_status().countOff == -1);
    run(pad(), 100);
    puts("count check: right count, nothing logged, status back to 0");
    mechOn = false; tap(B_R1);
    for (int i = 0; i < 2; i++) { ball = BALL_ORANGE; run(pad(), 60); ball = BALL_NONE; run(pad(), 60); }
    tap(B_R1);
    qn = 0; queue[qn++] = BALL_ORANGE; queue[qn++] = BALL_ORANGE;
    mechOn = true; outOr = outGr = 0; logClear();
    run(pad(0, 0, 0, B_L2), 3000);
    CHECK(outOr == 2 && logCount("count was") == 0 && logCount("release: hopper empty") == 1 && robot_status().countOff == 0);
    run(pad(), 100);
    puts("count check: empty hopper, empty count: silent");
    logClear(); run(pad(0, 0, 0, B_R2), 1500); run(pad(), 100);
    CHECK(logCount("count was") == 0 && robot_status().countOff == 0);
    mechOn = false;
#elif HAS_COLOUR_SENSOR
    puts("count check: the beam counts 2, the sensor saw 1 -> 1 off (or-1), logged once");
    logClear();
    ball = BALL_ORANGE; run(pad(), 60);
    beam = true; beamMs = 60; run(pad(), 80);        // two touching oranges: the sensor sees one
    ball = BALL_NONE; beam = true; beamMs = 60; run(pad(), 500);
    CHECK(robot_status().hopper == 2 && robot_status().nOrange == 2);
    CHECK(logCount("count was 1 off (or-1 gr+0)") == 1 && logCount("count was") == 1 && robot_status().countOff == -1);
    tap(B_R1);
#endif
    run(pad(0, 0, 0, B_SELECT | B_START), cfg::RESET_HOLD_MS + 100); run(pad(), 400);
    CHECK(robot_status().countOff == 0);
  }

  // ---- ball pass measurement tests (LOG_BALL_PASS) ----
  {
    run(pad(0, 0, 0, B_SELECT | B_START), cfg::RESET_HOLD_MS + 100); run(pad(), 400);   // new match
    mechOn = false; tap(B_LEFT); tap(B_R1);          // collect all, intake on
    logClear();
    auto lone = [](Ball b, int ms) { ball = b; run(pad(), ms); ball = BALL_NONE; run(pad(), 60); };
#if LOG_BALL_PASS
    CHECK(cfg::BALL_PASS_LOG_N == 9);
    puts("ball pass: each lone ball's time at the sensor is logged");
    for (int i = 0; i < 9; i++) lone(BALL_ORANGE, 80);   // fills the ring (the flag was on for every test above)
    CHECK(logCount("ball pass 80 ms (last 9: median 80 min 80 max 80)") >= 1 && logCount("ball pass") == 9);
    CHECK(HAS_HOPPER_BEAM || robot_status().hopper == 9);   // counting unchanged (beam build: no beam pulses here)
    puts("ball pass: samples survive a match reset; median / min / max of the last 9");
    tap(B_R1);
    run(pad(0, 0, 0, B_SELECT | B_START), cfg::RESET_HOLD_MS + 100); run(pad(), 400);
    tap(B_LEFT); tap(B_R1); logClear();
    lone(BALL_GREEN, 100); lone(BALL_ORANGE, 140); lone(BALL_GREEN, 120); lone(BALL_ORANGE, 120); lone(BALL_GREEN, 160);
    CHECK(logCount("ball pass 100 ms (last 9: median 80 min 80 max 100)") == 1);
    CHECK(logCount("ball pass 160 ms (last 9: median 100 min 80 max 160)") == 1 && logCount("ball pass") == 5);
    puts("ball pass: touching balls, a spat ball, roller off: not logged");
    logClear();
    ball = BALL_GREEN; run(pad(), 60); ball = BALL_ORANGE; run(pad(), 60); ball = BALL_NONE; run(pad(), 60);
    ball = BALL_GREEN; run(pad(), 40); run(pad(0, 0, 0, B_SQU), 100); ball = BALL_NONE; run(pad(), 60);
    tap(B_R1); lone(BALL_ORANGE, 100); tap(B_R1);
    CHECK(logCount("ball pass") == 0 && (HAS_HOPPER_BEAM || robot_status().hopper == 7));
#else
    puts("ball pass: nothing logged without LOG_BALL_PASS");
    lone(BALL_ORANGE, 120);
    CHECK(logCount("ball pass") == 0 && (HAS_HOPPER_BEAM || robot_status().hopper == (HAS_COLOUR_SENSOR ? 1 : 0)));
#endif
    tap(B_R1);
    run(pad(0, 0, 0, B_SELECT | B_START), cfg::RESET_HOLD_MS + 100); run(pad(), 400);
  }

  // ---- colour calibration tests (LOG_COLOUR_RAW, hal_colourRaw) ----
  {
    puts("colour raw: hal_colourRaw forwards to the board, false when it has none");
    ColourRaw r = {1, 2, 3, 4};
    rawOk = false; CHECK(!hal_colourRaw(r) && r.c == 4);
    rawOk = true; raw = ColourRaw{412, 203, 95, 702};
    CHECK(hal_colourRaw(r) && r.r == 412 && r.g == 203 && r.b == 95 && r.c == 702);
    run(pad(0, 0, 0, B_SELECT | B_START), cfg::RESET_HOLD_MS + 100); run(pad(), 400);   // new match, intake off
    mechOn = false; logClear();
#if LOG_COLOUR_RAW
    puts("colour raw: raw values, ratios and result every COLOUR_LOG_MS");
    ball = BALL_ORANGE; run(pad(), 1000);
    CHECK(logCount("colour r412 g203 b95 c702 r/g 2.02 g/r 0.49 orange") == 1000 / cfg::COLOUR_LOG_MS);
    logClear(); raw = ColourRaw{148, 262, 131, 548}; ball = BALL_GREEN; run(pad(), 500);
    CHECK(logCount("colour r148 g262 b131 c548 r/g 0.56 g/r 1.77 green") == 1);
    logClear(); raw = ColourRaw{31, 28, 22, 84}; ball = BALL_NONE; run(pad(), 500);   // empty throat: logged too (BALL_MIN_CLEAR)
    CHECK(logCount("colour r31 g28 b22 c84 r/g 1.10 g/r 0.90 none") == 1);
    logClear(); raw = ColourRaw{0, 0, 0, 0}; run(pad(), 500);
    CHECK(logCount("colour r0 g0 b0 c0 r/g 0.00 g/r 0.00 none") == 1);
    puts("colour raw: board without raw values: nothing logged");
    logClear(); rawOk = false; run(pad(), 1000);
    CHECK(logCount("colour r") == 0);
#else
    puts("colour raw: nothing logged without LOG_COLOUR_RAW");
    ball = BALL_ORANGE; run(pad(), 1000); ball = BALL_NONE; run(pad(), 600);
    CHECK(logCount("colour r") == 0);
#endif
    rawOk = false; ball = BALL_NONE;
    run(pad(0, 0, 0, B_SELECT | B_START), cfg::RESET_HOLD_MS + 100); run(pad(), 400);
  }

  // ---- no colour sensor tests (HAS_COLOUR_SENSOR 0: collect all, timed release) ----
#if !HAS_COLOUR_SENSOR
  {
    const int FULL_MS = cfg::HOPPER_CAP * cfg::RELEASE_MS_PER_BALL;   // timed release with no count
    run(pad(0, 0, 0, B_SELECT | B_START), cfg::RESET_HOLD_MS + 100); run(pad(), 400);   // new match
    mechOn = false; logClear();
    puts("no colour sensor: a colour from the board is ignored, nothing spat, no jam");
    tap(B_R1);                                       // intake on (profile: target orange, sort ON)
    CHECK(servoS[S_INTAKE] == cfg::INTAKE_IN && robot_status().sortAtIntake);
    ball = BALL_GREEN; run(pad(), 100);
    CHECK(servoS[S_INTAKE] == cfg::INTAKE_IN);       // not spat: nothing can be sorted
    run(pad(), cfg::JAM_MS + 200);
    CHECK(servoS[S_INTAKE] == cfg::INTAKE_IN && logCount("intake jam") == 0);
    ball = BALL_NONE; run(pad(), 60);
#if HAS_HOPPER_BEAM
    puts("no colour sensor: the beam still counts every ball going in");
    for (int i = 0; i < 4; i++) { beam = true; beamMs = 60; run(pad(), 120); }
    run(pad(), 400);
    CHECK(robot_status().hopper == 4 && robot_status().nOrange + robot_status().nGreen == 4);
#else
    CHECK(robot_status().hopper == 0 && robot_status().nOrange == 0 && robot_status().nGreen == 0);   // nothing counts it
#endif
    tap(B_R1);

    puts("no colour sensor: R2 pushes out every ball on a timer, then closes and holds");
    qn = 0; queue[qn++] = BALL_ORANGE; queue[qn++] = BALL_GREEN; queue[qn++] = BALL_ORANGE; queue[qn++] = BALL_GREEN;
    mechOn = true; outOr = outGr = 0; logClear();
#if HAS_HOPPER_BEAM
    run(pad(0, 0, 0, B_R2), 500);
    CHECK(servoA[S_GATE] == cfg::GATE_OPEN && servoS[S_INTAKE] == cfg::INTAKE_RELEASE);
    run(pad(0, 0, 0, B_R2), 2000);                   // beam count reaches 0, plus one ball time
    CHECK(outOr == 2 && outGr == 2 && qn == 0 && robot_status().hopper == 0);
#else
    run(pad(0, 0, 0, B_R2), FULL_MS - 100);
    CHECK(servoA[S_GATE] == cfg::GATE_OPEN && servoS[S_INTAKE] == cfg::INTAKE_RELEASE);   // no count: keeps going
    CHECK(outOr == 2 && outGr == 2 && qn == 0);
    run(pad(0, 0, 0, B_R2), 200);
#endif
    CHECK(servoA[S_GATE] == cfg::GATE_CLOSED && servoS[S_INTAKE] == 0);
    CHECK(logCount("release: timed release done (no colour sensor)") == 1);
    run(pad(0, 0, 0, B_R2), 1000);                   // still held: stays closed
    CHECK(servoA[S_GATE] == cfg::GATE_CLOSED && logCount("timed release done") == 1);
    run(pad(), 100);

    puts("no colour sensor: L2 (purge) also releases everything");
    qn = 0; queue[qn++] = BALL_GREEN; queue[qn++] = BALL_ORANGE; outOr = outGr = 0;
#if HAS_HOPPER_BEAM
    tap(B_R1); for (int i = 0; i < 2; i++) { beam = true; beamMs = 60; run(pad(), 120); } tap(B_R1); run(pad(), 400);
    CHECK(robot_status().hopper == 2);
#endif
    run(pad(0, 0, 0, B_L2), FULL_MS + 200);
    CHECK(outOr == 1 && outGr == 1 && qn == 0 && servoA[S_GATE] == cfg::GATE_CLOSED);
    run(pad(), 100);

    puts("no colour sensor: START releases everything even with no count");
    qn = 0; queue[qn++] = BALL_GREEN; queue[qn++] = BALL_GREEN; queue[qn++] = BALL_ORANGE; outOr = outGr = 0;
#if HAS_HOPPER_BEAM
    tap(B_R1); for (int i = 0; i < 3; i++) { beam = true; beamMs = 60; run(pad(), 120); } tap(B_R1); run(pad(), 400);
    CHECK(robot_status().hopper == 3);
#endif
    logClear(); tap(B_START);
    CHECK(servoA[S_GATE] == cfg::GATE_OPEN);         // running after START is let go
    run(pad(), FULL_MS + 200);
    CHECK(outOr == 1 && outGr == 2 && qn == 0 && servoA[S_GATE] == cfg::GATE_CLOSED && logCount("timed release done") == 1);
    run(pad(), 200);
    CHECK(servoA[S_GATE] == cfg::GATE_CLOSED && servoS[S_INTAKE] == 0);   // finished, not restarted
#if HAS_HOPPER_BEAM
    puts("no colour sensor: START with the beam counting 0 does nothing");
    logClear(); tap(B_START); run(pad(), 200);
    CHECK(servoA[S_GATE] == cfg::GATE_CLOSED && logCount("timed release") == 0);
#endif
    mechOn = false;
#if HAS_DISTANCE
    puts("no colour sensor: the approach macro releases for the full time, not done at once");
    {
      float wall = 300;
      qn = 0; queue[qn++] = BALL_ORANGE; queue[qn++] = BALL_GREEN; outOr = outGr = 0; mechOn = true;
#if HAS_HOPPER_BEAM
      tap(B_R1); for (int i = 0; i < 2; i++) { beam = true; beamMs = 60; run(pad(), 120); } tap(B_R1); run(pad(), 400);
#endif
      auto runN = [&](const Pad& p, int ms) {
        for (int t = 0; t < ms; t += cfg::LOOP_MS) {
          dist = (int16_t)wall; now_ms += cfg::LOOP_MS; robot_step(p, true, now_ms); mech();
          wall -= (motor[0] + motor[1] + motor[2] + motor[3]) / 4 * 680 * cfg::LOOP_MS / 1000.0f;
          if (wall < 5) wall = 5;
        }
      };
      const Pad r3 = pad(0, 0, 0, B_R3);
      for (int i = 0; i < 400 && robot_status().approachPhase != approach::RELEASE; i++) runN(r3, 20);
      CHECK(robot_status().approachPhase == approach::RELEASE);
      runN(r3, 200);
      CHECK(robot_status().approachPhase == approach::RELEASE && servoA[S_GATE] == cfg::GATE_OPEN);
      runN(r3, FULL_MS + 200);
      CHECK(outOr == 1 && outGr == 1 && qn == 0);
      CHECK(robot_status().approachPhase == approach::DONE && servoA[S_GATE] == cfg::GATE_CLOSED);
      runN(pad(), 100);
      mechOn = false; dist = -1;
    }
#endif
    run(pad(0, 0, 0, B_SELECT | B_START), cfg::RESET_HOLD_MS + 100); run(pad(), 400);
  }
#endif

  // ---- count error on the status screen tests ----
  {
    puts("status screen: last count error at the end of row 1, only if it fits whole");
    Status s = {};
    s.hopper = 5; s.nOrange = 3; s.nGreen = 2; s.battVolts = -1;
    char l[22];
    s.countOff = 0;  statusLine(s, 1, l, sizeof l); CHECK(strcmp(l, "hop 5 or3 gr2") == 0);
    s.countOff = 1;  statusLine(s, 1, l, sizeof l); CHECK(strcmp(l, "hop 5 or3 gr2 +1") == 0);
    s.countOff = -2; statusLine(s, 1, l, sizeof l); CHECK(strcmp(l, "hop 5 or3 gr2 -2") == 0);
    s.battVolts = 7.36f; statusLine(s, 1, l, sizeof l); CHECK(strcmp(l, "hop 5 or3 gr2 7.4V -2") == 0);   // 21: fits
    s.battLow = true; s.battVolts = 6.84f; statusLine(s, 1, l, sizeof l); CHECK(strcmp(l, "hop 5 or3 gr2 6.8V!") == 0);   // no room: battery wins
    s.battLow = false; s.hopper = 12; s.nOrange = 12; s.nGreen = 0; s.battVolts = -1; s.countOff = -127;
    statusLine(s, 1, l, sizeof l); CHECK(strcmp(l, "hop 12 or12 gr0 -127") == 0);
    s.battVolts = 8.0f; statusLine(s, 1, l, sizeof l); CHECK(strcmp(l, "hop 12 or12 gr0 8.0V") == 0 && strlen(l) <= 21);
#if HAS_COLOUR_SENSOR && !HAS_HOPPER_BEAM && HAS_DISPLAY
    puts("status screen: a release that finds a count error shows it on the screen");
    run(pad(0, 0, 0, B_SELECT | B_START), cfg::RESET_HOLD_MS + 100); run(pad(), 400);   // new match
    mechOn = false; tap(B_LEFT); tap(B_R1);
    for (int i = 0; i < 3; i++) { ball = BALL_ORANGE; run(pad(), 60); ball = BALL_NONE; run(pad(), 60); }
    tap(B_R1);
    qn = 0; queue[qn++] = BALL_ORANGE; queue[qn++] = BALL_ORANGE; mechOn = true;
    run(pad(0, 0, 0, B_R2), 3000); run(pad(), 4 * cfg::DISPLAY_MS);
    CHECK(robot_status().countOff == 1 && strcmp(screen[1], "hop 0 or0 gr0 +1") == 0);
    mechOn = false;
    run(pad(0, 0, 0, B_SELECT | B_START), cfg::RESET_HOLD_MS + 100); run(pad(), 4 * cfg::DISPLAY_MS + 100);
    CHECK(robot_status().countOff == 0 && strcmp(screen[1], "hop 0 or0 gr0") == 0);
#endif
  }

  // ---- reset combo before the match tests (SELECT + START while WAIT) ----
  {
    puts("reset combo: before the timer runs, SELECT+START is quick config and does nothing");
    run(pad(0, 0, 0, B_SELECT | B_START), cfg::RESET_HOLD_MS + 100); run(pad(), 400);   // new match (WAIT)
    CHECK(!robot_status().matchRunning && !robot_status().matchOver);
    bool tgt = robot_status().targetOrange; uint8_t prof = robot_status().profile;
    logClear();
    run(pad(0, 0, 0, B_START), 40);                                  // START first, then SELECT
    run(pad(0, 0, 0, B_SELECT | B_START), cfg::RESET_HOLD_MS + 100); run(pad(), 100);
    CHECK(!robot_status().matchRunning && logCount("reset") == 0);  // timer not started, nothing reset
    CHECK(robot_status().targetOrange == tgt && robot_status().profile == prof);
    puts("reset combo: SELECT first starts the timer, the held combo then resets to WAIT");
    run(pad(0, 0, 0, B_SELECT), 40);
    CHECK(robot_status().matchRunning);
    run(pad(0, 0, 0, B_SELECT | B_START), cfg::RESET_HOLD_MS + 100); run(pad(), 100);
    CHECK(!robot_status().matchRunning && logCount("reset") == 1 && robot_status().targetOrange == tgt);
  }

  // ---- battery smoothing tests ----
  {
    puts("battery: load sags are smoothed: no low warning, steady screen value");
    run(pad(0, 0, 0, B_SELECT | B_START), cfg::RESET_HOLD_MS + 100); run(pad(), 400);
    battV = -1; run(pad(), 40);
    CHECK(robot_status().battVolts < 0 && !robot_status().battLow);   // not measured: shown as nothing at once
    battV = 7.6f; run(pad(), 40);
    CHECK(fabsf(robot_status().battVolts - 7.6f) < 0.01f);             // first reading: no ramp from 0
    float lo = 99, hi = 0; bool low = false;
    for (int t = 0; t < 10000; t += cfg::LOOP_MS) {                   // 300 ms sag to 6.4 V every second (motors + winch)
      battV = (t % 1000) < 300 ? 6.4f : 7.6f; run(pad(), cfg::LOOP_MS);
      float v = robot_status().battVolts;
      if (t >= 5000) { if (v < lo) lo = v; if (v > hi) hi = v; }     // ripple once settled (raw: 1.2 V)
      low = low || robot_status().battLow;
    }
    CHECK(!low && lo > 7.1f && hi - lo < 0.15f);
    puts("battery: a real drop is reported after a few seconds; low clears only above BATT_WARN_V + BATT_HYST_V");
    battV = 6.6f; run(pad(), cfg::BATT_FILTER_MS / 2);
    CHECK(!robot_status().battLow);
    run(pad(), 4 * cfg::BATT_FILTER_MS);
    CHECK(robot_status().battLow && fabsf(robot_status().battVolts - 6.6f) < 0.05f);
    battV = cfg::BATT_WARN_V + cfg::BATT_HYST_V / 2; run(pad(), 6 * cfg::BATT_FILTER_MS);
    CHECK(robot_status().battLow);                                       // inside the hysteresis band: stays low
    int flips = 0; bool was = robot_status().battLow;
    for (int t = 0; t < 10000; t += cfg::LOOP_MS) {                   // noise around the threshold
      battV = cfg::BATT_WARN_V + ((t / 200) % 2 ? 0.06f : -0.04f); run(pad(), cfg::LOOP_MS);
      if (robot_status().battLow != was) { flips++; was = robot_status().battLow; }
    }
    CHECK(flips == 0);
    battV = cfg::BATT_WARN_V + 3 * cfg::BATT_HYST_V; run(pad(), 6 * cfg::BATT_FILTER_MS);
    CHECK(!robot_status().battLow);
    battV = -1; run(pad(), 40);
    CHECK(robot_status().battVolts < 0 && !robot_status().battLow);
  }

  // ---- top-of-lift switch tests (HAS_LIFT_LIMIT) ----
  {
    puts("status screen: row 2 shows top at the top switch");
    Status s = {};
    s.climbMode = true; s.climbPhase = climb::LIFT; s.lifted = true; s.liftTop = true;
    char l[22];
    statusLine(s, 2, l, sizeof l); CHECK(strcmp(l, "climb ON LIFT top") == 0);
    run(pad(0, 0, 0, B_SELECT | B_START), cfg::RESET_HOLD_MS + 100); run(pad(), 400);   // fresh match
    run(pad(0, 1), 500); tap(B_L2 | B_R2);
    CHECK(robot_status().climbMode && !robot_status().lifted);
    hook = true; heading = NAN;
#if HAS_LIFT_LIMIT
    puts("top switch: closed while on the floor = stuck: ignored, logged");
    liftTop = true; logClear();
    run(pad(0, 0, 0, B_UP), cfg::LIFT_LOCKOUT_MS + 200);
    CHECK(servoS[S_WINCH] == cfg::WINCH_UP && robot_status().lifted && !climb::atTop());
    CHECK(logHas("top switch closed on the floor") && !logHas("top of the lift"));
    puts("top switch: once it has opened it counts: the manual winch stops at the top");
    liftTop = false; run(pad(0, 0, 0, B_UP), 200);
    CHECK(servoS[S_WINCH] == cfg::WINCH_UP);
    liftTop = true; logClear(); run(pad(0, 0, 0, B_UP), 40);
    CHECK(servoS[S_WINCH] == 0 && climb::atTop() && robot_status().liftTop && logHas("climb: top of the lift, winch stopped"));
    logClear();
    run(pad(0, 0, 0, B_UP), 500); run(pad(), 40); run(pad(0, 0, 0, B_UP), 200);
    CHECK(servoS[S_WINCH] == 0 && !logHas("top of the lift"));       // UP again: stays stopped, logged once
    liftTop = false; run(pad(0, 0, 0, B_UP), 40);
    CHECK(servoS[S_WINCH] == cfg::WINCH_UP && !climb::atTop());       // slipped below the top: lifts again
    run(pad(), 40);
    puts("top switch: auto LIFT ends on the switch, not on AUTO_LIFT_MS");
    run(pad(0, 0, 0, B_SELECT | B_START), cfg::RESET_HOLD_MS + 100); run(pad(), 400);
    run(pad(0, 1), 500); tap(B_L2 | B_R2); liftTop = false; logClear();
    tap(B_START); run(pad(), cfg::AUTO_SEAT_MS + 800);
    CHECK(climb::phase() == climb::LIFT && servoS[S_WINCH] == cfg::WINCH_UP);
    liftTop = true; run(pad(), 40);
    CHECK(climb::phase() == climb::SETTLE && servoS[S_WINCH] == 0 && logHas("auto-climb: top switch, lift done"));
    run(pad(), cfg::AUTO_SETTLE_MAX_MS + cfg::AUTO_TRAVERSE_MS + 400);
    CHECK(climb::phase() == climb::DONE && servoS[S_WINCH] == 0 && robot_status().lifted);
    puts("top switch: never closes -> AUTO_LIFT_MS stops the lift, logged");
    run(pad(0, 0, 0, B_SELECT | B_START), cfg::RESET_HOLD_MS + 100); run(pad(), 400);
    run(pad(0, 1), 500); tap(B_L2 | B_R2); liftTop = false; logClear();
    tap(B_START); run(pad(), cfg::AUTO_SEAT_MS + cfg::AUTO_LIFT_MS + 100);
    CHECK(climb::phase() == climb::SETTLE && servoS[S_WINCH] == 0 && logHas("top switch not reached, lift stopped by time"));
#else
    puts("top switch: not fitted, the input is ignored");
    liftTop = false;
    run(pad(0, 0, 0, B_UP), cfg::LIFT_LOCKOUT_MS + 200);
    liftTop = true; run(pad(0, 0, 0, B_UP), 200);                     // would stop the winch if fitted
    CHECK(servoS[S_WINCH] == cfg::WINCH_UP && robot_status().lifted && !climb::atTop() && !robot_status().liftTop);
#endif
    liftTop = false; hook = false;
    run(pad(0, 0, 0, B_SELECT | B_START), cfg::RESET_HOLD_MS + 100); run(pad(), 400);
  }

  // ---- bar-end switch tests (HAS_TRAVERSE_END) ----
  {
    puts("status screen: row 2 shows end at the bar-end switch");
    Status s = {};
    s.climbMode = true; s.climbPhase = climb::DONE; s.lifted = true; s.liftTop = true; s.barEnd = true;
    char l[22];
    statusLine(s, 2, l, sizeof l); CHECK(strcmp(l, "climb ON DONE end") == 0);
    run(pad(0, 0, 0, B_SELECT | B_START), cfg::RESET_HOLD_MS + 100); run(pad(), 400);   // fresh match
    run(pad(0, 1), 500); tap(B_L2 | B_R2);
    hook = true; heading = NAN; liftTop = false;
#if HAS_TRAVERSE_END
    puts("bar-end switch: closed while on the floor = stuck: ignored, logged");
    barEndSw = true; logClear();
    run(pad(0, 0, 0, B_RIGHT), 200);
    CHECK(servoS[S_TRAVERSE] == cfg::TRAVERSE_SPEED && !climb::atEnd() && logHas("bar-end switch closed on the floor"));
    run(pad(0, 0, 0, B_UP), cfg::LIFT_LOCKOUT_MS + 200);              // hanging, switch still stuck: still ignored
    run(pad(0, 0, 0, B_RIGHT), 100);
    CHECK(robot_status().lifted && servoS[S_TRAVERSE] == cfg::TRAVERSE_SPEED && !climb::atEnd());
    puts("bar-end switch: once it has opened it counts: RIGHT stops at the end, LEFT backs off");
    barEndSw = false; run(pad(0, 0, 0, B_RIGHT), 100);
    CHECK(servoS[S_TRAVERSE] == cfg::TRAVERSE_SPEED);
    barEndSw = true; logClear(); run(pad(0, 0, 0, B_RIGHT), 40);
    CHECK(servoS[S_TRAVERSE] == 0 && climb::atEnd() && robot_status().barEnd && logHas("climb: end of the bar, traverse stopped"));
    logClear(); run(pad(0, 0, 0, B_RIGHT), 500);
    CHECK(servoS[S_TRAVERSE] == 0 && !logHas("end of the bar"));        // held: stays stopped, logged once
    run(pad(0, 0, 0, B_LEFT), 40);
    CHECK(servoS[S_TRAVERSE] == -cfg::TRAVERSE_SPEED);                 // backing off is allowed
    barEndSw = false; run(pad(0, 0, 0, B_RIGHT), 40);
    CHECK(servoS[S_TRAVERSE] == cfg::TRAVERSE_SPEED && !climb::atEnd());
    run(pad(), 40);
    puts("bar-end switch: auto TRAVERSE ends at the end of the bar (done)");
    run(pad(0, 0, 0, B_SELECT | B_START), cfg::RESET_HOLD_MS + 100); run(pad(), 400);
    run(pad(0, 1), 500); tap(B_L2 | B_R2); barEndSw = false; logClear();
    tap(B_START); run(pad(), cfg::AUTO_SEAT_MS + cfg::AUTO_LIFT_MS + cfg::AUTO_SETTLE_MAX_MS + 200);
    CHECK(climb::phase() == climb::TRAVERSE && servoS[S_TRAVERSE] == cfg::TRAVERSE_SPEED);
    barEndSw = true; run(pad(), 40);
    CHECK(climb::phase() == climb::DONE && servoS[S_TRAVERSE] == 0 && logHas("auto-climb: done, end of the bar"));
    CHECK(climb::rumble(now_ms) == 200);                                 // done: short buzz
    puts("bar-end switch: START again at the end finishes at once, no traverse");
    tap(B_START); run(pad(), cfg::AUTO_SETTLE_MAX_MS + 200);
    CHECK(climb::phase() == climb::DONE && servoS[S_TRAVERSE] == 0);
#else
    puts("bar-end switch: not fitted, the input is ignored");
    barEndSw = false;
    run(pad(0, 0, 0, B_UP), cfg::LIFT_LOCKOUT_MS + 200);
    barEndSw = true; run(pad(0, 0, 0, B_RIGHT), 100);
    CHECK(robot_status().lifted && servoS[S_TRAVERSE] == cfg::TRAVERSE_SPEED && !climb::atEnd() && !robot_status().barEnd);
#endif
    barEndSw = false; hook = false;
    run(pad(0, 0, 0, B_SELECT | B_START), cfg::RESET_HOLD_MS + 100); run(pad(), 400);
  }

  // ---- colour sensor lost tests (hal_colourOk: timed release, hysteresis) ----
#if HAS_COLOUR_SENSOR
  {
    const int FULL_MS = cfg::HOPPER_CAP * cfg::RELEASE_MS_PER_BALL;
    const int GOOD_MS = cfg::COLOUR_RECOVER_MS;
    puts("colour lost: hal_colourOk forwards to the board");
    colourHealthy = false; CHECK(!hal_colourOk()); colourHealthy = true; CHECK(hal_colourOk());
    run(pad(0, 0, 0, B_SELECT | B_START), cfg::RESET_HOLD_MS + 100); run(pad(), 400);   // new match
    mechOn = false; logClear(); tap(B_LEFT); tap(B_R1);                // collect all, intake on
#if HAS_HOPPER_BEAM
    ballIn(BALL_ORANGE); ballIn(BALL_GREEN); run(pad(), 400);
#else
    ball = BALL_ORANGE; run(pad(), 60); ball = BALL_NONE; run(pad(), 60);
    ball = BALL_GREEN; run(pad(), 60); ball = BALL_NONE; run(pad(), 60);
#endif
    CHECK(robot_status().hopper == 2 && robot_status().nOrange == 1 && robot_status().nGreen == 1);

    puts("colour lost: one log line, then nothing is read, sorted or counted");
    colourHealthy = false; run(pad(), 100);
    CHECK(logCount("colour sensor lost: no sorting, timed release of everything") == 1);
    tap(B_LEFT); CHECK(robot_status().sortAtIntake);                   // sorting asked for ...
    ball = BALL_GREEN; run(pad(), 100);
    CHECK(servoS[S_INTAKE] == cfg::INTAKE_IN);                         // ... but nothing can be read: not spat
    run(pad(), cfg::JAM_MS + 200);
    CHECK(servoS[S_INTAKE] == cfg::INTAKE_IN && logCount("intake jam") == 0);
    ball = BALL_NONE; run(pad(), 60);
    CHECK(robot_status().hopper == 2 && robot_status().nOrange + robot_status().nGreen == 2);   // not counted, old counts kept
    tap(B_R1);

    puts("colour lost: a flickering sensor does not switch back while balls are in");
    for (int i = 0; i < 3; i++) { colourHealthy = true; run(pad(), GOOD_MS + 200); colourHealthy = false; run(pad(), 40); }
    colourHealthy = true; run(pad(), GOOD_MS + 200);
    CHECK(logCount("colour sensor lost") == 1 && logCount("colour sensor back") == 0);

    puts("colour lost: R2 is the timed release of everything");
    colourHealthy = false;
    qn = 0; queue[qn++] = BALL_ORANGE; queue[qn++] = BALL_GREEN; outOr = outGr = 0; mechOn = true;
    run(pad(0, 0, 0, B_R2), 100);
    CHECK(servoA[S_GATE] == cfg::GATE_OPEN && servoS[S_INTAKE] == cfg::INTAKE_RELEASE);
    run(pad(0, 0, 0, B_R2), FULL_MS);
    CHECK(outOr == 1 && outGr == 1 && qn == 0 && servoA[S_GATE] == cfg::GATE_CLOSED);
    CHECK(logCount("release: timed release done (no colour sensor)") == 1 && robot_status().hopper == 0);
    run(pad(), 100); mechOn = false;

    puts("colour lost: sorting back after COLOUR_RECOVER_MS of good readings with the hopper empty");
    colourHealthy = true; run(pad(), GOOD_MS - 200);
    CHECK(logCount("colour sensor back") == 0);
    run(pad(), 400);
    CHECK(logCount("colour sensor back: sorting on") == 1);
    tap(B_R1); ball = BALL_GREEN; run(pad(), 60);
    CHECK(servoS[S_INTAKE] == cfg::INTAKE_SORT_REJECT);                // sorting again: green spat
    ball = BALL_NONE; run(pad(), intake::sortRejectMs() + 100); tap(B_R1);

    puts("colour lost: a ball pulled in while lost blocks the return until the next timed release");
    colourHealthy = false; run(pad(), 100);
    CHECK(logCount("colour sensor lost") == 2);
    tap(B_R1); run(pad(), 200); tap(B_R1);                             // roller pulled in: hopper not known empty
    colourHealthy = true; run(pad(), GOOD_MS + 500);
    CHECK(logCount("colour sensor back") == 1);
    run(pad(0, 0, 0, B_R2), FULL_MS + 200); run(pad(), 100);
    CHECK(logCount("colour sensor back") == 2);

    puts("colour lost: a reset also counts as an empty hopper");
    colourHealthy = false; run(pad(), 100);
    tap(B_R1); run(pad(), 200); tap(B_R1);
    run(pad(0, 0, 0, B_SELECT | B_START), cfg::RESET_HOLD_MS + 100); run(pad(), 400);
    CHECK(logCount("colour sensor lost") == 3 && logCount("colour sensor back") == 2);   // lost is kept across the reset
    colourHealthy = true; run(pad(), GOOD_MS + 100);
    CHECK(logCount("colour sensor back") == 3);
    run(pad(0, 0, 0, B_SELECT | B_START), cfg::RESET_HOLD_MS + 100); run(pad(), 400);
  }
#endif

  // ---- hop ? tests (status when the robot cannot count) ----
  {
    puts("hop ?: row 1 shows ? when the robot cannot count, or? gr? with the beam total only");
    Status s = {};
    s.hopper = 0; s.battVolts = -1; s.countUnknown = true;
    char l[22];
    statusLine(s, 1, l, sizeof l); CHECK(strcmp(l, "hop ?") == 0);
    s.battVolts = 7.36f; s.countOff = 2; statusLine(s, 1, l, sizeof l); CHECK(strcmp(l, "hop ? 7.4V +2") == 0);
    s.countUnknown = false; s.colourUnknown = true; s.hopper = 12; s.nOrange = 12; s.countOff = 0;
    statusLine(s, 1, l, sizeof l); CHECK(strcmp(l, "hop 12 or? gr? 7.4V") == 0);
    s.battVolts = -1; statusLine(s, 1, l, sizeof l); CHECK(strcmp(l, "hop 12 or? gr?") == 0);
    run(pad(0, 0, 0, B_SELECT | B_START), cfg::RESET_HOLD_MS + 100); run(pad(), 400);   // new match
    CHECK(robot_status().countUnknown == (!HAS_COLOUR_SENSOR && !HAS_HOPPER_BEAM));
    CHECK(robot_status().colourUnknown == !HAS_COLOUR_SENSOR);
#if HAS_COLOUR_SENSOR
    puts("hop ?: the colour sensor lost shows ? (or? gr? with the beam), back to numbers when it returns");
    colourHealthy = false; run(pad(), 100);
    CHECK(robot_status().countUnknown == !HAS_HOPPER_BEAM && robot_status().colourUnknown);
#if HAS_DISPLAY
    run(pad(), 4 * cfg::DISPLAY_MS);
    CHECK(strcmp(screen[1], HAS_HOPPER_BEAM ? "hop 0 or? gr?" : "hop ?") == 0);
#endif
    colourHealthy = true; run(pad(), cfg::COLOUR_RECOVER_MS + 100);    // hopper empty since the reset: back
    CHECK(!robot_status().countUnknown && !robot_status().colourUnknown);
#if HAS_DISPLAY
    run(pad(), 4 * cfg::DISPLAY_MS);
    CHECK(strcmp(screen[1], "hop 0 or0 gr0") == 0);
#endif
#endif
  }

  // ---- manual lift soft cap (no top switch) ----
  {
    puts("status screen: row 2 shows cap at the manual lift cap");
    Status s = {};
    s.climbMode = true; s.lifted = true; s.liftCap = true;
    char l[22];
    statusLine(s, 2, l, sizeof l); CHECK(strcmp(l, "climb ON - cap") == 0);
    s.liftTop = true; statusLine(s, 2, l, sizeof l); CHECK(strcmp(l, "climb ON - top") == 0);
    run(pad(0, 0, 0, B_SELECT | B_START), cfg::RESET_HOLD_MS + 100); run(pad(), 400);   // fresh match
    run(pad(0, 1), 500); tap(B_L2 | B_R2);
    hook = true; heading = NAN; liftTop = false; barEndSw = false; logClear();
#if !HAS_LIFT_LIMIT
    puts("lift cap: UP held stops after MANUAL_LIFT_CAP_MS of winch time, logged once");
    run(pad(0, 0, 0, B_UP), cfg::MANUAL_LIFT_CAP_MS - 100);
    CHECK(servoS[S_WINCH] == cfg::WINCH_UP && !climb::capped() && !robot_status().liftCap);
    run(pad(0, 0, 0, B_UP), 200);
    CHECK(servoS[S_WINCH] == 0 && climb::capped() && robot_status().liftCap && logCount("lift time cap") == 1);
    run(pad(0, 0, 0, B_UP), 1000);
    CHECK(servoS[S_WINCH] == 0);                                         // still held: stays stopped
    puts("lift cap: each new press gives one MANUAL_LIFT_BURST_MS burst");
    run(pad(), 40); run(pad(0, 0, 0, B_UP), cfg::MANUAL_LIFT_BURST_MS - 60);
    CHECK(servoS[S_WINCH] == cfg::WINCH_UP);
    run(pad(0, 0, 0, B_UP), 100);
    CHECK(servoS[S_WINCH] == 0);
    run(pad(), 40); run(pad(0, 0, 0, B_UP), 40);
    CHECK(servoS[S_WINCH] == cfg::WINCH_UP && logCount("lift time cap") == 1);   // logged once per match
    run(pad(), 40);
    run(pad(0, 0, 0, B_RIGHT), 40);
    CHECK(servoS[S_TRAVERSE] == cfg::TRAVERSE_SPEED && robot_status().lifted);  // traverse not affected
    run(pad(), 40);
    puts("lift cap: a reset clears it; auto-climb time counts towards it");
    run(pad(0, 0, 0, B_SELECT | B_START), cfg::RESET_HOLD_MS + 100); run(pad(), 400);
    CHECK(!climb::capped());
    run(pad(0, 1), 500); tap(B_L2 | B_R2); logClear();
    tap(B_START); run(pad(), cfg::AUTO_SEAT_MS + cfg::AUTO_LIFT_MS + cfg::AUTO_SETTLE_MS + cfg::AUTO_TRAVERSE_MS + 600);
    CHECK(climb::phase() == climb::DONE && !climb::capped());
    run(pad(0, 0, 0, B_UP), cfg::MANUAL_LIFT_CAP_MS - cfg::AUTO_LIFT_MS - 100);
    CHECK(servoS[S_WINCH] == cfg::WINCH_UP);
    run(pad(0, 0, 0, B_UP), 200);
    CHECK(servoS[S_WINCH] == 0 && climb::capped() && logCount("lift time cap") == 1);
#else
    puts("lift cap: not used with the top switch fitted");
    run(pad(0, 0, 0, B_UP), cfg::MANUAL_LIFT_CAP_MS + 1000);
    CHECK(servoS[S_WINCH] == cfg::WINCH_UP && !climb::capped() && !robot_status().liftCap && !logHas("lift time cap"));
#endif
    run(pad(), 40);
    hook = false;
    run(pad(0, 0, 0, B_SELECT | B_START), cfg::RESET_HOLD_MS + 100); run(pad(), 400);
  }

  // ---- hopper count across a restart tests ----
  {
    const uint16_t A = cfg::NV_HOPPER_ADDR;
    const int FULL_MS = cfg::HOPPER_CAP * cfg::RELEASE_MS_PER_BALL;   // timed release with no count
    (void)FULL_MS;
    run(pad(0, 0, 0, B_SELECT | B_START), cfg::RESET_HOLD_MS + 100); run(pad(), 400);   // new match
    run(pad(0, 0, 0, B_START), 40); run(pad(0, 0, 0, B_START | B_TRI), 40); run(pad(), 40);   // profile 0: target orange
    mechOn = false; hook = false; ball = BALL_NONE; qn = 0; colourHealthy = true;
    puts("hopper restart: not saved before the match, written when it starts");
    CHECK(nv[A] == 0 && !robot_status().matchRunning);
    memset(nvCalls, 0, sizeof nvCalls);
    tap(B_LEFT);                                     // match starts; sort at intake off: collect all
    CHECK(robot_status().matchRunning && nv[A] == 0x69 && nv[A + 1] == 0 && nv[A + 2] == 0 && nv[A + 3] == 0);
    CHECK(nvCalls[A] == 1);
    tap(B_R1);                                       // intake on
    puts("hopper restart: written when the count changes, at most every HOPPER_SAVE_MS");
#if HAS_COLOUR_SENSOR && HAS_HOPPER_BEAM
    ballIn(BALL_ORANGE); ballIn(BALL_GREEN); ballIn(BALL_GREEN);
    const uint8_t O = 1, G = 2;
#elif HAS_COLOUR_SENSOR
    const Ball IN[3] = {BALL_ORANGE, BALL_GREEN, BALL_GREEN};
    for (int i = 0; i < 3; i++) { ball = IN[i]; run(pad(), 60); ball = BALL_NONE; run(pad(), 60); }
    const uint8_t O = 1, G = 2;
#elif HAS_HOPPER_BEAM
    for (int i = 0; i < 3; i++) { beam = true; beamMs = 60; run(pad(), 120); }
    const uint8_t O = 3, G = 0;                      // no sensor: the beam total, counted as orange
#else
    const uint8_t O = 0, G = 0;                      // nothing counts: the record says "unknown"
#endif
    const uint8_t T = (HAS_COLOUR_SENSOR || HAS_HOPPER_BEAM) ? 3 : 0;
    run(pad(), 400);
    CHECK(robot_status().hopper == T && robot_status().nOrange == O && robot_status().nGreen == G);
    CHECK(nv[A + 1] == O && nv[A + 2] == G && nv[A + 3] == T);
    CHECK(nv[A + 4] == ((HAS_COLOUR_SENSOR || HAS_HOPPER_BEAM) ? 1 : 3));   // intake on (+ count unknown)
    CHECK(nv[A + 5] == (uint8_t)(nv[A] ^ nv[A + 1] ^ nv[A + 2] ^ nv[A + 3] ^ nv[A + 4] ^ 0xFF));
    CHECK(nvCalls[A] >= 2 && nvCalls[A] <= 2 + 2 * T);   // start, R1, per ball (sensor count and beam total on different ticks)
    int calls = nvCalls[A];
    run(pad(), 2000);
    CHECK(nvCalls[A] == calls);                      // nothing changed: no write

    puts("hopper restart: restored after a restart mid-match, intake still on");
    qn = 0; queue[qn++] = BALL_GREEN; queue[qn++] = BALL_ORANGE; queue[qn++] = BALL_GREEN;   // what is really on board
    now_ms += cfg::RESUME_GAP_MS; logClear();
    robot_begin(); run(pad(), 400);
    CHECK(robot_status().resumed && robot_status().hopper == T && robot_status().nOrange == O && robot_status().nGreen == G);
    CHECK(servoS[S_INTAKE] == cfg::INTAKE_IN);       // the roller runs as before the restart
    CHECK(nvCalls[A] == calls);                      // no write back
#if HAS_COLOUR_SENSOR || HAS_HOPPER_BEAM
    CHECK(!robot_status().countUnknown);
    {
      char want[56];
      snprintf(want, sizeof want, "hopper restored: %u balls (or%u gr%u), intake on", (unsigned)T, (unsigned)O, (unsigned)G);
      CHECK(logHas(want) && !logHas("hopper count lost"));
    }
#else
    CHECK(robot_status().countUnknown && logHas("hopper count lost at the restart"));
#endif
    tap(B_R1);                                       // intake off
    mechOn = true; outOr = outGr = 0; logClear();
#if HAS_COLOUR_SENSOR
    puts("hopper restart: R2 releases the restored orange, the greens stay");
    run(pad(0, 0, 0, B_R2), 3000);
    CHECK(outOr == 1 && outGr == 0 && qn == 2 && robot_status().nOrange == 0 && robot_status().nGreen == 2);
    run(pad(), 100);
    puts("hopper restart: L2 purges the restored greens");
    run(pad(0, 0, 0, B_L2), 3000);
    CHECK(outGr == 2 && qn == 0 && robot_status().hopper == 0 && robot_status().countOff == 0);
#else
    puts("hopper restart: no sensor: R2 still pushes everything out");
    run(pad(0, 0, 0, B_R2), FULL_MS + 500);
    CHECK(outOr == 1 && outGr == 2 && qn == 0 && robot_status().hopper == 0 && logCount("timed release done") == 1);
#endif
    run(pad(), 100);

    puts("hopper restart: a damaged record = count unknown (hop ?), START releases until the hopper is empty");
    mechOn = false;
#if HAS_COLOUR_SENSOR && HAS_HOPPER_BEAM
    ballIn(BALL_ORANGE);                             // counted 1; the restart then loses the record
#elif HAS_COLOUR_SENSOR
    ball = BALL_ORANGE; tap(B_R1); run(pad(), 60); ball = BALL_NONE; run(pad(), 60); tap(B_R1);
#endif
    run(pad(), 400);
    nv[A + 5] ^= 0x5A;                               // the brown-out hit the write
    qn = 0; queue[qn++] = BALL_ORANGE; queue[qn++] = BALL_GREEN; queue[qn++] = BALL_ORANGE;
    now_ms += cfg::RESUME_GAP_MS; logClear();
    robot_begin(); run(pad(), 400);
    CHECK(robot_status().resumed && robot_status().countUnknown && robot_status().hopper == 0);
    CHECK(logCount("hopper count lost at the restart: releases run until the hopper is empty") == 1 && !logHas("hopper restored"));
    CHECK(servoS[S_INTAKE] == 0);                    // no record: the roller stays off
    CHECK(nv[A + 4] & 2);                            // written back as "unknown" (a second restart stays unknown)
#if HAS_DISPLAY
    run(pad(), 4 * cfg::DISPLAY_MS);
    CHECK(strncmp(screen[1], "hop ?", 5) == 0);
#endif
    mechOn = true; outOr = outGr = 0; logClear();
    tap(B_START);                                    // START no longer does nothing on a count of 0
    CHECK(servoA[S_GATE] == cfg::GATE_OPEN);
#if HAS_COLOUR_SENSOR
    run(pad(), 2000);
    CHECK(outOr == 2 && outGr == 0 && qn == 1);      // both oranges out, the green kept, no early end on "0 left"
    run(pad(), (cfg::HOPPER_CAP + 2) * (cfg::KEEP_MS + 200));   // keeps the green HOPPER_CAP + 1 times, then stops
    CHECK(servoA[S_GATE] == cfg::GATE_CLOSED && qn == 1 && robot_status().countUnknown);   // not proven empty: still unknown
    puts("hopper restart: L2 empties the hopper: the count is known again");
    run(pad(0, 0, 0, B_L2), 3000);
    CHECK(outGr == 1 && qn == 0 && logCount("release: hopper empty") == 1 && logCount("count was") == 0);
#else
    run(pad(), FULL_MS + 500);                       // full-hopper timer, also with the beam
    CHECK(outOr == 2 && outGr == 1 && qn == 0 && logCount("timed release done") == 1);
#endif
    CHECK(robot_status().countUnknown == (!HAS_COLOUR_SENSOR && !HAS_HOPPER_BEAM) && robot_status().hopper == 0);
    run(pad(), 400);
    CHECK(((nv[A + 4] & 2) == 0) == (HAS_COLOUR_SENSOR || HAS_HOPPER_BEAM));   // saved as known again

    puts("hopper restart: erased at a reset, a normal boot restores nothing");
    run(pad(0, 0, 0, B_SELECT | B_START), cfg::RESET_HOLD_MS + 100); run(pad(), 400);
    CHECK(nv[A] == 0 && nv[A + 5] == 0);
    now_ms += cfg::RESUME_GAP_MS; logClear();
    robot_begin(); run(pad(), 400);
    CHECK(!robot_status().resumed && !logHas("hopper") && robot_status().hopper == 0 && servoS[S_INTAKE] == 0);
    CHECK(robot_status().countUnknown == (!HAS_COLOUR_SENSOR && !HAS_HOPPER_BEAM));
    mechOn = false; qn = 0;
  }

  // ---- climb switch logs after a restart tests ----
  {
    puts("switch logs: a switch already closed after a restart logs nothing (nothing was stopped)");
    run(pad(0, 0, 0, B_SELECT | B_START), cfg::RESET_HOLD_MS + 100); run(pad(), 400);   // fresh match
    run(pad(0, 1), 500); tap(B_L2 | B_R2);
    hook = true; liftTop = false; barEndSw = false; logClear();
    run(pad(0, 0, 0, B_UP), cfg::LIFT_LOCKOUT_MS + 200);
    CHECK(robot_status().lifted);
#if HAS_LIFT_LIMIT
    liftTop = true; run(pad(0, 0, 0, B_UP), 40);
    CHECK(servoS[S_WINCH] == 0 && logCount("climb: top of the lift, winch stopped") == 1);   // it stopped a running winch
    run(pad(), 40); logClear();
    now_ms += cfg::RESUME_GAP_MS; robot_begin(); run(pad(), 400);                      // brown-out at the top
    CHECK(robot_status().lifted && climb::atTop() && robot_status().liftTop);
    CHECK(logHas("still hanging after a restart") && !logHas("top of the lift"));
    run(pad(0, 0, 0, B_UP), 200);
    CHECK(servoS[S_WINCH] == 0 && !logHas("top of the lift"));                         // UP at the top: stopped, quiet
    liftTop = false; run(pad(0, 0, 0, B_UP), 100);
    CHECK(servoS[S_WINCH] == cfg::WINCH_UP);                                            // slipped: lifts again
    liftTop = true; run(pad(0, 0, 0, B_UP), 40);
    CHECK(servoS[S_WINCH] == 0 && logCount("climb: top of the lift, winch stopped") == 1);
    run(pad(), 40);
#endif
#if HAS_TRAVERSE_END
    run(pad(0, 0, 0, B_RIGHT), 200); barEndSw = true; run(pad(0, 0, 0, B_RIGHT), 40);
    CHECK(servoS[S_TRAVERSE] == 0 && logCount("climb: end of the bar, traverse stopped") == 1);
    run(pad(), 40); logClear();
    now_ms += cfg::RESUME_GAP_MS; robot_begin(); run(pad(), 400);                      // brown-out at the bar end
    CHECK(climb::atEnd() && robot_status().barEnd && !logHas("end of the bar"));
    run(pad(0, 0, 0, B_RIGHT), 200);
    CHECK(servoS[S_TRAVERSE] == 0 && !logHas("end of the bar"));
    run(pad(), 40);
#endif
    liftTop = false; barEndSw = false; hook = false;
    run(pad(0, 0, 0, B_SELECT | B_START), cfg::RESET_HOLD_MS + 100); run(pad(), 400);
  }

  // ---- lift time story tests (AUTO_LIFT_MS = measured time to the top) ----
  {
    puts("lift time: soft cap = AUTO_LIFT_MS + 1 s, lockout well inside the lift");
    CHECK(cfg::MANUAL_LIFT_CAP_MS == cfg::AUTO_LIFT_MS + 1000);
    CHECK(cfg::LIFT_LOCKOUT_MS < cfg::AUTO_LIFT_MS / 4);
#if !HAS_LIFT_LIMIT
    puts("lift time: auto LIFT without the top switch winches exactly AUTO_LIFT_MS (the time to the top)");
    run(pad(0, 0, 0, B_SELECT | B_START), cfg::RESET_HOLD_MS + 100); run(pad(), 400);   // fresh match
    run(pad(0, 1), 500); tap(B_L2 | B_R2);
    hook = true; heading = NAN; liftTop = false; barEndSw = false;
    tap(B_START);
    int winchMs = 0;
    for (int t = 0; t < cfg::AUTO_SEAT_MS + cfg::AUTO_LIFT_MS + 600; t += cfg::LOOP_MS) {
      run(pad(), cfg::LOOP_MS);
      if (servoS[S_WINCH] > 0) winchMs += cfg::LOOP_MS;
    }
    CHECK(winchMs == cfg::AUTO_LIFT_MS && climb::phase() != climb::LIFT);
    run(pad(), 40); hook = false;
    run(pad(0, 0, 0, B_SELECT | B_START), cfg::RESET_HOLD_MS + 100); run(pad(), 400);
#endif
  }

  // ---- menu trim tests (release distance, lift time; kept in EEPROM) ----
  {
    puts("menu trims: row 3 texts");
    Status s = {};
    char l[22];
    s.menuItem = menu::DIST; s.releaseMm = 55; s.distTrim = 5; statusLine(s, 3, l, sizeof l); CHECK(strcmp(l, "> dist 55mm (+5)") == 0);
    s.releaseMm = 30; s.distTrim = -20; statusLine(s, 3, l, sizeof l); CHECK(strcmp(l, "> dist 30mm (-20)") == 0);
    s.menuItem = menu::LIFT; s.liftMs = 2750; s.liftTrim = 250; statusLine(s, 3, l, sizeof l); CHECK(strcmp(l, "> lift 2.75s (+0.25)") == 0);
    s.liftMs = 1500; s.liftTrim = -1000; statusLine(s, 3, l, sizeof l); CHECK(strcmp(l, "> lift 1.50s (-1.00)") == 0);

    puts("menu trims: none by default");
    run(pad(0, 0, 0, B_SELECT | B_START), cfg::RESET_HOLD_MS + 100); run(pad(), cfg::MENU_SHOW_MS);   // fresh match, menu closed
    CHECK(robot_status().distTrim == 0 && robot_status().liftTrim == 0);
    CHECK(robot_status().releaseMm == cfg::APPROACH_TARGET_MM && robot_status().liftMs == cfg::AUTO_LIFT_MS);

    #define MENU_PRESS(ms) do { menuBtn = true; run(pad(), (ms)); menuBtn = false; run(pad(), 100); } while (0)
    MENU_PRESS(200); MENU_PRESS(200); MENU_PRESS(200);              // open: profile -> target -> sort
    CHECK(robot_status().menuItem == menu::SORT);
#if HAS_DISTANCE
    puts("menu trims: long press on dist = +step, logged, saved in EEPROM");
    MENU_PRESS(200); CHECK(robot_status().menuItem == menu::DIST);
    logClear(); int w0 = nvCalls[cfg::NV_TUNE_ADDR];
    MENU_PRESS(cfg::MENU_LONG_MS + 200);
    CHECK(robot_status().distTrim == cfg::MENU_DIST_STEP_MM && robot_status().releaseMm == cfg::APPROACH_TARGET_MM + cfg::MENU_DIST_STEP_MM);
    CHECK(nvCalls[cfg::NV_TUNE_ADDR] == w0 + 1 && nv[cfg::NV_TUNE_ADDR] == 0x7E);
    { char want[64]; snprintf(want, sizeof want, "menu: release %d mm (+%d), lift ", cfg::APPROACH_TARGET_MM + cfg::MENU_DIST_STEP_MM, cfg::MENU_DIST_STEP_MM);
      CHECK(logHas(want)); }
    puts("menu trims: dist cycles +step ... +max, -max ... 0");
    for (int v = cfg::MENU_DIST_STEP_MM; v < cfg::MENU_DIST_MAX_MM; v += cfg::MENU_DIST_STEP_MM) MENU_PRESS(cfg::MENU_LONG_MS + 200);
    CHECK(robot_status().distTrim == cfg::MENU_DIST_MAX_MM);
    MENU_PRESS(cfg::MENU_LONG_MS + 200);
    CHECK(robot_status().distTrim == -cfg::MENU_DIST_MAX_MM);
    for (int v = -cfg::MENU_DIST_MAX_MM; v < 0; v += cfg::MENU_DIST_STEP_MM) MENU_PRESS(cfg::MENU_LONG_MS + 200);
    CHECK(robot_status().distTrim == 0);
    MENU_PRESS(cfg::MENU_LONG_MS + 200); MENU_PRESS(cfg::MENU_LONG_MS + 200); MENU_PRESS(cfg::MENU_LONG_MS + 200);
    CHECK(robot_status().distTrim == 3 * cfg::MENU_DIST_STEP_MM);
#endif
    puts("menu trims: long press on lift = +step, saved");
    MENU_PRESS(200); CHECK(robot_status().menuItem == menu::LIFT);
    MENU_PRESS(cfg::MENU_LONG_MS + 200);
    CHECK(robot_status().liftTrim == cfg::MENU_LIFT_STEP_MS && robot_status().liftMs == cfg::AUTO_LIFT_MS + cfg::MENU_LIFT_STEP_MS);
    CHECK(nv[cfg::NV_TUNE_ADDR] == 0x7E && (int8_t)nv[cfg::NV_TUNE_ADDR + 2] == 1);
    puts("menu trims: lift cycles to -max and back round");
    for (int v = cfg::MENU_LIFT_STEP_MS; v <= cfg::MENU_LIFT_MAX_MS; v += cfg::MENU_LIFT_STEP_MS) MENU_PRESS(cfg::MENU_LONG_MS + 200);
    CHECK(robot_status().liftTrim == -cfg::MENU_LIFT_MAX_MS);
    for (int v = -cfg::MENU_LIFT_MAX_MS; v < cfg::MENU_LIFT_STEP_MS; v += cfg::MENU_LIFT_STEP_MS) MENU_PRESS(cfg::MENU_LONG_MS + 200);
    CHECK(robot_status().liftTrim == cfg::MENU_LIFT_STEP_MS);
    run(pad(), cfg::MENU_SHOW_MS);
    const int8_t D = HAS_DISTANCE ? 3 * cfg::MENU_DIST_STEP_MM : 0;
    const int16_t L = cfg::MENU_LIFT_STEP_MS;

    puts("menu trims: kept through a power cycle (read at start-up), logged");
    approach::setDistTrim(0); climb::setLiftTrim(0);                // RAM gone
    memset(nv, 0, cfg::NV_TUNE_ADDR);                               // no match running: a plain start-up
    logClear(); robot_begin(); run(pad(), 400);
    CHECK(robot_status().distTrim == D && robot_status().liftTrim == L && logHas("menu trims loaded: release "));
    puts("menu trims: kept through SELECT + START (new match)");
    run(pad(0, 0, 0, B_SELECT | B_START), cfg::RESET_HOLD_MS + 100); run(pad(), 400);
    CHECK(robot_status().distTrim == D && robot_status().liftTrim == L && nv[cfg::NV_TUNE_ADDR] == 0x7E);
    puts("menu trims: kept through a restart mid-match");
    run(pad(0, 1), 500); run(pad(0, 1), 5000);
    CHECK(robot_status().matchRunning);
    now_ms += cfg::RESUME_GAP_MS; robot_begin(); run(pad(), 400);   // brown-out
    CHECK(robot_status().resumed && robot_status().distTrim == D && robot_status().liftTrim == L);
    puts("menu trims: the menu does nothing during the match");
    MENU_PRESS(200); MENU_PRESS(200); MENU_PRESS(200); MENU_PRESS(200); MENU_PRESS(cfg::MENU_LONG_MS + 200);
    CHECK(robot_status().distTrim == D && robot_status().liftTrim == L);
    run(pad(0, 0, 0, B_SELECT | B_START), cfg::RESET_HOLD_MS + 100); run(pad(), 400);

#if !HAS_LIFT_LIMIT
    puts("menu trims: auto LIFT winches AUTO_LIFT_MS + the lift trim");
    run(pad(0, 1), 500); tap(B_L2 | B_R2);
    hook = true; heading = NAN; liftTop = false; barEndSw = false;
    tap(B_START);
    int winchMs = 0;
    for (int t = 0; t < cfg::AUTO_SEAT_MS + cfg::AUTO_LIFT_MS + L + 600; t += cfg::LOOP_MS) {
      run(pad(), cfg::LOOP_MS);
      if (servoS[S_WINCH] > 0) winchMs += cfg::LOOP_MS;
    }
    CHECK(winchMs >= cfg::AUTO_LIFT_MS + L && winchMs < cfg::AUTO_LIFT_MS + L + cfg::LOOP_MS && climb::phase() != climb::LIFT);   // whole ticks
    puts("menu trims: the manual lift cap moves with it");
    CHECK(!climb::capped());
    int upMs = 0;
    for (int t = 0; t < cfg::MANUAL_LIFT_CAP_MS + 600; t += cfg::LOOP_MS) {
      run(pad(0, 0, 0, B_UP), cfg::LOOP_MS);
      if (servoS[S_WINCH] > 0) upMs += cfg::LOOP_MS;
    }
    CHECK(climb::capped() && winchMs + upMs >= cfg::MANUAL_LIFT_CAP_MS + L && winchMs + upMs < cfg::MANUAL_LIFT_CAP_MS + L + cfg::LOOP_MS);
    run(pad(), 40); hook = false;
    run(pad(0, 0, 0, B_SELECT | B_START), cfg::RESET_HOLD_MS + 100); run(pad(), 400);
#endif

    puts("menu trims: damaged or out-of-range record = no trim");
    nv[cfg::NV_TUNE_ADDR + 3] ^= 1;
    robot_begin(); run(pad(), cfg::SOFT_START_MS + 100);
    CHECK(robot_status().distTrim == 0 && robot_status().liftTrim == 0);
    { uint8_t bad[4] = {0x7E, 100, 0, 0}; bad[3] = (uint8_t)(bad[0] ^ bad[1] ^ bad[2] ^ 0xFF);
      memcpy(nv + cfg::NV_TUNE_ADDR, bad, 4); }
    robot_begin(); run(pad(), cfg::SOFT_START_MS + 100);
    CHECK(robot_status().distTrim == 0 && robot_status().liftTrim == 0);
    #undef MENU_PRESS
    memset(nv + cfg::NV_TUNE_ADDR, 0, 4);
    robot_begin(); run(pad(), 200);
    run(pad(0, 0, 0, B_SELECT | B_START), cfg::RESET_HOLD_MS + 100); run(pad(), 400);
  }

#if HAS_DISTANCE
  {
    puts("menu trims: the approach releases at APPROACH_TARGET_MM + the distance trim");
    approach::setDistTrim(20);
    run(pad(0, 0, 0, B_SELECT | B_START), cfg::RESET_HOLD_MS + 100); run(pad(), 400);
    float wall = 400;
    auto runW = [&](const Pad& p, int ms) {
      for (int t = 0; t < ms; t += cfg::LOOP_MS) {
        dist = (int16_t)wall; now_ms += cfg::LOOP_MS; robot_step(p, true, now_ms);
        wall -= (motor[0] + motor[1] + motor[2] + motor[3]) / 4 * 680 * cfg::LOOP_MS / 1000.0f;
        if (wall < 5) wall = 5;
      }
    };
    const Pad r3 = pad(0, 0, 0, B_R3);
    runW(r3, 400);
    for (int i = 0; i < 200 && robot_status().approachPhase == approach::APPROACH; i++) runW(r3, 20);
    runW(r3, 200);
    CHECK(robot_status().approachPhase != approach::APPROACH && fabsf(wall - (cfg::APPROACH_TARGET_MM + 20)) <= cfg::APPROACH_TOL_MM + 5);
    runW(pad(), 100); dist = -1;
    approach::setDistTrim(0);
    run(pad(0, 0, 0, B_SELECT | B_START), cfg::RESET_HOLD_MS + 100); run(pad(), 400);
  }
#endif

  // ---- drive locked before lift-off tests ----
  {
    // the simulator's page physics (sim/simulator.html LIFT_OFF, WINCH_MM_S; fw_test.js reads them there)
    const float LIFT_OFF_MM = 20, WINCH_MM_S = 60, OFF_MS = LIFT_OFF_MM / WINCH_MM_S * 1000;
    puts("lift-off: LIFT_LOCKOUT_MS locks the drive before the wheels leave the floor");
    CHECK(cfg::LIFT_LOCKOUT_MS + cfg::LOOP_MS < OFF_MS);
    for (int autoClimb = 0; autoClimb < 2; autoClimb++) {
      run(pad(0, 0, 0, B_SELECT | B_START), cfg::RESET_HOLD_MS + 100); run(pad(), 400);   // fresh match
      run(pad(0, 1), 500); tap(B_L2 | B_R2);
      hook = true; heading = NAN; liftTop = false; barEndSw = false;
      if (autoClimb) tap(B_START);
      float lift = 0; int inAir = 0, wheelsInAir = 0;
      for (int t = 0; t < 1500; t += cfg::LOOP_MS) {
        run(pad(0.5f, 1, 0.3f, autoClimb ? 0 : B_UP), cfg::LOOP_MS);    // the driver keeps the stick pushed
        if (servoS[S_WINCH] > 0) lift += servoS[S_WINCH] * WINCH_MM_S * cfg::LOOP_MS / 1000.0f;
        bool wheels = false;
        for (int i = 0; i < 4; i++) if (motor[i] != 0) wheels = true;
        if (lift > LIFT_OFF_MM) { inAir++; if (wheels) wheelsInAir++; }
      }
      CHECK(inAir > 0 && wheelsInAir == 0);
      run(pad(), 40); hook = false;
      run(pad(0, 0, 0, B_SELECT | B_START), cfg::RESET_HOLD_MS + 100); run(pad(), 400);
    }
  }

  // ---- resume gap tests (restart at any point of a second: never late) ----
  {
    puts("resume gap: after a restart the robot is 0..1 s ahead of the field clock, never behind");
    const int fracs[] = {cfg::LOOP_MS, 500, 1000 - cfg::LOOP_MS};
    for (int k = 0; k < 3; k++) {
      run(pad(0, 0, 0, B_SELECT | B_START), cfg::RESET_HOLD_MS + 100); run(pad(), 400);   // fresh match
      run(pad(0, 1), cfg::LOOP_MS);                          // first input: the field clock starts here
      uint32_t fieldStart = now_ms;
      run(pad(), 60000 - cfg::LOOP_MS + fracs[k]);           // 60 s + frac into the match
      now_ms += cfg::RESUME_GAP_MS;                          // board off exactly as long as measured
      robot_begin(); run(pad(), 400);
      float fieldLeft = cfg::MATCH_S - (now_ms - fieldStart) / 1000.0f;
      float ahead = fieldLeft - robot_status().secondsLeft;  // + = the robot stops early
      CHECK(robot_status().resumed && ahead >= 0 && ahead <= 1.0f + cfg::LOOP_MS / 1000.0f);
      run(pad(), (cfg::MATCH_S - 64) * 1000);                // close to the end, then tick by tick
      while (!robot_status().matchOver && now_ms - fieldStart < cfg::MATCH_S * 1000UL + 2000) run(pad(), cfg::LOOP_MS);
      CHECK(robot_status().matchOver && now_ms - fieldStart <= cfg::MATCH_S * 1000UL && motor[M_FL] == 0);
    }
    run(pad(0, 0, 0, B_SELECT | B_START), cfg::RESET_HOLD_MS + 100); run(pad(), 400);
  }

  // ---- winch stall tests (HAS_POWER_MONITOR) ----
  {
    puts("status screen: row 2 shows stl when the winch stalled, W once in Water");
    Status s = {};
    s.climbMode = true; s.climbPhase = climb::SETTLE; s.lifted = true; s.winchStall = true; s.inWater = true;
    char l[22];
    statusLine(s, 2, l, sizeof l); CHECK(strcmp(l, "climb ON SETTLE stl W") == 0);
    s.winchStall = false; s.climbPhase = climb::TRAVERSE;
    statusLine(s, 2, l, sizeof l); CHECK(strcmp(l, "climb ON TRAV hang W") == 0);
    CHECK(isnan(hal_currentA()) && !hal_barMark() && hal_distance2Mm() == -1);   // test board: nothing fitted yet
    run(pad(0, 0, 0, B_SELECT | B_START), cfg::RESET_HOLD_MS + 100); run(pad(), 400);   // fresh match
    run(pad(0, 1), 500); tap(B_L2 | B_R2);
    hook = true; heading = NAN; liftTop = false; barEndSw = false;
#if HAS_POWER_MONITOR
    puts("winch stall: high current while still on the floor is ignored (the wheels may pull)");
    amps = 3.0f; logClear();
    run(pad(0, 0, 0, B_UP), cfg::LIFT_LOCKOUT_MS - 60);
    CHECK(servoS[S_WINCH] == cfg::WINCH_UP && !robot_status().lifted && !climb::stalled());
    run(pad(0, 0, 0, B_UP), 60 + cfg::WINCH_STALL_MS / 2);
    CHECK(servoS[S_WINCH] == cfg::WINCH_UP && robot_status().lifted && !climb::stalled());
    puts("winch stall: hanging, over WINCH_STALL_A for WINCH_STALL_MS -> winch stops, logged once");
    run(pad(0, 0, 0, B_UP), cfg::WINCH_STALL_MS);
    CHECK(servoS[S_WINCH] == 0 && climb::stalled() && robot_status().winchStall && logHas("climb: winch stalled (3.0 A), stopped"));
    run(pad(0, 0, 0, B_UP), 500);
    CHECK(servoS[S_WINCH] == 0 && logCount("winch stalled") == 1);  // held: stays stopped
    puts("winch stall: a new UP press tries again (and stops again while it is stalled)");
    run(pad(), 40); run(pad(0, 0, 0, B_UP), 40);
    CHECK(servoS[S_WINCH] == cfg::WINCH_UP && !climb::stalled());
    run(pad(0, 0, 0, B_UP), cfg::WINCH_STALL_MS + 40);
    CHECK(servoS[S_WINCH] == 0 && climb::stalled());
    amps = 1.0f; run(pad(), 40); run(pad(0, 0, 0, B_UP), cfg::WINCH_STALL_MS * 2);
    CHECK(servoS[S_WINCH] == cfg::WINCH_UP && !climb::stalled());   // normal current: keeps lifting
    run(pad(), 40);
    puts("winch stall: auto LIFT ends on a stall");
    run(pad(0, 0, 0, B_SELECT | B_START), cfg::RESET_HOLD_MS + 100); run(pad(), 400);
    run(pad(0, 1), 500); tap(B_L2 | B_R2); amps = 0.6f; logClear();
    tap(B_START); run(pad(), cfg::AUTO_SEAT_MS + 800);
    CHECK(climb::phase() == climb::LIFT && servoS[S_WINCH] == cfg::WINCH_UP && robot_status().lifted);
    amps = 3.0f; run(pad(), cfg::WINCH_STALL_MS + 60);
    CHECK(climb::phase() == climb::SETTLE && servoS[S_WINCH] == 0 && logHas("auto-climb: winch stalled, lift done"));
#else
    puts("winch stall: no power monitor, the current is ignored");
    amps = 3.0f;
    run(pad(0, 0, 0, B_UP), cfg::LIFT_LOCKOUT_MS + cfg::WINCH_STALL_MS * 2);
    CHECK(servoS[S_WINCH] == cfg::WINCH_UP && robot_status().lifted && !climb::stalled() && !robot_status().winchStall);
#endif
    amps = NAN; hook = false;
    run(pad(0, 0, 0, B_SELECT | B_START), cfg::RESET_HOLD_MS + 100); run(pad(), 400);
  }

  // ---- bar mark tests (HAS_BAR_MARK) ----
  {
    run(pad(0, 0, 0, B_SELECT | B_START), cfg::RESET_HOLD_MS + 100); run(pad(), 400);   // fresh match
    run(pad(0, 1), 500); tap(B_L2 | B_R2);
    hook = true; heading = NAN; liftTop = false; barEndSw = false; amps = NAN; markV = false;
#if HAS_BAR_MARK
    puts("bar mark: ignored while the robot is on the floor");
    markV = true; run(pad(0, 0, 0, B_RIGHT), 100);
    CHECK(!climb::inWater());
    markV = false; run(pad(0, 0, 0, B_UP), cfg::LIFT_LOCKOUT_MS + 200); run(pad(), 40);
    CHECK(robot_status().lifted);
    puts("bar mark: reached traversing towards the end -> in Water, buzz, logged; by hand it keeps going");
    logClear(); run(pad(0, 0, 0, B_RIGHT), 200);
    markV = true; run(pad(0, 0, 0, B_RIGHT), 40);
    CHECK(climb::inWater() && robot_status().inWater && logHas("climb: bar mark, hook in Water") && rumbleV > 0);
    CHECK(servoS[S_TRAVERSE] == cfg::TRAVERSE_SPEED);
    markV = false; run(pad(0, 0, 0, B_RIGHT), 300); run(pad(), 40);
    CHECK(climb::inWater() && logCount("bar mark") == 1);
    puts("bar mark: crossed again backing off -> back in Land");
    run(pad(0, 0, 0, B_LEFT), 100); markV = true; run(pad(0, 0, 0, B_LEFT), 40);
    CHECK(!climb::inWater() && logHas("climb: bar mark, hook back in Land"));
    markV = false; run(pad(0, 0, 0, B_LEFT), 100); run(pad(), 40);
    puts("bar mark: auto TRAVERSE ends at the mark, not on AUTO_TRAVERSE_MS");
    logClear(); tap(B_START);
    run(pad(), cfg::AUTO_LIFT_MS + cfg::AUTO_SETTLE_MAX_MS + 400);
    CHECK(climb::phase() == climb::TRAVERSE && servoS[S_TRAVERSE] == cfg::TRAVERSE_SPEED);
    markV = true; run(pad(), 40);
    CHECK(climb::phase() == climb::DONE && servoS[S_TRAVERSE] == 0 && climb::inWater() && logHas("auto-climb: done, in Water (bar mark)"));
#else
    puts("bar mark: not fitted, the input is ignored");
    run(pad(0, 0, 0, B_UP), cfg::LIFT_LOCKOUT_MS + 200); run(pad(), 40);
    run(pad(0, 0, 0, B_RIGHT), 100); markV = true; run(pad(0, 0, 0, B_RIGHT), 100);
    CHECK(robot_status().lifted && !climb::inWater() && servoS[S_TRAVERSE] == cfg::TRAVERSE_SPEED && !robot_status().inWater);
#endif
    markV = false; hook = false;
    run(pad(0, 0, 0, B_SELECT | B_START), cfg::RESET_HOLD_MS + 100); run(pad(), 400);
  }

  // ---- second distance sensor tests (HAS_DISTANCE2: square up to the mountain) ----
#if HAS_DISTANCE && HAS_DISTANCE2 && HAS_COLOUR_SENSOR
  {
    run(pad(0, 0, 0, B_SELECT | B_START), cfg::RESET_HOLD_MS + 100); run(pad(), 400);   // fresh match
    // fake world: dL / dR = left / right sensor to the mountain face, sensors 60 mm either
    // side of the centre; mecanum kinematics as in the line tests
    float dL = 0, dR = 0; bool rightDead = false;
    auto runD = [&](const Pad& p, int ms) {
      for (int t = 0; t < ms; t += cfg::LOOP_MS) {
        dist = (int16_t)dL; dist2 = rightDead ? -1 : (int16_t)dR;
        now_ms += cfg::LOOP_MS; robot_step(p, true, now_ms); mech();
        float vf = (motor[M_FL] + motor[M_FR] + motor[M_RL] + motor[M_RR]) / 4 * 680;
        float om = (motor[M_FL] - motor[M_FR] + motor[M_RL] - motor[M_RR]) / 4 * 680 / 198;   // rad/s clockwise
        dL -= (vf + om * 60) * cfg::LOOP_MS / 1000.0f;
        dR -= (vf - om * 60) * cfg::LOOP_MS / 1000.0f;
      }
    };
    auto load2 = [&]() {                               // two oranges in the hopper (target orange)
      mechOn = false; tap(B_R1);
#if HAS_HOPPER_BEAM
      ballIn(BALL_ORANGE); ballIn(BALL_ORANGE);
#else
      for (int i = 0; i < 2; i++) { ball = BALL_ORANGE; run(pad(), 60); ball = BALL_NONE; run(pad(), 60); }
#endif
      tap(B_R1);
      qn = 0; queue[qn++] = BALL_ORANGE; queue[qn++] = BALL_ORANGE; mechOn = true; outOr = outGr = 0;
    };
    const Pad r3 = pad(0, 0, 0, B_R3);
    puts("distance pair: askew robot turns square while it approaches, releases only when square");
    load2(); dL = 300; dR = 270;                       // left side 30 mm further: turn clockwise
    runD(r3, 200);
    CHECK(robot_status().approachPhase == approach::APPROACH && motor[M_FL] > motor[M_FR] + 0.1f);
    float skewAtRelease = 999;
    for (int i = 0; i < 400 && robot_status().approachPhase != approach::RELEASE; i++) runD(r3, cfg::LOOP_MS);
    skewAtRelease = dL - dR;
    CHECK(robot_status().approachPhase == approach::RELEASE && fabsf(skewAtRelease) <= cfg::DIST2_TOL_MM + 1);
    CHECK(fabsf((dL + dR) / 2 - cfg::APPROACH_TARGET_MM) <= cfg::APPROACH_TOL_MM + 5);
    runD(r3, 5000);
    CHECK(outOr == 2 && robot_status().approachPhase == approach::DONE);
    runD(pad(), 100);
    puts("distance pair: at the distance but askew -> turns on the spot, no release yet");
    load2(); dL = 62; dR = 38;
    runD(r3, 100);
    CHECK(robot_status().approachPhase == approach::APPROACH && fabsf(motor[M_FL] + motor[M_FR]) < 0.02f && motor[M_FL] > 0.03f);   // (still ramping up)
    runD(r3, 5000);
    CHECK(outOr == 2 && fabsf(dL - dR) <= cfg::DIST2_TOL_MM + 1);
    runD(pad(), 100);
    puts("distance pair: one sensor looks past the mountain's edge -> no turning, nearer reading");
    load2(); dL = 200; dR = 200 + cfg::DIST2_MAX_SKEW_MM + 100;
    runD(r3, 300);
    CHECK(robot_status().approachPhase == approach::APPROACH && fabsf(motor[M_FL] - motor[M_FR]) < 0.02f && motor[M_FL] > 0.1f);
    runD(pad(), 100);
    puts("distance pair: second sensor dead -> approaches on the first alone");
    load2(); rightDead = true; dL = 250; dR = 300;
    runD(r3, 5000);
    CHECK(outOr == 2 && robot_status().approachPhase == approach::DONE && fabsf(dL - cfg::APPROACH_TARGET_MM) <= cfg::APPROACH_TOL_MM + 5);
    runD(pad(), 100);
    rightDead = false; dist = -1; dist2 = -1; mechOn = false; qn = 0;
    run(pad(0, 0, 0, B_SELECT | B_START), cfg::RESET_HOLD_MS + 100); run(pad(), 400);
  }
#else
  {
    puts("distance pair: second sensor not fitted (or no first sensor): its reading is ignored");
    run(pad(0, 0, 0, B_SELECT | B_START), cfg::RESET_HOLD_MS + 100); run(pad(), 400);
    dist2 = 50; run(pad(0, 0, 0, B_R3), 200);
    CHECK(NO_TARGET_OK());
    run(pad(), 100); dist2 = -1;
    run(pad(0, 0, 0, B_SELECT | B_START), cfg::RESET_HOLD_MS + 100); run(pad(), 400);
  }
#endif

  printf(fails ? "\n%d check(s) FAILED\n" : "\nall checks passed\n", fails);
  return fails ? 1 : 0;
}
