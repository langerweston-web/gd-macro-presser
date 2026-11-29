// ============================================================
// Peko Actuator — enclosure for ESP32 carrier PCB (or jumper-wire)
// Sized for custom pcb/peko_carrier (~100×70 mm) + OLED + buttons
// ============================================================

/* [Board sizes] */
// Custom carrier PCB outline (see pcb/)
pcb_l = 100.0;
pcb_w = 70.0;
pcb_hole_xy = [
    [4.0, 4.0],
    [4.0, 66.0],
    [96.0, 4.0],
    [96.0, 66.0]
];

// ESP32 DevKit footprint if using jumper-wire build (no carrier)
esp32_l = 55.0;
esp32_w = 28.0;

oled_w = 27.0;
oled_h = 28.0;
oled_view_w = 24.0;
oled_view_h = 13.0;

btn_pitch = 18.0;
btn_size = 12.0;
btn_count = 3;

sd_slot_w = 14.0;
sd_slot_h = 2.2;

/* [Case] */
wall = 2.4;
floor_t = 2.4;
lid_t = 2.2;
inner_h = 32.0;
lip = 1.2;
clearance = 1.0;

foot_recess = 2.0;
rubber_foot_d = 10.0;
cable_slot_w = 14.0;
cable_slot_h = 8.0;

/* [USB / power cutouts] */
usb_w = 12.0;
usb_h = 8.0;
barrel_w = 11.0;
barrel_h = 12.0;

/* [Export] */
// "base" | "lid" | "preview"
part = "preview";

eps = 0.05;

inner_l = pcb_l + 2*clearance + 6;
inner_w = pcb_w + 2*clearance + 10;
outer_l = inner_l + 2*wall;
outer_w = inner_w + 2*wall;
outer_h = floor_t + inner_h + lid_t;

module rounded_rect(l, w, h, r=2.5) {
    hull() {
        for (x=[r, l-r], y=[r, w-r])
            translate([x, y, 0]) cylinder(h=h, r=r, $fn=24);
    }
}

module standoff(h=6, od=7, id=2.7) {
    difference() {
        cylinder(h=h, d=od, $fn=24);
        translate([0,0,-eps]) cylinder(h=h+2*eps, d=id, $fn=20);
    }
}

module case_base() {
    difference() {
        rounded_rect(outer_l, outer_w, floor_t + inner_h, 3);
        translate([wall, wall, floor_t])
            rounded_rect(inner_l, inner_w, inner_h + eps, 2);

        // USB-C / microUSB toward ESP32 end
        translate([-eps, wall + 18, floor_t + 4])
            cube([wall + 10, usb_w, usb_h]);

        // 12V barrel / XT60 pass for solenoid PSU
        translate([-eps, wall + 40, floor_t + 3])
            cube([wall + 10, barrel_w, barrel_h]);

        // Cable pass-through to arm (3 solenoid leads + optical)
        translate([outer_l - wall - eps, outer_w/2 - cable_slot_w/2, floor_t + 5])
            cube([wall + 2*eps, cable_slot_w, cable_slot_h]);

        // microSD edge access
        translate([outer_l/2 - sd_slot_w/2, -eps, floor_t + 4])
            cube([sd_slot_w, wall + 6, sd_slot_h + 1.5]);

        for (xy = [[12,12], [outer_l-12,12], [12,outer_w-12], [outer_l-12,outer_w-12]])
            translate([xy[0], xy[1], -eps])
                cylinder(h=foot_recess + eps, d=rubber_foot_d, $fn=28);

        for (xy = [[5,5], [outer_l-5,5], [5,outer_w-5], [outer_l-5,outer_w-5]])
            translate([xy[0], xy[1], -eps])
                cylinder(h=floor_t + inner_h + 2*eps, d=3.2, $fn=20);
    }

    // PCB standoffs
    translate([wall + clearance + 3, wall + clearance + 5, floor_t]) {
        for (h = pcb_hole_xy)
            translate(h) standoff(h=6);
    }

    // Lid screw bosses
    for (xy = [[5,5], [outer_l-5,5], [5,outer_w-5], [outer_l-5,outer_w-5]])
        translate([xy[0], xy[1], floor_t])
            difference() {
                cylinder(h=inner_h - 1, d=9, $fn=24);
                translate([0,0,-eps]) cylinder(h=inner_h, d=2.6, $fn=18);
            }
}

module case_lid() {
    difference() {
        union() {
            rounded_rect(outer_l, outer_w, lid_t, 3);
            translate([wall - lip/2, wall - lip/2, -lip])
                difference() {
                    rounded_rect(inner_l + lip, inner_w + lip, lip + eps, 2);
                    translate([lip, lip, -eps])
                        rounded_rect(inner_l - lip, inner_w - lip, lip + 2*eps, 1.5);
                }
        }

        // OLED window
        translate([outer_l/2 - oled_view_w/2, outer_w - 20 - oled_view_h, -eps])
            cube([oled_view_w, oled_view_h, lid_t + lip + 2*eps]);

        translate([outer_l/2 - oled_w/2, outer_w - 22 - oled_h, -1.2])
            cube([oled_w, oled_h, 1.4]);

        for (i = [0:btn_count-1]) {
            bx = outer_l/2 - (btn_count-1)*btn_pitch/2 + i*btn_pitch;
            by = 24;
            translate([bx, by, -eps])
                cube([btn_size + 0.4, btn_size + 0.4, lid_t + lip + 2*eps], center=true);
        }

        for (xy = [[5,5], [outer_l-5,5], [5,outer_w-5], [outer_l-5,outer_w-5]])
            translate([xy[0], xy[1], -lip - eps])
                cylinder(h=lid_t + lip + 2*eps, d=3.2, $fn=20);

        for (xy = [[5,5], [outer_l-5,5], [5,outer_w-5], [outer_l-5,outer_w-5]])
            translate([xy[0], xy[1], lid_t - 1.2])
                cylinder(h=1.4, d=6, $fn=24);
    }
}

if (part == "base") case_base();
else if (part == "lid") case_lid();
else {
    case_base();
    translate([0, 0, floor_t + inner_h + 10]) case_lid();
}
