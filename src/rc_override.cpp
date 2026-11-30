#include "rc_override.h"
#include "driver/gpio.h"
#include "soc/gpio_struct.h"

constexpr uint8_t PIN_DATA = 32;
constexpr uint8_t PIN_CLOCK = 33;
constexpr uint32_t DATA_MASK = 1UL << (PIN_DATA - 32);  // GPIO 32..39 live in the "1" registers
constexpr uint32_t CLOCK_MASK = 1UL << (PIN_CLOCK - 32);
constexpr uint32_t CLOCK_HZ = 48000;
constexpr uint32_t FIRST_BIT_US = 8;  // ISR entry to the first data change

static uint32_t bitCycles;       // CPU cycles per clock period
static uint32_t firstBitCycles;

static volatile uint32_t txFrame = 0;
static volatile uint32_t txCoastFrame = 0;  // txFrame without FORWARD/BACK
static volatile uint32_t framesLeft = 0;
static volatile bool soloMode = false;

static volatile uint8_t pulseOn = 0;
static volatile uint8_t pulsePeriod = 0;
static volatile uint8_t pulsePhase = 0;

static volatile uint32_t framesDriven = 0;
static volatile uint32_t framesWrong = 0;
static volatile uint32_t wrongBitMask = 0;
static volatile uint32_t lastSent = 0;
static volatile uint32_t lastRead = 0;
static volatile uint32_t framesCoasted = 0;

static inline void IRAM_ATTR waitUntil(uint32_t start, uint32_t cycles) {
  while ((uint32_t)(xthal_get_ccount() - start) < cycles) {
  }
}

// Runs on the first rising clock edge of a frame and stays here for the whole
// frame (about 0.45 ms), timing every data bit from that edge.
static void IRAM_ATTR onClockRise() {
  uint32_t t0 = xthal_get_ccount();
  uint32_t pins = GPIO.in1.val;
  uint32_t frame;

  if (soloMode) {
    if (!(pins & CLOCK_MASK)) return;  // a noise spike is already over by now
    frame = framesLeft ? txFrame : buildFrame(0);
  } else {
    // A real frame starts with data already high. Motor noise does not.
    if (!framesLeft || (pins & (CLOCK_MASK | DATA_MASK)) != (CLOCK_MASK | DATA_MASK)) return;
    frame = txFrame;
  }

  if (framesLeft) {
    framesLeft = framesLeft - 1;
    if (pulsePeriod) {
      if (pulsePhase >= pulseOn && txCoastFrame != txFrame) {
        frame = txCoastFrame;
        framesCoasted = framesCoasted + 1;
      }
      pulsePhase = pulsePhase + 1;
      if (pulsePhase >= pulsePeriod) pulsePhase = 0;
    }
  }

  uint32_t readback = 0;
  GPIO.out1_w1ts.val = DATA_MASK;
  GPIO.enable1_w1ts.val = DATA_MASK;

  // Each bit goes out just before the falling clock edge, like the receiver's.
  // The pin is read first, which gives the previous bit as the motor chip saw it.
  uint32_t offset = firstBitCycles;
  for (int8_t i = FRAME_BITS - 2; i >= 0; i--) {
    waitUntil(t0, offset);
    readback = (readback << 1) | (GPIO.in1.val & DATA_MASK);
    if (frame & (1UL << i)) {
      GPIO.out1_w1ts.val = DATA_MASK;
    } else {
      GPIO.out1_w1tc.val = DATA_MASK;
    }
    offset += bitCycles;
  }
  waitUntil(t0, offset);
  readback = (readback << 1) | (GPIO.in1.val & DATA_MASK);

  if (!soloMode) GPIO.enable1_w1tc.val = DATA_MASK;

  lastRead = readback;
  lastSent = frame;
  if (readback != frame) {
    framesWrong = framesWrong + 1;
    wrongBitMask |= readback ^ frame;
  }
  framesDriven = framesDriven + 1;

  // Drop the other 21 clock edges of this frame, or the ISR would fire again.
  GPIO.status1_w1tc.val = CLOCK_MASK;
}

void overrideBegin() {
  uint32_t cyclesPerUs = getCpuFrequencyMhz();
  bitCycles = cyclesPerUs * 1000000UL / CLOCK_HZ;
  firstBitCycles = cyclesPerUs * FIRST_BIT_US;

  pinMode(PIN_CLOCK, INPUT);
  pinMode(PIN_DATA, OUTPUT);
  GPIO.enable1_w1tc.val = DATA_MASK;
  overrideSetMaxDrive(true);
  attachInterrupt(digitalPinToInterrupt(PIN_CLOCK), onClockRise, RISING);
}

void overrideEnd() {
  framesLeft = 0;
  detachInterrupt(digitalPinToInterrupt(PIN_CLOCK));
  GPIO.enable1_w1tc.val = DATA_MASK;
}

void overrideSetCommand(uint8_t cmd, uint8_t extra) {
  static uint8_t lastDirection = 0;
  static uint32_t lastDirectionMs = 0;

  uint8_t direction = cmd & (CMD_FORWARD | CMD_BACK);
  if (direction == CMD_FORWARD || direction == CMD_BACK) {
    bool reversing = lastDirection && direction != lastDirection;
    if (reversing && millis() - lastDirectionMs < OVERRIDE_REVERSAL_GAP_MS) {
      cmd &= ~(CMD_FORWARD | CMD_BACK);
    } else {
      lastDirection = direction;
      lastDirectionMs = millis();
    }
  }

  if (cmd == 0 && extra == 0) {
    framesLeft = 0;
    return;
  }
  txCoastFrame = buildFrame(cmd & ~(CMD_FORWARD | CMD_BACK), extra);
  txFrame = buildFrame(cmd, extra);
  framesLeft = OVERRIDE_HOLD_FRAMES;
}

bool overrideIsActive() { return framesLeft != 0; }

void overrideSetPulse(uint8_t on, uint8_t period) {
  noInterrupts();
  pulseOn = on;
  pulsePeriod = (period > 0 && on < period) ? period : 0;
  pulsePhase = 0;
  interrupts();
}

void overrideSetMaxDrive(bool maxDrive) {
  gpio_set_drive_capability((gpio_num_t)PIN_DATA, maxDrive ? GPIO_DRIVE_CAP_3 : GPIO_DRIVE_CAP_2);
}

void overrideSetSolo(bool solo) { soloMode = solo; }

OverrideStats overrideTakeStats() {
  noInterrupts();
  OverrideStats stats = {framesDriven, framesWrong, wrongBitMask, lastSent, lastRead, framesCoasted};
  framesCoasted = 0;
  framesDriven = 0;
  framesWrong = 0;
  wrongBitMask = 0;
  interrupts();
  return stats;
}
