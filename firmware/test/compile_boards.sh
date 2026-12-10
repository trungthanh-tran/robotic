#!/bin/bash
# Compile check of the whole firmware (robot.ino + every .cpp under src/) for
# each board, against the minimal stand-in headers in firmware/test/stubs/
# (not the real Arduino core or libraries: types and calls only, nothing runs).
# Catches what the host test cannot: board files, drivers, #if branches.
#   bash firmware/test/compile_boards.sh        (from anywhere; Git Bash on Windows works)
# Prints one line per build, exits non-zero on any error or warning.
cd "$(dirname "$0")" || exit 2
STUBS="$(pwd)/stubs"
ROBOT="$(cd ../robot && pwd)"
TMP="${TMPDIR:-${TEMP:-/tmp}}/robot_compile_$$"
mkdir -p "$TMP"
trap 'rm -rf "$TMP"' EXIT

ALL_ON="-DHAS_HOPPER_BEAM=1 -DHAS_IMU=1 -DHAS_DISTANCE=1 -DHAS_LINE_SENSORS=1 -DHAS_BATTERY_SENSE=1 -DHAS_DISPLAY=1 -DHAS_LIFT_LIMIT=1 -DHAS_TRAVERSE_END=1 -DHAS_DISTANCE2=1 -DHAS_POWER_MONITOR=1 -DHAS_BAR_MARK=1 -DLOG_BALL_PASS=1 -DLOG_COLOUR_RAW=1"
ALL_OFF="-DHAS_COLOUR_SENSOR=0 -DHAS_HOOK_SWITCH=0"
failed=0

# build <name> <board flags and stub dirs> <feature flags>
build() {
  local name="$1" board="$2" flags="$3" log="$TMP/build.log" ok=1
  : > "$log"
  cp "$ROBOT/robot.ino" "$TMP/robot_ino.cpp"
  for f in "$TMP/robot_ino.cpp" $(find "$ROBOT/src" -name '*.cpp'); do
    g++ -std=c++11 -Wall -Wextra -Werror -fsyntax-only -DARDUINO $board $flags -I"$ROBOT" "$f" >> "$log" 2>&1 || ok=0
  done
  if [ $ok = 1 ]; then
    printf 'ok    %s\n' "$name"
  else
    printf 'FAIL  %s\n' "$name"; sed 's/^/      /' "$log" | head -40; failed=1
  fi
}

MEGA="-DBOARD=1 -I$STUBS/mega -I$STUBS/common"
ESP="-DBOARD=2 -DARDUINO_ARCH_ESP32 -DESP32 -I$STUBS/esp32 -I$STUBS/common"
build "mega (default config)"     "$MEGA" ""
build "mega (every option on)"    "$MEGA" "$ALL_ON"
build "mega (no colour, no hook)" "$MEGA" "$ALL_OFF"
build "thingbot (default config)"     "$ESP" ""
build "thingbot (every option on)"    "$ESP" "$ALL_ON"
build "thingbot (no colour, no hook)" "$ESP" "$ALL_OFF"
exit $failed
