# JLCPCB PCBA — no-solder carrier

Factory-assembled carrier for the kid-friendly **no-solder** build. See [`docs/NO_SOLDER.md`](../../docs/NO_SOLDER.md).

## Files

| File | Use |
| --- | --- |
| [`BOM.csv`](BOM.csv) | JLCPCB BOM (LCSC part numbers) |
| [`CPL.csv`](CPL.csv) | Pick-and-place / centroid (mm, top side, origin = board SW corner) |
| [`../pcb/peko_carrier_gerbers.zip`](../../pcb/peko_carrier_gerbers.zip) | Gerbers (re-export after opening KiCad if you change footprints) |

Board outline: **100 × 70 mm**, 2-layer, 1.6 mm FR-4. Mounting holes M3 at corners (4 / 4 / 96 / 66 mm).

## Upload steps (JLCPCB)

1. **PCB** → upload `pcb/peko_carrier_gerbers.zip` (or fresh export from `pcb/peko_carrier.kicad_pcb`).
2. Confirm layers, 1.6 mm, HASL or ENIG.
3. Enable **PCB Assembly** (Economic is fine if all Basic parts; Standard OK).
4. Upload **`BOM.csv`** then **`CPL.csv`**. Confirm every LCSC match.
5. **SMT** builds the SMD parts (MOSFETs, diodes, resistors, caps).
6. Enable **THT / Through-hole assembly** for: screw terminals, JST-XH, barrel jack, ESP32 female headers. If THT is unavailable on your quote, order those parts separately and have an adult press-fit / ask a makerspace — the point of this path is you never hand-solder.
7. Parts marked **`TODO-verify`** (ESP32 female headers): look up a current Basic/Extended 2.54 mm 1×40 female on JLCPCB Parts Library before paying. Cut each strip to **19 pins**.

## Orientation

- Place the finished PCB so **`J_BARREL` faces the enclosure right-side barrel hole**.
- ESP32 DevKit plugs into `J_ESP_L` / `J_ESP_R` (USB toward the right wall USB cutout).
- JST headers along the rear edge face the rear OLED/button console.
- Screw terminals face up for coil + 12 V wires with ferrules.

## Honesty checklist

| LCSC | Status |
| --- | --- |
| C20917 AO3400A, C2480 SS14, C17557 / C17414 / C15850 / C49678 | Verified Basic |
| C242036 100 µF, C474881 KF301-2P, C129006 barrel, C14439x / C158012 JST-XH | Verified Extended |
| ESP32 1×19 / 1×40 female | **TODO-verify** — do not invent a number |
| Old BOM `C2883509`, `C124407` | **Do not use** — unverified / wrong |

Pin map unchanged vs firmware: gates GPIO **25/26/27**, OLED 21/22, buttons 32/33/34, SD 5/23/19/18, optical ADC **36**.
