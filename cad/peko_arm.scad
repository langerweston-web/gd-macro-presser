// ============================================================
// Peko Actuator — LEGACY separate arm / clamp modules (OpenSCAD)
// The production print is now peko_unified_body.scad (box+arm+3 clamps).
// This file still exports damping_pad + optional servo_mount, and keeps
// #412 clamp geometry as reference.
// Solenoid: Adafruit #412 — 34.40 × 14.00 × 17.00 mm, shaft Ø5, stroke 5.5
// https://www.adafruit.com/product/412
// ============================================================

/* [Keyboard / reach] */
key_height = 12;
desk_clearance = 2;
reach = 90;
tower_h = 80;
rail_span = 100;
key_pitch = 19.05;

/* [Adafruit #412 — rectangular open-frame] */
// DigiKey / Adafruit published envelope (plunger axis = L)
sol_L = 34.4;             // overall length along plunger (tabs + body)
sol_W = 14.0;             // frame width
sol_H = 17.0;             // frame height
sol_body_L = 30.0;        // coil body length (Adafruit "≈30 mm body")
plunger_d = 5.0;          // shaft diameter
plunger_stroke = 5.5;
// Mounting tabs: two M3-ish holes along L. Exact pitch not on datasheet —
// use 28 mm centers with elongated slots (±2 mm) so real tabs always fit.
mount_span = 28.0;
mount_slot_extra = 2.0;   // each hole elongated ± this along L
mount_hole_d = 3.2;       // M3 clearance
clamp_wall = 2.6;
cavity_clear = 0.45;      // snug print clearance per side

/* [Rail / clamps] */
rail_w = 22;
rail_t = 8;
slot_w = 3.4;
clamp_slide_w = 30;
clamp_slide_t = 6;

/* [Servo alternate] */
servo_l = 23.0;
servo_w = 12.5;
servo_h = 16.0;

/* [Adjustment] */
height_slot_len = 32.0;
height_slot_w = 3.4;
m3 = 3.2;

/* [Base] */
base_l = 90;
base_w = 60;
base_t = 6;
weight_pocket_d = 32;
weight_pocket_h = 3.5;
rubber_foot_d = 10;
foot_recess = 2.0;

/* [Export] */
// "tower" | "rail" | "solenoid_clamp" | "servo_mount" | "damping_pad" | "preview"
part = "preview";

eps = 0.05;
$fn = 36;

cav_w = sol_W + 2*cavity_clear;
cav_h = sol_H + 2*cavity_clear;
cav_l = sol_body_L + 2*cavity_clear; // body nest; tabs sit on mount face

module rubber_feet_on_base() {
    for (xy = [[10,10],[base_l-10,10],[10,base_w-10],[base_l-10,base_w-10]])
        translate([xy[0], xy[1], -eps])
            cylinder(h=foot_recess+eps, d=rubber_foot_d);
}

module arm_tower() {
    difference() {
        union() {
            cube([base_l, base_w, base_t]);
            translate([base_l/2 - 10, base_w/2 - 10, base_t])
                cube([20, 20, tower_h]);
            translate([base_l/2 - 10, base_w/2 - 3, base_t])
                rotate([90,0,90])
                linear_extrude(20)
                polygon([[0,0],[22,0],[0,26]]);
        }
        rubber_feet_on_base();
        translate([base_l/2, base_w/2, -eps])
            cylinder(h=weight_pocket_h+eps, d=weight_pocket_d);
        translate([base_l/2 - height_slot_w/2, base_w/2 - 11, base_t + 18])
            cube([height_slot_w, 22, height_slot_len]);
        translate([base_l/2 - 6, base_w/2 + 8, base_t + 18])
            cube([12, 5, height_slot_len]);
    }
}

module arm_rail() {
    beam_len = reach + rail_span + 10;
    difference() {
        union() {
            cube([22, 22, rail_t + 4]);
            translate([20, (22-rail_w)/2, 2])
                cube([beam_len, rail_w, rail_t]);
            translate([20 + beam_len - 4, (22-rail_w)/2 - 2, 0])
                cube([6, rail_w + 4, rail_t + 4]);
        }
        translate([11, 11, -eps]) cylinder(h=30, d=m3);
        translate([20 + reach - 5, 11 - slot_w/2, -eps])
            cube([rail_span + 10, slot_w, rail_t + 10]);
        translate([30, 11 - 1.5, rail_t])
            cube([beam_len - 40, 3, 5]);
        for (i = [0:5])
            translate([20 + reach + i * key_pitch, 2, -eps])
                cylinder(h=0.6, d=1.6);
    }
}

module solenoid_clamp() {
    // Holds Adafruit #412 with plunger pointing DOWN (−Z).
    // Coordinate: cavity centered on XY; Z=0 at plunger exit; body rises +Z.
    // Mounting-tab face is −Y (back); open front +Y for drop-in.
    outer_w = cav_w + 2*clamp_wall;
    outer_d = cav_h + clamp_wall + 8; // back wall + front lip
    outer_h = cav_l + 6;              // floor + lid lip

    difference() {
        union() {
            // rail slide plate (rides under slotted rail)
            translate([-clamp_slide_w/2, -outer_d/2 - 6, outer_h/2 - clamp_slide_t/2])
                cube([clamp_slide_w, 8, clamp_slide_t]);
            // main cradle shell
            translate([-outer_w/2, -outer_d/2, 0])
                cube([outer_w, outer_d, outer_h]);
            // side ears for M3 through #412 mounting tabs (back face)
            translate([-outer_w/2 - 3, -outer_d/2, 0])
                cube([outer_w + 6, 4, outer_h]);
        }

        // rectangular body cavity (snug)
        translate([-cav_w/2, -cav_h/2 + 1, 3])
            cube([cav_w, cav_h, cav_l + 2]);

        // open front so frame drops in (keep thin lip at bottom)
        translate([-cav_w/2 - 0.2, 2, 5])
            cube([cav_w + 0.4, outer_d, cav_l]);

        // plunger exit (bottom) — Ø5 shaft + tip clearance
        translate([0, 0, -eps])
            cylinder(h=5, d=plunger_d + 1.8);

        // wire exit top-back
        translate([-3, -outer_d/2 - 1, outer_h - 8])
            cube([6, 10, 5]);

        // M3 elongated slots for #412 mounting tabs (along body L = Z)
        // Tabs bolt through back wall; span measured along plunger axis.
        z0 = 3 + cav_l/2;
        for (dz = [-mount_span/2, mount_span/2]) {
            hull() {
                translate([0, -outer_d/2 - 1, z0 + dz - mount_slot_extra])
                    rotate([-90,0,0]) cylinder(h=12, d=mount_hole_d);
                translate([0, -outer_d/2 - 1, z0 + dz + mount_slot_extra])
                    rotate([-90,0,0]) cylinder(h=12, d=mount_hole_d);
            }
        }

        // rail carriage M3 holes
        translate([-8, -outer_d/2 - 3, outer_h/2])
            rotate([-90,0,0]) cylinder(h=14, d=m3);
        translate([8, -outer_d/2 - 3, outer_h/2])
            rotate([-90,0,0]) cylinder(h=14, d=m3);

        // foam damping pocket (between slide plate and cradle back)
        translate([-10, -outer_d/2 - 5.5, outer_h/2 - 4])
            cube([20, 3.2, 8]);
    }
}

module damping_pad() {
    // Matches foam pocket in #412 clamp
    cube([19.5, 3.0, 7.5]);
}

module servo_mount() {
    difference() {
        cube([servo_l + 8, servo_w + 10, servo_h + 4]);
        translate([4, 5, 2])
            cube([servo_l + 0.4, servo_w + 0.4, servo_h + 2]);
        translate([2, 1, servo_h]) cube([3, servo_w + 8, 3]);
        translate([servo_l + 3, 1, servo_h]) cube([3, servo_w + 8, 3]);
        translate([servo_l/2 + 2, 2, -eps]) cylinder(h=10, d=m3);
        translate([servo_l/2 + 2, servo_w + 8, -eps]) cylinder(h=10, d=m3);
        translate([servo_l/2 - 4, -eps, -eps]) cube([10, 6, 8]);
    }
}

if (part == "tower") arm_tower();
else if (part == "rail") arm_rail();
else if (part == "bridge") arm_rail();
else if (part == "solenoid_clamp") solenoid_clamp();
else if (part == "servo_mount") servo_mount();
else if (part == "damping_pad") damping_pad();
else {
    arm_tower();
    translate([base_l/2 - 11, base_w/2 - 11, base_t + 22 + key_height])
        arm_rail();
    for (i = [0:2])
        translate([base_l/2 - 11 + reach + 24 + i * key_pitch,
                   base_w/2,
                   base_t + 14 + key_height])
            solenoid_clamp();
    translate([0, -80, 0]) servo_mount();
    translate([50, -80, 0]) damping_pad();
}
