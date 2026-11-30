# Fit check (v2.7.1)

The v2.7.0 table that used to be here was wrong in several places: the drive could not work, the inserts collided, the standoffs floated and the ports were misaligned. The full re-check, with measured numbers and every fix, is in **[`VERIFY_3D.md`](VERIFY_3D.md)**.

- Model: `cad/fit_check.scad`. Every printed and bought part is placed there.
  - Use `-D 'part="<name>"'` for one part, `"all"` for the whole assembly, or `"section"` for a side cut.
  - Use `-D 'pose=0|1'` for rest or full stroke.
- Checker: `python3 tools/verify_3d.py`. It does the mesh checks and the pairwise collision test (0 collisions at rest and at full stroke in v2.7.1).
- Previews: `cad/previews/fit_*.png`.

## Quick numbers

| Item | Value |
| --- | --- |
| Finger pitch | 19.05 mm (X 40.95 / 60 / 79.05); tips 50 mm in front of the front wall |
| Tip rest height | 32.0 mm above the desk; adapter deck should be at 31.5 (0.5 mm hover) |
| Tip travel | ≈ 3.9 mm, so the key moves ≈ 3.4–3.66 mm (actuates at 2.0, bottoms out at 4.0) |
| Height trim | 0–6 × `insert_spacer_1mm` per channel (±5.9 mm at the tip), plus 2/4 mm feet shims |
| #412 | Lies on the floor in `solenoid_insert_412`; `solenoid_yoke` screws to the plunger (4-40), with an M3 × 12 cross-pin into the lever crank |
| PCB | 100 × 70 on 4 grounded standoffs with M3 heat-set inserts (Ø4.1 × 5), underside at Z 29.8 |
| Ports (right wall) | USB cable notch Y 76.5; barrel Ø11.5 at Y 87.65 / Z 37.9; SD slot 14 × 3.4 |
| Rear pod | 25° lean-back; OLED window 24 × 14; 3 × Ø8.2 button holes at 16 mm pitch |
