# Changelog

## v2.7.1

- **3D verification:** every STL and the full assembly were re-checked at rest and at full stroke. Results are in [`docs/VERIFY_3D.md`](docs/VERIFY_3D.md), and you can re-run them with `tools/verify_3d.py`. Now: 23/23 STLs are single watertight bodies and there are 0 collisions.
- **Drive fixed (v2.7.0 could not press a key):** bell-crank fingers, plus a new `solenoid_yoke` screwed onto the #412 plunger (it *pulls*), an M3 cross-pin in a slack slot, and a downward tip stub. Tip travel ≈ 3.9 mm; tip force ≈ 50–260 gf.
- **Collisions fixed:**
  - inserts 22 → 17.4 mm wide (they overlapped at 19.05 pitch)
  - PCB standoffs grounded
  - PCB moved 1.5 mm off the rear-left lid boss
  - axle path and lid-screw pilot re-cut through the front-left boss
  - lid lip notched around the bosses
- **Ports aligned to the real PCB parts:** USB cable notch, Ø11.5 barrel teardrop on the jack axis, and an SD module ledge with the slot level with its socket.
- **Rear OLED pod:** leans back 25°, has 27×27 OLED rails and 12×12 button locators, and prints without supports.
- **Stem adapters:**
  - skirt removed, since it hit the switch housing
  - MX std socket 4.10/1.35 (tight 4.04/1.28, loose 4.20/1.45)
  - Choc v1 now has male prongs
  - exported deck-down
- **Printability:**
  - flat lever and flipped lid
  - foot recesses moved off the R10 corners and made 1.6 mm deep
  - foam-mat bridge removed
  - saddles get long-side lips and sit on the bed
  - `quiet_plunger_tip` is manifold, Ø7.4
- New STLs: `solenoid_yoke`, `insert_spacer_1mm`. Rest-height trim: 1 mm spacers (±5.9 mm at the tip).
- New hardware: 3 mm × 89 mm rod, 3× 4-40 × 1/4", 3× M3 × 12 + nuts, 4× M3 heat-set + M3 × 6, 4× M3 × 10. Return springs and felt dots are no longer needed.
- `fit_check.scad` and `assembly_preview.scad` rewritten (part selector, `pose` 0/1, section view). Previews re-rendered.

## v2.7.0

- **No-solder build path:** JLCPCB PCBA BOM + CPL in `hardware/jlcpcb/` (AO3400A / SS14 / JST-XH / KF301 / barrel; honest `TODO-verify` for ESP32 females); kid guide [`docs/NO_SOLDER.md`](docs/NO_SOLDER.md) + wiring [`docs/no_solder_wiring.png`](docs/no_solder_wiring.png)
- Carrier PCB redesigned for factory SMT+THT: SMD FETs/diodes/resistors, screw terminals, pluggable XH headers, right-edge barrel; gerbers refreshed
- **Stem adapters:** square ~14.5 mm keycap-style skirt + real MX + socket (4.0 / 1.22 / boss 5.5 / depth 3.8); bottom/section/on-switch/on-keyboard previews
- **Fit audit:** PCB stacked above #412 (was XY collision); bay_l 40 for DigiKey 34.4 envelope; OLED rails for 27×27; `inner_h` 52; ports raised to PCB Z — see [`docs/FIT_CHECK.md`](docs/FIT_CHECK.md)

## v2.6.2

- **Longer fingers:** reach past front ≈ **50 mm** (\(L_\mathrm{in}/L_\mathrm{out}=51/62\), ratio ≈ **1.22**); stiffening ribs; tip travel ≈ 3.9 mm; tip force ≫ MX 45–60 gf; +**6–12 ms** latency
- **Rear OLED console:** SSD1306 + UP/DN/SEL on the **back wall** (opposite fingers), angled **~25° up** for reading from above/behind; USB/SD/barrel moved to the right side wall
- **Switch stem adapters** replace keycaps: MX cross socket (tight/std/loose + dish top) and optional **Kailh Choc v1** variant
- Low cup / dish top so the finger tip cannot slip; height ~7.4 mm (MX) so ≈3.9 mm finger travel still actuates (~2 mm) and near-bottoms (~4 mm)
- Height note: bare stem is lower than a keycap — use/remove `height_shim_2mm` under the presser feet to match; saddles still available if you keep keycaps
- Docs/BOM/BUILD_GUIDE: keycap-puller install step; rear OLED notes; new STLs + previews

## v2.6.1

- **Longer finger levers (“hands”):** tip reaches **~30 mm** past the front wall; finger-like tapered shape; pitch still 19.05 mm
- Lever math: \(L_\mathrm{in}=38\,\mathrm{mm}\), \(L_\mathrm{out}=46\,\mathrm{mm}\), ratio ≈ **1.21** → ~3.9 mm tip travel; force similar to v2.6.0; **+4–8 ms** inertia — recalibrate
- More quieting: 10–12 mm foam foot pockets, optional foam base mat outline, tip foam pocket + `soft_tip_tpu`; felt stop pads kept/shown in previews
- **Quiet mode** (per channel, default OFF): kick → 25 kHz PWM hold → soft duty → release ramp; OLED Calibrate + web Timing + CFG7
- STLs: updated `finger_lever` / `square_body`; new `soft_tip_tpu`, `foam_base_mat`

## v2.6.0

- **Square finger-lever body** (~120×120×53 mm): 3× #412 solenoids inside; pivoting levers tap keys at 19.05 mm pitch — **no protruding arm**
- Lever ratio \(L_\mathrm{out}/L_\mathrm{in}=22/18\approx1.22\) (~3.9 mm tip travel); return springs/bands; +2–4 ms latency absorbed by lead calib
- **Quiet end stops:** pad pockets on lever + plunger stops (top/bottom) for adhesive felt/rubber dots ~6–8 mm
- **Modular solenoid inserts:** body has generic bay + 2×2 M3 pattern; `solenoid_insert_412` is separate (easy actuator swap later)
- **Fixed timing buffer** (default **10 ms**, 0–50): mod sends SchedPress early with clock-synced device target; ESP32 queues and fires at target−lead; late packet count on Stats/web
- New STLs: `square_body`, `finger_lever`×3, `solenoid_insert_412`×3; removed `unified_body` L-bridge; binary STL export; assembly + cutaway previews
- Docs/BOM: M3 axle, springs, felt dots, insert screws; PRINT_NOTES, README, BUILD_GUIDE updated

## v2.5.0

- **Full OLED menu** mirrors the web UI / JSON API (macros, playback, sync, calib, practice, test, map, stats, Wi-Fi scan + on-screen keyboard, BLE, system/factory reset)
- Buttons: UP/DN/SEL, long-SEL = back, hold-repeat for number edit; redraw throttled during playback (µs scheduler untouched)
- OLED setting changes share `/peko.cfg` and push live WebSocket status (`:81`); `/api/factory`, status fields `version` / `opticalThr` / `bleAdv`
- Docs: OLED menu map in README + BUILD_GUIDE; website optional

## v2.4.0

- **µs-precise device scheduling**: precomputed PAM schedule + FreeRTOS high-priority task (`esp_timer`)
- Per-solenoid **lead times (µs)**, kick-and-hold PWM, release lead — SD CFG5, web UI, OLED, `/api/settings`
- **Auto-calib** (`/api/calib`) via optical sensor or mod UDP InputEcho; mean/σ on web + OLED
- **NTP-style TimeSync**, FrameBeacon drift correction, InputEcho; mod frame-accuracy report
- Honest accuracy notes: solenoids still ± few ms (~±1 frame @ 240 FPS after calib)

## v2.3.1

- Pin Geode SDK to **v6.1.0** in CI (`build.yml` `sdk: v6.1.0`) matching `mod.json`
- Port mod sources to Geode 6 APIs: non-template `Popup`, `asp::fs::Path`, matjson `ParseError.message`, PlayLayer `init(level, dontCreateObjects)`
- Fix Windows Winsock include order (`WIN32_LEAN_AND_MEAN` / `_WINSOCKAPI_` + winsock2 before Geode)

## v2.3.0

- **Control website PWA** in `web/` (Wi-Fi HTTP/WebSocket + Web Bluetooth, macro convert/upload, practice/sync/map, Wi-Fi setup)
- GitHub Pages workflow; device serves the same UI from SD `/www` with CORS JSON API
- Docs: simple phone/PC setup; iOS uses device HTTP page (no Web Bluetooth)

## v2.2.0

- **Unified L-bridge print**: one `unified_body.stl` merges 120×120 box + arm + 3× #412 clamps (19.05 mm pitch, cable trunk, foam pockets)
- Separate only: lid, optional height shims, tips/saddles/pads/sensor — removed obsolete tower/rail/clamp/base STLs
- Updated PRINT_NOTES, previews, BUILD_GUIDE assembly

## v2.1.0

- **Wireless attempt sync**: UDP PKS1 packets (START/STOP/RESUME/DISCOVER/PING/ACK) on port 42150; mDNS `pekopresser.local`; broadcast discovery
- Mod sends START on level start, every respawn, and practice checkpoint respawns; STOP on death/exit/pause; RESUME on unpause; HUD latency indicator
- Device **sync mode** Wireless / Light / Both + wireless latency compensation (web UI + OLED); light sensor fine-correction in Both
- **BLE fallback** via `tools/ble_bridge.py` (ESP32 GATT + bleak); not in-mod WinRT — documented limits

## v2.0.0

- **3 independent solenoid channels** (ESP32 GPIO 25–27 / Uno D5–D7) with per-channel latency, mapping, calibration
- Channel map presets: platformer (L/R/J) and 2-player (P1/P2 jump + spare); PAM2 with channel byte (PAM1 still loads)
- **ESP32 primary** firmware with Wi-Fi SoftAP web UI; Uno retained as lite
- Optical sync (screen flash + TEMT6000/LDR), practice range/slow-mo, SD stats
- Mod auto-upload/arm/start/stop (`auto-start`) over USB serial and optional Wi-Fi
- Quieter plunger tips + clamp damping pads; 3-clamp slotted rail CAD
- KiCad ESP32 carrier PCB + JLCPCB gerbers (`pcb/`)

## v1.0.0

- Parse Pekobot/xdBot macros + compact `.pam`
- Drive single Arduino actuator over Win32 serial
- OLED + SD standalone playback; OpenSCAD enclosure/arm/saddle
