#pragma once
// Stand-in header for the compile check (firmware/test/compile_boards.sh): only the
// types and calls the firmware uses, no real code. Not the real library.
#include <stdint.h>
#include <math.h>
#define F(x) x
#define A0 54
#define OUTPUT 1
#define INPUT 0
#define INPUT_PULLUP 2
#define HIGH 1
#define LOW 0
extern uint8_t MCUSR;
#define BORF 2
#define WDRF 3
#define EXTRF 1
unsigned long millis();
unsigned long micros();
void delay(unsigned long);
void pinMode(uint8_t, uint8_t);
void digitalWrite(uint8_t, uint8_t);
int digitalRead(uint8_t);
int analogRead(uint8_t);
void analogWrite(uint8_t, int);
struct SerialT {
  void begin(long);
  void print(const char*); void print(int); void print(unsigned); void print(long); void print(unsigned long); void print(double, int = 2);
  void println(const char* = ""); void println(int); void println(unsigned); void println(long); void println(unsigned long); void println(double, int = 2);
};
extern SerialT Serial;
#define PROGMEM
#define pgm_read_byte(p) (*(const uint8_t*)(p))
