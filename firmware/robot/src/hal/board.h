// board.h - the Board interface. One class per kind of board implements it.
//
// Three ways to support a new board (any Arduino, any ThingBot version):
//   1. Plain pins       -> a PinTableBoard with your pin numbers (boards/mega.cpp)
//   2. Mostly plain     -> subclass PinTableBoard, override what differs
//                          (e.g. motors through a vendor library)
//   3. Own library/code -> subclass Board and implement every function
//                          (boards/custom.cpp is a template)
// Then pick it in config.h. Exactly one board file must define board().
//
// Units every board must follow (the robot logic relies on them):
//   motor power -1..1 (+ = wheel drives the robot forward, after MOTOR_INVERT)
//   servo angle 0..180 degrees, 360-degree servo speed -1..1 (0 = stop)
//   pad: sticks -1..1, ly = +1 when pushed forward, buttons as Btn bits
#pragma once
#include <math.h>
#include "hal.h"

class Board {
public:
  virtual ~Board() {}
  virtual const char* name() const = 0;
  virtual void     begin() = 0;
  virtual uint32_t millis() = 0;
  virtual bool     readPad(Pad& p) = 0;
  virtual void     motor(Motor m, float power) = 0;
  virtual void     servoAngle(ServoCh s, float deg) = 0;
  virtual void     servoSpeed(ServoCh s, float speed) = 0;
  virtual void     log(const char* msg) = 0;
  // optional parts: the defaults mean "not fitted"
  virtual void     rumble(uint8_t) {}
  virtual Ball     ballColour() { return BALL_NONE; }
  virtual bool     colourRaw(ColourRaw&) { return false; }   // raw values behind the last ballColour() (calibration log)
  virtual bool     colourOk() { return true; }               // colour sensor healthy (false: lost, intake falls back to timed release)
  virtual bool     hookSwitch() { return false; }
  virtual bool     hopperBeam() { return false; }
  virtual float    batteryVolts() { return -1; }
  virtual float    headingDeg() { return NAN; }
  virtual int16_t  distanceMm() { return -1; }
  virtual uint8_t  lineSensors() { return 0; }       // bit0 = left sees the line, bit1 = right
  virtual int16_t  distance2Mm() { return -1; }      // second front distance sensor, right of the first (HAS_DISTANCE2)
  virtual float    currentA() { return NAN; }        // total current, A (power monitor, HAS_POWER_MONITOR)
  virtual bool     barMark() { return false; }       // hook sensor over the tape mark on the bar (HAS_BAR_MARK)
  virtual void     display(uint8_t /*row 0..3*/, const char* /*text, up to 21 chars*/) {}   // status screen
  virtual bool     menuButton() { return false; }    // on-board push button for the settings menu, true = held
  virtual bool     liftLimit() { return false; }     // top-of-lift switch, true = closed (winch at the top)
  virtual bool     traverseEnd() { return false; }   // bar-end switch, true = closed (far end of the bar)
  virtual bool     nvRead(uint16_t, uint8_t*, uint8_t) { return false; }
  virtual void     nvWrite(uint16_t, const uint8_t*, uint8_t) {}
};

Board& board();   // the board selected in config.h (defined in its board file)
