// ============================================================
// Peko Actuator — square enclosure (clean aesthetic)
// Outer footprint: square (outer_size × outer_size)
// Fits ESP32 carrier PCB 100×70 mm + OLED + 3 buttons + SD + DC jack
// Solenoid clamps stay on the separate rail arm (see peko_arm.scad);
// rear cable exit + optional rail-link bosses face the keyboard arm.
// ============================================================

/* [Board] */
pcb_l = 100.0;
pcb_w = 70.0;
pcb_hole_xy = [
    [4.0, 4.0],
    [4.0, 66.0],
    [96.0, 4.0],
    [96.0, 66.0]
];

oled_w = 27.0;
oled_h = 28.0;
oled_view_w = 23.5;
oled_view_h = 12.5;
oled_bezel = 0.6;         // flush recess depth for glass face

btn_pitch = 20.0;
btn_size = 12.0;
btn_count = 3;
btn_corner_r = 1.2;

sd_slot_w = 14.0;
sd_slot_h = 2.2;

/* [Square case] */
outer_size = 120.0;       // square footprint (width = depth)
wall = 2.6;
floor_t = 2.6;
lid_t = 2.4;
inner_h = 34.0;
corner_r = 10.0;          // large rounded vertical edges
top_chamfer = 2.2;        // chamfer on upper outer rim
lip = 1.4;
clearance = 1.2;

foot_recess = 2.0;
rubber_foot_d = 11.0;
m3 = 3.2;
boss_od = 9.5;
boss_id = 2.6;            // self-tap / heat-set M3
screw_xy_inset = 7.0;     // M3 centers from outer edge

cable_slot_w = 16.0;
cable_slot_h = 9.0;
usb_w = 12.0;
usb_h = 8.0;
barrel_d = 11.5;          // round DC jack cutout

vent_slot_l = 18.0;
vent_slot_w = 1.8;
vent_count = 5;
vent_pitch = 4.5;

/* [Export] */
// "base" | "lid" | "preview"
part = "preview";

eps = 0.05;
$fn = 48;

inner_size = outer_size - 2*wall;
outer_h = floor_t + inner_h + lid_t;
// aliases used by assembly_preview / older scripts
outer_l = outer_size;
outer_w = outer_size;

module rounded_square(s, h, r) {
    hull() {
        for (x = [r, s - r], y = [r, s - r])
            translate([x, y, 0]) cylinder(h = h, r = r);
    }
}

module chamfered_rounded_square(s, h, r, ch) {
    // Vertical rounded prism with top outer chamfer (hull of two profiles)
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

module rounded_btn_hole(s, r) {
    hull() {
        for (x = [r, s - r], y = [r, s - r])
            translate([x - s/2, y - s/2, 0]) cylinder(h = 20, r = r);
    }
}

module vent_bank() {
    for (i = [0:vent_count - 1]) {
        translate([i * vent_pitch, 0, 0])
            hull() {
                translate([0, 0, 0]) cylinder(h = wall + 2, d = vent_slot_w);
                translate([0, vent_slot_l, 0]) cylinder(h = wall + 2, d = vent_slot_w);
            }
    }
}

function screw_pts() = [
    [screw_xy_inset, screw_xy_inset],
    [outer_size - screw_xy_inset, screw_xy_inset],
    [screw_xy_inset, outer_size - screw_xy_inset],
    [outer_size - screw_xy_inset, outer_size - screw_xy_inset]
];

module case_base() {
    // PCB origin: centered in square floor
    pcb_ox = (outer_size - pcb_l) / 2;
    pcb_oy = (outer_size - pcb_w) / 2 - 4; // slight shift toward front for OLED room at back of lid

    difference() {
        chamfered_rounded_square(outer_size, floor_t + inner_h, corner_r, top_chamfer);

        // cavity
        translate([wall, wall, floor_t])
            rounded_square(inner_size, inner_h + eps, max(1.5, corner_r - wall));

        // Front: microSD card slot (centered)
        translate([outer_size/2 - sd_slot_w/2, -eps, floor_t + 5])
            cube([sd_slot_w, wall + 8, sd_slot_h + 1.6]);

        // Left: USB + round DC jack
        translate([-eps, outer_size/2 - 28, floor_t + 5])
            cube([wall + 10, usb_w, usb_h]);
        translate([-eps, outer_size/2 + 10, floor_t + 5 + barrel_d/2])
            rotate([0, 90, 0]) cylinder(h = wall + 10, d = barrel_d);

        // Right: cable exit toward solenoid arm (3 coils + optical)
        translate([outer_size - wall - eps, outer_size/2 - cable_slot_w/2, floor_t + 6])
            cube([wall + 2*eps, cable_slot_w, cable_slot_h]);

        // Rear: tidy vent slots
        translate([outer_size/2 - (vent_count - 1)*vent_pitch/2,
                   outer_size - wall - eps,
                   floor_t + 10])
            rotate([90, 0, 0])
            vent_bank();

        // Side vents (left, above USB)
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

        // Through holes for lid screws
        for (xy = screw_pts())
            translate([xy[0], xy[1], -eps])
                cylinder(h = floor_t + inner_h + 2*eps, d = m3);
    }

    // PCB standoffs (centered-ish)
    translate([pcb_ox, pcb_oy, floor_t]) {
        for (h = pcb_hole_xy)
            translate(h) standoff(h = 6.5);
    }

    // Lid screw bosses (square layout)
    for (xy = screw_pts())
        translate([xy[0], xy[1], floor_t])
            difference() {
                cylinder(h = inner_h - 1.2, d = boss_od);
                translate([0, 0, -eps]) cylinder(h = inner_h, d = boss_id);
            }

    // Small rail-link pads on right outer wall (tie-wrap / M3 to arm cable path)
    translate([outer_size - wall - 1, outer_size/2 - 18, floor_t + 14])
        cube([3, 36, 8]);
}

module case_lid() {
    difference() {
        union() {
            // Chamfered square lid plate
            difference() {
                rounded_square(outer_size, lid_t, corner_r);
                // underside edge soften
                translate([0, 0, -eps])
                    difference() {
                        rounded_square(outer_size + eps, 0.6, corner_r);
                        translate([0.8, 0.8, -eps])
                            rounded_square(outer_size - 1.6, 1, max(0.5, corner_r - 0.8));
                    };
            }
            // locating lip
            translate([wall - lip/2, wall - lip/2, -lip])
                difference() {
                    rounded_square(inner_size + lip, lip + eps, max(1, corner_r - wall + lip/2));
                    translate([lip, lip, -eps])
                        rounded_square(inner_size - lip, lip + 2*eps, max(0.8, corner_r - wall - 0.5));
                }
        }

        // Flush OLED window (centered on rear half)
        oled_cx = outer_size / 2;
        oled_cy = outer_size - 28;
        translate([oled_cx - oled_view_w/2, oled_cy - oled_view_h/2, -eps])
            cube([oled_view_w, oled_view_h, lid_t + lip + 2*eps]);
        // module recess underside (flush glass)
        translate([oled_cx - oled_w/2, oled_cy - oled_h/2, -oled_bezel])
            cube([oled_w, oled_h, oled_bezel + 0.2]);

        // Neatly aligned button row (front half, centered)
        btn_cy = 28;
        for (i = [0:btn_count - 1]) {
            bx = outer_size/2 - (btn_count - 1)*btn_pitch/2 + i*btn_pitch;
            translate([bx, btn_cy, -lip - eps])
                rounded_btn_hole(btn_size + 0.35, btn_corner_r);
        }

        // Subtle label wells (engraved dots under buttons)
        for (i = [0:btn_count - 1]) {
            bx = outer_size/2 - (btn_count - 1)*btn_pitch/2 + i*btn_pitch;
            translate([bx, btn_cy + 11, lid_t - 0.4])
                cylinder(h = 0.5, d = 1.4);
        }

        // M3 through + countersink
        for (xy = screw_pts()) {
            translate([xy[0], xy[1], -lip - eps])
                cylinder(h = lid_t + lip + 2*eps, d = m3);
            translate([xy[0], xy[1], lid_t - 1.3])
                cylinder(h = 1.5, d = 6.2);
        }
    }
}

if (part == "base") case_base();
else if (part == "lid") case_lid();
else {
    case_base();
    translate([0, 0, floor_t + inner_h + 12]) case_lid();
}
