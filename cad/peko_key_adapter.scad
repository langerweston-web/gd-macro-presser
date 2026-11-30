// ============================================================
// Peko Actuator — keycap saddle + quiet plunger tip (OpenSCAD)
// ============================================================

/* [Keycap top — Cherry-ish footprint] */
key_units = 1;
unit_mm = 19.05;
key_top_w = (key_units == 6.25) ? 114.0
          : (key_units == 1.25) ? 22.5
          : 18.0;
key_top_d = 18.0;
saddle_t = 1.6;
lip_h = 1.8;
lip_inset = 0.35;
tape_recess = 0.3;

/* [Target / socket for plunger] */
target_od = 12.0;
target_h = 3.5;
socket_d = 7.2;
socket_depth = 2.2;

/* [Quiet plunger tip — pocket for rubber/foam pad] */
plunger_shaft_d = 5.0;   // Adafruit #412 shaft Ø5.0 mm
tip_od = 7.0;
tip_len = 12.0;
tip_bore = plunger_shaft_d + 0.15;
pad_pocket_d = 5.5;       // foam/rubber disc diameter
pad_pocket_h = 2.4;       // depth for ~2 mm pad
pad_lip = 0.6;            // retaining lip under pad
quiet_od = 7.4;           // v2.7.1: 7.0 left a 0.75 mm rim / 0.9 mm bore wall

/* [Export] */
// "saddle" | "tip" | "quiet_tip" | "preview"
part = "preview";

eps = 0.05;
$fn = 48;

module key_saddle() {
    w = key_top_w;
    d = key_top_d;
    difference() {
        union() {
            translate([-w/2, -d/2, 0]) cube([w, d, saddle_t]);
            if (lip_h > 0.01) {
                for (x = [-w/2 - lip_inset, w/2 - 1.0 + lip_inset])
                    translate([x, -d/2 + 1, -lip_h])
                        cube([1.0, d - 2, lip_h + saddle_t]);
                // long-side lips on every size (v2.7.1: the spacebar plate
                // used to be a 112 mm unsupported bridge between the end lips)
                for (y = [-d/2 - lip_inset, d/2 - 1.0 + lip_inset])
                    translate([-w/2 + 1, y, -lip_h])
                        cube([w - 2, 1.0, lip_h + saddle_t]);
            }
            translate([0, 0, saddle_t])
                cylinder(h=target_h, d=target_od);
        }
        translate([0, 0, saddle_t + target_h - socket_depth])
            cylinder(h=socket_depth + eps, d=socket_d);
        translate([-w/2 + 1.5, -d/2 + 1.5, -eps])
            cube([w - 3, d - 3, tape_recess + eps]);
        if (w > 40) {
            for (i = [-2, -1, 1, 2])
                translate([i * 18, 0, -eps])
                    cylinder(h=saddle_t + target_h + 1, d=6);
        }
    }
}

module plunger_tip() {
    // Legacy hard tip
    difference() {
        union() {
            cylinder(h=tip_len - 2, d=tip_od - 0.2);
            translate([0, 0, tip_len - 2])
                cylinder(h=2, d=tip_od + 1.0);
        }
        translate([0, 0, -eps])
            cylinder(h=tip_len - 1.5, d=tip_bore);
        translate([-0.6, tip_od/2 - 1.4, 2])
            cube([1.2, 3, 4]);
    }
}

module quiet_plunger_tip() {
    // Tip with face pocket for rubber/foam pad (quieter key strikes)
    body_h = tip_len - pad_pocket_h;
    difference() {
        union() {
            cylinder(h=body_h, d=quiet_od);
            // thin retaining rim around pad
            translate([0, 0, body_h - eps])
                difference() {
                    cylinder(h=pad_pocket_h + eps, d=quiet_od);
                    translate([0, 0, pad_lip])
                        cylinder(h=pad_pocket_h, d=pad_pocket_d);
                }
            // seating flange mid-body
            translate([0, 0, body_h - 3])
                cylinder(h=1.5, d=quiet_od + 1.4);
        }
        translate([0, 0, -eps])
            cylinder(h=body_h - 1.2, d=tip_bore);
        // glue window
        translate([-0.6, quiet_od/2 - 1.2, 2])
            cube([1.2, 3, 4]);
    }
}

if (part == "saddle") translate([0, 0, lip_h]) key_saddle();   // lips on the bed
else if (part == "tip") plunger_tip();
else if (part == "quiet_tip") quiet_plunger_tip();
else {
    key_saddle();
    translate([0, 30, 0]) plunger_tip();
    translate([0, 55, 0]) quiet_plunger_tip();
}
