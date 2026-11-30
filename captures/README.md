# Captures

Recordings of the two wires between the car's radio chip and motor chip.
GPIO32 is data, GPIO33 is clock.

## `edges/`

The first recordings, one file per button held on the remote. Each row is one pin
change: `index, time_us, pin, level`. Timestamps come from `micros()` on the ESP32, so
they are only good to about 10 us.

| File | Remote |
|---|---|
| `idle.csv` | nothing pressed |
| `forward.csv`, `back.csv`, `left.csv`, `right.csv` | one direction |
| `forward_left.csv`, `back_left.csv`, `back_right.csv` | two at once |

There is no `forward_right.csv`. That take turned out to be plain forward. The real
forward + right frame is in the sniffer session below.

## `sniffer_session.txt`

About 12 minutes of the `stream` firmware's output, logged with `tools/stream_log.py`
while going through every button, the demo mode and the light button.

- `F,<ms>,<bits>,<frame>` is a frame that differs from the one before, with the decoded
  command after it.
- `S,...` is a once-a-second status line: frames seen, noise bursts, line levels, and
  the shortest and longest gap between frames in microseconds.

Frames reported as 23 or more bits long are from when the drive motor was running. Its
noise adds extra edges on the clock wire.

## `conflict_test.txt`

The remote held RIGHT while the ESP32 sent LEFT for five seconds. Every frame read back
as LEFT and the wheels went left.
