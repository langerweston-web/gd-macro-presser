# Peko Actuator carrier PCB

2-layer FR-4, **100 × 70 mm**, 1.6 mm — ESP32 DevKit V1 on dual female headers, 3× **AO3400A** channels, SS14 flybacks, KF301 screw terminals, JST-XH for OLED/buttons/optical/SD, barrel jack.

## No-solder / JLCPCB PCBA (preferred)

Follow [`docs/NO_SOLDER.md`](../docs/NO_SOLDER.md). Upload gerbers here plus:

- [`hardware/jlcpcb/BOM.csv`](../hardware/jlcpcb/BOM.csv)
- [`hardware/jlcpcb/CPL.csv`](../hardware/jlcpcb/CPL.csv)

Enable **SMT + THT** assembly. Do not invent LCSC IDs marked `TODO-verify`.

## Order (JLCPCB) — boards only

1. Upload [`pcb/peko_carrier_gerbers.zip`](peko_carrier_gerbers.zip)
2. 2 layers, 1.6 mm, HASL or ENIG
3. Prefer PCBA (above). Hand-solder path is retired for kids.

## Open in KiCad

Open `peko_carrier.kicad_pro` in KiCad 7+. Footprints are embedded in the PCB file.

## Pin map (matches ESP32 firmware)

| Net | ESP32 GPIO | Function |
| --- | --- | --- |
| CH0_GATE | 25 | MOSFET Q1 gate |
| CH1_GATE | 26 | MOSFET Q2 gate |
| CH2_GATE | 27 | MOSFET Q3 gate |
| BTN_UP/DN/SEL | 32 / 33 / 34 | menu buttons |
| SDA/SCL | 21 / 22 | OLED |
| SD CS/MOSI/MISO/SCK | 5 / 23 / 19 / 18 | microSD |
| OPT_ADC | 36 | TEMT6000 / LDR |

Solenoids: **Adafruit #412** (12 V). Coil → MOSFET drain; source → GND; 1N4007 across coil.
