// ============================================================
// Peko Actuator — SQUARE finger-lever body (v2.6)
// Everything in one ~120×120 box: ESP32/PCB/OLED/SD + 3× #412
// solenoids + pivoting finger levers. No protruding arm.
//
// Lever math (side view):
//   L_in  = 18 mm  (pivot → plunger contact)
//   L_out = 22 mm  (pivot → fingertip)
//   ratio = L_out/L_in ≈ 1.22
//   usable plunger stroke ≈ 3.2 mm → tip travel ≈ 3.9 mm
//   F_tip ≈ F_plunger / 1.22  (slight force reduction, more travel)
//   Stops limit tip to ~3.5–4.0 mm. Added latency ≈ 2–4 ms
//   (lever inertia) — v2.4+ lead calib compensates.
//
// Exports: body | lid | finger | insert | shim | preview | cutaway
// Quieting: felt/rubber pad pockets on lever + plunger end stops (top/bottom).
// Solenoid mounts are separate inserts (easy actuator swap later).
// ============================================================

/* [Case] */
outer_size = 120.0;
wall = 2.6;
floor_t = 2.8;
lid_t = 2.4;
inner_h = 48.0;            // taller than v2.2 box — solenoids + levers
corner_r = 10.0;
top_chamfer = 2.2;
lip = 1.4;

pcb_l = 100.0;
pcb_w = 70.0;
pcb_hole_xy = [[4,4],[4,66],[96,4],[96,66]];

foot_recess = 2.0;
rubber_foot_d = 11.0;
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

/* [Adafruit #412] */
sol_W = 14.0;              // across pitch (X)
sol_H = 17.0;              // vertical (Z)
sol_body_L = 30.0;         // depth (Y)
plunger_d = 5.0;
stroke = 5.5;
mount_span = 28.0;         // #412 tab hole span (X)
mount_hole_d = 3.2;
cavity_clear = 0.4;
key_pitch = 19.05;

/* [Modular solenoid bay / insert] */
// Body keeps a generic bay + 2× M3 pattern; #412 lives on a separate insert
// so a later actuator only needs a new insert STL.
bay_w = 22.0;
bay_l = 38.0;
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

/* [Lever geometry] */
L_in = 18.0;               // pivot → plunger pad
L_out = 22.0;              // pivot → tip center
lever_t = 3.2;             // thickness (along X / pitch)
lever_beam_w = 7.0;        // beam height in Z when level
pivot_d = 3.2;             // M3 axle clearance
tip_stub_d = 5.0;          // press-fit quiet tip (same as #412 shaft)
tip_stub_len = 8.0;
axle_y = 20.0;             // from front inner wall to axle center
axle_z = 10.0;             // from floor top to axle center
finger_slot_clear = 1.2;
return_hook = true;

/* [Height shim] */
shim_t = 2.0;
shim_foot_d = 14.0;

/* [Export] */
// "body" | "lid" | "finger" | "insert" | "shim" | "preview" | "cutaway" | "print_orient"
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
sol_body_z0 = floor_t + 14;             // lift so plunger hits lever pad mid-height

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
    for (p = screw_pts())
        translate([p[0], p[1], -eps])
            cylinder(h = foot_recess + eps, d = rubber_foot_d);
}

module port_cuts() {
    // Rear wall (Y = outer_size): USB + barrel + SD
    translate([outer_size/2 - usb_w/2, outer_size - wall - eps, floor_t + 6])
        cube([usb_w, wall + 2*eps, usb_h]);
    translate([outer_size/2 + 22, outer_size - wall - eps, floor_t + 7])
        rotate([-90, 0, 0]) cylinder(h = wall + 2*eps, d = barrel_d);
    translate([wall + 8, outer_size - wall - eps, floor_t + 4])
        cube([sd_slot_w, wall + 2*eps, sd_slot_h]);
    // Side cable slot (MOSFET / solenoid harness)
    translate([-eps, outer_size/2 - cable_slot_w/2, floor_t + 10])
        cube([wall + 2*eps, cable_slot_w, cable_slot_h]);
    // Vents left/right
    for (side = [0, 1]) {
        x = side ? outer_size - wall - eps : -eps;
        for (i = [0:vent_count-1])
            translate([x, wall + 28 + i*vent_pitch, floor_t + 22])
                cube([wall + 2*eps, vent_slot_w, vent_slot_l]);
    }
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
    cav_l = sol_body_L + 2*cavity_clear;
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
    // Floor + front wall slots so tips reach keys
    for (i = [0:2]) {
        cx = ch_x(i);
        // Floor slot from front lip back past axle
        translate([cx - (lever_t + 2)/2, wall - eps, -eps])
            cube([lever_t + 2, axle_y + 8, floor_t + 2*eps]);
        // Front wall notch
        translate([cx - (lever_t + 2.5)/2, -eps, -eps])
            cube([lever_t + 2.5, wall + 2*eps, axle_z + 8]);
    }
}

module pcb_standoffs() {
    // PCB sits in rear half, raised above wiring
    origin = [wall + 6, outer_size - wall - pcb_w - 4, floor_t + 4];
    translate(origin) {
        for (h = pcb_hole_xy)
            translate([h[0], h[1], 0])
                difference() {
                    cylinder(h = 6, d = 7);
                    translate([0,0,-eps]) cylinder(h = 8, d = boss_id);
                }
        // Outline keeper rails
        translate([-1, -1, 0]) cube([pcb_l + 2, 2, 2]);
        translate([-1, pcb_w - 1, 0]) cube([pcb_l + 2, 2, 2]);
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
    // Bottom + top hard stops for lever arms (felt dots sit in pockets)
    for (i = [0:2]) {
        cx = ch_x(i);
        // Bottom stop under input arm (plunger side)
        translate([cx - 4.5, axle_y + L_in - 4, floor_t])
            cube([9, 8, 3.8]);
        // Bottom stop under tip arm (near floor slot)
        translate([cx - 4.5, axle_y - L_out + 2, floor_t])
            cube([9, 7, 3.2]);
        // Top stop bar segment (above input arm) — hangs from return crossbar region
        translate([cx - 4.5, axle_y + L_in - 4, floor_t + axle_z + 7])
            cube([9, 8, 3.5]);
        // Top stop above tip arm
        translate([cx - 4.5, axle_y - L_out + 2, floor_t + axle_z + 6])
            cube([9, 7, 3.5]);
    }
}

module stop_pad_pockets() {
    // Recesses for adhesive felt/rubber dots (~6–8 mm) on every end stop
    for (i = [0:2]) {
        cx = ch_x(i);
        // Lever input arm — bottom stop (upward-facing pocket)
        translate([cx, axle_y + L_in, floor_t + 3.8 - pad_t])
            pad_pocket();
        // Lever tip arm — bottom stop
        translate([cx, axle_y - L_out + 5, floor_t + 3.2 - pad_t])
            pad_pocket();
        // Lever input arm — top stop (downward-facing: cut from below into top bar)
        translate([cx, axle_y + L_in, floor_t + axle_z + 7 - eps])
            pad_pocket();
        // Lever tip arm — top stop
        translate([cx, axle_y - L_out + 5, floor_t + axle_z + 6 - eps])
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
        }
        foot_recesses();
        port_cuts();
        finger_slots();
        for (i = [0:2]) solenoid_bay_cut(i);
        stop_pad_pockets();
        // Axle access holes on side walls
        translate([-eps, axle_y, floor_t + axle_z])
            rotate([0, 90, 0]) cylinder(h = wall + 2*eps, d = pivot_d + 0.3);
        translate([outer_size - wall - eps, axle_y, floor_t + axle_z])
            rotate([0, 90, 0]) cylinder(h = wall + 2*eps, d = pivot_d + 0.3);
    }
}

module case_lid() {
    difference() {
        union() {
            chamfered_rounded_square(outer_size, lid_t, corner_r, 1.2);
            // lip
            translate([wall, wall, -lip])
                rounded_square(inner_size - 0.3, lip, max(0.5, corner_r - wall));
        }
        // OLED window (centered forward of rear)
        translate([outer_size/2 - 14, outer_size - 38, -eps])
            cube([28, 16, lid_t + lip + 1]);
        // Three button holes
        for (i = [0:2])
            translate([outer_size/2 - 18 + i*18, outer_size - 18, -eps])
                cylinder(h = lid_t + lip + 1, d = 8.2);
        // Screw holes
        for (p = screw_pts())
            translate([p[0], p[1], -eps])
                cylinder(h = lid_t + lip + 1, d = m3);
    }
}

// Finger lever — print ×3. Tip stub takes quiet_plunger_tip / foam pad.
module finger_lever() {
    // Local coords: pivot at origin; +Y toward solenoid (rear); −Y toward tip (front)
    difference() {
        union() {
            hull() {
                translate([0, -L_out, -1])
                    rotate([0, 90, 0]) cylinder(h = lever_t, d = lever_beam_w, center = true);
                rotate([0, 90, 0]) cylinder(h = lever_t, d = lever_beam_w + 3, center = true);
                translate([0, L_in, 1])
                    rotate([0, 90, 0]) cylinder(h = lever_t, d = lever_beam_w + 1, center = true);
                if (return_hook)
                    translate([0, 5, lever_beam_w/2 + 2]) sphere(d = 5);
            }
            // Tip stub (overlaps beam end)
            translate([0, -L_out - 1, -1])
                rotate([90, 0, 0])
                    cylinder(h = tip_stub_len, d = tip_stub_d - 0.08);
            // Plunger strike pad block
            translate([-lever_t/2, L_in - 4, -5])
                cube([lever_t, 8, 12]);
        }
        rotate([0, 90, 0]) cylinder(h = lever_t + 6, d = pivot_d, center = true);
        if (return_hook)
            translate([0, 5, lever_beam_w/2 + 2])
                rotate([0, 90, 0]) cylinder(h = lever_t + 6, d = 2.0, center = true);
        // Felt pad pocket on plunger strike face (top of block)
        translate([0, L_in, 5.5 - pad_t])
            pad_pocket();
        // Felt pad pocket on underside of strike block (bottom stop mate)
        translate([0, L_in, -5])
            pad_pocket();
        // Tip-arm bottom pad pocket (mates with case bottom stop)
        translate([0, -L_out + 4, -lever_beam_w/2 - 1])
            pad_pocket();
        // Tip-arm top pad pocket
        translate([0, -L_out + 4, lever_beam_w/2 - pad_t + 1])
            pad_pocket();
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

module assembly_preview() {
    color("SteelBlue") square_body();
    translate([0, 0, floor_t + inner_h]) color("LightSkyBlue") case_lid();
    for (i = [0:2]) {
        ghost_solenoid(i);
        ghost_lever(i);
    }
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
    else if (part == "cutaway") cutaway_preview();
    else if (part == "print_orient") {
        square_body();
        translate([130, 0, 0]) case_lid();
        for (i = [0:2]) translate([130, 40 + i*18, lever_t/2]) rotate([0, 90, 0]) finger_lever();
        for (i = [0:2]) translate([160, 40 + i*45, 0]) solenoid_insert_412();
    }
    else assembly_preview(); // preview
}
