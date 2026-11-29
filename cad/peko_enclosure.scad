// ============================================================
// Peko Actuator — parametric enclosure (OpenSCAD)
// Units: millimeters
// Export helpers: see export_stls.sh / README print section
// ============================================================

/* [Board sizes] */
arduino_l = 68.6;
arduino_w = 53.4;
arduino_t = 1.6;
// Official Uno mounting hole centers (approx from USB-B end / left edge)
uno_hole_xy = [
    [14.0,  2.5],
    [15.3, 50.8],
    [66.1,  7.6],
    [66.1, 35.5]
];

mosfet_l = 33.0;   // IRF520 module
mosfet_w = 24.0;
mosfet_hole_dx = 27.0;
mosfet_hole_dy = 18.0;

oled_w = 27.0;     // 0.96" module outline (set 35 for 1.3")
oled_h = 28.0;
oled_view_w = 24.0;
oled_view_h = 13.0;

btn_pitch = 18.0;
btn_size = 12.0;   // 12x12 tactile (use 6 for 6x6)
btn_count = 3;

sd_module_l = 43.0; // Catalex microSD SPI module
sd_module_w = 24.0;
sd_slot_w = 14.0;
sd_slot_h = 2.2;

/* [Case] */
wall = 2.2;
floor_t = 2.4;
lid_t = 2.0;
clearance = 0.4;
inner_h = 28.0;    // board + headers + wires
lip = 1.2;

/* [Feet / anti-slide] */
foot_d = 12.0;
foot_recess = 2.0;
rubber_foot_d = 10.0;

/* [Wire pass-through] */
cable_slot_w = 10.0;
cable_slot_h = 6.0;

/* [Which part to render for export] */
// "base" | "lid" | "preview"
part = "preview";

eps = 0.05;

inner_l = max(arduino_l, mosfet_l + 10) + 18;
inner_w = arduino_w + mosfet_w + 14;
outer_l = inner_l + 2*wall;
outer_w = inner_w + 2*wall;
outer_h = floor_t + inner_h + lid_t;

module rounded_rect(l, w, h, r=2) {
    hull() {
        for (x=[r, l-r], y=[r, w-r])
            translate([x, y, 0]) cylinder(h=h, r=r, $fn=24);
    }
}

module standoff(h=6, od=6.5, id=2.7) {
    difference() {
        cylinder(h=h, d=od, $fn=24);
        translate([0,0,-eps]) cylinder(h=h+2*eps, d=id, $fn=20);
    }
}

module case_base() {
    difference() {
        // shell
        rounded_rect(outer_l, outer_w, floor_t + inner_h, 3);
        // cavity
        translate([wall, wall, floor_t])
            rounded_rect(inner_l, inner_w, inner_h + eps, 2);

        // USB-B cutout (Uno USB at approx x=0 end, y~32)
        translate([-eps, wall + 12, floor_t + 2])
            cube([wall + 8, 14, 12]);

        // Barrel jack cutout
        translate([-eps, wall + 32, floor_t + 2])
            cube([wall + 8, 11, 12]);

        // Side cable pass-through toward arm
        translate([outer_l - wall - eps, outer_w/2 - cable_slot_w/2, floor_t + 4])
            cube([wall + 2*eps, cable_slot_w, cable_slot_h]);

        // microSD module access — card inserts from front face
        translate([outer_l/2 - sd_slot_w/2, -eps, floor_t + 3])
            cube([sd_slot_w, wall + 6, sd_slot_h + 1.5]);

        // Rubber foot recesses
        for (xy = [[10,10], [outer_l-10,10], [10,outer_w-10], [outer_l-10,outer_w-10]])
            translate([xy[0], xy[1], -eps])
                cylinder(h=foot_recess + eps, d=rubber_foot_d, $fn=28);

        // Lid screw holes (M3 through)
        for (xy = [[4,4], [outer_l-4,4], [4,outer_w-4], [outer_l-4,outer_w-4]])
            translate([xy[0], xy[1], -eps])
                cylinder(h=floor_t + inner_h + 2*eps, d=3.2, $fn=20);
    }

    // Arduino standoffs
    translate([wall + 4, wall + 4, floor_t]) {
        for (h = uno_hole_xy)
            translate(h) standoff(h=6);
    }

    // MOSFET standoffs (beside Uno)
    translate([wall + 8, wall + arduino_w + 8, floor_t]) {
        translate([0,0,0]) standoff(h=5);
        translate([mosfet_hole_dx, 0, 0]) standoff(h=5);
        translate([0, mosfet_hole_dy, 0]) standoff(h=5);
        translate([mosfet_hole_dx, mosfet_hole_dy, 0]) standoff(h=5);
    }

    // SD module shelf near front wall
    translate([outer_l/2 - sd_module_l/2, wall + 1, floor_t]) {
        difference() {
            cube([sd_module_l, 3, 4]);
            translate([4, -eps, 1]) cube([sd_module_l-8, 3+2*eps, 2]);
        }
        // tiny pegs
        translate([3, 2, 0]) cylinder(h=3, d=2.2, $fn=16);
        translate([sd_module_l-3, 2, 0]) cylinder(h=3, d=2.2, $fn=16);
    }

    // Lid screw bosses
    for (xy = [[4,4], [outer_l-4,4], [4,outer_w-4], [outer_l-4,outer_w-4]])
        translate([xy[0], xy[1], floor_t])
            difference() {
                cylinder(h=inner_h - 1, d=8, $fn=24);
                translate([0,0,-eps]) cylinder(h=inner_h, d=2.6, $fn=18); // M3 heat-set / self-tap
            }
}

module case_lid() {
    difference() {
        union() {
            rounded_rect(outer_l, outer_w, lid_t, 3);
            // lip
            translate([wall - lip/2, wall - lip/2, -lip])
                difference() {
                    rounded_rect(inner_l + lip, inner_w + lip, lip + eps, 2);
                    translate([lip, lip, -eps])
                        rounded_rect(inner_l - lip, inner_w - lip, lip + 2*eps, 1.5);
                }
        }

        // OLED window
        translate([outer_l/2 - oled_view_w/2, outer_w - 18 - oled_view_h, -eps])
            cube([oled_view_w, oled_view_h, lid_t + lip + 2*eps]);

        // OLED module recess (underside)
        translate([outer_l/2 - oled_w/2, outer_w - 20 - oled_h, -1.2])
            cube([oled_w, oled_h, 1.4]);

        // Button holes
        for (i = [0:btn_count-1]) {
            bx = outer_l/2 - (btn_count-1)*btn_pitch/2 + i*btn_pitch;
            by = 22;
            translate([bx, by, -eps])
                cube([btn_size + 0.4, btn_size + 0.4, lid_t + lip + 2*eps], center=true);
        }

        // Lid screws
        for (xy = [[4,4], [outer_l-4,4], [4,outer_w-4], [outer_l-4,outer_w-4]])
            translate([xy[0], xy[1], -lip - eps])
                cylinder(h=lid_t + lip + 2*eps, d=3.2, $fn=20);

        // Countersink-ish
        for (xy = [[4,4], [outer_l-4,4], [4,outer_w-4], [outer_l-4,outer_w-4]])
            translate([xy[0], xy[1], lid_t - 1.2])
                cylinder(h=1.4, d=6, $fn=24);
    }
}

if (part == "base") case_base();
else if (part == "lid") case_lid();
else {
    case_base();
    translate([0, 0, floor_t + inner_h + 8]) case_lid();
}
