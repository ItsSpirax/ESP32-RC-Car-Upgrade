// Takes over the data line between the car's receiver and motor chips.
// GPIO32 = data, GPIO33 = clock (never driven), GND shared with the car.
//
// The receiver keeps sending its frames; while a command is active the ESP32
// overwrites the data bits in step with the receiver's clock. With no command
// the pin is released and the stock remote works as before.

#pragma once
#include <Arduino.h>
#include "rc_frame.h"

// A command lasts this many frames (0.3 s) unless it is repeated. The countdown
// runs in the interrupt, so the car stops even if the main loop hangs.
constexpr uint32_t OVERRIDE_HOLD_FRAMES = 15;

// Going straight from FORWARD to BACK (or the other way) browns out an ESP32
// that shares the car's battery, so the car coasts this long in between.
constexpr uint32_t OVERRIDE_REVERSAL_GAP_MS = 600;

struct OverrideStats {
  uint32_t framesDriven;
  uint32_t framesWrong;    // frames where the pin did not read back what was sent
  uint32_t wrongBitMask;
  uint32_t lastSent;
  uint32_t lastRead;
  uint32_t framesCoasted;  // frames where speed pulsing left FORWARD/BACK out
};

void overrideBegin();
void overrideEnd();

// CMD_* bits; 0 releases the line.
void overrideSetCommand(uint8_t cmd, uint8_t extra = 0);
bool overrideIsActive();

// Speed control: FORWARD/BACK go out on `on` of every `period` frames, steering
// on all of them. period 0 = full speed.
void overrideSetPulse(uint8_t on, uint8_t period);

// The motor chip ignores the frames at the default pin drive strength, so
// overrideBegin() selects the maximum. This is here for bench tests.
void overrideSetMaxDrive(bool maxDrive);

// For a cut data trace: send every frame (idle when there is no command) and
// never release the line.
void overrideSetSolo(bool solo);

// Counters since the previous call.
OverrideStats overrideTakeStats();
