# 3D verification — v2.7.1

This is an independent check of every printed part and of the whole assembly. I did not trust the v2.7.0 notes in `FIT_CHECK.md`. Every number below was measured again from the meshes.

**How it was checked**

- **Mesh checks.** Every STL in `cad/stl/` was loaded with trimesh and checked for:
  - watertight surface and number of bodies
  - degenerate faces and volume
  - bounding box in mm
  - flat bed face
  - faces steeper than 50° from vertical (overhangs)
  - wall thickness under 0.8 mm (ray cast inward from 40–150 k surface samples)
- **Re-export check.** The v2.7.0 STLs were re-exported from their `.scad` files and matched the committed files.
- **Collision check.** `cad/fit_check.scad` places every printed part and every bought part (as ghosts) where it goes. This is done at rest (`pose=0`) and at full solenoid stroke (`pose=1`).
  - `tools/verify_3d.py` exports 47 solids and intersects every pair with manifold3d. A collision is any overlap over 0.5 mm³.
  - Contact gaps were measured with nearest-point distances on dense surface samples. They are accurate to about ±0.05 mm.
- **Re-run it:** `python3 tools/verify_3d.py --out /tmp/peko_verify`. It needs openscad, trimesh, manifold3d and scipy.
- **Software:** OpenSCAD 2021.01.

**Result for v2.7.1**

- 23/23 STLs are single, watertight, positive-volume bodies that sit flat on the bed.
- 0 collisions at rest and 0 at full stroke.
- One zero-area sliver triangle is left in `square_body` (at the SD column/gusset seam). It is still watertight and harmless to slicers.

## 1. What was wrong in v2.7.0, and the fix

| Part | Check | Result (v2.7.0) | Fix (v2.7.1) |
| --- | --- | --- | --- |
| Drive (lever + #412) | Mechanism | **Could not work.** The plunger ran horizontally and parallel to the lever arm, giving about 6.5 mm of effective input arm, so the tip force was about 5 gf. The #412 **pulls** (its spring end retracts) but the design assumed it pushes. The tip stub pointed forward, not down. | Redesigned as a **bell crank**. A vertical crank (31.5 mm) is pulled back by a printed **yoke** screwed onto the plunger (4-40 thread) with an M3 cross-pin in a slotted crank. A 3.5 mm slack slot lets the plunger get moving first. The stub now points down. Tip travel is 2 × 62/31.5 ≈ **3.9 mm**. Tip force ≈ 0.51 × plunger force ≈ 50–260 gf over the strong last 2 mm. |
| `solenoid_insert_412` | Collision | The three inserts were 22 mm wide at 19.05 pitch, so neighbours overlapped. | 17.4 mm wide (1.65 mm gap). Floor guide ribs and front stop blocks added. Removable 1 mm `insert_spacer_1mm` parts (0–6, 3 nominal) trim the rest height by ±5.9 mm at the tip. |
| `square_body` PCB standoffs | Support | The standoffs floated in mid-air and didn't reach the floor. The top stops were also floating. | Standoffs grounded on the floor (Ø7.5, heat-set pocket Ø4.1 × 5). Floating stops removed. |
| `square_body` / `enclosure_lid` | Fit | The lid lip overlapped the 4 screw bosses. The 2.2 mm top chamfer left a knife edge at the wall top. | Chamfer 1.0, lip-seat cut removed, lip notched around the bosses. Bosses are now full height. The lid is exported upside down, ready to print. |
| `square_body` | Port alignment | The USB cut was about 57 mm from where the DevKit USB actually is. The barrel hole was about 11 mm off the jack. A crossbar blocked the SD slot. | USB: open-top cable notch derived from the DevKit position (Y 76.5, 8 wide, from Z 40). Barrel: teardrop Ø11.5 on the DC-044A axis (Y 87.65, Z 37.9), with 1.0 mm radial clearance to a Ø9.5 plug. SD: a 42 × 24 module sits on a column plus a wall ledge, and the 14 × 3.4 slot is level with its socket. |
| `square_body` rear console | Fit / print | The screen was vertical inside a tunnel. The wedge tilted down. Backing blocks covered the buttons. The middle button hit the OLED. There was a 10 mm flat overhang. | Replaced with a rear **pod** that sits on the desk and leans back 25°. It has a 24 × 14 OLED window, side rails and a chamfered ledge for a 27.3 × 27.8 board, 3 × Ø8.2 holes for 12 × 12 tactile buttons with side locators, and no bridge over the cavity. |
| `square_body` | Collision (new in v2.7.1 work) | The front-left lid boss sat on the axle line, and the pivot beam plugged that boss's screw pilot from Z 39.8 to 50.8. | Axle bore cut through the boss. All 4 pilots are re-cut after the union; ray tests confirm they are clear down to the floor. |
| `square_body` | Collision (new in v2.7.1 work) | The rear-left PCB corner clipped the lid boss (1.2 mm³). | PCB origin moved 1.5 mm toward the front. All ports are derived from the PCB position, so they moved with it. |
| `square_body` | Thin wall | The Ø12 foot recesses (inset 7) broke out of the R10 rounded corners. Their 2.4 depth also left a 0.4 mm skin under the bosses. | Recesses moved onto the corner-radius centre (inset 10) and made 1.6 mm deep, leaving a 1.2 mm floor. |
| `square_body` | Overhang | The foam-mat recess made a 112 mm bridge. | Recess disabled (`foam_mat_recess = false`). The mat is now just a separate cut guide. |
| `finger_lever` | Print | Not printable flat. | Flat 2D profile extruded 3.6 mm. It prints lying down with 891 mm² on the bed and no overhangs. |
| Switch stem adapter (MX) | Fit | A skirt landed on the switch housing, so it bottomed out before the key. The std socket was 4.0/1.22, which is tighter than real stems (arm 1.25–1.30). | Skirt removed. Ø5.5 boss, 14.5 × 2.4 deck at 4.4 mm, Ø6 × 1 cup. Socket std **4.10/1.35**, tight 4.04/1.28, loose 4.20/1.45, 3.8 deep. Exported upside down with the deck on the bed. |
| Switch stem adapter (Choc) | Fit | It had an MX-style socket, but a Choc v1 *switch* has the holes and the *cap* has the prongs. | Two male prongs, 2.9 × 1.1 × 3.0 mm, at 5.7 mm pitch. |
| `quiet_plunger_tip` | Mesh | Non-manifold: the rim touched the body on a zero-thickness edge. Its rim and bore wall were 0.75 and 0.9 mm. | Overlap by eps (now 1 body). OD 7.0 → 7.4 (rim 0.95 mm). |
| `key_saddle_*` | Print / overhang | The part floated 1.8 mm below Z 0. The spacebar plate was a 112 mm bridge between its end lips. | Exported with the lips on the bed. Long-side lips added to every size, so the plate bridges at most about 16 mm. |
| `fit_check.scad` / `assembly_preview.scad` | Model | The ghost PCB was at the wrong Z and Y, and ghosts didn't match the parts. | Rewritten. Every part has a selector, and there is a `pose` 0/1 switch plus a `section` view. |

## 2. Mesh checks (v2.7.1 STLs)

All files: watertight, 1 body, 0 degenerate faces (except the one sliver noted above), and Z min = 0.

"Overhang" below means the area of faces steeper than 50° that don't touch the bed.

| Part | Bounding box (mm) | Volume (mm³) | On bed (mm²) | >50° faces (mm²) | What those faces are | Result |
| --- | --- | --- | --- | --- | --- | --- |
| square_body | 120 × 144 × 54.8 | 149 648 | 15 134 | 1 784 | Pivot-beam underside bridges (≤ 13.5 mm), Ø3.2 axle bore, Ø12 foot-recess ceilings, vent / SD / cable slot tops (≤ 14 mm), the 24 mm OLED window top (an inclined bridge), and button holes (30°) | PASS |
| enclosure_lid | 120 × 120 × 3.8 | 51 488 | 13 633 | 0 | — | PASS |
| finger_lever | 40.6 × 71 × 3.6 | 3 210 | 892 | 0 | — | PASS |
| solenoid_insert_412 | 17.4 × 34.6 × 13 | 3 143 | 602 | 0 | — | PASS |
| solenoid_yoke | 10 × 9 × 17 | 724 | 83 | 8.6 | Tops of the Ø3.3 holes | PASS |
| insert_spacer_1mm | 14 × 5.5 × 1 | 77 | 77 | 0 | — | PASS |
| soft_tip_tpu | 8 × 8 × 7 | 261 | 50 | 0 | — | PASS |
| switch_stem_adapter_mx_std / tight / loose | 14.5 × 14.5 × 6.8 | 542 / 544 / 539 | 181 | 28 | Ø6 cup ceiling (bridge) | PASS |
| switch_stem_adapter_mx_dish_std | 14.5 × 14.5 × 6.8 | 523 | 97 | 114 | Shallow dish dome facing the bed | PASS (socket version recommended) |
| switch_stem_adapter_choc_std | 14 × 14 × 8.6 | 515 | 167 | 28 | Cup ceiling | PASS |
| key_saddle_1u / 1_25u / spacebar | 18.7 / 23.2 / 114.7 × 18.7 × 6.9 | 907 / 1 038 / 3 547 | 64 / 73 / 256 | 282 / 358 / 1 773 | Plate underside bridging between lips (≤ 16 mm) | PASS |
| plunger_tip / quiet_plunger_tip | 8 / 8.8 Ø × 12 | 241 / 319 | 15 / 22 | 36 / 40 | 0.5–0.7 mm flange ledges | PASS |
| sensor_holder / sensor_suction_ring | 22 × 36.2 × 6.6 / 26 × 26 × 4 | 2 321 / 1 364 | 614 / 473 | 56 / 0 | 3 × 3 pocket bridges | PASS |
| height_shim_2mm / 4mm, foam_base_mat, damping_pad | — | — | full face | 0 | — | PASS |

**Walls under 0.8 mm (ray-cast):**

- **Body:** none, apart from the acute 65° edge where the inclined pod face meets the desk. That is geometry, not a thin wall.
- **Lever, insert, yoke, Choc adapter, saddle and spacer:** minimum 1.0–2.2 mm.
- **MX adapter:** the Ø5.5 boss wall at the four cross tips is **0.70 mm** (0.59 at the socket corners). Real MX keycaps have the same Ø5.5 stem. A thicker boss would rub inside the switch housing, so this is left as is and **reported only**. Print with 0.12–0.16 mm layers, or use resin.

**Holes:**

- Lid screw clearance: Ø3.3.
- Wall axle hole: Ø3.4.
- Yoke cross-pin: Ø3.3.
- Axle bore: Ø3.2 for a 3 mm rod.
- Self-tap pilots: Ø2.6.
- Heat-set pockets: Ø4.1 × 5.

All are inside the 3.2–3.4 (clearance) and 4.0–4.2 (heat-set) bands.

## 3. Assembly collisions (manifold intersection, all pairs)

There are 33 solids in each pose: body, lid, 3 levers, 3 yokes, 3 #412 (frame + plunger), 3 inserts, 3 spacer stacks, 3 cross-pins, the TPU tips, axle, PCB, PCB screws, DevKit (with headers and USB), USB plug + cable, barrel jack, barrel plug, terminals + C1, SD module, OLED + Dupont plug, buttons, and the 3 MX switches + adapters.

| Pose | Pairs | Over 0.5 mm³ | Result |
| --- | --- | --- | --- |
| Rest (pose 0) | 528 | 0 | PASS |
| Full stroke (pose 1) | 528 | 0 | PASS |

**Contact gaps** (the parts should touch; anything over 0.5 mm would be flagged):

| Contact | Gap (mm) | Result |
| --- | --- | --- |
| PCB on standoffs / screws on PCB | 0.01 / 0.00 | PASS |
| #412 on insert floor / insert on body floor | 0.00 / 0.00 | PASS |
| Spacers to stop block / spacers to insert | 0.00 / 0.00 | PASS |
| Plunger end to yoke (rest and stroke) | 0.00 / 0.00 | PASS |
| Cross-pin in yoke / pin to crank slot (rest, stroke) | 0.00 / 0.20, 0.14 | PASS |
| Axle in bore / axle in lever hub | 0.10 / 0.10 | PASS |
| Lever to pivot slot (side clearance) | 0.20 | PASS |
| Lid on wall top | 0.00 | PASS |
| OLED on rails / buttons on face plate | 0.01 / 0.00 | PASS |
| DevKit on headers / barrel and terminals on PCB | 0.00 / 0.00 | PASS |
| SD module on ledge | 0.00 | PASS |
| TPU tip on lever stub | 0.00 | PASS |

**Running clearances** (moving parts must not touch):

| Clearance | Gap (mm) |
| --- | --- |
| Lever to lid (rest and stroke) | 2.6 |
| Yoke cheek to crank | 1.2 each side |
| Neighbouring inserts | 1.65 |
| Barrel overmold to wall hole | 1.0 |
| USB plug to wall | 1.0 |
| OLED to PCB | 2.2 |
| SD to PCB | 3.0 |

## 4. Fingers, keys and ports

| Check | Result | Status |
| --- | --- | --- |
| Pitch | Channel X = 40.95 / 60.00 / 79.05 mm, so 19.05 mm apart | PASS |
| Tip on adapter centre | The tip and the adapter centre match at (X, Y −50.0), i.e. 50 mm in front of the front wall | PASS |
| Rest height | TPU tip face at Z 32.0; adapter deck top at 31.5 (0.5 mm hover) | PASS (set up with spacers and shims) |
| Travel | Tip centre drops 3.9 mm (the boot edge drops 4.16 because of the 3.64° tilt). The key moves 3.4–3.66 mm, which is past the 2.0 mm actuation point and at least 0.34 mm short of the 4.0 mm bottom-out. | PASS |
| Adapter vs plate and neighbours | At full stroke the deck is still 0.74–1.0 mm above the housing top. Neighbouring decks are 4.55 mm apart. The tip slides only 0.78 mm across the 14.5 mm deck. | PASS |
| USB | The DevKit micro-USB is at case (60.1, 83.2, 43.0). The plug and cable reach the 8 mm right-wall notch, with 1.0 mm clearance. | PASS |
| Barrel | The jack axis (Y 87.65, Z 37.9) is concentric with the Ø11.5 teardrop. The jack face is 6.6 mm inside the wall, so a standard plug overmold (≥ 10 mm) reaches it. | PASS |
| SD | The slot (Z 35.6–39.0, 14 wide) is level with the module socket (Z 36.0–38.0) and centred on it. | PASS |
| OLED / buttons | The 24 × 14 window covers the 0.96" active area (≈ 21.7 × 10.9). The buttons are 16 mm apart and clear the OLED by 3.0 mm. | PASS (glass offset not verified) |

**SayoDevice O3C fit (report only, nothing changed):**

- The O3C is about 64 × 51 × 30–38 mm with 3 keys in a row. If its pitch is 19.05 (likely, but I couldn't confirm it), the three tips line up.
- The key row has to sit 50 mm in front of the Peko front wall. With the keys around the middle of the O3C, that leaves roughly 25 mm between the O3C's back edge and the Peko.
- **Height:** the MX housing tops need to be at about 24.7 mm above the desk for the 0.5 mm hover. That is 31.5 − 6.8 (adapter height).
- You can adjust this with the insert spacers (±5.9 mm at the tip) and the 2/4 mm feet shims.
- The O3C case top under the lever arms (Z ≈ 32–47) must stay below the arms. This is not verified.

## 5. Not verified (no physical parts here)

- **Adafruit #412:** the real plunger length when off (20.9 mm from the frame is assumed), the 4-40 hole depth, the force curve (0.5 N at start / ≥5 N closed from the datasheet), and whether 2 mm of useful stroke after the slack gives enough force on every key.
- **OLED:** the glass offset on the SSD1306 board and the exact board size (27.3 × 27.8 assumed).
- **Bought parts:** actuator height of the 12 × 12 tactile buttons, SD module variants (42 × 24 assumed), real DevKit size (55 × 28 × 13 with USB assumed), DC-044A body length, and the PCB C1 height under the DevKit (≈ 0.8 mm clearance with 8.5 mm headers).
- **Keyboards:** O3C pitch and height, and real MX stem tolerances from your printer. Print the tight/std/loose set and test.
- **CAD only:** nothing was printed. **Print one channel first** (body corner or full body, one lever, yoke, insert, spacers, adapter) and check the stroke by hand before printing all three.

## 6. Previews

All in `cad/previews/`:

- **Fit renders:** `fit_assembly_rest.png`, `fit_assembly_stroke.png`, `fit_section_rest.png`, `fit_section_stroke.png`, `fit_ports.png`, `fit_oled.png`
- **Assembly:** `assembly_preview.png`, `assembly_stroke.png`, `cutaway.png`, `print_orient.png`
- **Single parts:** `square_body.png`, `enclosure_lid.png`, `finger_lever.png`, `solenoid_insert_412.png`, `solenoid_yoke.png`, `soft_tip_tpu.png`
- **Stem adapters:** `switch_stem_adapter*.png` (including `switch_stem_adapter_choc.png`)
