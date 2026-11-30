# Peko Actuator

Geode mod for **Geometry Dash 2.2091** (Geode **v6.1.0**, Windows) that loads **Pekobot** / xdBot / GDR macros and drives a **3-channel physical solenoid presser** over **USB serial** and/or **ESP32 Wi-Fi**. Macros also live on **microSD** for standalone playback (OLED menu + phone web UI).

**Wireless attempt sync:** UDP **START** on level start / every respawn / practice checkpoints (port **42150**, `pekopresser.local`); **STOP** / **RESUME** on death, exit, pause. **BLE** via the control website (or `tools/ble_bridge.py`).

**Control website (PWA):** folder `web/` — phone/PC UI over Wi-Fi or Bluetooth. Pages URL: **https://langerweston-web.github.io/gd-macro-presser/** (enable Pages → GitHub Actions). Same site on the ESP32 from SD **`/www`**.

Inputs are **not** injected into the game.

![Assembly overview](cad/previews/assembly_preview.png)

**New to hardware?** Start with the beginner walkthrough: [`BUILD_GUIDE.md`](BUILD_GUIDE.md) (also [`BUILD_GUIDE.pdf`](BUILD_GUIDE.pdf)) — ordering, flashing, wiring, assembly, mod install, calibration, troubleshooting.

**No soldering iron?** Use the kid-friendly factory path: [`docs/NO_SOLDER.md`](docs/NO_SOLDER.md) (JLCPCB PCBA + plug/screw only). Fit audit: [`docs/FIT_CHECK.md`](docs/FIT_CHECK.md).

## Install

1. Install [Geode](https://geode-sdk.org/install).
2. Get `cursor.peko-actuator.geode` from CI artifact **`peko-actuator-windows`**.
3. Flash **ESP32** firmware (`arduino/PekoActuatorESP32`) — primary. Uno lite: `arduino/PekoActuator`.
4. Copy `arduino/PekoActuatorESP32/data/www/` onto the SD card as **`/www`** (control website on the device).
5. Pause in a level → **Peko Actuator** panel — **or** open the phone/web app (below).

### Phone / website control (easy)

1. Put the ESP32 on your Wi-Fi (`wifi.cfg` or SoftAP `PekoActuator` / `pekopeko`).
2. On your phone or PC open **`http://pekopresser.local/`** (or `http://192.168.4.1/`).  
   Prefer this for Wi-Fi control (works on iPhone too).
3. Optional: install the **GitHub Pages** PWA —  
   **https://langerweston-web.github.io/gd-macro-presser/**  
   Use **Bluetooth** from that HTTPS page (Chrome/Android), or open the device HTTP page for full Wi-Fi features.
4. Browser menu → **Add to Home Screen** / **Install** for an app icon.

Enable Pages once: GitHub repo **Settings → Pages → Source: GitHub Actions**.

## What the mod tells the device

Over **USB serial** and optionally **Wi-Fi** (mod setting **Also control over Wi-Fi** → ESP32 SoftAP `192.168.4.1` or your STA IP):

| Path | Behavior |
| --- | --- |
| **Live presses** | Timed `P`/`R` (+ channel) during play; Wi-Fi `GET /api/press?ch=&down=` |
| **Upload** | Current level macro → SD as `<id>_<name>.pam` (serial `F` or `POST /api/upload_raw`) |
| **Auto-start** | Setting **Auto-start device** (default on): enter level → upload + arm/start (`W` / `/api/start`); attempt restart → re-arm; death/exit → stop (`K` / `/api/stop`) |

Disable **Auto-start device** to drive everything manually from the pause panel.

---

## Controllers

### ESP32 (primary)

- SoftAP `PekoActuator` / `pekopeko` → [http://192.168.4.1](http://192.168.4.1) — upload macros, pick/start/stop, practice, sync mode, settings.
- Optional STA: put `ssid` + `pass` lines in SD `/wifi.cfg` → mDNS **pekopresser.local**, UDP **42150**, BLE **PekoPresser**.
- Pins: MOSFET gates **GPIO 25/26/27**, buttons 32/33/34, OLED SDA/SCL 21/22, SD CS 5, optical ADC **GPIO 36**.
- Use **logic-level** MOSFETs (**IRLZ44N** or **AO3400** modules) — ESP32 is 3.3 V.
- Libraries: **U8g2**, **SD**, WiFi/WebServer/ESPmDNS/WiFiUdp, built-in **BLE** (Arduino-ESP32 Bluedroid).

### Arduino Uno (lite)

- Same 3-channel protocol, OLED, SD, optical sync, practice, stats — **no Wi-Fi**.
- Pins: CH0/1/2 = **D5/D6/D7**, buttons D2–D4, SD D10–13, OLED A4/A5, optical **A0**.

Libraries: **U8g2**, **SD** (+ WiFi/WebServer on ESP32).

---

## Power (3 solenoids)

**Solenoid: [Adafruit #412](https://www.adafruit.com/product/412)** Small Push-Pull **12 V** (rectangular open-frame, DigiKey envelope **34.4 × 14.0 × 17.0 mm**, Ø5 mm shaft, 5.5 mm stroke — not a round 20 mm can). Three on a dedicated **≥3 A 12 V** supply so all can fire together. A **Mini360 / LM2596 buck (12 V → 5 V)** feeds the ESP32 5 V pin (or Uno). **Common GND** across PSU, MOSFET sources, and MCU. Never power coils from USB or the MCU rail.

Servo is **optional** (`ENABLE_SERVO`); default build is solenoids-only.

---

## Channel mapping

Configurable in `/peko.cfg`, OLED **Map** page, web UI, and mod **Map preset**:

| Preset | CH0 | CH1 | CH2 |
| --- | --- | --- | --- |
| **platformer** (default) | P1 Left | P1 Right | P1 Jump |
| **twoplayer** | P1 Jump | P2 Jump | P1 Left (spare) |

xd/GDR `button` + `player` fields are preserved. PAM2 stores an optional channel byte; `0xFF` = resolve from the map at play time. PAM1 files still load.

---

## OLED menu (v2.5 — website optional)

The **128×64 SSD1306** + buttons **UP/DN/SEL** (GPIO **32/33/34**) can do everything the web UI / JSON API can. Long-press **SEL** = back. Hold **UP/DN** while editing numbers for auto-repeat. Redraws throttle during playback so the µs press scheduler stays free; OLED changes write `/peko.cfg` and push live status over WebSocket `:81`.

```
Peko Menu
├─ Status          live attempt / frame% / sync / Wlat
├─ Macros          browse SD /macros → Load / Start / Info / Delete
├─ Playback        Start · Arm · Pause · Resume · Stop
├─ Sync            Wireless|Light|Both · optical · thr+bar · Wlat
├─ Calibrate       run CH0–2 · lead µs · release lead · kick-hold
├─ Practice        start% · end% · slow-mo · precise sched
├─ Test            fire CH0–2 · duration ms
├─ Mapping         Plat/2P preset · per-channel P1/P2 + J/L/R
├─ Stats           attempts / best / presses / calib μ±σ
├─ Wi-Fi / BLE     SoftAP|STA · IP · mDNS · scan+OSK password · BLE adv
└─ System          save/load cfg · factory reset · FW 2.5.0
```

Wi-Fi password entry uses an on-screen keyboard (SEL types, OK joins, long-SEL cancels). You can still write `/wifi.cfg` on the SD if you prefer.

Mockups: ![home](docs/oled/home.png) · ![status](docs/oled/status.png) · ![macros](docs/oled/macros.png) · ![sync](docs/oled/sync.png) · ![calib](docs/oled/calib.png) · ![wifi](docs/oled/wifi-kb.png)

## Timing accuracy (v2.4+ — “as frame-perfect as hardware allows”)

Truly frame-perfect physical presses are **not** possible: Adafruit #412 solenoids + MOSFET drive still jitter by a few milliseconds. At **240 FPS**, one frame is **4.17 ms**, so **±1 frame** (~±4 ms) after calibration is a realistic best case; uncalibrated or cold coils are often **±2 frames**.

What v2.4 does to get as close as possible:

| Layer | Behavior |
| --- | --- |
| **Device scheduler** | Precomputes the PAM press/release schedule in RAM and fires from a **high-priority FreeRTOS task** on core 1 using `esp_timer_get_time()` (busy-wait in the last ~1.5 ms) |
| **Per-solenoid lead (µs)** | Each channel fires early by its lead time (SD `/peko.cfg` CFG5, web UI, OLED Latency page, API `lead0/1/2`) |
| **Auto-calib** | `/api/calib?ch=&n=&mode=optical\|echo` — fires N times, measures delay via light sensor or mod **InputEcho**, sets lead = mean, reports mean/σ on web + OLED |
| **Clock sync** | NTP-style **TimeSync** UDP exchange; optional **FrameBeacon** drift nudge mid-attempt |
| **Fixed buffer (v2.6)** | Default **10 ms** (0–50): mod sends **SchedPress** early with a clock-synced device target; ESP32 queues and fires at **target−lead**. Late arrivals counted on Stats/web. Match mod `fixed-buffer-ms` ↔ OLED Sync ↔ web Timing. |
| **Kick-and-hold** | Full PWM for `kickMs`, then lower `holdDuty`; optional `releaseLeadUs` |
| **Mod accuracy log** | Compares send frame vs macro frame → exact / ±1 / ±2 report (software scheduling; physical still limited by the coil) |

**Honest expectation after calib + kick-hold + clock sync + 10 ms buffer:** most presses land within **±1 frame** at 240 TPS when the coil is warm and lead times are measured on that machine; treat **exact-frame** rates as a bonus, not a guarantee.

---

## Wireless attempt sync (UDP primary)

Put the ESP32 on the **same Wi-Fi** as the PC (SD `/wifi.cfg` with `ssid` / `pass`), or join the SoftAP from the PC. Device advertises **mDNS** `pekopresser.local` and listens on **UDP 42150**.

| Packet | When |
| --- | --- |
| **START** | Level enter, every respawn/restart, practice checkpoint load — includes attempt #, level id, start frame/%, timestamp, latency compensation ms |
| **STOP** | Death, level exit, pause |
| **RESUME** | Unpause |
| **DISCOVER / PING** | Broadcast discover + keep-alive; device **ACK**s |
| **TIMESYNC** | NTP-style t1→t2/t3 exchange (µs32 fields) for clock offset / RTT |
| **INPUTECHO** | Mod reports GD-registered input (calib / accuracy) |
| **FRAMEBEACON** | Periodic frame/time during an attempt for drift correction |
| **SCHEDPRESS** | Live press with absolute device target µs32 (fixed-buffer path) |

**Mod settings:** Wireless sync, sync host/port, latency compensation, **clock sync**, **fixed-buffer-ms** (default 10), **frame beacons**, **input echo**, **frame accuracy log**. Pause panel **UDP** button runs discovery. HUD shows sync RTT when clock-synced.

**Device sync mode** (web UI + OLED Practice page): **Wireless** | **Light** | **Both** (UDP/BLE starts the clock; light sensor can fine-correct within ~400 ms). Existing optical path still works in Light/Both.

### BLE fallback (companion helper)

In-mod WinRT BLE is not used (GD/Geode process cannot reliably host WinRT Bluetooth). Use:

```bash
pip install bleak
python tools/ble_bridge.py                 # type start/stop/resume
python tools/ble_bridge.py --udp-forward   # forward 127.0.0.1:42151 → BLE
```

ESP32 advertises **PekoPresser**; GATT service `70656b6f-0001-…`, write characteristic `70656b6f-0002-…` (same 28-byte **PKS1** payload). Limits: needs a BLE adapter + OS permission; higher latency/jitter than UDP; sync commands only (not live press stream).

---

## Optical sync

Stick a **TEMT6000** or LDR module to the screen with the printed **sensor_holder**. With **Flash corner on attempt start** enabled, the mod paints a white corner patch; the device waits for the ADC flash before starting the attempt clock (`Z` / optical arm). Prefer **Both** sync mode when using wireless + light together.

---

## Practice & stats

- **Practice**: start/end % + slow-mo × — OLED, web UI, mod settings (`Q` packet).
- **Stats**: attempts, presses/channel, best % — SD `/stats.bin`; mod reports progress with `G`.

---

## Parts list (exact BOM)

| Part | Qty | Notes |
| --- | --- | --- |
| ESP32 DevKit V1 | 1 | Primary MCU |
| 1×19 female header 2.54 mm | 2 | ESP32 sockets on carrier |
| Male pin header strip 2.54 mm (40-pin) | 1 | Break for OLED/BTN/OPT/SD/5V |
| Arduino Uno (optional lite) | 0–1 | USB-only build |
| IRLZ44N (or AO3400 module) | 3 | Logic-level MOSFET |
| 1N4007 flyback diode | 3 | Across each coil |
| 220 Ω gate resistor | 3 | Series |
| 10 kΩ pulldown | 3 | Gate → GND |
| Adafruit #412 12 V solenoid | 3 | 34.4×14×17 mm open-frame |
| 12 V PSU ≥3 A | 1 | All coils simultaneous (~0.3 A each) |
| Buck 12→5 V (Mini360/LM2596) | 1 | MCU 5 V |
| SSD1306 OLED 0.96" I2C | 1 | |
| Tactile buttons 12×12 | 3 | |
| microSD SPI module + FAT32 card | 1 | `/macros`, `/peko.cfg`, `/stats.bin` |
| TEMT6000 or LDR module | 1 | Optical sync |
| KF301-2P screw terminals | 4 | VIN + 3 coils (PCB) |
| 100 µF 25 V + 10 µF 16 V | 1+1 | Bulk caps |
| Carrier PCB `pcb/` | 1 | Gerbers: `pcb/peko_carrier_gerbers.zip` |
| M3 screws/nuts, rubber feet, tape | assorted | Lid + #412 tabs |
| **M3 × 55–70 mm axle** (or threaded rod) | 1 | Common lever pivot through case |
| M3 locknuts / washers | 4 | Axle retainers |
| Light extension springs ~10–15 mm (or rubber bands) | 3 | Lever return |
| Foam/rubber discs ~5×2 mm | 3 | Quiet tip pads |
| 20 mm suction cup | 0–1 | Sensor mount |
| Printed parts (see below) | — | `cad/stl/` |

PCB BOM detail: [`pcb/BOM.csv`](pcb/BOM.csv). JLCPCB gerbers: [`pcb/peko_carrier_gerbers.zip`](pcb/peko_carrier_gerbers.zip).

**Jumper-wire alternative:** skip the PCB; wire ESP32 (or Uno) to three MOSFET modules, SD, OLED, buttons, and optical module per the pin tables above.

---

## Wiring

### ESP32

| Function | GPIO |
| --- | --- |
| CH0 / CH1 / CH2 gates | 25 / 26 / 27 |
| Buttons UP / DOWN / SEL | 32 / 33 / 34 (34 needs external pull-up) |
| OLED SDA / SCL | 21 / 22 |
| SD CS / MOSI / MISO / SCK | 5 / 23 / 19 / 18 |
| Optical ADC | 36 |

### Uno lite

| Function | Pin |
| --- | --- |
| Buttons UP / DOWN / SEL | D2 / D3 / D4 |
| CH0 / CH1 / CH2 gates | D5 / D6 / D7 |
| SD CS + SPI | D10–D13 |
| OLED | A4 / A5 |
| Optical ADC | A0 |

---

## PAM2 format

```
"PAM2" | float32 fps | uint32 count | { uint32 frame, uint8 flags, uint8 channel }×N
flags: bit0=down, bit1=player2, bits2-3=button (0=J,1=L,2=R)
channel: 0..2 or 0xFF (map later)
```

PAM1 (5-byte events) still readable. Convert: `python3 tools/convert_to_pam.py in.xd out.pam`.

Level auto-upload names: `<levelId>_<sanitizedName>.pam` on the SD `/macros/` folder.

---

## 3D-printed parts (v2.6 square finger-lever)

STLs in `cad/stl/`, sources in `cad/`, previews in `cad/previews/`. Re-export: `cad/export_stls.sh` (binary STLs).

**Square body + long finger “hands”** (~**50 mm** past the front wall). Three #412 solenoids on **swappable inserts**; levers tap MX stem adapters (or saddles) at **19.05 mm** pitch. Felt stop pads, foam tip discs / TPU tips, and corner foam feet cut click/desk noise. Optional **Quiet mode** soft-lands with 25 kHz PWM (default OFF — recalibrate if enabled).

| STL | Role |
| --- | --- |
| `square_body` | ≈ **120 × 120 × 53 mm** — bays, long finger slots, foot/mat pockets |
| `enclosure_lid` | Plain 120×120 lid (OLED is on the **rear** angled console) |
| `finger_lever` ×3 | Long finger-like levers (~50 mm reach) with stiffening ribs |
| `soft_tip_tpu` ×3 | Optional TPU soft tip |
| `foam_base_mat` | Optional cut guide / mat |
| `solenoid_insert_412` ×3 | #412 mount insert (swap to change actuators) |
| `height_shim_2mm` / `_4mm` | Optional foot shims |
| `quiet_plunger_tip` ×3 | Alternate tip |
| `switch_stem_adapter_mx_*` ×3 | **Replaces keycaps** (MX stem; tight/std/loose + dish) |
| `switch_stem_adapter_choc_std` | Optional Kailh Choc v1 |
| `key_saddle_*` ×0–3 | Only if you keep keycaps |
| `sensor_holder` (+ suction ring) | Screen optical sensor |

**Buy:** felt dots **~6–8 mm** (≥24), foam feet **~10–12 mm** (×4), tip foam **~5×2 mm** (×3) or TPU filament; optional keycap puller.

**Stem adapter (v2.6.2):** MX cross ≈ **4.0 mm**, arms ≈ **1.22 mm**, boss **Ø5.5**, depth **3.8 mm**, overall height ≈ **7.4 mm** with tip cup. Pull keycaps → push adapter on stem → seat fingertip in cup.

**Lever math (v2.6.2):** \(L_\mathrm{in}=51\,\mathrm{mm}\), \(L_\mathrm{out}=62\,\mathrm{mm}\), ratio ≈ **1.22**, reach past front ≈ **50 mm** → ~3.9 mm tip travel; \(F_\mathrm{tip}\approx F_{412}/1.22\) (hundreds of gf vs MX 45–60 gf). Extra latency ≈ **6–12 ms**; **recalibrate** lead.

Print `square_body` floor-down (no arm supports). Levers: 40%+ infill. See `cad/PRINT_NOTES.txt`.

![Assembly](cad/previews/assembly_preview.png)
![Cutaway](cad/previews/cutaway.png)
![Body](cad/previews/square_body.png)

---

## Serial protocol (host → device)

`H` handshake → `ACK3` · `P/R/T` + ch · `E` scheduled press (flags + target µs32 + frame) · `C` preset · `L` ch latency · `Q` practice · `G` progress% · `Y` optical · `Z` arm flash · `W` start · `K` stop · `F` PAM upload · `U` status sync

---

## Build

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release   # needs GEODE_SDK
cmake --build build --config Release
python3 tools/convert_to_pam.py tools/parser_test/sample.gdr.json /tmp/sample.pam
```

CI: `.github/workflows/build.yml` → **`peko-actuator-windows`**.

## Layout

```
src/          Geode mod (parsers, serial+Wi-Fi transport, playback, UI)
arduino/      PekoActuatorESP32 (primary) + PekoActuator (Uno lite)
cad/          OpenSCAD + stl/ + previews/
pcb/          KiCad carrier + gerbers zip + BOM.csv
tools/        convert_to_pam.py, format checks
```
