"""oracle.py: an independent model of the weather station.

It reads a scenario file and prints the trace that SPEC.md says the station
must print, one line per second. It follows the rules in SPEC.md only and
shares no code with the C program. The seven trace files in scenarios/ were made
with it, for example:

    python3 tests/oracle.py scenarios/normal.txt > scenarios/normal.expected

(scenarios/report.expected is the report, not a trace. I worked it out by hand
from the readings.) make test compares the C program's output with these files.
Temperatures and humidities are kept in tenths (36.0 C is 360), like the
report does.
"""
import sys
import time

NAMES = ["CALM", "WATCH", "WARNING", "SEVERE"]


def level(t, rh):
    """Level of one reading. t and rh are in tenths (36.0 C is 360)."""
    if t >= 400:
        return 3
    if t >= 350 or (t >= 320 and rh >= 700):
        return 2
    if t >= 300:
        return 1
    return 0


def load(path):
    start = None
    lines = []
    for raw in open(path):
        parts = raw.split("#")[0].split()
        if not parts:
            continue
        if start is None:
            start = int(parts[1])
        else:
            lines.append((int(parts[0]), round(float(parts[1]) * 10),
                          round(float(parts[2]) * 10), int(parts[3], 16)))
    return start, lines


def run(path):
    start, lines = load(path)
    state, buzzer, count, before = 0, 0, 0, 0
    temp, rh, sw = 235, 750, 0      # the values before the first line
    i = 0
    for tick in range(lines[-1][0] + 1):
        while i < len(lines) and lines[i][0] <= tick:
            _, temp, rh, sw = lines[i]
            i += 1
        ack = (sw & 1) == 1 and (before & 1) == 0
        before = sw
        if ack and state >= 2:
            buzzer = 0
        lv = level(temp, rh)
        if lv > state:
            state = lv
            count = 0
            if lv >= 2:
                buzzer = 1
        elif lv == state:
            count = 0
        else:
            count += 1
            if count == 30:
                state -= 1
                count = 0
        lamp = (1 << (state - 1)) if state >= 1 else 0
        leds = lamp | (buzzer << 3)
        status = state | (leds << 2) | (buzzer << 6)
        stamp = time.strftime("%Y-%m-%d %H:%M:%S", time.gmtime(start + tick))
        print(f"{stamp} state={NAMES[state]} temp={temp / 10:.1f} "
              f"rh={rh / 10:.1f} leds=0x{leds:x} status=0x{status:08x}")


run(sys.argv[1])
