// Continuous sniffer: decodes every frame on the receiver -> motor-chip lines and
// streams changes over serial. Listen-only; the pins are never driven.
//
//   F,<ms>,<nbits>,<bits>            a frame that differs from the previous one
//   S,<ms>,<frames>,<noise>,<data>,<clock>,<pullup>,<pulldown>,<minGapUs>,<maxGapUs>
//                                    once a second: counts since the last S line, idle
//                                    line levels, data-line level with the internal
//                                    pull-up / pull-down applied ('-' = not tested)

#include <Arduino.h>
#include "soc/gpio_struct.h"

constexpr uint8_t PIN_DATA = 32;
constexpr uint8_t PIN_CLOCK = 33;
constexpr uint32_t FRAME_GAP_US = 200;  // longer than this between clock edges ends a frame
constexpr uint8_t QUEUE_SIZE = 32;

struct Frame {
  uint32_t startUs;
  uint32_t bits;
  uint8_t count;
};

volatile Frame queue[QUEUE_SIZE];
volatile uint8_t queueHead = 0, queueTail = 0;
volatile uint32_t curBits = 0, curStartUs = 0, lastEdgeUs = 0;
volatile uint8_t curCount = 0;

void IRAM_ATTR pushCurrent() {
  uint8_t next = (queueHead + 1) % QUEUE_SIZE;
  if (next != queueTail) {
    queue[queueHead].startUs = curStartUs;
    queue[queueHead].bits = curBits;
    queue[queueHead].count = curCount;
    queueHead = next;
  }
  curCount = 0;
  curBits = 0;
}

void IRAM_ATTR onClockRise() {
  uint32_t data = GPIO.in1.val & 1;  // GPIO32, sampled before anything else
  uint32_t now = micros();
  if (curCount && (uint32_t)(now - lastEdgeUs) > FRAME_GAP_US) pushCurrent();
  if (curCount == 0) curStartUs = now;
  if (curCount < 32) {
    curBits = (curBits << 1) | data;
    curCount++;
  }
  lastEdgeUs = now;
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_DATA, INPUT);
  pinMode(PIN_CLOCK, INPUT);
  attachInterrupt(digitalPinToInterrupt(PIN_CLOCK), onClockRise, RISING);
  Serial.println("STREAM_READY");
}

void loop() {
  static uint32_t lastBits = 0xFFFFFFFF, lastFrameStartUs = 0, lastStatusMs = 0;
  static uint8_t lastCount = 0;
  static uint32_t frames = 0, noise = 0, minGap = 0xFFFFFFFF, maxGap = 0;

  // Close a frame that has gone quiet.
  noInterrupts();
  if (curCount && (uint32_t)(micros() - lastEdgeUs) > 1000) pushCurrent();
  interrupts();

  while (queueTail != queueHead) {
    Frame f;
    f.startUs = queue[queueTail].startUs;
    f.bits = queue[queueTail].bits;
    f.count = queue[queueTail].count;
    queueTail = (queueTail + 1) % QUEUE_SIZE;

    if (f.count < 10) {  // stray edges, e.g. motor noise
      noise++;
      continue;
    }
    if (frames > 0 || lastFrameStartUs != 0) {
      uint32_t gap = f.startUs - lastFrameStartUs;
      if (gap < minGap) minGap = gap;
      if (gap > maxGap) maxGap = gap;
    }
    lastFrameStartUs = f.startUs;
    frames++;

    if (f.bits != lastBits || f.count != lastCount) {
      lastBits = f.bits;
      lastCount = f.count;
      char text[33];
      for (uint8_t i = 0; i < f.count; i++) {
        text[i] = (f.bits >> (f.count - 1 - i)) & 1 ? '1' : '0';
      }
      text[f.count] = 0;
      Serial.printf("F,%lu,%u,%s\n", (unsigned long)millis(), f.count, text);
    }
  }

  if (millis() - lastStatusMs >= 1000) {
    // Only test the data line's pulls well clear of a frame.
    uint32_t quiet = micros() - lastEdgeUs;
    bool silent = quiet > 100000;
    if (silent || (quiet > 3000 && quiet < 12000)) {
      lastStatusMs = millis();
      uint8_t dataLevel = digitalRead(PIN_DATA), clockLevel = digitalRead(PIN_CLOCK);
      pinMode(PIN_DATA, INPUT_PULLUP);
      delayMicroseconds(100);
      uint8_t withPullUp = digitalRead(PIN_DATA);
      pinMode(PIN_DATA, INPUT_PULLDOWN);
      delayMicroseconds(100);
      uint8_t withPullDown = digitalRead(PIN_DATA);
      pinMode(PIN_DATA, INPUT);

      Serial.printf("S,%lu,%lu,%lu,%u,%u,%u,%u,%lu,%lu\n", (unsigned long)millis(),
                    (unsigned long)frames, (unsigned long)noise, dataLevel, clockLevel,
                    withPullUp, withPullDown,
                    (unsigned long)(frames > 1 ? minGap : 0), (unsigned long)maxGap);
      frames = 0;
      noise = 0;
      minGap = 0xFFFFFFFF;
      maxGap = 0;
    }
  }
}
