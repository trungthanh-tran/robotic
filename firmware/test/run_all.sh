#!/bin/bash
# Every check in one command: the host test for each build option alone and
# together, then the simulator's test. One line per build; exits non-zero on
# any failed check, compiler error or warning (-Werror).
#   bash firmware/test/run_all.sh            (from anywhere; Git Bash on Windows works)
#   bash firmware/test/run_all.sh --boards   (also the board compile check, compile_boards.sh)
cd "$(dirname "$0")" || exit 2
TEST="$(pwd)"
TMP="${TMPDIR:-${TEMP:-/tmp}}/robot_tests_$$"
mkdir -p "$TMP"
trap 'rm -rf "$TMP"' EXIT
SRC="../robot/src/hal/hal.cpp $(find ../robot/src/core ../robot/src/features -name '*.cpp')"
failed=0

# host <name> <flags>: build host_test.cpp with the flags, run it
host() {
  local name="$1" flags="$2" exe="$TMP/host_test.exe" log="$TMP/host.log"
  if ! g++ -std=c++11 -Wall -Wextra -Werror $flags host_test.cpp $SRC -o "$exe" > "$log" 2>&1; then
    printf 'FAIL  host %-28s compile error or warning\n' "$name"; sed 's/^/      /' "$log" | head -30; failed=1; return
  fi
  if "$exe" > "$log" 2>&1; then
    printf 'ok    host %-28s %s\n' "$name" "$(tail -n 1 "$log")"
  else
    printf 'FAIL  host %-28s %s\n' "$name" "$(tail -n 1 "$log")"; grep "FAIL" "$log" | sed 's/^/      /' | head -30; failed=1
  fi
}

host "default"                ""
for f in HAS_HOPPER_BEAM HAS_IMU HAS_DISTANCE HAS_LINE_SENSORS HAS_BATTERY_SENSE HAS_DISPLAY HAS_LIFT_LIMIT HAS_TRAVERSE_END HAS_DISTANCE2 HAS_POWER_MONITOR HAS_BAR_MARK HAS_CHUTE_TILT LOG_BALL_PASS LOG_COLOUR_RAW; do
  host "$f=1" "-D$f=1"
done
host "HAS_COLOUR_SENSOR=0"    "-DHAS_COLOUR_SENSOR=0"
host "HAS_HOOK_SWITCH=0"      "-DHAS_HOOK_SWITCH=0"
host "HAS_MECANUM=0"          "-DHAS_MECANUM=0"
host "no hook, climb switches" "-DHAS_HOOK_SWITCH=0 -DHAS_LIFT_LIMIT=1 -DHAS_TRAVERSE_END=1"
host "no colour sensor, beam" "-DHAS_COLOUR_SENSOR=0 -DHAS_HOPPER_BEAM=1"
host "two distance sensors"   "-DHAS_DISTANCE=1 -DHAS_DISTANCE2=1"
host "everything on"          "-DHAS_HOPPER_BEAM=1 -DHAS_IMU=1 -DHAS_DISTANCE=1 -DHAS_LINE_SENSORS=1 -DHAS_BATTERY_SENSE=1 -DHAS_DISPLAY=1 -DHAS_LIFT_LIMIT=1 -DHAS_TRAVERSE_END=1 -DHAS_DISTANCE2=1 -DHAS_POWER_MONITOR=1 -DHAS_BAR_MARK=1 -DHAS_CHUTE_TILT=1 -DLOG_BALL_PASS=1 -DLOG_COLOUR_RAW=1"

# simulator: rebuild index.html from simulator.html, then run its test
cd ../../sim || exit 2
if node build.js > "$TMP/sim.log" 2>&1 && node test/fw_test.js >> "$TMP/sim.log" 2>&1; then
  printf 'ok    sim  %-28s %s\n' "fw_test.js" "$(tail -n 1 "$TMP/sim.log")"
else
  printf 'FAIL  sim  %-28s %s\n' "fw_test.js" "$(tail -n 1 "$TMP/sim.log")"; grep "FAIL\|Error" "$TMP/sim.log" | sed 's/^/      /' | head -30; failed=1
fi
# the page in plain Node, one autopilot match (keeps sim/test/tune working)
if node test/tune/smoke.js > "$TMP/tune.log" 2>&1; then
  printf 'ok    sim  %-28s %s\n' "tune/smoke.js" "$(tail -n 1 "$TMP/tune.log")"
else
  printf 'FAIL  sim  %-28s %s\n' "tune/smoke.js" "$(tail -n 1 "$TMP/tune.log")"; grep "FAIL\|Error" "$TMP/tune.log" | sed 's/^/      /' | head -30; failed=1
fi

if [ "$1" = "--boards" ]; then
  bash "$TEST/compile_boards.sh" || failed=1
fi
[ $failed = 0 ] && echo "ALL PASSED" || echo "SOMETHING FAILED"
exit $failed
