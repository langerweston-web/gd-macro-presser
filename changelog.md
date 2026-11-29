# Changelog

## v2.0.0

- **3 independent solenoid channels** (ESP32 GPIO 25–27 / Uno D5–D7) with per-channel latency, mapping, calibration
- Channel map presets: platformer (L/R/J) and 2-player (P1/P2 jump + spare); PAM2 with channel byte (PAM1 still loads)
- **ESP32 primary** firmware with Wi-Fi SoftAP web UI; Uno retained as lite
- Optical sync (screen flash + TEMT6000/LDR), practice range/slow-mo, SD stats
- Mod auto-upload/arm/start/stop (`auto-start`) over USB serial and optional Wi-Fi
- Quieter plunger tips + clamp damping pads; 3-clamp slotted rail CAD
- KiCad ESP32 carrier PCB + JLCPCB gerbers (`pcb/`)

## v1.0.0

- Parse Pekobot/xdBot macros + compact `.pam`
- Drive single Arduino actuator over Win32 serial
- OLED + SD standalone playback; OpenSCAD enclosure/arm/saddle
