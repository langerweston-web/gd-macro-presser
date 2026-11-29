# Peko Actuator carrier PCB

2-layer FR-4, **100 × 70 mm**, 1.6 mm — ESP32 DevKit V1 headers, 3× logic-level MOSFET channels (IRLZ44N), flyback diodes, screw terminals, OLED/SD/button/optical headers.

## Order (JLCPCB)

1. Upload `gerbers/peko_carrier_gerbers.zip`
2. 2 layers, 1.6 mm, HASL or ENIG, default colors OK
3. Assemble through-hole parts yourself (see `BOM.csv`)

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

Solenoid coils: 12 V supply → coil → MOSFET drain; source → GND; 1N4007 across coil.
