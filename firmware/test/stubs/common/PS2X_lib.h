#pragma once
// Stand-in header for the compile check (firmware/test/compile_boards.sh): only the
// types and calls the firmware uses, no real code. Not the real library.
#include <stdint.h>
#define PSB_SELECT 0x0001
#define PSB_START 0x0008
#define PSB_PAD_UP 0x0010
#define PSB_PAD_RIGHT 0x0020
#define PSB_PAD_DOWN 0x0040
#define PSB_PAD_LEFT 0x0080
#define PSB_L2 0x0100
#define PSB_R2 0x0200
#define PSB_L1 0x0400
#define PSB_R1 0x0800
#define PSB_TRIANGLE 0x1000
#define PSB_CIRCLE 0x2000
#define PSB_CROSS 0x4000
#define PSB_SQUARE 0x8000
#define PSS_RX 5
#define PSS_RY 6
#define PSS_LX 7
#define PSS_LY 8
struct PS2X{ uint8_t config_gamepad(uint8_t,uint8_t,uint8_t,uint8_t,bool,bool){return 0;} bool read_gamepad(bool,uint8_t){return true;} bool Button(uint16_t){return false;} uint8_t Analog(uint8_t){return 128;} };
#define PSB_L3 0x0002
#define PSB_R3 0x0004
