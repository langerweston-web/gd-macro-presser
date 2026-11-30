# Fit check (v2.7.0)

Honest audit of printed parts vs real hardware. Source: `cad/fit_check.scad`, `cad/peko_square_fingers.scad`, `cad/peko_switch_stem_adapter.scad`. Previews: `cad/previews/fit_*.png`.

## Switch stem adapter (measured from STL, fit=std)

| Feature | Design | Measured from mesh | OK? |
| --- | --- | --- | --- |
| Cap footprint | 14.5 × 14.5 mm square, R≈1.2 | 14.5 × 14.5 | OK |
| Overall height | skirt+deck ≈ 6.2 mm | 6.2 mm | OK |
| MX cross tip-to-tip | 4.00 mm | ≈4.0 mm (arms to ±2.0) | OK |
| MX arm thickness | 1.22 mm | ≈1.22 mm (walls at ±0.61) | OK |
| Boss OD | 5.50 mm | 5.50 mm | OK |
| Socket depth | 3.80 mm | 3.80 mm from Z=0 | OK |
| Neighbor gap @ 19.05 pitch | 19.05 − 14.5 = 4.55 mm | — | OK |
| Variants | tight/std/loose + dish + choc | exported | OK |

tight: cross 3.92 / arm 1.14. loose: 4.12 / 1.34.

## Assembly table

| Part | Real size (datasheet / common) | Cavity / feature in CAD | Clearance | Status |
| --- | --- | --- | --- | --- |
| Adafruit #412 solenoid | DigiKey **34.4 × 14.0 × 17.0** mm (tabs+body); Adafruit body ≈**30** mm; Ø5 shaft; 5.5 stroke | Body pocket ≈31 mm L × 15 W × 18 H; **bay_l = 40** | Body +1 mm L; envelope vs bay **+5.6 mm** | **Fixed** (bay 38→40; cavity clear 0.5) |
| Solenoid insert `solenoid_insert_412` | — | Rails + tab holes span 28 mm; bay screws 28×18 | Tab holes ≠ bay corner screws | OK |
| Solenoid Z vs PCB | #412 H 17 | `sol_body_z0 = floor_t+8` → top Z≈27.8; PCB standoffs clear +2 mm | ≥2 mm above coil | **Fixed** (was XY collision at same Z) |
| Carrier PCB | **100 × 70** mm | Standoffs M3/heat-set; board stacks **above** #412 | XY still overlaps bay footprint; Z clears | **Fixed** (stack); route USB/barrel to right |
| ESP32 DevKit | ≈51.5 × 28.2 × ~13 (with pins) | Sits on PCB; USB → right wall cut 12×8 | Lid inner H 52; headroom after PCB ≈12 mm | OK (tight but fits) |
| OLED SSD1306 0.96" | Board ≈**27 × 27** mm | Rear shelf rails 27.4; window **28 × 16** (active area) | Board behind bezel; window shows glass | **Fixed** (was tiny bumps) |
| Tactile buttons | Cap ≈6–7 mm | Holes **Ø8.2**, pitch 16 | +1–2 mm | OK |
| microSD breakout | Often ≈40×20–25×4 | Right wall slot 14 × ~4; internal space | Slot is for card edge; breakout sits inside on `J_SD` | OK (orient card to slot) |
| Barrel jack (DC-044A class) | OD ≈10–11 mm, 5 A | Right wall **Ø11.5** at PCB height | +0.5–1 mm | OK |
| USB (DevKit) | micro/USB-C keepout ~12×8 | Right wall 12×8 at PCB Z | Align DevKit USB to cutout | OK if PCB oriented |
| M3 axle | Ø3.0 | Pivot tunnel **Ø3.2**; side access Ø3.5 | +0.2 / +0.5 | OK |
| Heat-set M3 inserts | Ø≈4.0 short | Standoff pocket Ø4.0 × 5 mm deep | Snug | OK |
| Return springs / bands | — | Hook posts Ø6 with Ø2.2 eye | — | OK |
| Lid | 120×120×2.4 + lip | Screw bosses; rear peek slot | Clears tall ESP32 | OK (inner_h 48→**52**) |
| Finger lever | L_out 62, L_in 51, t 3.6 | Slots t+clear; reach ≈50 mm past front | Neighbor gap 15.45 | OK |
| Tip vs MX + adapter | Adapter top ≈6.2 above housing | Tip Z depends on desk/keyboard height | Use `height_shim_2mm` under feet | **Calibrate** (not a hard collision) |
| Quiet pads / foam feet | Dot Ø6–8; foot Ø10–12 | Pockets Ø7 / Ø12 | — | OK |

## Collisions found & fixes

1. **PCB vs #412 (XY overlap at same height)** — The 100×70 board could not sit “behind” the solenoids (only ~16 mm behind the bay). **Fix:** tall PCB standoffs so the board stacks above the coils; `inner_h` 52 mm; ports raised to PCB Z.
2. **#412 bay short for DigiKey 34.4 envelope** — **Fix:** `bay_l` 40 mm; cavity clear 0.5 mm.
3. **OLED mount undersized** — **Fix:** 27.4 mm rails + ledge for 27×27 board.
4. **Stem adapter looked like a puck / previews hid the +** — **Fix:** 14.5 mm square keycap-style skirt + downward + socket; new bottom/section/on-switch/on-keyboard previews.
5. **Solenoid Z too high for stacked PCB** — **Fix:** `sol_body_z0 = floor_t+8`.

## Still watch / not a hard CAD fail

| Item | Note |
| --- | --- |
| PCB copper vs DevKit pin order | Carrier routing assumes a common 30-pin DevKit map (USB toward +X). **Dry-fit continuity before ordering a large PCBA run.** |
| ESP32 female header LCSC | Marked **TODO-verify** in `hardware/jlcpcb/BOM.csv` |
| Tip height on a real keyboard | Case + plate + switch + adapter vary; shims/Quiet tip change feel — run OLED **Calibrate** |
| Lever full-stroke vs bay roof | Soft-check in `fit_check.scad` part `collisions`; felt stops should limit travel before hard bind |
| DC barrel center pin | PCBA part **C129006** is ~2.0 mm center (many bricks are 2.1 mm — usually fits) |

## Preview index

| File | Shows |
| --- | --- |
| `cad/previews/fit_lid_off.png` | Top view, lid off, internals |
| `cad/previews/fit_exploded.png` | Exploded stack |
| `cad/previews/fit_section.png` | Side section solenoid + lever |
| `cad/previews/fit_oled.png` | Rear OLED / buttons |
| `cad/previews/fit_ports.png` | Right-side USB / SD / barrel |
| `cad/previews/fit_finger_mx.png` | Finger + adapter on MX |
| `cad/previews/switch_stem_adapter_bottom.png` | Underside **+** socket |
| `cad/previews/switch_stem_adapter_section.png` | Adapter cross-section |
| `cad/previews/switch_stem_adapter_on_switch.png` | On MX switch + finger |
| `cad/previews/switch_stem_adapter_on_keyboard.png` | Between normal keycaps |
