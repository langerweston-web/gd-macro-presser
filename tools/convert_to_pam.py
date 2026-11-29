#!/usr/bin/env python3
"""
Convert Pekobot/xdBot/GDR macros to compact PAM1 for the Arduino SD player.

Usage:
  python3 tools/convert_to_pam.py input.xd output.pam
  python3 tools/convert_to_pam.py input.gdr.json output.pam

PAM1 layout (little-endian):
  magic "PAM1"
  float32 fps
  uint32  count
  repeated: uint32 frame, uint8 flags
    flags: bit0=down, bit1=player2, bits2-3=button (0=jump,1=left,2=right)
"""

from __future__ import annotations

import argparse
import json
import struct
import sys
from pathlib import Path


def parse_xd(text: str):
    lines = [ln.strip() for ln in text.splitlines() if ln.strip()]
    if not lines:
        raise ValueError("empty xd")
    start = 0
    if "|" not in lines[0]:
        fps = float(lines[0])
        start = 1
    else:
        fps = 240.0
    events = []
    for ln in lines[start:]:
        parts = ln.split("|")
        if len(parts) < 4:
            continue
        frame = int(parts[0])
        down = parts[1] == "1"
        btn = int(parts[2]) if parts[2].isdigit() else 1
        p2 = parts[3] != "1"
        events.append((frame, down, btn, p2))
    return fps, events


def parse_gdr_json(text: str):
    data = json.loads(text)
    fps = float(data.get("framerate", 240))
    events = []
    for item in data.get("inputs", []):
        frame = int(item.get("frame", 0))
        down = bool(item.get("down", False))
        btn = int(item.get("btn", item.get("button", 1)))
        p2 = bool(item.get("2p", item.get("player2", False)))
        events.append((frame, down, btn, p2))
    return fps, events


def pack_flags(down: bool, btn: int, p2: bool) -> int:
    flags = 0
    if down:
        flags |= 0x01
    if p2:
        flags |= 0x02
    code = 0
    if btn == 2:
        code = 1
    elif btn == 3:
        code = 2
    flags |= (code & 0x03) << 2
    return flags


def write_pam(path: Path, fps: float, events):
    with path.open("wb") as f:
        f.write(b"PAM1")
        f.write(struct.pack("<fI", float(fps), len(events)))
        for frame, down, btn, p2 in events:
            f.write(struct.pack("<IB", int(frame), pack_flags(down, btn, p2)))


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("input")
    ap.add_argument("output")
    args = ap.parse_args()
    src = Path(args.input)
    dst = Path(args.output)
    raw = src.read_bytes()
    name = src.name.lower()
    if name.endswith(".xd"):
        fps, events = parse_xd(raw.decode("utf-8", errors="replace"))
    elif name.endswith(".json") or name.endswith(".gdr.json"):
        fps, events = parse_gdr_json(raw.decode("utf-8"))
    elif name.endswith(".pam"):
        print("already pam; copying")
        dst.write_bytes(raw)
        return 0
    else:
        # Try JSON then xd text
        try:
            fps, events = parse_gdr_json(raw.decode("utf-8"))
        except Exception:
            fps, events = parse_xd(raw.decode("utf-8", errors="replace"))
    write_pam(dst, fps, events)
    print(f"Wrote {dst} — {len(events)} events @ {fps} TPS ({12 + 5 * len(events)} bytes)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
