// ============================================================
// LEGACY (v2.2–v2.5) — superseded by peko_square_fingers.scad (v2.6).
// Kept for reference only; export_stls.sh no longer emits unified_body.
// ============================================================
// Peko Actuator — UNIFIED one-piece body (OpenSCAD)
// Square 120×120 electronics base + integrated L-bridge arm
// carrying 3× Adafruit #412 solenoid clamps at 19.05 mm pitch.
//
// Separate prints (keep): lid, height shims, tips, saddles,
// damping pads, sensor holder.
// Obsolete separate parts: arm_tower, arm_rail, solenoid_clamp.
// ============================================================

/* [Square case — match peko_enclosure.scad] */
pcb_l = 100.0;
pcb_w = 70.0;
pcb_hole_xy = [
    [4.0, 4.0],
    [4.0, 66.0],
    [96.0, 4.0],
    [96.0, 66.0]
];

outer_size = 120.0;
wall = 2.6;
floor_t = 2.6;
lid_t = 2.4;
inner_h = 34.0;
corner_r = 10.0;
top_chamfer = 2.2;
lip = 1.4;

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
cable_slot_w = 16.0;
cable_slot_h = 9.0;

vent_slot_l = 18.0;
vent_slot_w = 1.8;
vent_count = 5;
vent_pitch = 4.5;

/* [L-bridge arm] */
key_pitch = 19.05;
reach = 95.0;             // box right wall → first clamp center
arm_beam_w = 28.0;        // beam width (Y)
arm_beam_t = 10.0;        // beam thickness (Z)
arm_height = 52.0;        // floor → beam underside (plunger clearance)
pillar_w = 22.0;          // rising pillar thickness (X)
fillet_r = 8.0;           // L-junction fillet

/* [Adafruit #412 clamp — integrated] */
sol_W = 14.0;
sol_H = 17.0;
sol_body_L = 30.0;
plunger_d = 5.0;
mount_span = 28.0;
mount_slot_extra = 2.0;
mount_hole_d = 3.2;
clamp_wall = 2.6;
cavity_clear = 0.45;
foam_pocket = [20, 3.2, 8];

/* [Cable trunk] */
trunk_w = 8.0;
trunk_h = 6.0;

/* [Height shim] */
shim_t = 2.0;             // override with -D for 4 mm
shim_foot_d = 14.0;

/* [Export] */
// "body" | "lid" | "shim" | "preview" | "print_orient"
part = "preview";

eps = 0.05;
$fn = 48;

inner_size = outer_size - 2*wall;
outer_h = floor_t + inner_h + lid_t;
outer_l = outer_size;
outer_w = outer_size;

cav_w = sol_W + 2*cavity_clear;
cav_h = sol_H + 2*cavity_clear;
cav_l = sol_body_L + 2*cavity_clear;

// Clamp outer shell sizes (same family as old solenoid_clamp)
clamp_outer_w = cav_w + 2*clamp_wall;          // ~19.7 along beam (X)
clamp_outer_d = cav_h + clamp_wall + 8;        // ~28 along Y
clamp_outer_h = cav_l + 6;                     // ~36.9 below beam

function screw_pts() = [
    [screw_xy_inset, screw_xy_inset],
    [outer_size - screw_xy_inset, screw_xy_inset],
    [screw_xy_inset, outer_size - screw_xy_inset],
    [outer_size - screw_xy_inset, outer_size - screw_xy_inset]
];

module rounded_square(s, h, r) {
    hull() {
        for (x = [r, s - r], y = [r, s - r])
            translate([x, y, 0]) cylinder(h = h, r = r);
    }
}

module chamfered_rounded_square(s, h, r, ch) {
    hull() {
        rounded_square(s, max(eps, h - ch), r);
        translate([ch, ch, h - ch])
            rounded_square(s - 2*ch, ch, max(0.8, r - ch));
    }
}

module standoff(h = 6, od = 7.5, id = 2.7) {
    difference() {
        cylinder(h = h, d = od);
        translate([0, 0, -eps]) cylinder(h = h + 2*eps, d = id);
    }
}

module vent_bank() {
    for (i = [0:vent_count - 1]) {
        translate([i * vent_pitch, 0, 0])
            hull() {
                cylinder(h = wall + 2, d = vent_slot_w);
                translate([0, vent_slot_l, 0]) cylinder(h = wall + 2, d = vent_slot_w);
            }
    }
}

// ---------- #412 cradle (plunger −Z, nest open +Y) ----------
module clamp_cradle() {
    outer_w = clamp_outer_w;
    outer_d = clamp_outer_d;
    outer_h = clamp_outer_h;

    difference() {
        union() {
            // rounded cradle shell
            hull() {
                for (x = [-outer_w/2 + 2, outer_w/2 - 2],
                     y = [-outer_d/2 + 2, outer_d/2 - 2])
                    translate([x, y, 0]) cylinder(h = outer_h, r = 2);
            }
            // mount-tab ears (back −Y)
            translate([-outer_w/2 - 3, -outer_d/2, 0])
                cube([outer_w + 6, 4, outer_h]);
            // beam tie fillet (top → beam)
            translate([-outer_w/2 - 1, -arm_beam_w/2 + 1, outer_h - 1])
                cube([outer_w + 2, arm_beam_w - 2, 4]);
        }

        // body cavity
        translate([-cav_w/2, -cav_h/2 + 1, 3])
            cube([cav_w, cav_h, cav_l + 2]);

        // open front drop-in
        translate([-cav_w/2 - 0.2, 2, 5])
            cube([cav_w + 0.4, outer_d, cav_l]);

        // plunger exit
        translate([0, 0, -eps])
            cylinder(h = 5, d = plunger_d + 1.8);

        // wire exit top-back into trunk
        translate([-3, -outer_d/2 - 1, outer_h - 8])
            cube([6, 12, 5]);

        // M3 elongated slots for #412 tabs
        z0 = 3 + cav_l/2;
        for (dz = [-mount_span/2, mount_span/2]) {
            hull() {
                translate([0, -outer_d/2 - 1, z0 + dz - mount_slot_extra])
                    rotate([-90, 0, 0]) cylinder(h = 12, d = mount_hole_d);
                translate([0, -outer_d/2 - 1, z0 + dz + mount_slot_extra])
                    rotate([-90, 0, 0]) cylinder(h = 12, d = mount_hole_d);
            }
        }

        // foam damping pocket
        translate([-foam_pocket[0]/2, -outer_d/2 - 5.5, outer_h/2 - foam_pocket[2]/2])
            cube(foam_pocket);
    }
}

module electronics_box() {
    pcb_ox = (outer_size - pcb_l) / 2;
    pcb_oy = (outer_size - pcb_w) / 2 - 4;

    difference() {
        chamfered_rounded_square(outer_size, floor_t + inner_h, corner_r, top_chamfer);

        translate([wall, wall, floor_t])
            rounded_square(inner_size, inner_h + eps, max(1.5, corner_r - wall));

        // Front microSD
        translate([outer_size/2 - sd_slot_w/2, -eps, floor_t + 5])
            cube([sd_slot_w, wall + 8, sd_slot_h + 1.6]);

        // Left USB + DC
        translate([-eps, outer_size/2 - 28, floor_t + 5])
            cube([wall + 10, usb_w, usb_h]);
        translate([-eps, outer_size/2 + 10, floor_t + 5 + barrel_d/2])
            rotate([0, 90, 0]) cylinder(h = wall + 10, d = barrel_d);

        // Right: cable trunk entry from arm (wider than old slot)
        translate([outer_size - wall - eps, outer_size/2 - cable_slot_w/2, floor_t + 6])
            cube([wall + 2*eps, cable_slot_w, cable_slot_h + 4]);

        // Rear vents
        translate([outer_size/2 - (vent_count - 1)*vent_pitch/2,
                   outer_size - wall - eps,
                   floor_t + 10])
            rotate([90, 0, 0]) vent_bank();

        // Side vents
        translate([-eps, outer_size/2 - 8, floor_t + 18])
            rotate([0, 90, 0])
            for (i = [0:3])
                translate([0, i * 5, 0])
                    hull() {
                        cylinder(h = wall + 2, d = 1.6);
                        translate([10, 0, 0]) cylinder(h = wall + 2, d = 1.6);
                    };

        // Rubber feet
        for (xy = [[14, 14], [outer_size - 14, 14],
                   [14, outer_size - 14], [outer_size - 14, outer_size - 14]])
            translate([xy[0], xy[1], -eps])
                cylinder(h = foot_recess + eps, d = rubber_foot_d);

        // Lid screw through-holes
        for (xy = screw_pts())
            translate([xy[0], xy[1], -eps])
                cylinder(h = floor_t + inner_h + 2*eps, d = m3);
    }

    // PCB standoffs
    translate([pcb_ox, pcb_oy, floor_t]) {
        for (h = pcb_hole_xy)
            translate(h) standoff(h = 6.5);
    }

    // Lid bosses
    for (xy = screw_pts())
        translate([xy[0], xy[1], floor_t])
            difference() {
                cylinder(h = inner_h - 1.2, d = boss_od);
                translate([0, 0, -eps]) cylinder(h = inner_h, d = boss_id);
            }
}

// L-junction fillet (quarter-cylinder style brace under the beam)
module l_fillet() {
    // Fills under-beam corner where pillar meets beam (printable ~45° slope)
    translate([outer_size - eps, outer_size/2 - arm_beam_w/2, arm_height])
        rotate([90, 0, 90])
        linear_extrude(pillar_w + 2)
        polygon([
            [0, 0],
            [fillet_r + 6, 0],
            [0, fillet_r + 6]
        ]);
}

module arm_pillar_and_beam() {
    beam_y0 = outer_size/2 - arm_beam_w/2;
    beam_len = reach + 2*key_pitch + clamp_outer_w/2 + 8;
    beam_z = arm_height;

    difference() {
        union() {
            // Rising pillar from right wall (chamfered edges)
            hull() {
                translate([outer_size - wall - 1, beam_y0 + 2, floor_t])
                    cube([wall + pillar_w, arm_beam_w - 4, 1]);
                translate([outer_size - 1, beam_y0, beam_z])
                    cube([pillar_w, arm_beam_w, arm_beam_t]);
            }

            // Horizontal beam over keys (rounded leading edge)
            hull() {
                translate([outer_size - 1, beam_y0, beam_z])
                    cube([4, arm_beam_w, arm_beam_t]);
                translate([outer_size + beam_len - 4, beam_y0 + 2, beam_z])
                    cube([4, arm_beam_w - 4, arm_beam_t]);
                // rounded tip
                translate([outer_size + beam_len - 2, outer_size/2, beam_z])
                    cylinder(h = arm_beam_t, d = arm_beam_w - 2);
            }

            // Print-friendly underside chamfer at tip (reduces support mass)
            translate([outer_size + beam_len - 28, beam_y0 + 1, beam_z - 6])
                rotate([0, -28, 0])
                cube([30, arm_beam_w - 2, 3]);

            l_fillet();

            // Three integrated clamps hanging under beam
            for (i = [0:2]) {
                cx = outer_size + reach + i * key_pitch;
                translate([cx, outer_size/2, beam_z - clamp_outer_h + 2])
                    clamp_cradle();
            }
        }

        // Cable trunk: open channel along beam underside → into box
        translate([outer_size - wall - 1,
                   outer_size/2 - trunk_w/2,
                   beam_z - trunk_h + 1])
            cube([beam_len + wall + 4, trunk_w, trunk_h + 1]);

        // Vertical trunk down the pillar into box cable slot
        translate([outer_size - wall - 1,
                   outer_size/2 - trunk_w/2,
                   floor_t + 6])
            cube([wall + pillar_w/2 + 2, trunk_w, beam_z - (floor_t + 6) + 2]);

        // Access slots on beam top for tying wires (optional M3)
        for (i = [0:2]) {
            cx = outer_size + reach + i * key_pitch;
            translate([cx, outer_size/2, beam_z - eps])
                cylinder(h = arm_beam_t + 2*eps, d = 2.5);
        }

        // Pitch fiducials on beam top
        for (i = [0:2])
            translate([outer_size + reach + i * key_pitch,
                       beam_y0 + 2, beam_z + arm_beam_t - 0.5])
                cylinder(h = 0.6, d = 1.6);
    }
}

module unified_body() {
    electronics_box();
    arm_pillar_and_beam();
}

// Lid (same as enclosure — kept as separate printable)
module case_lid() {
    oled_w = 27.0;
    oled_h = 28.0;
    oled_view_w = 23.5;
    oled_view_h = 12.5;
    oled_bezel = 0.6;
    btn_pitch = 20.0;
    btn_size = 12.0;
    btn_count = 3;
    btn_corner_r = 1.2;

    module rounded_btn_hole(s, r) {
        hull() {
            for (x = [r, s - r], y = [r, s - r])
                translate([x - s/2, y - s/2, 0]) cylinder(h = 20, r = r);
        }
    }

    difference() {
        union() {
            difference() {
                rounded_square(outer_size, lid_t, corner_r);
                translate([0, 0, -eps])
                    difference() {
                        rounded_square(outer_size + eps, 0.6, corner_r);
                        translate([0.8, 0.8, -eps])
                            rounded_square(outer_size - 1.6, 1, max(0.5, corner_r - 0.8));
                    };
            }
            translate([wall - lip/2, wall - lip/2, -lip])
                difference() {
                    rounded_square(inner_size + lip, lip + eps, max(1, corner_r - wall + lip/2));
                    translate([lip, lip, -eps])
                        rounded_square(inner_size - lip, lip + 2*eps, max(0.8, corner_r - wall - 0.5));
                }
        }

        oled_cx = outer_size / 2;
        oled_cy = outer_size - 28;
        translate([oled_cx - oled_view_w/2, oled_cy - oled_view_h/2, -eps])
            cube([oled_view_w, oled_view_h, lid_t + lip + 2*eps]);
        translate([oled_cx - oled_w/2, oled_cy - oled_h/2, -oled_bezel])
            cube([oled_w, oled_h, oled_bezel + 0.2]);

        btn_cy = 28;
        for (i = [0:btn_count - 1]) {
            bx = outer_size/2 - (btn_count - 1)*btn_pitch/2 + i*btn_pitch;
            translate([bx, btn_cy, -lip - eps])
                rounded_btn_hole(btn_size + 0.35, btn_corner_r);
        }
        for (i = [0:btn_count - 1]) {
            bx = outer_size/2 - (btn_count - 1)*btn_pitch/2 + i*btn_pitch;
            translate([bx, btn_cy + 11, lid_t - 0.4])
                cylinder(h = 0.5, d = 1.4);
        }
        for (xy = screw_pts()) {
            translate([xy[0], xy[1], -lip - eps])
                cylinder(h = lid_t + lip + 2*eps, d = m3);
            translate([xy[0], xy[1], lid_t - 1.3])
                cylinder(h = 1.5, d = 6.2);
        }
    }
}

// Stackable foot shim — raise whole body for key alignment
module height_shim() {
    difference() {
        hull() {
            for (xy = [[3, 3], [shim_foot_d - 3, 3],
                       [3, shim_foot_d - 3], [shim_foot_d - 3, shim_foot_d - 3]])
                translate(xy) cylinder(h = shim_t, r = 3);
        }
        translate([shim_foot_d/2, shim_foot_d/2, -eps])
            cylinder(h = shim_t + 2*eps, d = 3.5); // optional M3 / pin
        // match rubber-foot recess boss on top
        translate([shim_foot_d/2, shim_foot_d/2, shim_t - 0.6])
            cylinder(h = 0.7, d = rubber_foot_d - 1);
    }
}

// Print orientation: box floor on bed (arm cantilevered — tree supports under arm)
module body_print_orient() {
    unified_body();
}

if (part == "body") unified_body();
else if (part == "lid") case_lid();
else if (part == "shim") height_shim();
else if (part == "print_orient") body_print_orient();
else {
    // Preview assembly
    color("SteelBlue") unified_body();
    translate([0, 0, floor_t + inner_h + 10]) color("LightSkyBlue") case_lid();
    for (i = [0:3])
        translate([20 + i * 18, -25, 0]) color("Silver") height_shim();
}
