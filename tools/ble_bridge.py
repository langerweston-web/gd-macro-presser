#!/usr/bin/env python3
"""
Peko Actuator — BLE companion helper (Windows / Linux / macOS)

Why this exists
---------------
In-mod Windows BLE (WinRT) from a Geometry Dash / Geode plugin is fragile:
GD runs as a fullscreen game process, WinRT Bluetooth APIs need apartment
threading + device capabilities that Geode mods usually cannot declare, and
many GD installs lack the packaging identity needed for BLE. So the **primary**
wireless path is UDP (built into the mod). This script is the **BLE fallback**.

What it does
------------
- Scans for ESP32 advertising as "PekoPresser"
- Connects to GATT service 70656b6f-0001-4000-8000-00805f9b34fb
- Writes binary PKS1 SyncPackets (same 28-byte layout as UDP) to characteristic
  70656b6f-0002-4000-8000-00805f9b34fb
- Optional: listens on UDP 42151 and forwards START/STOP/RESUME from the mod
  (set mod sync-host to 127.0.0.1 and sync-port to 42151 while this bridge runs)

Limits
------
- Requires a BLE adapter and OS Bluetooth permissions
- Latency is typically higher and jitterier than Wi-Fi UDP (tens of ms+)
- Does not replace serial press streaming; only attempt sync commands
- Install: pip install bleak

Usage
-----
  python tools/ble_bridge.py                  # interactive: type start/stop/resume
  python tools/ble_bridge.py --udp-forward    # forward localhost UDP → BLE
  python tools/ble_bridge.py --address AA:BB  # skip scan
"""

from __future__ import annotations

import argparse
import asyncio
import struct
import sys
import time

try:
    from bleak import BleakClient, BleakScanner
except ImportError:
    print("Install bleak first:  pip install bleak", file=sys.stderr)
    sys.exit(1)

SERVICE_UUID = "70656b6f-0001-4000-8000-00805f9b34fb"
CHAR_UUID = "70656b6f-0002-4000-8000-00805f9b34fb"
MAGIC = b"PKS1"

TYPE_START = 1
TYPE_STOP = 2
TYPE_RESUME = 3
TYPE_PING = 5

# SyncPacket: packed little-endian 28 bytes (matches SyncProtocol.hpp / PekoSync.h)
# magic, type, flags, seq, attempt, levelId, startFrame, startPct, reserved,
# latencyCompMs (i16), timestampMs (u32)
FMT = "<4sBBHIIIBbhI"
assert struct.calcsize(FMT) == 28


def pack_packet(
    ptype: int,
    *,
    seq: int = 1,
    attempt: int = 0,
    level_id: int = 0,
    start_frame: int = 0,
    start_pct: int = 0,
    latency_ms: int = 0,
    flags: int = 0,
) -> bytes:
    return struct.pack(
        FMT,
        MAGIC,
        ptype,
        flags,
        seq & 0xFFFF,
        attempt & 0xFFFFFFFF,
        level_id & 0xFFFFFFFF,
        start_frame & 0xFFFFFFFF,
        start_pct & 0xFF,
        0,
        int(latency_ms),
        int(time.time() * 1000) & 0xFFFFFFFF,
    )


async def find_device(timeout: float = 8.0):
    print(f"Scanning for PekoPresser ({timeout:.0f}s)…")
    devices = await BleakScanner.discover(timeout=timeout)
    for d in devices:
        name = (d.name or "").strip()
        if name == "PekoPresser" or "Peko" in name:
            print(f"Found {name} @ {d.address}")
            return d
    return None


async def write_cmd(client: BleakClient, payload: bytes) -> None:
    await client.write_gatt_char(CHAR_UUID, payload, response=False)
    print(f"Wrote {len(payload)} bytes type={payload[4]}")


async def interactive(client: BleakClient) -> None:
    seq = 1
    print("Commands: start | stop | resume | ping | quit")
    loop = asyncio.get_event_loop()
    while True:
        line = await loop.run_in_executor(None, sys.stdin.readline)
        if not line:
            break
        cmd = line.strip().lower()
        if cmd in ("q", "quit", "exit"):
            break
        if cmd == "start":
            await write_cmd(client, pack_packet(TYPE_START, seq=seq, attempt=seq))
        elif cmd == "stop":
            await write_cmd(client, pack_packet(TYPE_STOP, seq=seq, flags=1))
        elif cmd == "resume":
            await write_cmd(client, pack_packet(TYPE_RESUME, seq=seq))
        elif cmd == "ping":
            await write_cmd(client, pack_packet(TYPE_PING, seq=seq))
        else:
            print("Unknown command")
        seq += 1


async def udp_forward(client: BleakClient, port: int) -> None:
    """Forward PKS1 UDP datagrams from the Geode mod to BLE."""
    loop = asyncio.get_running_loop()
    transport = None

    class Protocol(asyncio.DatagramProtocol):
        def datagram_received(self, data, addr):
            if len(data) < 28 or data[:4] != MAGIC:
                return
            asyncio.ensure_future(write_cmd(client, data[:28]))

    print(f"UDP→BLE forward listening on 127.0.0.1:{port}")
    print("Set mod sync-host=127.0.0.1 and sync-port to this port.")
    transport, _ = await loop.create_datagram_endpoint(
        Protocol, local_addr=("127.0.0.1", port)
    )
    try:
        while True:
            await asyncio.sleep(3600)
    finally:
        transport.close()


async def main() -> int:
    ap = argparse.ArgumentParser(description="Peko BLE sync companion")
    ap.add_argument("--address", help="BLE address (skip scan)")
    ap.add_argument("--udp-forward", action="store_true", help="Forward localhost UDP to BLE")
    ap.add_argument("--udp-port", type=int, default=42151)
    ap.add_argument("--latency-ms", type=int, default=0)
    args = ap.parse_args()

    address = args.address
    if not address:
        dev = await find_device()
        if not dev:
            print("No PekoPresser found. Is the ESP32 powered and BLE advertising?")
            return 2
        address = dev.address

    async with BleakClient(address) as client:
        print(f"Connected to {address}")
        if args.udp_forward:
            await udp_forward(client, args.udp_port)
        else:
            await interactive(client)
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(asyncio.run(main()))
    except KeyboardInterrupt:
        print("\nBye")
