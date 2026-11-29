// ============================================================
// Peko Actuator — keycap saddle + plunger tip (OpenSCAD)
// Small parts sized for online print services (JLC3DP / Craftcloud).
// Units: mm
// ============================================================

/* [Keycap top — Cherry-ish footprint] */
// 1u ≈ 18.0 outer; spacebar 6.25u ≈ 114; 1.25u ≈ 22.5
key_units = 1;            // 1, 1.25, or 6.25 (spacebar)
unit_mm = 19.05;          // MX unit pitch
key_top_w = (key_units == 6.25) ? 114.0
          : (key_units == 1.25) ? 22.5
          : 18.0;
key_top_d = 18.0;         // depth of flat top to cover
saddle_t = 1.6;           // plate thickness over keycap
lip_h = 1.8;              // tiny side lips for friction (set 0 for tape-only)
lip_inset = 0.35;         // how much lips tuck past keycap edge
tape_recess = 0.3;        // underside recess for double-sided tape

/* [Target / socket for plunger] */
target_od = 12.0;         // raised pad diameter
target_h = 3.5;           // height above saddle
socket_d = 7.2;            // capture cup ID (plunger tip OD + clearance)
socket_depth = 2.2;

/* [Plunger tip extension — press-fit on solenoid shaft] */
plunger_shaft_d = 4.0;    // solenoid shaft / plunger rod diameter
tip_od = 6.8;             // outer tip that seats in socket
tip_len = 10.0;
tip_bore = plunger_shaft_d + 0.15; // press-fit bore
rubber_tip_flat = true;   // flat face (false = slight dome)

/* [Export] */
// "saddle" | "tip" | "preview"
part = "preview";

eps = 0.05;
$fn = 48;

module key_saddle() {
    w = key_top_w;
    d = key_top_d;
    difference() {
        union() {
            // top plate
            translate([-w/2, -d/2, 0])
                cube([w, d, saddle_t]);
            // friction lips (optional)
            if (lip_h > 0.01) {
                // left/right
                for (x = [-w/2 - lip_inset, w/2 - 1.0 + lip_inset])
                    translate([x, -d/2 + 1, -lip_h])
                        cube([1.0, d - 2, lip_h + saddle_t]);
                // front/back short lips (skip on very wide spacebars ends only)
                if (w < 40) {
                    for (y = [-d/2 - lip_inset, d/2 - 1.0 + lip_inset])
                        translate([-w/2 + 1, y, -lip_h])
                            cube([w - 2, 1.0, lip_h + saddle_t]);
                }
            }
            // raised target
            translate([0, 0, saddle_t])
                cylinder(h=target_h, d=target_od);
        }
        // socket cup
        translate([0, 0, saddle_t + target_h - socket_depth])
            cylinder(h=socket_depth + eps, d=socket_d);
        // tape recess underside
        translate([-w/2 + 1.5, -d/2 + 1.5, -eps])
            cube([w - 3, d - 3, tape_recess + eps]);
        // lightening / filament save on spacebar
        if (w > 40) {
            for (i = [-2, -1, 1, 2])
                translate([i * 18, 0, -eps])
                    cylinder(h=saddle_t + target_h + 1, d=6);
        }
    }
}

module plunger_tip() {
    difference() {
        union() {
            cylinder(h=tip_len - 2, d=tip_od);
            // seating flange
            translate([0, 0, tip_len - 2])
                cylinder(h=2, d=tip_od + 1.2);
            if (!rubber_tip_flat) {
                translate([0, 0, tip_len])
                    sphere(d=tip_od * 0.9);
            }
        }
        translate([0, 0, -eps])
            cylinder(h=tip_len - 1.5, d=tip_bore);
        // glue window
        translate([-0.6, tip_od/2 - 1.2, 2])
            cube([1.2, 3, 4]);
    }
}

if (part == "saddle") key_saddle();
else if (part == "tip") plunger_tip();
else {
    key_saddle();
    translate([0, 30, 0]) plunger_tip();
    // spacebar variant ghosted to the side for preview only
    translate([80, 0, 0]) {
        key_units_local = 6.25;
        // show outline note via second saddle with forced width
    }
}
