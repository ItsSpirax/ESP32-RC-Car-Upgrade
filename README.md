# RC car, taken over by an ESP32

A cheap toy RC car, driven from a web page instead of its remote. An ESP32 sits on the
two wires between the car's radio chip and its motor chip and sends its own commands down
them. Nothing on the car's board is cut or replaced, and the original remote still works
whenever the ESP32 is not driving.

The car is this one: [Popsugar rechargeable remote control car](https://www.amazon.in/Popsugar-Rechargeable-Control-Headlight-Charging/dp/B0CQJRQWHN/).
Any toy built around the same pair of chips should behave the same way, but this is the
only one it has been tried on.

![The two printed mounts on a rough model of the car](docs/images/assembly.png)

## What it does

- Drive from a phone or laptop browser on the same Wi-Fi: forward, back, left, right, brake.
- Eight speed steps. The car itself only knows full throttle, see [Speed](#speed).
- Stops by itself within 0.3 s if the Wi-Fi drops, the page closes or the ESP32 hangs.
- Line following with three IR sensors, and a colour sensor that can stop the car on a
  red, green or blue marker. The colour thresholds in `src/wifi_car.cpp` are starting
  values and will need adjusting for your track and lighting.

## How the car works inside

The board has two unmarked chips. One has the antenna on it and receives the remote.
The other drives the two motors (one for the rear wheels, one for steering). Two wires
run between them: a clock and a data line.

With a wire soldered to each, the ESP32 logged both lines while every button on the
remote was pressed. The raw logs are in [`captures/`](captures/).

## The protocol

The radio chip sends one 22-bit frame about every 20 ms, so 50 a second. It does this
all the time, even with the remote switched off (then it sends "idle").

- The clock runs at 48 kHz and only during a frame. A frame takes about 0.45 ms.
- Data is valid on the rising clock edge and changes just before the falling edge.
- Between frames both lines sit low.

A frame looks like this:

```
1111 0 | 7 data bits, Manchester coded | parity | 0 0
```

- `11110` is a fixed start pattern.
- Each data bit takes two bits on the wire: `01` for 0 and `10` for 1.
- The seven data bits, in the order they are sent, are `x x x RIGHT LEFT BACK FORWARD`.
  The first three were 0 in every capture. What they do is unknown.
- Parity is the XOR of the seven data bits.
- The frame ends with `00`.

| Command | Frame on the wire |
|---|---|
| idle | `11110 01 01 01 01 01 01 01 0 00` |
| forward | `11110 01 01 01 01 01 01 10 1 00` |
| back | `11110 01 01 01 01 01 10 01 1 00` |
| left | `11110 01 01 01 01 10 01 01 1 00` |
| right | `11110 01 01 01 10 01 01 01 1 00` |
| forward + left | `11110 01 01 01 01 10 01 10 0 00` |
| forward + back | `11110 01 01 01 01 01 10 10 0 00` |

Forward and back together is a brake. The remote can't send it, but the car's built-in
demo mode does, between moves. The headlight button never shows up on these wires, so
the lights must be handled inside the radio chip.

The frame builder is in [`include/rc_frame.h`](include/rc_frame.h).

## How the ESP32 takes over

Wiring is three wires: GPIO32 to the data line, GPIO33 to the clock, and ground.

The ESP32 never touches the clock. It waits for the first clock edge of a frame, then
writes its own data bits on top of the radio chip's, timed from that edge. A frame is so
short that the whole thing is done inside one interrupt, using the CPU cycle counter for
timing. Code: [`src/rc_override.cpp`](src/rc_override.cpp).

Things that were not obvious:

- The radio chip actively holds the data line low, so the ESP32 has to overpower it. At
  the default pin drive strength the motor chip ignores the frames. At the maximum
  setting it accepts every one. The "proper" fix would be a 1 k resistor in the data
  trace, but that needs a trace cut and this works without it.
- When the motor runs it throws noise onto the clock wire, a few hundred fake edges a
  second. A real frame always starts with data already high, so edges without that are
  ignored.
- The ESP32 reads the pin back after every bit it writes. That confirms the frames
  go out clean, and it showed that the ESP32 wins even while the remote is asking for
  the opposite direction (`captures/conflict_test.txt`).
- A command only lasts 15 frames (0.3 s) unless it is sent again. That countdown lives in
  the interrupt, not the main loop, so the car stops even if everything else has crashed.

### Speed

The motor chip is on/off only. To go slower, the ESP32 sends "forward" on some frames
and leaves it out on the rest, for example 1 frame in 3. Steering is sent on every frame
so the wheels don't twitch. It is crude but it works well enough for line following.

## Wiring

| ESP32 pin | Goes to |
|---|---|
| D32 | car data line |
| D33 | car clock line |
| GND | car ground |
| VIN | car battery, after the power switch |
| D25, D26, D27 | IR sensors: left, centre, right |
| D18, D19, D21, D22 | colour sensor S0, S1, S2, S3 |
| D23 | colour sensor OUT |
| 3V3 | power for all four sensors |

The colour sensor's OE pin goes to ground. There is a 1000 uF capacitor across 3V3 and
GND on the ESP32.

![Sensor wiring](docs/images/front_wiring.png)

### Power

The ESP32 runs from the car's own single LiPo cell. That is tight: 3.7 to 4.2 V in, minus
what the dev board's regulator drops, and the battery dips every time the motor starts.
Slamming from forward straight into reverse reset the ESP32 every time. What helped:

- the capacitor,
- the firmware waits 0.6 s before reversing direction,
- brownout detector off, Wi-Fi transmit power turned down,
- driving below full speed.

A boost converter would be the clean answer. An XL6019 module was tried, but it needs 5 V in and never
started.

## Printed parts

Both are in [`3d-models/`](3d-models/) as STL, with the OpenSCAD source next to them.

| File | What |
|---|---|
| `esp_frame.stl` | Frame that holds the ESP32 above the gearbox on the two rear screw bosses, pins up, USB facing back |
| `sensor_bracket.stl` | Front bracket for the three IR sensors and the colour sensor, plus the two small clamps that hold the colour sensor |

Printed in PETG, 0.6 mm nozzle, 0.3 mm layers, no supports. Everything is held with
M2.5 screws (8 mm) and nuts. The nuts sit in open pockets or side slots so you can
actually get them in.

![ESP32 frame](docs/images/esp_frame.png)

![Sensor bracket](docs/images/sensor_bracket.png)

The dimensions at the top of each `.scad` file were measured on this car with calipers.
Check them against yours before printing.

## Building

You need [PlatformIO](https://platformio.org/).

1. Copy `include/wifi_secrets.example.h` to `include/wifi_secrets.h` and fill in your
   Wi-Fi name and password.
2. Plug in the ESP32 and run `pio run -t upload`.
3. Open the serial monitor (`pio device monitor`). It prints the car's address once it is
   on Wi-Fi. `http://rccar.local/` works too if your network does mDNS.

The LED on the ESP32 blinks while it is looking for Wi-Fi and stays on once connected.

Other builds, picked with `-e`:

| Environment | What it is |
|---|---|
| `wifi` | The default: control page, speed, line following |
| `wifi_ota` | Same thing, uploaded over Wi-Fi. Set `RC_OTA_PASSWORD` in your shell first |
| `wifi_basic` | Just the remote control page. Shows why the ESP32 last reset |
| `override` | No Wi-Fi. Drive with W A S D over the serial monitor |
| `stream` | Listens only and prints every frame. The captures were made with it |

`tools/stream_log.py` records the sniffer output to a file and decodes each frame.

## Driving

Hold the buttons on the page, or use W A S D or the arrow keys, space to brake. On a
phone, turn it sideways: throttle is under the left thumb and steering under the right.

The page shows link state, latency and signal strength. If it says LOST, the car has
already stopped.

Put the car on blocks the first time you try forward and back.
