# Peko Actuator

Geode mod for **Geometry Dash 2.2091** (Geode **v6.1.0**, Windows) that loads **Pekobot** / xdBot / GDR macros and drives a **physical Arduino actuator** (solenoid or SG90/MG90S) over USB serial. Macros can also live on a **microSD card** for standalone playback with an OLED menu.

Inputs are **not** injected into the game.

## Install the `.geode`

1. Install [Geode](https://geode-sdk.org/install).
2. Get `cursor.peko-actuator.geode` from GitHub Actions artifact **`peko-actuator-windows`** (or a Release).
3. Geode → Mods → **Install from file** → restart GD.
4. Flash `arduino/PekoActuator/PekoActuator.ino` (see libraries below).

## Quick usage (PC-driven)

1. Pause in a level → **Peko Actuator** button.
2. **Folder** → drop macros into the mod `macros/` save dir.
3. **Load** → set COM port in mod settings → **Serial** → **Calib** → **Play**.
4. Optional: **PAM** converts the loaded macro to compact `.pam`; **Upload** writes it to the Arduino SD `/macros/`.

## Standalone (SD + OLED)

1. Convert: `python3 tools/convert_to_pam.py my.xd my.pam` (or use in-game **PAM** + **Upload**).
2. Put `.pam` files in SD card `/macros/` (FAT32). Config is stored as `/peko.cfg`.
3. On the device: **Macros** page → select → load. On **Status**, **Select** starts solo playback from frame 0 using `micros()` at the macro TPS, minus latency.
4. When the Geode mod is connected, frame sync (`U` packets) drives SD playback instead of the local clock.

---

## Parts list

| Part | Notes |
| --- | --- |
| Arduino **Uno** (or Mega / Nano Every / ESP32 if RAM/flash is tight) | Classic Uno = 2KB SRAM — use **U8g2 page mode** only |
| 0.96" or 1.3" **SSD1306** I2C OLED (0x3C) | SDA/SCL |
| 3× tactile buttons **12×12** or **6×6** | INPUT_PULLUP |
| **IRF520** MOSFET module (~33×24 mm) | Logic-level gate for solenoid |
| 5V solenoid (~20 mm body, e.g. Adafruit 2776) **or** SG90/MG90S servo | One actuator |
| Catalex-style **microSD SPI** module (5V + level shifter) | CS=10 |
| microSD card (FAT32) | `/macros/*.pam` |
| Flyback diode, external 5–12V for solenoid, common GND | Do not power big coils from Uno 5V |
| M3 screws/nuts, rubber feet, double-sided tape | Assembly |
| Optional printed parts in `cad/stl/` | Or use no-print alternative below |

### Arduino libraries

- **U8g2** (page buffer — required on Uno)
- **SD** (bundled)
- **Servo**

If the sketch will not fit a classic Uno: use **Arduino Mega 2560**, **Nano Every**, or **ESP32**; keep the same pin roles where possible (move SPI CS if needed on ESP32).

---

## Wiring (Uno)

| Function | Pin |
| --- | --- |
| Button UP | D2 |
| Button DOWN | D3 |
| Button SELECT / START | D4 |
| Solenoid MOSFET gate | D8 |
| Servo signal | D9 |
| microSD CS | D10 |
| SPI MOSI / MISO / SCK | D11 / D12 / D13 |
| OLED SDA / SCL | A4 / A5 |

**Solenoid:** external supply → coil → MOSFET drain; source → GND; diode across coil; gate ← D8 (+ pulldown). Common GND with Uno.

**Servo:** signal D9, 5V, GND (separate pack if noisy).

**OLED:** VCC 5V/3.3V per module, GND, SDA, SCL.

**SD module:** 5V, GND, CS=10, MOSI=11, MISO=12, SCK=13.

**Buttons:** to GND, INPUT_PULLUP (active LOW).

Pins **do not conflict** with SPI.

---

## PAM1 on-card format

Compact binary for streaming on 2KB RAM:

```
"PAM1" | float32 fps | uint32 count | { uint32 frame, uint8 flags }×N
flags: bit0=down, bit1=player2, bits2-3=button (0=jump,1=left,2=right)
```

5 bytes/event. PC: `tools/convert_to_pam.py`. Mod: **PAM** / **Upload** (`F` serial file write).

---

## 3D-printed parts (`cad/`)

![Assembly overview](cad/previews/assembly_preview.png)

STLs live in `cad/stl/`, OpenSCAD sources and `PRINT_NOTES.txt` in `cad/`, per-part renders in `cad/previews/`.

**No printer?** Order from [JLC3DP](https://jlc3dp.com/) / [Craftcloud](https://craftcloud.com/) — parts are split small/cheap. PLA or PETG, **0.2 mm** layers, **15–20%** infill, **no supports** for listed parts if oriented as below. See `cad/PRINT_NOTES.txt` for quantities and bed orientation.

| STL | Bounding box (mm) | Orient / notes |
| --- | --- | --- |
| `enclosure_base.stl` | 91.0 × 95.8 × 30.4 | Floor down; USB/barrel/SD cutouts |
| `enclosure_lid.stl` | 91.0 × 95.8 × 3.2 | Outer face up; OLED window + 3 button holes |
| `arm_tower.stl` | 70.0 × 50.0 × 76.0 | Base down; M3 height slot + weight pocket |
| `arm_bridge.stl` | 121.0 × 18.0 × 10.0 | Flat; tip mounts clamp/servo |
| `solenoid_clamp.stl` | 25.2 × 28.1 × 24.0 | Split clamp for Ø20 body |
| `servo_mount.stl` | 31.0 × 22.5 × 20.0 | Alternate tip for SG90/MG90S |
| `key_saddle_1u.stl` | 18.7 × 18.7 × 6.9 | Friction + tape recess; plunger socket |
| `key_saddle_1_25u.stl` | 23.2 × 18.7 × 6.9 | Wider caps |
| `key_saddle_spacebar_6_25u.stl` | 114.7 × 18.0 × 6.9 | Spacebar; lightening holes |
| `plunger_tip.stl` | 8.0 × 8.0 × 10.0 | Press-fit on solenoid shaft → seats in saddle socket |

Parametric sources: `cad/peko_enclosure.scad`, `cad/peko_arm.scad`, `cad/peko_key_adapter.scad`. Re-export: `cad/export_stls.sh`. Previews: `cad/previews/*.png`.

**Key adapter:** saddle sits on the keycap (tape and/or lips). Solenoid tip (or `plunger_tip.stl`) hits the centered socket so strikes stay square. Edit `key_units`, `plunger_shaft_d`, etc. at the top of `peko_key_adapter.scad`.

### Print settings (summary)

- Layer 0.2 mm, nozzle 0.4 mm, wall ≥2, infill 15–20% (tower base 30%+)
- No supports if oriented as in the table
- M3 holes: self-tap or heat-set inserts in bosses

### No-print alternative

1. Small project box for Uno + MOSFET + SD + OLED (drill USB + card slot).
2. Foam/EVA pad or eraser slice taped on the keycap as a strike target.
3. Solenoid in a third-hand / gooseneck / wooden block with a slot for height; rubber foot under the base.
4. Skip servo mount / printed clamp — zip-tie the solenoid body to the arm.

---

## Hardware timing limits

Physical actuators are **not** frame-perfect.

| Actuator | Practical min press spacing |
| --- | --- |
| SG90 | ~80–120 ms (default warning threshold **80**) |
| Solenoid | ~25–50 ms |

At 240 TPS one frame ≈ 4.2 ms. Dense macros are flagged when loaded. One actuator = **jump only** (P2 / left / right skipped by default).

---

## Pekobot / format research

**Sources:** [PekoBot](https://github.com/incRxYT/PekoBot) (xdBot fork), [nat-converter](https://github.com/peonii/nat-converter), [orbitalcb](https://github.com/thisisignitedoreo/orbitalcb), [GDReplayFormat](https://github.com/maxnut/GDReplayFormat).

### Verified

| Format | Ext | Notes |
| --- | --- | --- |
| xdBot legacy | `.xd` | Text; FPS header or default 240; `frame\|hold\|button\|player` (`1`=P1) |
| GDR1 JSON | `.gdr.json` | `framerate`, `inputs[]` with `frame/btn/2p/down` |
| GDR1 binary | `.gdr` | MessagePack of same schema |
| GDR2 | `.gdr2` | Magic `GDR`, delta/varint (parser isolated; prefer JSON if unsure) |
| PAM1 | `.pam` | This project’s SD format (documented above) |

### Guessed / unverified

- Every Pekobot build’s exact `.gdr` vs JSON default
- GDR2 varint edge-cases vs all writers (parser isolated under `src/macro/`)
- Platformer buttons inside legacy `.xd`
- `m_gameState.m_currentProgress` naming on every 2.2091 build

Base GDR/xd have **no** required physics fixes; extensions are ignored.

---

## Build

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release   # needs GEODE_SDK
cmake --build build --config Release
python3 tools/verify_xd_format.py
python3 tools/convert_to_pam.py tools/parser_test/sample.xd /tmp/sample.pam
```

CI: `.github/workflows/build.yml` → Win64 `.geode` artifact **`peko-actuator-windows`**.

## Layout

```
src/macro/     parsers + PAM codec (isolated)
src/serial/    Win32 CreateFile/WriteFile
src/playback/  frame timing, status sync, SD upload
src/ui/        pause panel
arduino/       U8g2 + SD streaming sketch
cad/           OpenSCAD + exported stl/
tools/         convert_to_pam.py, format smoke tests
```
