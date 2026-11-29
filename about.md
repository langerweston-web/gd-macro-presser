# Peko Actuator

Plays **Pekobot** / xdBot / GDR macros through a **physical 3-channel solenoid presser** (USB serial and/or ESP32 Wi-Fi), with microSD standalone playback, OLED menu, and phone web UI.

**v2.1** adds low-latency **UDP attempt sync** (START every respawn / practice checkpoint; STOP/RESUME on pause) plus optional **BLE** via `tools/ble_bridge.py`.

Not an in-game input injector — timing is limited by hardware. See the README for wiring, PAM2, auto-start, wireless sync, PCB, and printable parts.
