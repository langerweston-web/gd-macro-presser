// ============================================================
// Peko Actuator — optical sensor holder (screen suction / stick-on)
// Fits TEMT6000 breakout (~15×15) or LDR module (~25×15)
// ============================================================

/* [Sensor] */
sensor = "temt6000"; // "temt6000" | "ldr"
temt_w = 15.0;
temt_d = 15.0;
temt_t = 3.5;
ldr_w = 26.0;
ldr_d = 16.0;
ldr_t = 4.0;

window_d = 6.0;          // aperture facing screen
cable_slot_w = 4.0;
cable_slot_h = 2.5;

/* [Mount] */
wall = 1.6;
suction_od = 22.0;       // recess for 20 mm suction cup stalk
suction_id = 6.5;
tape_pad = 18.0;         // flat pad for adhesive if no suction

/* [Export] */
// "holder" | "suction_ring" | "preview"
part = "preview";

eps = 0.05;
$fn = 48;

sw = (sensor == "ldr") ? ldr_w : temt_w;
sd = (sensor == "ldr") ? ldr_d : temt_d;
st = (sensor == "ldr") ? ldr_t : temt_t;

module sensor_holder() {
    outer_w = sw + 2*wall + 2;
    outer_d = sd + 2*wall + 6;
    outer_h = st + wall + 1.5;
    difference() {
        union() {
            // body
            translate([-outer_w/2, -outer_d/2, 0])
                cube([outer_w, outer_d, outer_h]);
            // adhesive / suction flange
            translate([0, -outer_d/2 - 1, 0])
                cylinder(h=2.2, d=suction_od);
        }
        // sensor cavity
        translate([-sw/2 - 0.2, -sd/2 - 0.2, wall])
            cube([sw + 0.4, sd + 0.4, st + 2]);
        // optical window toward screen (bottom)
        translate([0, 0, -eps])
            cylinder(h=wall + 2*eps, d=window_d);
        // cable exit
        translate([-cable_slot_w/2, sd/2 - 1, wall + 0.5])
            cube([cable_slot_w, 10, cable_slot_h]);
        // suction stalk hole through flange
        translate([0, -outer_d/2 - 1, -eps])
            cylinder(h=4, d=suction_id);
        // tape wells on flange underside
        for (a = [30, 150, 210, 330])
            translate([cos(a)*6, -outer_d/2 - 1 + sin(a)*6, -eps])
                cylinder(h=0.5, d=3);
    }
}

module suction_ring() {
    // Optional clip that locks a 20 mm suction cup neck
    difference() {
        cylinder(h=4, d=suction_od + 4);
        translate([0,0,-eps]) cylinder(h=5, d=suction_id);
        translate([0,0,2]) cylinder(h=3, d=suction_od - 2);
        translate([-1.2, 0, -eps]) cube([2.4, suction_od, 6]);
    }
}

if (part == "holder") sensor_holder();
else if (part == "suction_ring") suction_ring();
else {
    sensor_holder();
    translate([40, 0, 0]) suction_ring();
}
