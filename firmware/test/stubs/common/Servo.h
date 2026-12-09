#pragma once
// Stand-in header for the compile check (firmware/test/compile_boards.sh): only the
// types and calls the firmware uses, no real code. Not the real library.
struct Servo{ void attach(int){} void writeMicroseconds(int){} };
