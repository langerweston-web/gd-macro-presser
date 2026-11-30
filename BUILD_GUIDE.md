# Peko Actuator — Build Guide (beginner)

This guide walks you through building the **3-key physical Geometry Dash presser** from scratch.

You do **not** need to be an engineer. Go step by step. Ask a grown-up for help with power supplies and knives.

**No soldering iron?** Skip the hand-solder PCB steps and follow **[`docs/NO_SOLDER.md`](docs/NO_SOLDER.md)** (JLCPCB builds the board; you only plug and screw). Fit sizes: [`docs/FIT_CHECK.md`](docs/FIT_CHECK.md).

**Safety first**

- Never touch bare wires while the 12 V power supply is plugged in.
- Do not power the solenoids from a computer USB port.
- Keep fingers clear of the plungers when testing — they poke hard and fast.
- If something smells hot or smokes, unplug power immediately.

---

## What you are building

Three little “robot fingers” (solenoids) sit above three keyboard keys. A small computer (ESP32) tells them when to press, using a macro file from Geometry Dash.

You will:

1. Order parts, 3D prints, and (optional) a circuit board  
2. Flash software onto the ESP32  
3. Wire everything  
4. Assemble the plastic parts  
5. Mount it over your keyboard  
6. Install the Geode mod in Geometry Dash  
7. Calibrate and play  

---

## Step 1 — Order parts

### Electronics (buy these)

| What | How many | Why |
| --- | ---: | --- |
| ESP32 DevKit V1 board | 1 | The brain |
| **Adafruit #412** Small Push-Pull Solenoid **12 V** | 3 | Rectangular open-frame fingers ([product page](https://www.adafruit.com/product/412)) — **not** round cans |
| **1×19 female headers (2.54 mm)** | **2** | Socket the ESP32 onto the carrier PCB |
| **Male pin header strip (2.54 mm, 40-pin breakaway)** | **1** | Snap into shorter rows for OLED, buttons, SD, sensor, 5 V |
| Logic-level MOSFETs (IRLZ44N **or** AO3400 modules) | 3 | Switches that let 12 V flow safely |
| 1N4007 diodes | 3 | Protects the circuit when a solenoid turns off |
| 220 Ω resistors | 3 | Gate resistors |
| 10 kΩ resistors | 3 | Pull-downs so gates stay off |
| 12 V power supply, **at least 3 amps** | 1 | Strong enough for 3 solenoids at once |
| Buck converter 12 V → 5 V (Mini360 or LM2596) | 1 | Safe 5 V for the ESP32 |
| 0.96" SSD1306 OLED (I2C) | 1 | Tiny screen for menus |
| Tactile buttons (12×12 mm is fine) | 3 | Up / Down / Select |
| **3 mm steel rod (or M3 threaded rod), cut to 89 mm** | 1 | Common finger-lever axle (slides in from the left wall) |
| 4-40 × 1/4" pan-head screws | 3 | Fix each `solenoid_yoke` to the #412 plunger end |
| M3 × 12 screws + M3 nuts | 3 + 3 | Yoke cross-pin through each finger's crank slot |
| microSD SPI module + microSD card (FAT32) | 1 | Stores macros |
| TEMT6000 or LDR light sensor module | 1 | Sees the flash on screen |
| Screw terminals, jumper wires, breadboard **or** the custom PCB | — | Connecting things |
| Foam/rubber discs ~**5 mm × 2 mm** | 3 | Soft tip faces (or print `soft_tip_tpu` in TPU) |
| **Rubber feet Ø12 mm** | **4** | Corner bumper pockets under the square body |
| Optional thin foam sheet ~110×110×1–2 mm | 1 | Base mat (use `foam_base_mat.stl` as cut guide) |
| M3 heat-set inserts (Ø4.0–4.2) + M3 × 6 screws | 4 + 4 | PCB standoffs |
| M3 × 10 (self-tapping) screws | 4 | Lid into the corner bosses |
| Hot glue or double-sided foam tape | — | Holds each #412 in its insert |
| M3 screws & nuts, rubber feet, double-sided tape | assorted | Holding plastic together |
| Optional: 20 mm suction cup | 1 | Holds the light sensor on the monitor |

**Why Adafruit #412 (12 V)?**  
It’s a small rectangular open-frame push-pull with a return spring and mounting tabs (~**34.4 × 14 × 17 mm**, Ø5 mm plunger). Three keys may press together; a **≥3 A** 12 V brick feeds all three (~0.3 A each). The buck converter makes a gentle 5 V for the ESP32.

A full spreadsheet lives in `pcb/BOM.csv`.

### Optional custom PCB

If you want fewer messy wires:

1. Upload **`pcb/peko_carrier_gerbers.zip`** at [JLCPCB](https://jlcpcb.com/) (or similar)
2. Prefer **no-solder PCBA**: follow [`docs/NO_SOLDER.md`](docs/NO_SOLDER.md) — upload `hardware/jlcpcb/BOM.csv` + `CPL.csv` and enable SMT **and** THT
3. Order **2-layer**, **1.6 mm**, default copper is fine
4. Carrier PCB is about **100 × 70 mm** (stacks above the solenoids inside the **120 × 120** case — [`docs/FIT_CHECK.md`](docs/FIT_CHECK.md))
5. Kids: do not hand-solder. Adults only may assemble from `pcb/BOM.csv` if skipping PCBA

**No PCB?** Use a breadboard or perfboard and jumper wires. Same pins — just more spaghetti.

### 3D printed parts

Upload the files in `cad/stl/` to a print service (JLC3DP, Craftcloud, local library, etc.) **or** print them yourself.

**Print one full kit** — square body (no arm) + lid + **3 finger levers**.

| File | Qty | Notes |
| --- | ---: | --- |
| `square_body.stl` | 1 | ≈ **120 × 144 × 55 mm** (incl. rear OLED pod) — see `docs/VERIFY_3D.md` |
| `enclosure_lid.stl` | 1 | Plain lid (OLED is on the **rear** console) |
| `finger_lever.stl` | **3** | Bell-crank finger (~**50 mm** past front); prints flat |
| `soft_tip_tpu.stl` | **3** | Optional TPU soft tip (or foam disc in tip pocket) |
| `foam_base_mat.stl` | 0–1 | Cut guide / optional TPU mat under the body |
| `solenoid_insert_412.stl` | **3** | #412 mount insert (swap this STL to change actuators later) |
| `solenoid_yoke.stl` | **3** | Screws onto the #412 plunger, pulls the finger crank |
| `insert_spacer_1mm.stl` | ~12 | Rest-height trim (3 per channel nominal) |
| `height_shim_2mm.stl` (or `_4mm`) | 0–4 | Optional under feet |
| `quiet_plunger_tip.stl` | 3 | |
| `damping_pad.stl` | 3 | or cut foam instead |
| `key_saddle_1u.stl` (or wider) | 0–3 | Keep if you leave keycaps on |
| `switch_stem_adapter_mx_std.stl` | **3** | **Replaces keycaps** (try `_tight` / `_loose` if fit is off) |
| `switch_stem_adapter_mx_dish_std.stl` | 0–3 | Flat dished top instead of tip cup |
| `switch_stem_adapter_choc_std.stl` | 0–3 | Kailh Choc v1 boards only (male prongs) |
| `sensor_holder.stl` | 1 | |
| `sensor_suction_ring.stl` | 0–1 | |

**Also buy:** 1× **3 mm rod cut to 89 mm** (axle), 3× **4-40 × 1/4"** screws, 3× **M3 × 12 + nuts**, 4× M3 heat-set inserts + M3 × 6, 4× M3 × 10 lid screws, optional **keycap puller**. No return springs: the #412 has its own.

Settings: **PLA+ or PETG**, **0.2 mm** layers, body **20–25%** infill (**≥3 walls**), levers **40%+**. Floor on bed — **no arm supports**. Details: `cad/PRINT_NOTES.txt`.

---

## Step 2 — Flash the ESP32 firmware

You will put the project software onto the ESP32.

1. Install [Arduino IDE](https://www.arduino.cc/en/software) (or PlatformIO if you already use it).
2. In Arduino IDE → **Boards Manager**, install **esp32** by Espressif.
3. Install libraries: **U8g2** (Library Manager). SD and WiFi come with the ESP32 package.
4. Open `arduino/PekoActuatorESP32/PekoActuatorESP32.ino`.
5. Plug the ESP32 in with a USB data cable (not charge-only).
6. Tools → Board → **ESP32 Dev Module**. Pick the right **COM port**.
7. Click **Upload**. Wait until it says Done.
8. Open **Serial Monitor** at **115200** baud. You should see `ACK3`.

**Phone / website control (recommended):**  
1. Copy the folder `arduino/PekoActuatorESP32/data/www/` onto the SD card as **`/www`**.  
2. SoftAP: join Wi-Fi **PekoActuator** / password **pekopeko**, open [http://192.168.4.1](http://192.168.4.1).  
3. Or home Wi-Fi: open [http://pekopresser.local/](http://pekopresser.local/).  
4. Tap **Connect Wi-Fi**, upload a macro, hit **Start**.  
5. On a phone: browser menu → **Add to Home Screen** (installable app).  
6. Online copy (GitHub Pages): `https://langerweston-web.github.io/gd-macro-presser/` — enable **Settings → Pages → GitHub Actions** on the GitHub repo. From that HTTPS site use **Bluetooth** (Chrome/Android); for Wi-Fi on iPhone always use the device `http://` page.

**Same Wi-Fi as your PC (recommended for UDP sync):**  
Create a text file on the SD card named `wifi.cfg` with two lines — your router SSID, then the password. Reboot the ESP32. It should join that network. From the PC you can then use hostname **`pekopresser.local`** (mDNS) or the IP shown on the web UI / OLED.

*(Arduino Uno “lite” sketch is in `arduino/PekoActuator` if you prefer Uno — no Wi-Fi / UDP / BLE.)*

---

## Step 3 — Wire each part

Unplug **all** power while wiring.

### Pin table (ESP32 — primary)

| What | Connect to ESP32 |
| --- | --- |
| Solenoid channel 0 MOSFET **gate** | GPIO **25** |
| Solenoid channel 1 MOSFET **gate** | GPIO **26** |
| Solenoid channel 2 MOSFET **gate** | GPIO **27** |
| Button UP | GPIO **32** (other side → GND) |
| Button DOWN | GPIO **33** (→ GND) |
| Button SELECT | GPIO **34** (→ GND) **needs a pull-up resistor to 3.3 V** |
| OLED SDA | GPIO **21** |
| OLED SCL | GPIO **22** |
| OLED VCC / GND | **3.3 V or 5 V** (check your module) / GND |
| microSD CS | GPIO **5** |
| microSD MOSI | GPIO **23** |
| microSD MISO | GPIO **19** |
| microSD SCK | GPIO **18** |
| microSD VCC / GND | **5 V or 3.3 V** (module) / GND |
| Light sensor analog out | GPIO **36** |
| Light sensor VCC / GND | 3.3 V / GND |

### Each solenoid channel (repeat 3 times)

Think of one channel like this:

```
12V PSU (+) ──► solenoid coil ──► MOSFET drain
                                     MOSFET source ──► GND (common)
                                     MOSFET gate ──► 220Ω ──► ESP32 GPIO
                                     10kΩ from gate to GND
Diode across the coil: stripe (cathode) toward 12V (+)
```

All grounds must touch: **PSU GND, MOSFET sources, ESP32 GND**.

### Power plan

```
12V wall brick ─┬─► three solenoid circuits
                └─► buck converter IN
                       buck OUT 5V ─► ESP32 5V pin
                       buck GND ─► common GND
```

You may still use USB for programming. For real play, prefer the buck 5 V so USB is optional.

### Format the SD card

1. Format the card as **FAT32**.
2. Create a folder named `macros`.
3. Put `.pam` files inside `/macros/` (the mod can upload them later too).

---

## Step 4 — Assemble the 3D parts

1. **Soft tips + feet (quieter)**  
   - Push a `soft_tip_tpu` (TPU) onto each finger's square stub (or glue a ~5 × 2 mm foam disc on).  
   - Stick **4× Ø12 rubber feet** into the corner recesses under the body. The foam mat is optional.  
   - Optional: a felt dot on each insert stop block softens the return click.

2. **Solenoid inserts (swappable mounts)**  
   - Screw a `solenoid_yoke` onto each #412 plunger end (the spring end, 4-40 × 1/4").  
   - Lay each **#412** in a `solenoid_insert_412` with the plunger and yoke pointing to the **front**. Fix it with hot glue or foam tape.  
   - Slide each insert between the floor ribs. Put **3×** `insert_spacer_1mm` between the front stop block and the insert (fewer spacers = fingertip lower).  
   - To swap actuators later, print a new insert. The body stays the same.

3. **Square body + levers**  
   - Screw the ESP32 carrier PCB onto the **rear** standoffs inside `square_body` (clear of the rear OLED console and the front solenoids).  
   - Drop each `finger_lever` into its pivot-beam slot, with the crank pointing down between the yoke cheeks and the arm out through the front-wall notch.  
   - Push the **3 mm × 89 mm rod** in through the left-wall hole, through the beam and all three levers. A dab of glue or tape over the hole keeps it in.  
   - Push an **M3 × 12** through each yoke and the crank slot, then add a nut (finger tight, the pin must turn freely).  
   - Route coil wires to the MOSFET terminals; keep them clear of the levers.  
   - **Rear OLED console (back wall, opposite the fingers):** slide the 0.96" SSD1306 (pins at the top) down the pod's side rails onto the ledge behind the angled window (~**25°** lean-back). Drop the 3× 12×12 buttons into their locators behind the three holes below the screen. Route SDA/SCL/VCC/GND along the rear wire trough to the PCB — stays clear of pivots and solenoids.  
   - USB / barrel / SD exit the **right** side wall (rear is for the display).  
   - Close with `enclosure_lid` + 4× M3 × 10 into the corner bosses.  
   - Height: each `insert_spacer_1mm` you remove lowers the fingertip ≈ 2 mm (add one to raise it). `height_shim_*` under the feet raise everything. Aim for the tip ≈ 0.5 mm above the adapter. Place the box so you can read the rear screen from above/behind while fingers reach over the keys in front.

4. **Soft tips**  
   - Already done in step 1 (`soft_tip_tpu` on the square stub).  
   - The legacy `quiet_plunger_tip` also fits the stub with a drop of glue. Never put a tip on the solenoid shaft.

5. **Key targets — pick one**

   **A — Stem adapters (recommended, no keycap)**  
   - Use a **keycap puller** to remove the three target keycaps.  
   - Push a `switch_stem_adapter_mx_*` straight onto each Cherry MX stem (cross aligned). Start with **`_std`**; if FDM is tight use `_loose`, if resin is sloppy use `_tight`. Choc boards: `switch_stem_adapter_choc_std`.  
   - Seat the soft fingertip into the adapter’s top cup (or on the dish variant).  
   - **Height:** without a keycap the top is lower. The adapter is ~**7.4 mm** tall (MX) so it recovers part of a keycap’s height. If the finger sits **high**, add `height_shim_2mm` under the presser feet; if it sits **low** / bottoms too early, remove shims or nudge the box back slightly. Finger travel ≈ **3.9 mm** still covers MX actuation (~2 mm) and near-bottom (~4 mm).

   **B — Keep keycaps (saddles)**  
   - Stick a `key_saddle` on each target keycap with double-sided tape.  
   - Place the box so fingertips hit the saddle cups at 19.05 mm pitch.

6. **Light sensor**  
   - Snap the sensor into `sensor_holder`.  
   - Stick or suction-cup it on the **corner of the monitor** where the white flash will appear.

Peek at `cad/previews/assembly_preview.png`, `cutaway.png`, and `square_body.png`.

**Lever note (v2.6.2):** fingers reach **~50 mm** past the front; \(L_\mathrm{in}/L_\mathrm{out}=51/62\), ratio ≈ **1.22**, tip travel ≈ 3.9 mm; tip force ≫ MX 45–60 gf. Longer hands add ≈ **6–12 ms** — run **Calibrate** after assembly. Optional **Quiet mode** adds a bit more; recalibrate when you turn it on.

---

## Step 5 — Mount on the keyboard

1. Set the **square body** on the desk **behind** the three keys  
   - Platformer default: **Left**, **Right**, **Jump**  
   - Two-player default: P1 jump, P2 jump, spare  
2. Fingertips should rest just above the saddles. Use height shims if needed.  
3. Confirm no wobble; a small weight on the box helps on slick desks.  
4. Plug in **12 V**, then confirm the OLED wakes up.

On the OLED (**v2.5+ menu**): **UP/DN** move, **SEL** choose, **long-press SEL** = back. Open **Test** → fire CH0 — the long fingertip should tap the stem adapter (or saddle) ~**50 mm** past the front. **System** shows FW **2.7.0**. Optional: **Calibrate → Quiet0/1/2** for soft landing (recalib after).

---

## Step 6 — Install the Geode mod

1. Install [Geode](https://geode-sdk.org/install) for Geometry Dash.  
2. Get `cursor.peko-actuator.geode` from the project’s CI / release artifact named **peko-actuator-windows**.  
3. In Geode → Mods → **Install from file** → restart GD.  
4. Pause in a level → tap the **Peko Actuator** button.  
5. Mod settings (Geode → this mod):  
   - **COM port** (Device Manager shows it; often `COM3`)  
   - **Map preset** (platformer or twoplayer)  
   - **Auto-start device** = on (uploads + arms when you enter a level)  
   - **Send UDP START/STOP/RESUME** = on  
   - **ESP32 sync host** = `pekopresser.local` (or the device IP, or `255.255.255.255` to discover)  
   - **Wireless latency compensation (ms)** — start at 0; nudge if attempts feel early/late  
   - Optional: **Also control over Wi-Fi** + host `192.168.4.1` (HTTP mirror; separate from UDP sync)

6. On the device web UI or OLED **Practice** page, set **Sync mode**:  
   - **Wireless** — attempt clock starts from UDP/BLE only  
   - **Light** — light sensor only (old behavior)  
   - **Both** — wireless starts immediately; light can fine-correct for ~400 ms  

7. In the pause panel, tap **UDP** once to discover the device. In a level you should see a small **UDP: OK …ms** label in the top-right.

### BLE fallback (only if Wi-Fi UDP is impossible)

Windows Geode mods cannot reliably host WinRT Bluetooth inside Geometry Dash. Use the companion helper instead:

1. `pip install bleak`  
2. Power the ESP32 (it advertises as **PekoPresser**).  
3. `python tools/ble_bridge.py` — type `start` / `stop` / `resume`, **or**  
   `python tools/ble_bridge.py --udp-forward` and set mod sync host to `127.0.0.1`, port `42151`.  
4. Pairing is automatic on connect; grant OS Bluetooth permission if prompted.

BLE is slower and jitterier than UDP. Prefer Wi-Fi when you can.

### Put macros on the PC

1. In the panel, click **Folder**.  
2. Drop `.xd` / `.gdr` / `.gdr.json` / `.pam` files in.  
3. For auto-start naming, prefer files like `12345_stereomadness.xd` (level id + name).  
4. **Load** → **Serial** → **Play** (or rely on auto-start).

---

## Step 7 — First calibration

Calibration measures how long the **physical** press takes — solenoids are not digitally exact. After a good calib, expect about **±1 frame at 240 FPS** (±~4 ms), not perfect every frame.

**A — Device auto-calib (recommended, v2.4)**

1. Open the device web UI → **Timing** card.  
2. Enable **Precise FreeRTOS schedule** + **Kick-and-hold**.  
3. Pick calib mode: **Optical** (sensor sees the flash) or **Mod input-echo** (GD reports the press over UDP).  
4. Tap **Calib CH0/1/2**. The device fires each coil ~10 times, computes mean ± σ, and saves lead times (µs) to SD.  
5. Results show on the web card and OLED **Calibrate** / **Stats** screens.

**B — Mod one-shot calib (still available)**

1. Connect **Serial**.  
2. Set **Calibration channel** (0–2).  
3. Enter a level, press **Calib** in the pause panel, then jump when the coil taps.  
4. The mod saves that channel’s latency (ms) and sends it to the device.

Also: enable mod **clock sync** / **frame beacons**; keep **fixed timing buffer** at **10 ms** (mod setting + OLED Sync / web Timing — same value). Match wireless latency compensation on mod + device until restarts feel locked. Try a slow practice range first.

---

## Step 8 — Everyday use

**With auto-start on (default)**

1. Power the presser (same Wi-Fi as PC for UDP).  
2. Open the level in GD.  
3. The mod uploads `<id>_<name>.pam`, arms the device, sends **UDP START**, and streams live presses.  
4. Every respawn / practice checkpoint sends **START** again. Pause → **STOP**; unpause → **RESUME**. Dying or quitting → **STOP**.

**From the phone (ESP32)**

1. Join **PekoActuator** Wi-Fi.  
2. Open `http://192.168.4.1`.  
3. Upload a `.pam`, pick it, hit Start / Stop.

**OLED alone (no PC / website optional)**

Buttons: **UP/DN** navigate, **SEL** select, **hold SEL** back; hold UP/DN to scrub numbers.

| Menu | What you can do |
| --- | --- |
| Status | Live play state, macro, frame/%, sync, wireless latency |
| Macros | Browse `/macros`, load, start, info (events/FPS), delete |
| Playback | Start / Arm / Pause / Resume / Stop |
| Sync | Wireless · Light · Both; optical on/off; threshold + live light bar; Wlat |
| Calibrate | Auto-calib per channel; edit lead µs, release lead, kick-hold |
| Practice | Start%/end%, slow-mo, precise scheduler toggle |
| Test | Fire each channel; press duration |
| Mapping | Plat / 2P presets; per-channel map |
| Stats | Attempts, best %, presses, last calib μ/σ |
| Wi-Fi / BLE | SoftAP ↔ STA, scan + on-screen password keyboard, BLE adv |
| System | Save/reload config, factory reset (confirm), FW version |

Settings sync live to the web UI over WebSocket when a browser is connected.

**OLED alone (no PC)** — quick path:

1. Macros page → select a file → load.  
2. Status page → Select starts solo playback.

---

## Troubleshooting

| Problem | Try this |
| --- | --- |
| ESP32 won’t upload | Hold BOOT, click Upload, release when it starts writing; use a data USB cable |
| No `ACK3` in Serial Monitor | Wrong COM port / baud not 115200 / cable |
| OLED blank | Check SDA=21 SCL=22, power, and I2C address 0x3C |
| Solenoid never moves | 12 V plugged in? Common GND? Gate wire on 25/26/27? Diode direction? |
| Solenoid stuck on | Missing 10 kΩ pulldown; MOSFET may be wrong type (need **logic-level**) |
| ESP32 browns out when coils fire | Coils stealing USB power — use the 12→5 V buck; thicken GND wires |
| SoftAP missing | Firmware flashed? Wait 10 s after boot; phone may need to ignore “no internet” |
| Mod can’t open COM | Close Serial Monitor / other apps using the port; run GD as usual user |
| Presses too early/late | Re-run **Calib** per channel; raise/lower latency sliders |
| Optical wait forever | Sensor facing the flash corner; raise/lower optical threshold; or set sync mode to Wireless |
| UDP: offline / stale | Same Wi-Fi? `wifi.cfg` correct? Tap **UDP** discover; try host `255.255.255.255` or SoftAP IP |
| `pekopresser.local` fails | Some Windows setups need Bonjour/mDNS; use the numeric IP from the web UI instead |
| BLE bridge finds nothing | Adapter on? Close other BLE apps; device name **PekoPresser**; `pip install bleak` |
| SD empty on device | Card FAT32? Folder `/macros`? File ends with `.pam`? |
| Too loud | Felt stop pads + foam tip discs/`soft_tip_tpu` + 10–12 mm corner feet; enable **Quiet mode** per channel (OLED Calibrate / web Timing) then **re-Calib** (adds a few ms); lower hold % / raise ramp |
| Wrong keys | Change map preset (platformer vs 2-player); shift the whole body so clamps sit over the right caps |
| Arm droops / tips too low | Print in PETG or raise body infill/walls; add height shims under feet |

---

## Quick checklist

- [ ] Parts ordered (3× Adafruit #412, ESP32, 2×1×19 female + male header strip, MOSFETs, 12 V ≥3 A, buck, OLED, SD, sensor)  
- [ ] STLs printed / ordered  
- [ ] Optional PCB ordered from gerbers zip  
- [ ] Firmware uploaded; Serial shows `ACK3`  
- [ ] Wiring matches pin table; common GND  
- [ ] Unified body + lid + 3 solenoids + saddles + sensor mounted  
- [ ] Geode mod installed; COM port set  
- [ ] Macro loaded; calibration done  
- [ ] First clear attempt with auto-start or manual Play  

You’re done — have fun, and keep fingers away from the plungers when they fire!

---

*More technical detail: `README.md`. PCB order notes: `pcb/README.md`. Print orientation: `cad/PRINT_NOTES.txt`.*
