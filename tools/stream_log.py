"""Log the stream sniffer (env:stream) to a file with timestamps and decoded frames.

usage: python tools/stream_log.py <port> <logfile> [stopfile]
"""
import sys
import time
from pathlib import Path

import serial

NAMES = ["bit6", "bit5", "bit4", "RIGHT", "LEFT", "BACK", "FORWARD"]


def decode(bits):
    if len(bits) != 22:
        return f"UNEXPECTED LENGTH {len(bits)}"
    if not bits.startswith("11110") or not bits.endswith("00"):
        return "UNEXPECTED SYNC/TAIL"
    data = []
    for i in range(5, 19, 2):
        pair = bits[i:i + 2]
        if pair not in ("01", "10"):
            return f"BAD MANCHESTER PAIR {pair} at bit {i}"
        data.append(int(pair == "10"))
    parity_ok = int(bits[19]) == sum(data) % 2
    active = [n for n, d in zip(NAMES, data) if d] or ["idle"]
    return (f"data={''.join(map(str, data))} [{'+'.join(active)}] "
            f"parity={'ok' if parity_ok else 'BAD'}")


def main():
    port, log_path = sys.argv[1], Path(sys.argv[2])
    stop = Path(sys.argv[3]) if len(sys.argv) > 3 else None
    t0 = time.time()
    def running():
        return not (stop and stop.exists()) and time.time() - t0 < 3600

    def write(log, text):
        log.write(f"{time.strftime('%H:%M:%S')} {time.time() - t0:8.2f} {text}\n")
        log.flush()

    with log_path.open("a", encoding="ascii") as log:
        while running():
            # Reopen after an unplug instead of dying.
            try:
                with serial.Serial(port, 115200, timeout=0.2) as ser:
                    write(log, "PORT_OPEN")
                    while running():
                        line = ser.readline().decode("ascii", "ignore").strip()
                        if not line:
                            continue
                        extra = ""
                        parts = line.split(",")
                        if parts[0] == "F" and len(parts) == 4:
                            extra = "  " + decode(parts[3])
                        write(log, line + extra)
            except serial.SerialException as exc:
                write(log, f"PORT_LOST {type(exc).__name__}")
                time.sleep(1)


if __name__ == "__main__":
    main()
