// ============================================================
// Peko Actuator — 3-channel slotted rail arm (OpenSCAD)
// Tower + horizontal slotted rail + 3 sliding solenoid clamps
// ============================================================

/* [Keyboard / reach] */
key_height = 12;
desk_clearance = 2;
reach = 90;               // tower face → rail start
tower_h = 75;
rail_span = 95;           // covers ~5u of keys; clamps slide for spacing
key_pitch = 19.05;        // MX unit — default clamp centers at 1u gaps

/* [Solenoid — 12V push-type ~20mm body preferred] */
solenoid_body_d = 20.0;
solenoid_body_l = 25.0;
plunger_d = 6.0;
clamp_wall = 2.4;

/* [Rail / clamps] */
rail_w = 18;
rail_t = 8;
slot_w = 3.4;             // M3 clearance along rail
rail_slot_margin = 8;
clamp_slide_w = 22;
clamp_slide_t = 6;

/* [Servo alternate — optional single tip] */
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
        // vertical height slot
        translate([base_l/2 - height_slot_w/2, base_w/2 - 11, base_t + 18])
            cube([height_slot_w, 22, height_slot_len]);
        translate([base_l/2 - 6, base_w/2 + 8, base_t + 18])
            cube([12, 5, height_slot_len]);
    }
}

module arm_rail() {
    // Horizontal slotted rail for 3 sliding clamps
    beam_len = reach + rail_span + 10;
    difference() {
        union() {
            // tower clamp plate
            cube([22, 22, rail_t + 4]);
            // main rail beam
            translate([20, (22-rail_w)/2, 2])
                cube([beam_len, rail_w, rail_t]);
            // end stop
            translate([20 + beam_len - 4, (22-rail_w)/2 - 2, 0])
                cube([6, rail_w + 4, rail_t + 4]);
        }
        translate([11, 11, -eps]) cylinder(h=30, d=m3);
        // long M3 slot for clamp carriage screws
        translate([20 + reach - 5, 11 - slot_w/2, -eps])
            cube([rail_span + 10, slot_w, rail_t + 10]);
        // cable channel on top
        translate([30, 11 - 1.5, rail_t])
            cube([beam_len - 40, 3, 5]);
        // engraved pitch marks every 19.05 mm along rail underside
        for (i = [0:4])
            translate([20 + reach + i * key_pitch, 2, -eps])
                cylinder(h=0.6, d=1.6);
    }
}

module solenoid_clamp() {
    // Sliding carriage + body clamp; foam damping pocket behind flange
    id = solenoid_body_d + 0.4;
    od = id + 2*clamp_wall;
    h = solenoid_body_l + 4;
    difference() {
        union() {
            // slide plate that rides under rail
            translate([-clamp_slide_w/2, -od/2 - 8, 0])
                cube([clamp_slide_w, od + 10, clamp_slide_t]);
            cylinder(h=h, d=od);
            // mount flange
            translate([-12, -od/2 - 3, 0]) cube([24, 4, 8]);
        }
        translate([0,0,2]) cylinder(h=h, d=id);
        translate([0,0,-eps]) cylinder(h=3, d=plunger_d + 1.5);
        translate([0, od/2 - 1, h - 8]) rotate([90,0,0]) cylinder(h=10, d=5);
        translate([-0.6, 0, -eps]) cube([1.2, od, h + 2*eps]);
        // M3 through slide → rail slot
        translate([-6, -od/2 - 5, -eps]) cylinder(h=20, d=m3);
        translate([6, -od/2 - 5, -eps]) cylinder(h=20, d=m3);
        // damping foam pocket (underside of flange)
        translate([-8, -od/2 - 7.5, clamp_slide_t - 2.2])
            cube([16, 3.5, 2.0]);
        // flange screws
        translate([-8, -od/2 - 4, 4]) rotate([-90,0,0]) cylinder(h=10, d=m3);
        translate([8, -od/2 - 4, 4]) rotate([-90,0,0]) cylinder(h=10, d=m3);
    }
}

module damping_pad() {
    // Soft insert for clamp pocket (print TPU or cut foam to this size)
    cube([15.5, 3.2, 1.8]);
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
else if (part == "bridge") arm_rail(); // alias
else if (part == "solenoid_clamp") solenoid_clamp();
else if (part == "servo_mount") servo_mount();
else if (part == "damping_pad") damping_pad();
else {
    arm_tower();
    translate([base_l/2 - 11, base_w/2 - 11, base_t + 22 + key_height])
        arm_rail();
    for (i = [0:2])
        translate([base_l/2 - 11 + reach + 20 + i * key_pitch,
                   base_w/2 - 11 + 11,
                   base_t + 18 + key_height])
            solenoid_clamp();
    translate([0, -70, 0]) servo_mount();
    translate([40, -70, 0]) damping_pad();
}
