// Host unit tests for the robot logic (every feature), using a fake HAL.
// Build and run from firmware/test:
//   g++ -std=c++11 -Wall -Wextra host_test.cpp $(find ../robot/src/core ../robot/src/features -name '*.cpp') -o host_test && ./host_test
#include <cstdio>
#include <cmath>
#include <cstring>
#include "../robot/src/core/robot.h"
#include "../robot/config.h"

// ---- fake HAL ----------------------------------------------------------
static uint32_t now_ms;
static float motor[4], servoA[5], servoS[5];
static Ball ball = BALL_NONE;      // what the throat sensor sees
static bool hook, mechOn;          // mechOn: simulate the hopper below
// tiny hopper model: gate open + roller reversed feeds the front ball to the
// sensor; after 60 ms a reversed roller pushes it out, a forward roller pulls
// it back to the end of the queue.
static Ball queue[16]; static int qn, outOr, outGr, throatMs;
static void mech() {
  if (!mechOn) return;
  if (ball == BALL_NONE) {
    if (servoA[S_GATE] > 35 && servoS[S_INTAKE] < -0.1f && qn) { ball = queue[0]; for (int i = 1; i < qn; i++) queue[i-1] = queue[i]; qn--; throatMs = 0; }
    return;
  }
  throatMs += cfg::LOOP_MS;
  if (throatMs < 60) return;
  if (servoS[S_INTAKE] < -0.1f) { (ball == BALL_ORANGE ? outOr : outGr)++; ball = BALL_NONE; }
  else if (servoS[S_INTAKE] > 0.1f) { queue[qn++] = ball; ball = BALL_NONE; }
}
void     hal_begin() {}
uint32_t hal_millis() { return now_ms; }
bool     hal_readPad(Pad&) { return true; }
void     hal_rumble(uint8_t) {}
void     hal_motor(Motor m, float p) { motor[m] = p; }
void     hal_servoAngle(ServoCh s, float d) { servoA[s] = d; }
void     hal_servoSpeed(ServoCh s, float v) { servoS[s] = v; }
Ball     hal_ballColour() { return ball; }
bool     hal_hookSwitch() { return hook; }
float    hal_batteryVolts() { return -1; }
void     hal_log(const char* m) { printf("    [log] %s\n", m); }
static uint8_t nv[64];             // fake EEPROM: survives robot_begin()
static int nvWrites;
bool     hal_nvRead(uint16_t a, uint8_t* b, uint8_t n) { memcpy(b, nv + a, n); return true; }
void     hal_nvWrite(uint16_t a, const uint8_t* b, uint8_t n) { for (int i = 0; i < n; i++) if (nv[a + i] != b[i]) { nv[a + i] = b[i]; nvWrites++; } }

static int fails;
#define CHECK(c) do { if (!(c)) { printf("  FAIL line %d: %s\n", __LINE__, #c); fails++; } } while (0)

static Pad pad(float lx = 0, float ly = 0, float rx = 0, uint16_t held = 0) { return Pad{lx, ly, rx, held}; }
static void run(const Pad& p, int ms, bool ok = true) {
  for (int t = 0; t < ms; t += cfg::LOOP_MS) { now_ms += cfg::LOOP_MS; robot_step(p, ok, now_ms); mech(); }
}
static void tap(uint16_t b) { run(pad(0, 0, 0, b), 40); run(pad(), 40); }

int main() {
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
  run(pad(1, 0), 1000);                              // strafe right
  CHECK(motor[M_FL] > 0.9f && motor[M_FR] < -0.9f && motor[M_RL] < -0.9f && motor[M_RR] > 0.9f);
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

  puts("intake: colour sorting at the intake");
  tap(B_R1);                                         // intake on, target orange
  CHECK(servoS[S_INTAKE] == cfg::INTAKE_IN);
  ball = BALL_ORANGE; run(pad(), 60); ball = BALL_NONE; run(pad(), 60);
  CHECK(robot_status().hopper == 1 && robot_status().nOrange == 1);
  ball = BALL_GREEN; run(pad(), 60);
  CHECK(servoS[S_INTAKE] == cfg::INTAKE_REJECT);     // spit wrong colour
  ball = BALL_NONE; run(pad(), 400);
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
  CHECK(servoS[S_WINCH] == 0);                        // not on the bar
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
  CHECK(nvWrites <= 2 * cfg::MATCH_S + 6);           // 2 changed bytes per second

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

  printf(fails ? "\n%d check(s) FAILED\n" : "\nall checks passed\n", fails);
  return fails ? 1 : 0;
}
