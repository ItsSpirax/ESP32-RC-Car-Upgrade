// The 22-bit frame the car's receiver chip sends to its motor chip.
//
//   1111 0 | 7 Manchester bits (0 = "01", 1 = "10") | parity | 0 0
//   data bits, first to last: x x x RIGHT LEFT BACK FORWARD
//   parity = XOR of the data bits

#pragma once
#include <Arduino.h>

constexpr uint8_t FRAME_BITS = 22;

constexpr uint8_t CMD_FORWARD = 1;
constexpr uint8_t CMD_BACK = 2;
constexpr uint8_t CMD_LEFT = 4;
constexpr uint8_t CMD_RIGHT = 8;

// `extra` fills the three leading data bits, which the stock remote never sets.
inline uint32_t buildFrame(uint8_t cmd, uint8_t extra = 0) {
  if ((cmd & CMD_LEFT) && (cmd & CMD_RIGHT)) cmd &= ~(CMD_LEFT | CMD_RIGHT);

  const bool data[7] = {
      (extra & 4) != 0,
      (extra & 2) != 0,
      (extra & 1) != 0,
      (cmd & CMD_RIGHT) != 0,
      (cmd & CMD_LEFT) != 0,
      (cmd & CMD_BACK) != 0,
      (cmd & CMD_FORWARD) != 0,
  };

  uint32_t frame = 0b11110;
  bool parity = false;
  for (bool bit : data) {
    frame = (frame << 2) | (bit ? 0b10 : 0b01);
    parity ^= bit;
  }
  return (frame << 3) | (parity ? 0b100 : 0);
}
