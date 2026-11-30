# No-solder build (kid-friendly)

**Goal:** build Peko Actuator **without a soldering iron**. A factory (JLCPCB) solders the circuit board. You only **plug** and **screw** things together. Ask an adult for the **12 V** power supply.

Wiring picture: [`no_solder_wiring.png`](no_solder_wiring.png)

Also read [`BUILD_GUIDE.md`](../BUILD_GUIDE.md) for printing, flashing, and game setup. This page is only the **no-solder hardware path**.

---

## What you order

### A. Factory board (JLCPCB PCBA)

1. Open [JLCPCB](https://jlcpcb.com/) → **Order now**.
2. Upload gerbers: [`pcb/peko_carrier_gerbers.zip`](../pcb/peko_carrier_gerbers.zip).
3. Board: **2 layers**, **1.6 mm**, HASL or ENIG is fine. Size ≈ **100 × 70 mm**.
4. Turn **PCB Assembly** **ON**.
5. Upload BOM: [`hardware/jlcpcb/BOM.csv`](../hardware/jlcpcb/BOM.csv).
6. Upload CPL (pick-and-place): [`hardware/jlcpcb/CPL.csv`](../hardware/jlcpcb/CPL.csv).
7. Confirm each LCSC part. Anything marked **`TODO-verify`** (ESP32 female headers) — search JLCPCB Parts for a **2.54 mm 1×40 female** header and substitute before checkout.
8. Enable **through-hole (THT) assembly** for screw terminals, JST-XH plugs, barrel jack, and ESP32 sockets. That is how those parts get soldered for you.
9. Order at least **2 boards** if JLCPCB requires a minimum — keep a spare.

Details: [`hardware/jlcpcb/README.md`](../hardware/jlcpcb/README.md).

### B. Pre-soldered / plug-in shopping list (you / adult buy separately)

| Item | Qty | Notes |
| --- | --- | --- |
| **ESP32 DevKit V1** (30-pin / 38-pin with **pre-soldered pins**) | 1 | Plugs into the female headers on the PCBA. USB-C or micro-USB both OK. |
| **0.96" SSD1306 OLED** I²C breakout **with header pins already soldered** | 1 | 4 pins: VCC GND SCL SDA. |
| **microSD breakout** SPI **with pins soldered** | 1 | 6 pins: VCC GND CS MOSI MISO SCK (match silk on `J_SD`). |
| **TEMT6000 / LDR light-sensor breakout** with pins | 1 | 3 pins: VCC OUT GND → `J_OPT`. |
| **Tactile buttons** on short **pre-crimped Dupont or XH leads** (or a 3-button module + Dupont cable) | 3 | UP / DN / SEL → `J_BTN`. |
| **Adafruit #412** 12 V push-pull solenoids | 3 | Coil wires → screw terminals `J_CH0`…`J_CH2` with ferrules. |
| **Mini360 / LM2596 buck** 12 V→5 V module **with pins or screw pads** | 1 | Output → `J_5V` (or power ESP32 from USB only while testing). |
| **12 V ≥ 3 A** wall supply with **5.5×2.1 mm** (or 5.5×2.0) barrel tip | 1 | Adult handles this. Plugs into board barrel `J_BARREL`. |
| **JST-XH pre-crimped cables** or **Dupont F-F** jumpers | assorted | OLED 4p, buttons 4p, optical 3p, SD 6p, 5 V 2p. |
| **Wire ferrules** (22–18 AWG) + ferrule crimper | 1 set | Adult: crimp on solenoid / 12 V wires before screw terminals. |
| **M3 screws + standoffs** | pack | Mount PCB in the printed case. |

**Do not buy** bare chips, TO-220 MOSFETs, or “solder yourself” header kits for this path.

---

## Kid wiring steps (after the board arrives)

1. **Wash hands. Unplug 12 V.** Work on a table with an adult nearby.
2. **Plug the ESP32** into the two long sockets (`J_ESP_L` / `J_ESP_R`). USB faces the **right** wall hole.
3. **OLED:** plug the 4-pin cable into `J_OLED` — match labels **VCC / GND / SCL / SDA**. Seat the screen in the **rear** angled window.
4. **Buttons:** plug UP / DN / SEL (+ GND) into `J_BTN`. Push the three buttons through the rear holes under the screen.
5. **microSD breakout:** plug into `J_SD`. Card slot should line up with the **right-side SD window** (or use a short extension).
6. **Light sensor:** plug into `J_OPT`. Aim it at the monitor corner later.
7. **Buck 5 V (optional):** plug into `J_5V` — red = 5 V, black = GND. Or skip and use USB power for the ESP32 only.
8. **Solenoids:** adult puts **ferrules** on each coil pair. Screw into `J_CH0`, `J_CH1`, `J_CH2` (no bare frayed wire).
9. **12 V:** adult plugs the barrel into `J_BARREL` on the right side — **or** screws the supply into `J_VIN` if you use a pigtail. Common ground is already on the board.
10. Close the lid. Flash firmware over USB. Never touch solenoids while powered — they get **hot**.

### Wiring table

| From | To (board) | Pins (board silk) |
| --- | --- | --- |
| ESP32 DevKit | `J_ESP_L` + `J_ESP_R` | All pins seat fully |
| OLED | `J_OLED` | 1 VCC, 2 GND, 3 SCL, 4 SDA |
| Buttons UP/DN/SEL | `J_BTN` | 1 UP, 2 DN, 3 SEL, 4 GND |
| Light sensor | `J_OPT` | 1 VCC, 2 ADC, 3 GND |
| microSD breakout | `J_SD` | 1 VCC, 2 GND, 3 CS, 4 MOSI, 5 MISO, 6 SCK |
| Buck 5 V out | `J_5V` | 1 5V, 2 GND |
| Solenoid 0 / 1 / 2 coils | `J_CH0` / `J_CH1` / `J_CH2` | 2-pin screw (polarity either way for these coils) |
| 12 V supply | `J_BARREL` or `J_VIN` | Center tip = +12 V; sleeve / other screw = GND |

ESP32 GPIO map (firmware): gates **25 / 26 / 27**, OLED **21 / 22**, buttons **32 / 33 / 34**, SD **5 / 23 / 19 / 18**, optical **36**.

---

## Safety

- **Adult only** for the 12 V brick, ferrule crimping, and first power-on.
- **Never** touch solenoid metal after it has been firing — it can burn fingers.
- Keep drinks away from the board. If anything smells like smoke, unplug 12 V **first**, then USB.
- Use a supply rated **≥ 3 A at 12 V**. A weak phone charger is not enough and is unsafe for this load.
- The barrel part on the PCBA is rated **5 A** (LCSC **C129006**, ~2.0 mm center). Confirm tip size on your adapter.

---

## What still might need a solder joint?

With JLCPCB **SMT + THT** assembly and **pre-pinned** modules, the intended answer is: **nothing you have to solder.**

Honest exceptions:

| Situation | What to do |
| --- | --- |
| JLCPCB quote refuses THT | Ask a makerspace / adult to solder only the THT connectors — or pick modules that screw/clamp. |
| ESP32 / OLED / SD sold **without** pins | Buy the **pre-soldered** version instead. Do not start soldering those yourself for this path. |
| Solenoid wires too short / no ferrules | Adult: ferrules or a screw-terminal adapter. Still no board soldering. |
| `TODO-verify` female headers | Confirm LCSC on JLCPCB before ordering; wrong socket = ESP32 will not seat. |

---

## Print / case notes

Use the **v2.6.2+** square body: rear angled OLED + **right-side** USB / SD / barrel. PCB orientation: barrel and ESP32 USB toward that right wall. See CAD `port_cuts()` in `cad/peko_square_fingers.scad`.
