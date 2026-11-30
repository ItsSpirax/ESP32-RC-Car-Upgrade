// Bench test firmware: drives the override engine from serial keys.
//
//   w a s d    forward, left, back, right        q e z c    the diagonals
//   b          brake (forward + back)            space, x   release
//   2 / 3      default / maximum pin drive       n          solo mode (reset to leave)
//
// A key lasts 0.3 s. Hold it down (key repeat) to keep going.

#include <Arduino.h>
#include "rc_override.h"

constexpr uint8_t CMD_NONE = 0xFF;

uint8_t commandForKey(char key) {
  switch (tolower(key)) {
    case 'w': return CMD_FORWARD;
    case 's': return CMD_BACK;
    case 'a': return CMD_LEFT;
    case 'd': return CMD_RIGHT;
    case 'q': return CMD_FORWARD | CMD_LEFT;
    case 'e': return CMD_FORWARD | CMD_RIGHT;
    case 'z': return CMD_BACK | CMD_LEFT;
    case 'c': return CMD_BACK | CMD_RIGHT;
    case 'b': return CMD_FORWARD | CMD_BACK;
    case ' ':
    case 'x': return 0;
  }
  return CMD_NONE;
}

void setup() {
  Serial.begin(115200);
  overrideBegin();
  Serial.println("OVERRIDE_READY  w/s = forward/back, a/d = left/right,");
  Serial.println("  q/e = forward-left/right, z/c = back-left/right, b = brake, space = release");
}

void loop() {
  static uint32_t lastStatusMs = 0;

  while (Serial.available()) {
    char key = Serial.read();
    if (key == '2' || key == '3') {
      overrideSetMaxDrive(key == '3');
      Serial.printf("drive strength %c\n", key);
      continue;
    }
    if (key == 'n') {
      overrideSetSolo(true);
      Serial.println("solo mode on (reset to leave)");
      continue;
    }
    uint8_t cmd = commandForKey(key);
    if (cmd != CMD_NONE) overrideSetCommand(cmd);
  }

  if (millis() - lastStatusMs >= 1000) {
    lastStatusMs = millis();
    OverrideStats s = overrideTakeStats();
    Serial.printf("driven=%lu wrong=%lu mask=%06lX sent=%06lX read=%06lX\n",
                  (unsigned long)s.framesDriven, (unsigned long)s.framesWrong,
                  (unsigned long)s.wrongBitMask, (unsigned long)s.lastSent,
                  (unsigned long)s.lastRead);
  }
}
