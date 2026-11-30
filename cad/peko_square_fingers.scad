// ============================================================
// Peko Actuator — SQUARE finger-lever body (v2.7.0)
// Everything in one ~120×120 box: ESP32/PCB/OLED/SD + 3× #412
// solenoids + long pivoting finger levers (hands reach past front).
//
// Lever math (side view) — long “hands” (v2.6.2+):
//   axle_y = 12 mm from front face → tip past wall ≈ 50 mm
//   L_in  = 51 mm  (pivot → plunger contact)
//   L_out = 62 mm  (pivot → fingertip)
//   ratio = L_out/L_in ≈ 1.22
//   usable plunger stroke ≈ 3.2 mm → tip travel ≈ 3.9 mm
//   F_tip ≈ F_plunger / 1.22  (≥45–60 gf MX with #412 mid-stroke)
//   Stops limit tip to ~3.5–4.0 mm. Stiffening ribs on output arm.
//   Added latency ≈ 6–12 ms (longer finger) — recalibrate lead.
//
// v2.7.0 fit fixes:
//   - PCB on tall standoffs clearing #412 tops (XY may overlap solenoids)
//   - OLED shelf sized for 27×27 SSD1306; button holes 8.2 for 6–7 mm caps
//   - #412 DigiKey envelope 34.4×14×17 (body ≈30); bay_l clears 34.4
//   - Right-wall USB/SD/barrel Z aligned to elevated PCB
//
// Exports: body | lid | finger | insert | shim | soft_tip | foam_mat | preview | cutaway
// ============================================================

/* [Case] */
outer_size = 120.0;
wall = 2.6;
floor_t = 2.8;
lid_t = 2.4;
inner_h = 52.0;            // v2.7: room for PCB stacked above #412 + ESP32
corner_r = 10.0;
top_chamfer = 2.2;
lip = 1.4;

pcb_l = 100.0;
pcb_w = 70.0;
pcb_hole_xy = [[4,4],[4,66],[96,4],[96,66]];
// Standoff top (= PCB bottom). Must clear sol_body_z0 + sol_H.
pcb_standoff_h = 22.0;     // floor_t+4+standoff ≈ PCB at Z≥29; #412 top ~34 → raise sol lower / see below
pcb_clear_above_sol = 2.0;

foot_recess = 2.4;          // deep enough for 10–12 mm adhesive bumpers
rubber_foot_d = 12.0;       // pocket Ø for ~10–12 mm foam/rubber feet
foam_mat_inset = 4.0;       // optional thin foam base mat outline (underside)
foam_mat_t = 0.8;           // shallow cut so mat seats flush
m3 = 3.2;
boss_od = 9.5;
boss_id = 2.6;
screw_xy_inset = 7.0;

sd_slot_w = 14.0;
sd_slot_h = 2.2;
usb_w = 12.0;
usb_h = 8.0;
barrel_d = 11.5;
cable_slot_w = 14.0;
cable_slot_h = 8.0;

vent_slot_l = 18.0;
vent_slot_w = 1.8;
vent_count = 5;
vent_pitch = 4.5;

/* [Rear OLED console — back wall, opposite fingers] */
// Screen faces up+back so it’s readable from above/behind the box.
oled_tilt = 25.0;          // degrees from vertical (top tips outward/up)
oled_win_w = 28.0;
oled_win_h = 16.0;
oled_bezel_w = 52.0;
oled_bezel_h = 42.0;
oled_protrude = 10.0;      // how far the console sticks past the rear wall
btn_d = 8.2;
btn_pitch = 16.0;

/* [Adafruit #412] */
// DigiKey envelope 34.4 × 14.0 × 17.0 (L includes mounting tabs).
// Adafruit copy: body ≈ 30 mm. Cavity uses body length; bay clears envelope.
sol_W = 14.0;              // across pitch (X)
sol_H = 17.0;              // vertical (Z)
sol_body_L = 30.0;         // ferromagnetic body depth (Y)
sol_envelope_L = 34.4;     // tabs + body (DigiKey)
plunger_d = 5.0;
stroke = 5.5;
mount_span = 28.0;         // #412 tab hole span (X)
mount_hole_d = 3.2;
cavity_clear = 0.5;
key_pitch = 19.05;

/* [Modular solenoid bay / insert] */
// Body keeps a generic bay + 2× M3 pattern; #412 lives on a separate insert
// so a later actuator only needs a new insert STL.
bay_w = 22.0;
bay_l = 40.0;              // clears 34.4 envelope + insert walls
bay_h = 20.0;
bay_floor = 2.0;
insert_clear = 0.25;
// Universal screw pattern on bay floor (matches insert posts)
bay_screw_span_x = 28.0;
bay_screw_span_y = 18.0;
bay_screw_d = 3.2;

/* [Quiet stop pads — adhesive felt/rubber dots ~6–8 mm] */
pad_d = 7.0;               // pocket diameter for 6–8 mm dots
pad_t = 1.6;               // pocket depth (dot thickness ~1–2 mm)

/* [Lever geometry — longer finger / hand (v2.6.2)] */
// Tip reaches ~50 mm past the front wall.
// Pivot forward + plunger attach farther back keeps ratio ~1.22
// (~3.9 mm tip travel; F_tip ≈ F/#412 / 1.22 ≫ MX 45–60 gf).
L_in = 51.0;               // pivot → plunger pad
L_out = 62.0;              // pivot → tip center
lever_t = 3.6;             // thickness (along X / pitch) — stiffer
lever_beam_w = 8.0;        // beam height in Z near knuckle
pivot_d = 3.2;             // M3 axle clearance
tip_stub_d = 5.0;          // press-fit quiet tip (same as #412 shaft)
tip_stub_len = 8.0;
tip_foam_d = 5.0;          // ~5 mm foam/rubber disc in tip face
tip_foam_t = 2.0;          // ~2 mm thick
axle_y = 12.0;             // absolute Y from front face to axle center
axle_z = 10.0;             // from floor top to axle center
// reach_past_front = L_out - axle_y ≈ 50 mm
finger_slot_clear = 1.2;
return_hook = true;
rib_h = 2.2;               // vertical stiffening ribs on long finger
rib_t = 1.2;

/* [Height shim] */
shim_t = 2.0;
shim_foot_d = 14.0;

/* [Export] */
// "body" | "lid" | "finger" | "insert" | "shim" | "soft_tip" | "foam_mat" | "preview" | "cutaway"
part = "preview";

eps = 0.05;
$fn = 48;

inner_size = outer_size - 2*wall;
outer_h = floor_t + inner_h + lid_t;

// Three channel X centers (left → right), case coords
function ch_x(i) = outer_size/2 + (i - 1)*key_pitch;

// Solenoid cradle: plunger faces FRONT (−Y). Body sits behind axle.
sol_plunger_y = axle_y + L_in;          // contact roughly under plunger tip
sol_body_y0 = sol_plunger_y + 2;        // body starts just behind contact
// Lower #412 so PCB can stack above with ESP32 under the lid
sol_body_z0 = floor_t + 8;              // plunger center ≈ floor_t+8+8.5 → aligns with lever pad

function screw_pts() = [
    [screw_xy_inset, screw_xy_inset],
    [outer_size - screw_xy_inset, screw_xy_inset],
    [screw_xy_inset, outer_size - screw_xy_inset],
    [outer_size - screw_xy_inset, outer_size - screw_xy_inset]
];

module rounded_square(s, h, r) {
    hull() for (x = [r, s-r], y = [r, s-r])
        translate([x, y, 0]) cylinder(h=h, r=r);
}

module chamfered_rounded_square(s, h, r, ch) {
    hull() {
        rounded_square(s, max(eps, h - ch), r);
        translate([ch, ch, h - ch])
            rounded_square(s - 2*ch, ch, max(0.8, r - ch));
    }
}

module case_shell() {
    difference() {
        chamfered_rounded_square(outer_size, floor_t + inner_h, corner_r, top_chamfer);
        // cavity
        translate([wall, wall, floor_t])
            rounded_square(inner_size, inner_h + eps, max(0.5, corner_r - wall));
        // lid lip seat
        translate([wall - lip, wall - lip, floor_t + inner_h - lip])
            rounded_square(inner_size + 2*lip, lip + eps, max(0.5, corner_r - wall + lip));
    }
}

module lid_bosses() {
    for (p = screw_pts())
        translate([p[0], p[1], floor_t])
            difference() {
                cylinder(h = inner_h - 0.4, d = boss_od);
                translate([0, 0, -eps]) cylinder(h = inner_h + 1, d = boss_id);
            }
}

module foot_recesses() {
    // 4 corner pockets for 10–12 mm adhesive foam/rubber bumpers
    for (p = screw_pts())
        translate([p[0], p[1], -eps])
            cylinder(h = foot_recess + eps, d = rubber_foot_d);
}

module foam_mat_outline_cut() {
    // Shallow underside outline — seat an optional thin foam base mat
    translate([foam_mat_inset, foam_mat_inset, -eps])
        rounded_square(outer_size - 2*foam_mat_inset, foam_mat_t + eps,
                       max(1.0, corner_r - foam_mat_inset));
}

// Cut template / optional TPU mat — print or use as knife guide
module foam_base_mat() {
    difference() {
        rounded_square(outer_size - 2*foam_mat_inset, 1.5, max(1.0, corner_r - foam_mat_inset));
        for (p = screw_pts())
            translate([p[0] - foam_mat_inset, p[1] - foam_mat_inset, -eps])
                cylinder(h = 2, d = rubber_foot_d + 1.5);
    }
}

// Soft tip for TPU (or PLA shell + foam disc) — press onto lever Ø5 stub
module soft_tip_tpu() {
    body_h = 7.0;
    difference() {
        union() {
            cylinder(h = body_h, d = tip_stub_d + 2.4);
            // striking face flange
            translate([0, 0, body_h - 1.2])
                cylinder(h = 1.2, d = tip_stub_d + 3.2);
        }
        // press-fit onto lever stub
        translate([0, 0, -eps])
            cylinder(h = body_h - tip_foam_t - 0.4, d = tip_stub_d + 0.15);
        // face pocket for ~5×2 mm foam/rubber disc (also soft when printed in TPU)
        translate([0, 0, body_h - tip_foam_t])
            cylinder(h = tip_foam_t + eps, d = tip_foam_d + 0.2);
    }
}

module port_cuts() {
    // Ports on RIGHT side wall — Z matched to elevated PCB (v2.7)
    // PCB bottom ≈ floor_t + 4 + pcb_standoff_h; barrel/USB sit near board edge
    pcb_z = floor_t + 4 + pcb_standoff_h;
    translate([outer_size - wall - eps, outer_size/2 - usb_w/2, pcb_z + 1])
        cube([wall + 2*eps, usb_w, usb_h]);
    translate([outer_size - wall - eps, outer_size/2 + 18, pcb_z + 2 + barrel_d/2])
        rotate([0, 90, 0]) cylinder(h = wall + 2*eps, d = barrel_d);
    translate([outer_size - wall - eps, wall + 10, pcb_z - 1])
        cube([wall + 2*eps, sd_slot_w, max(sd_slot_h + 1.6, 4.0)]);
    // Left side cable slot (solenoid harness / optical lead)
    translate([-eps, outer_size/2 - cable_slot_w/2, floor_t + 10])
        cube([wall + 2*eps, cable_slot_w, cable_slot_h]);
    // Vents left/right (keep clear of right-side ports)
    for (side = [0, 1]) {
        x = side ? outer_size - wall - eps : -eps;
        for (i = [0:vent_count-1]) {
            y = wall + 28 + i*vent_pitch;
            if (!(side == 1 && y > outer_size/2 - 20 && y < outer_size/2 + 30))
                translate([x, y, floor_t + 26])
                    cube([wall + 2*eps, vent_slot_w, vent_slot_l]);
        }
    }
}

// Rear (back) wall console: OLED + UP/DN/SEL, angled slightly up.
module rear_oled_console_solid() {
    cx = outer_size/2;
    z0 = floor_t + 14;
    w = oled_bezel_w;
    h = oled_bezel_h;
    d = oled_protrude;
    top_out = d + (h * 0.45) * tan(oled_tilt);
    // Bond to outer rear face only (avoid overlapping shell wall)
    translate([cx - w/2, outer_size - 0.2, z0])
        hull() {
            cube([w, 0.4, h]);
            translate([2, d, 2])
                cube([w - 4, 0.4, h * 0.5]);
            translate([4, top_out, h - 2])
                cube([w - 8, 0.4, 2]);
        }
}

module rear_oled_face_cuts() {
    cx = outer_size/2;
    z0 = floor_t + 14;
    // Window + buttons through wedge and rear wall (single pass)
    translate([cx - oled_win_w/2, outer_size - wall - 1, z0 + oled_bezel_h - oled_win_h - 8])
        cube([oled_win_w, wall + oled_protrude + 6, oled_win_h]);
    for (i = [0:2])
        translate([cx + (i - 1)*btn_pitch, outer_size - wall - 1, z0 + 9])
            rotate([-90, 0, 0])
                cylinder(h = wall + oled_protrude + 6, d = btn_d);
}

module rear_oled_internal() {
    // Shelf + posts for 27×27 SSD1306 (v2.7 — was undersized bumps)
    cx = outer_size/2;
    z0 = floor_t + 14;
    yw = outer_size - wall;
    oled_mount = 27.4; // board + 0.4 clearance
    hull() {
        translate([cx - 24, yw - 12, floor_t])
            cube([48, 12, 2.5]);
        translate([cx - 20, yw - 1, z0 + 2])
            cube([40, 1, 32]);
    }
    // Rails for 27×27 board (open pocket — board slides in from inside)
    translate([cx - oled_mount/2 - 1.2, yw - 6, z0 + 8])
        cube([1.6, 5, oled_mount]);
    translate([cx + oled_mount/2 - 0.4, yw - 6, z0 + 8])
        cube([1.6, 5, oled_mount]);
    translate([cx - oled_mount/2, yw - 6, z0 + 8 - 1.2])
        cube([oled_mount, 5, 1.6]); // bottom ledge
    // Corner keepers
    for (dx = [-oled_mount/2 + 1.5, oled_mount/2 - 1.5])
        for (dz = [8, 8 + oled_mount - 3])
            translate([cx + dx, yw - 2.5, z0 + dz])
                cube([3, 2.5, 3], center = true);
    // Button backers (6–7 mm tactile caps through btn_d = 8.2)
    for (i = [0:2])
        translate([cx + (i - 1)*btn_pitch - 3.5, yw - 3, z0 + 5])
            cube([7, 3, 7]);
}

// Pivot towers — common M3 axle through all three levers
module pivot_towers() {
    tower_w = 5.0;
    tower_h = axle_z + 6;
    // Outer towers + dividers between channels
    xs = [ch_x(0) - key_pitch/2, ch_x(0) - lever_t/2 - 1.2,
          ch_x(1) - lever_t/2 - 1.2, ch_x(1) + lever_t/2 + 1.2,
          ch_x(2) + lever_t/2 + 1.2, ch_x(2) + key_pitch/2];
    // Simpler: continuous rail with axle hole + lever slots carved later
    translate([wall + 2, axle_y - 5, floor_t])
        difference() {
            cube([inner_size - 4, 10, tower_h]);
            // axle tunnel
            translate([-eps, 5, axle_z])
                rotate([0, 90, 0])
                    cylinder(h = inner_size - 4 + 2*eps, d = pivot_d);
            // lever clearances
            for (i = [0:2])
                translate([ch_x(i) - wall - 2 - (lever_t + finger_slot_clear)/2,
                           -eps, -eps])
                    cube([lever_t + finger_slot_clear, 10 + 2*eps, tower_h + 1]);
        }
}

module solenoid_bay_cut(i) {
    // Generic rectangular bay — insert drops in; plunger faces −Y
    cx = ch_x(i);
    translate([cx - bay_w/2, sol_body_y0 - 2, floor_t + bay_floor])
        cube([bay_w, bay_l, bay_h + 2]);
    // Longitudinal slot so odd-shaped actuators / wiring can seat
    translate([cx - 3, sol_body_y0 - 4, floor_t + bay_floor])
        cube([6, bay_l + 6, bay_h]);
    // Universal 2×2 M3 pattern through bay floor (insert / alternate mounts)
    for (dx = [-bay_screw_span_x/2, bay_screw_span_x/2])
        for (dy = [-bay_screw_span_y/2, bay_screw_span_y/2])
            translate([cx + dx, sol_body_y0 + bay_l/2 - 2 + dy, floor_t - eps])
                cylinder(h = bay_floor + 4, d = bay_screw_d);
    // Plunger / lever tunnel toward front
    translate([cx - (plunger_d + 2)/2, axle_y - 2, sol_body_z0 + sol_H/2 - (plunger_d+2)/2])
        cube([plunger_d + 2, sol_body_y0 - (axle_y - 2) + 6, plunger_d + 2]);
}

// Separate #412 insert — print ×3. Swap this part to change actuator later.
module solenoid_insert_412() {
    // Local: origin at bay floor center; +Y = body rear; plunger exits −Y
    iw = bay_w - 2*insert_clear;
    il = bay_l - 2*insert_clear;
    ih = 8.0;
    cav_w = sol_W + 2*cavity_clear;
    cav_h = sol_H + 2*cavity_clear;
    // Body pocket ≈30 mm; tab ears may extend to DigiKey 34.4 — rails leave Y freer
    cav_l = max(sol_body_L, sol_envelope_L - 4.0) + 2*cavity_clear;
    difference() {
        union() {
            // Base plate
            translate([-iw/2, -il/2, 0]) cube([iw, il, ih]);
            // Side rails that hug #412
            for (sx = [-1, 1])
                translate([sx*(cav_w/2 + 1.2) - 1.5, -cav_l/2, ih])
                    cube([3, cav_l, sol_H*0.55]);
            // Rear stop wall
            translate([-cav_w/2 - 1, cav_l/2 - 2, ih])
                cube([cav_w + 2, 3, sol_H*0.7]);
        }
        // #412 body pocket
        translate([-cav_w/2, -cav_l/2, ih - 1])
            cube([cav_w, cav_l, cav_h + 2]);
        // Plunger exit (−Y)
        translate([-(plunger_d + 1.2)/2, -il/2 - eps, ih + sol_H/2 - (plunger_d+1.2)/2 - 1])
            cube([plunger_d + 1.2, 12, plunger_d + 1.2]);
        // #412 tab holes (span along X through rails)
        for (dx = [-mount_span/2, mount_span/2])
            translate([dx, 0, -eps])
                cylinder(h = ih + sol_H, d = mount_hole_d);
        // Bay screw clearance (through to body pattern)
        for (dx = [-bay_screw_span_x/2, bay_screw_span_x/2])
            for (dy = [-bay_screw_span_y/2, bay_screw_span_y/2])
                translate([dx, dy, -eps])
                    cylinder(h = ih + 2, d = bay_screw_d);
        // Plunger retract stop pad pocket (rear, top of stroke)
        translate([0, cav_l/2 - 5, ih + sol_H*0.55])
            cylinder(h = pad_t + 0.2, d = pad_d);
        // Plunger extend stop pad pocket (front of insert floor under plunger path)
        translate([0, -cav_l/2 + 3, ih - pad_t])
            cylinder(h = pad_t + 0.4, d = pad_d);
    }
}

module solenoid_shelf() {
    // Raised floor under solenoid bays
    translate([wall + 2, sol_body_y0 - 4, floor_t])
        cube([inner_size - 4, bay_l + 10, bay_floor]);
}

module pad_pocket(d = pad_d, t = pad_t) {
    cylinder(h = t + eps, d = d);
}

module finger_slots() {
    // Floor + front wall slots — long fingers exit and hang over the keys
    for (i = [0:2]) {
        cx = ch_x(i);
        // Floor slot from front lip back past axle
        translate([cx - (lever_t + 2.4)/2, wall - eps, -eps])
            cube([lever_t + 2.4, axle_y + 10, floor_t + 2*eps]);
        // Front wall notch (taller for finger swing)
        translate([cx - (lever_t + 3)/2, -eps, -eps])
            cube([lever_t + 3, wall + 2*eps, axle_z + 10]);
    }
}

module pcb_standoffs() {
    // v2.7: tall standoffs — PCB stacks above #412 (XY overlaps bay; Z clears).
    // Orient board so USB/barrel on PCB face the RIGHT wall ports.
    origin = [wall + 6, outer_size - wall - pcb_w - 8, floor_t + 4];
    sol_top = sol_body_z0 + sol_H;
    need_h = sol_top + pcb_clear_above_sol - (floor_t + 4);
    st_h = max(pcb_standoff_h, need_h);
    translate(origin) {
        for (h = pcb_hole_xy)
            translate([h[0], h[1], 0])
                difference() {
                    cylinder(h = st_h, d = 7.5);
                    translate([0, 0, -eps]) cylinder(h = st_h + 2, d = boss_id);
                    // heat-set M3 insert pocket near top
                    translate([0, 0, st_h - 5]) cylinder(h = 5.5, d = 4.0);
                }
        // Low keeper nibs at PCB corners (do not span into solenoid volume as walls)
        for (h = pcb_hole_xy)
            translate([h[0] - 4, h[1] - 4, st_h - 1.2])
                cube([8, 8, 1.2]);
    }
}

module return_spring_bosses() {
    // Crossbar from pivot rail up + hook posts (extension spring / rubber band)
    bar_z0 = floor_t + axle_z + 6;
    bar_h = inner_h - (axle_z + 6) - 4;
    translate([wall + 2, axle_y + 4, bar_z0])
        cube([inner_size - 4, 4, max(2, bar_h)]);
    for (i = [0:2]) {
        cx = ch_x(i);
        translate([cx, axle_y + 6, floor_t + inner_h - 12])
            difference() {
                cylinder(h = 10, d = 6);
                translate([0, 0, 3]) rotate([0, 90, 0])
                    cylinder(h = 8, d = 2.2, center = true);
            }
    }
}

module travel_stops() {
    // Bottom + top hard stops (felt dots in pockets).
    // Tip-arm stops sit just inside the front wall — not out at the fingertip.
    for (i = [0:2]) {
        cx = ch_x(i);
        // Bottom stop under input arm (plunger side)
        translate([cx - 4.5, axle_y + L_in - 4, floor_t])
            cube([9, 8, 3.8]);
        // Bottom stop under tip arm near front exit
        translate([cx - 4.5, wall + 1.5, floor_t])
            cube([9, 7, 3.2]);
        // Top stop above input arm
        translate([cx - 4.5, axle_y + L_in - 4, floor_t + axle_z + 7])
            cube([9, 8, 3.5]);
        // Top stop above tip arm near front exit
        translate([cx - 4.5, wall + 1.5, floor_t + axle_z + 6])
            cube([9, 7, 3.5]);
    }
}

module stop_pad_pockets() {
    // Recesses for adhesive felt/rubber dots (~6–8 mm) on every end stop
    for (i = [0:2]) {
        cx = ch_x(i);
        translate([cx, axle_y + L_in, floor_t + 3.8 - pad_t])
            pad_pocket();
        translate([cx, wall + 5, floor_t + 3.2 - pad_t])
            pad_pocket();
        translate([cx, axle_y + L_in, floor_t + axle_z + 7 - eps])
            pad_pocket();
        translate([cx, wall + 5, floor_t + axle_z + 6 - eps])
            pad_pocket();
    }
}

module square_body() {
    difference() {
        union() {
            case_shell();
            lid_bosses();
            solenoid_shelf();
            pivot_towers();
            pcb_standoffs();
            if (return_hook) return_spring_bosses();
            travel_stops();
            rear_oled_console_solid();
            rear_oled_internal();
        }
        foot_recesses();
        foam_mat_outline_cut();
        port_cuts();
        finger_slots();
        for (i = [0:2]) solenoid_bay_cut(i);
        stop_pad_pockets();
        rear_oled_face_cuts();
        // Axle access holes on side walls
        translate([-eps, axle_y, floor_t + axle_z])
            rotate([0, 90, 0]) cylinder(h = wall + 2*eps, d = pivot_d + 0.3);
        translate([outer_size - wall - eps, axle_y, floor_t + axle_z])
            rotate([0, 90, 0]) cylinder(h = wall + 2*eps, d = pivot_d + 0.3);
    }
}

module case_lid() {
    // Plain lid — OLED/buttons live on the rear console (v2.6.2)
    difference() {
        union() {
            chamfered_rounded_square(outer_size, lid_t, corner_r, 1.2);
            translate([wall, wall, -lip])
                rounded_square(inner_size - 0.3, lip, max(0.5, corner_r - wall));
        }
        for (p = screw_pts())
            translate([p[0], p[1], -eps])
                cylinder(h = lid_t + lip + 1, d = m3);
        // Lightening / cable peek slot near rear (optional access)
        translate([outer_size/2 - 8, outer_size - 22, -eps])
            cube([16, 6, lid_t + lip + 1]);
    }
}

module ghost_rear_oled() {
    // Preview: screen + buttons on rear console (angled up)
    cx = outer_size/2;
    z0 = floor_t + 14;
    color("Black", 0.9)
        translate([cx - oled_win_w/2, outer_size + oled_protrude - 1.5,
                   z0 + oled_bezel_h - oled_win_h - 8])
            cube([oled_win_w, 1.4, oled_win_h]);
    color("LightBlue", 0.55)
        translate([cx - oled_win_w/2 + 1, outer_size + oled_protrude - 1.2,
                   z0 + oled_bezel_h - oled_win_h - 7])
            cube([oled_win_w - 2, 0.9, oled_win_h - 2]);
    for (i = [0:2])
        color("DarkSlateGray")
            translate([cx + (i - 1)*btn_pitch, outer_size + oled_protrude - 1, z0 + 9])
                sphere(d = 7);
}

// Finger lever — print ×3. Long finger-like hand past the case front.
// Tip stub: foam disc pocket and/or soft_tip_tpu.
module finger_lever() {
    // Local: pivot at origin; +Y = plunger (rear); −Y = fingertip (front)
    knuckle = lever_beam_w + 4;
    mid_w = lever_beam_w + 1;
    tip_w = lever_beam_w - 1.5;
    difference() {
        union() {
            // Knuckle at pivot
            rotate([0, 90, 0]) cylinder(h = lever_t, d = knuckle, center = true);
            // Input arm (plunger side) — shorter chunky segment
            hull() {
                rotate([0, 90, 0]) cylinder(h = lever_t, d = knuckle - 1, center = true);
                translate([0, L_in, 0.5])
                    rotate([0, 90, 0]) cylinder(h = lever_t, d = mid_w + 1, center = true);
            }
            // Finger phalanges (output arm) — taper toward tip, slight downward bias
            hull() {
                rotate([0, 90, 0]) cylinder(h = lever_t, d = knuckle - 1, center = true);
                translate([0, -L_out * 0.38, -0.4])
                    rotate([0, 90, 0]) cylinder(h = lever_t * 0.95, d = mid_w, center = true);
            }
            hull() {
                translate([0, -L_out * 0.38, -0.4])
                    rotate([0, 90, 0]) cylinder(h = lever_t * 0.95, d = mid_w, center = true);
                translate([0, -L_out * 0.72, -0.9])
                    rotate([0, 90, 0]) cylinder(h = lever_t * 0.9, d = tip_w + 1, center = true);
            }
            hull() {
                translate([0, -L_out * 0.72, -0.9])
                    rotate([0, 90, 0]) cylinder(h = lever_t * 0.9, d = tip_w + 1, center = true);
                translate([0, -L_out, -1.3])
                    rotate([0, 90, 0]) cylinder(h = lever_t * 0.85, d = tip_w, center = true);
            }
            // Fingertip pad / stub
            translate([0, -L_out - 1, -1.3])
                rotate([90, 0, 0])
                    cylinder(h = tip_stub_len, d = tip_stub_d - 0.08);
            // Plunger strike pad block
            translate([-lever_t/2, L_in - 4, -5])
                cube([lever_t, 8, 12]);
            // Stiffening ribs along long output arm (top + bottom) — cut flex
            hull() {
                translate([-rib_t/2, -2, tip_w/2 - 0.5])
                    cube([rib_t, 2, rib_h]);
                translate([-rib_t/2, -L_out + 6, tip_w/2 - 1.2])
                    cube([rib_t, 2, rib_h * 0.7]);
            }
            hull() {
                translate([-rib_t/2, -2, -tip_w/2 - rib_h + 0.5])
                    cube([rib_t, 2, rib_h]);
                translate([-rib_t/2, -L_out + 6, -tip_w/2 - rib_h * 0.7 + 1.2])
                    cube([rib_t, 2, rib_h * 0.7]);
            }
            // Side web ribs (X) for torsion stiffness
            for (sx = [-1, 1])
                hull() {
                    translate([sx * (lever_t/2 - 0.2), -4, -1])
                        cube([0.9, 2, mid_w * 0.7], center = true);
                    translate([sx * (lever_t/2 - 0.4), -L_out * 0.7, -1.2])
                        cube([0.7, 2, tip_w * 0.8], center = true);
                }
            if (return_hook)
                translate([0, 6, knuckle/2 + 1]) sphere(d = 5.5);
        }
        rotate([0, 90, 0]) cylinder(h = lever_t + 6, d = pivot_d, center = true);
        if (return_hook)
            translate([0, 6, knuckle/2 + 1])
                rotate([0, 90, 0]) cylinder(h = lever_t + 6, d = 2.0, center = true);
        // Felt pad pockets on plunger strike block
        translate([0, L_in, 5.5 - pad_t]) pad_pocket();
        translate([0, L_in, -5]) pad_pocket();
        // Felt pad pockets on tip arm (mate with case stops near front wall)
        // Local Y of front-wall stop ≈ -(axle_y - wall - 5)
        translate([0, -(axle_y - wall - 5), -tip_w/2 - 0.5]) pad_pocket();
        translate([0, -(axle_y - wall - 5), tip_w/2 - pad_t + 0.5]) pad_pocket();
        // Soft tip face: ~5×2 mm foam/rubber disc pocket at stub end
        translate([0, -L_out - 1 - tip_stub_len + tip_foam_t, -1.3])
            rotate([90, 0, 0])
                cylinder(h = tip_foam_t + eps, d = tip_foam_d + 0.15);
    }
}

module height_shim() {
    difference() {
        cylinder(h = shim_t, d = shim_foot_d);
        translate([0, 0, -eps]) cylinder(h = shim_t + 2*eps, d = 3.2);
    }
}

// Ghost #412 + insert for preview
module ghost_solenoid(i) {
    cx = ch_x(i);
    color("SlateGray", 0.55)
        translate([cx, sol_body_y0 + bay_l/2 - 2, floor_t + bay_floor + insert_clear])
            solenoid_insert_412();
    color("Goldenrod", 0.75)
        translate([cx - sol_W/2, sol_body_y0 + 4, sol_body_z0])
            cube([sol_W, sol_body_L, sol_H]);
    color("Silver", 0.85)
        translate([cx, sol_body_y0 + 4, sol_body_z0 + sol_H/2])
            rotate([90, 0, 0]) cylinder(h = 14, d = plunger_d);
}

module ghost_lever(i, ang = -8) {
    cx = ch_x(i);
    translate([cx, axle_y, floor_t + axle_z])
        rotate([ang, 0, 0])
            color("MediumSeaGreen") finger_lever();
}

// Visible felt/rubber stop pads + soft tip discs for previews
module ghost_felt_pads(i, ang = -8) {
    cx = ch_x(i);
    color("Tan", 0.95) {
        translate([cx, axle_y + L_in, floor_t + 3.8 - pad_t])
            cylinder(h = pad_t, d = pad_d - 0.4);
        translate([cx, wall + 5, floor_t + 3.2 - pad_t])
            cylinder(h = pad_t, d = pad_d - 0.4);
        translate([cx, axle_y + L_in, floor_t + axle_z + 7])
            cylinder(h = pad_t, d = pad_d - 0.4);
        translate([cx, wall + 5, floor_t + axle_z + 6])
            cylinder(h = pad_t, d = pad_d - 0.4);
    }
    translate([cx, axle_y, floor_t + axle_z])
        rotate([ang, 0, 0]) {
            color("Peru", 0.95) {
                translate([0, L_in, 5.5 - pad_t]) cylinder(h = pad_t, d = pad_d - 0.5);
                translate([0, L_in, -5]) cylinder(h = pad_t, d = pad_d - 0.5);
            }
            color("DarkOliveGreen", 0.9)
                translate([0, -L_out - 1 - tip_stub_len + tip_foam_t/2, -1.3])
                    rotate([90, 0, 0])
                        cylinder(h = tip_foam_t, d = tip_foam_d, center = true);
        }
}

module ghost_feet_and_mat() {
    // Corner foam bumpers under body
    for (p = screw_pts())
        color("DimGray", 0.85)
            translate([p[0], p[1], -2.0])
                cylinder(h = 2.0, d = rubber_foot_d - 1);
    // Optional foam mat under outline
    color("DarkSlateGray", 0.35)
        translate([foam_mat_inset, foam_mat_inset, -1.2])
            rounded_square(outer_size - 2*foam_mat_inset, 1.0,
                           max(1.0, corner_r - foam_mat_inset));
}

module assembly_preview() {
    ghost_feet_and_mat();
    color("SteelBlue") square_body();
    translate([0, 0, floor_t + inner_h]) color("LightSkyBlue") case_lid();
    for (i = [0:2]) {
        ghost_solenoid(i);
        ghost_lever(i);
        ghost_felt_pads(i);
    }
    ghost_rear_oled();
    // Axle
    color("DimGray")
        translate([wall - 2, axle_y, floor_t + axle_z])
            rotate([0, 90, 0]) cylinder(h = outer_size - 2*wall + 4, d = 3);
}

module cutaway_preview() {
    difference() {
        assembly_preview();
        // Slice half the case for mechanism view
        translate([-eps, -eps, floor_t + 8])
            cube([outer_size/2 + eps, outer_size + 2, outer_h]);
    }
}

// ---- part switch (skipped when included by assembly_preview.scad) ----
if (is_undef($peko_lib_only)) {
    if (part == "body") square_body();
    else if (part == "lid") case_lid();
    else if (part == "finger") finger_lever();
    else if (part == "insert") solenoid_insert_412();
    else if (part == "shim") height_shim();
    else if (part == "soft_tip") soft_tip_tpu();
    else if (part == "foam_mat") foam_base_mat();
    else if (part == "cutaway") cutaway_preview();
    else if (part == "print_orient") {
        square_body();
        translate([130, 0, 0]) case_lid();
        for (i = [0:2]) translate([130, 40 + i*18, lever_t/2]) rotate([0, 90, 0]) finger_lever();
        for (i = [0:2]) translate([160, 40 + i*45, 0]) solenoid_insert_412();
        for (i = [0:2]) translate([200, 40 + i*20, 0]) soft_tip_tpu();
        translate([0, 140, 0]) foam_base_mat();
    }
    else assembly_preview(); // preview
}
