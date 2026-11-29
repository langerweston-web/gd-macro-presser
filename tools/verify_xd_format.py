#!/usr/bin/env python3
"""Smoke-check the documented xdBot/.xd layout used by Pekobot legacy macros."""

from pathlib import Path

SAMPLE = Path(__file__).parent / "parser_test" / "sample.xd"


def parse_xd(text: str):
    lines = [ln.strip() for ln in text.splitlines() if ln.strip()]
    assert lines, "empty"
    start = 0
    if "|" not in lines[0]:
        fps = float(lines[0])
        start = 1
    else:
        fps = 240.0
    events = []
    for ln in lines[start:]:
        parts = ln.split("|")
        assert len(parts) >= 4, ln
        frame = int(parts[0])
        hold = parts[1] == "1"
        btn = int(parts[2])
        player2 = parts[3] != "1"
        events.append((frame, hold, btn, player2))
    return fps, events


def main():
    fps, events = parse_xd(SAMPLE.read_text())
    assert fps == 240.0
    assert events[0] == (12, True, 1, False)
    assert events[1] == (18, False, 1, False)
    # frames 40→41 are 1 frame apart (~4.2ms @240) — below any physical actuator
    delta = events[3][0] - events[2][0]
    assert delta == 1
    print(f"OK: {len(events)} events @ {fps} TPS; tight pair delta={delta} frame")


if __name__ == "__main__":
    main()
