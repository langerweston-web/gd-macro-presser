// ============================================================
// Peko Actuator — adjustable key arm / bridge (OpenSCAD)
// Positions a 5V solenoid (or SG90/MG90S) above a keyboard key.
// ============================================================

/* [Keyboard / reach] */
key_height = 12;          // top of keycap above desk (parametric)
desk_clearance = 2;       // arm underside above surrounding keys
reach = 85;               // horizontal reach from tower to key center
tower_h = 70;             // vertical tower height (must clear key_height + travel)

/* [Solenoid — Adafruit 2776 / similar ~20mm body] */
solenoid_body_d = 20.0;
solenoid_body_l = 20.0;   // along stroke
solenoid_stroke = 5.5;
plunger_d = 6.0;
clamp_wall = 2.4;

/* [Servo alternate — SG90 / MG90S] */
servo_l = 23.0;
servo_w = 12.5;
servo_h = 16.0;
servo_flange_t = 2.5;
servo_horn_clearance = 18;

/* [Adjustment] */
slot_len = 30.0;          // vertical height-adjust slot
slot_w = 3.4;             // M3 screw clearance
m3 = 3.2;

/* [Base] */
base_l = 70;
base_w = 50;
base_t = 6;
weight_pocket_d = 28;     // optional coin/washer stack
weight_pocket_h = 3.5;
rubber_foot_d = 10;
foot_recess = 2.0;

/* [Export] */
// "tower" | "bridge" | "solenoid_clamp" | "servo_mount" | "preview"
part = "preview";

eps = 0.05;
$fn = 36;

module rubber_feet_on_base() {
    for (xy = [[8,8],[base_l-8,8],[8,base_w-8],[base_l-8,base_w-8]])
        translate([xy[0], xy[1], -eps])
            cylinder(h=foot_recess+eps, d=rubber_foot_d);
}

module arm_tower() {
    difference() {
        union() {
            // weighted base
            translate([0,0,0]) cube([base_l, base_w, base_t]);
            // vertical column
            translate([base_l/2 - 8, base_w/2 - 8, base_t])
                cube([16, 16, tower_h]);
            // gusset
            translate([base_l/2 - 8, base_w/2 - 2, base_t])
                rotate([90,0,90])
                linear_extrude(16)
                polygon([[0,0],[18,0],[0,22]]);
        }
        rubber_feet_on_base();
        // weight pocket underside
        translate([base_l/2, base_w/2, -eps])
            cylinder(h=weight_pocket_h+eps, d=weight_pocket_d);
        // vertical M3 slot for bridge height
        translate([base_l/2 - slot_w/2, base_w/2 - 9, base_t + 15])
            cube([slot_w, 18, slot_len]);
        // access for nut on back
        translate([base_l/2 - 5, base_w/2 + 6, base_t + 15])
            cube([10, 4, slot_len]);
    }
}

module arm_bridge() {
    // Horizontal beam + tower clamp plate
    beam_t = 6;
    beam_w = 14;
    difference() {
        union() {
            // clamp plate against tower
            cube([18, 18, beam_t + 4]);
            // beam
            translate([16, 2, 2])
                cube([reach, beam_w, beam_t]);
            // tip plate for clamp mount
            translate([16 + reach - 2, 0, 0])
                cube([22, 18, beam_t + 2]);
        }
        // tower slot screw
        translate([9, 9, -eps]) cylinder(h=20, d=m3);
        // tip mount holes (M3 pattern for solenoid clamp / servo mount)
        translate([16 + reach + 8, 5, -eps]) cylinder(h=20, d=m3);
        translate([16 + reach + 8, 13, -eps]) cylinder(h=20, d=m3);
        // cable notch
        translate([30, beam_w/2 + 2 - 1.5, beam_t])
            cube([12, 3, 5]);
    }
}

module solenoid_clamp() {
    // Clamps ~20mm cylindrical body; plunger aims down onto key
    id = solenoid_body_d + 0.4;
    od = id + 2*clamp_wall;
    h = solenoid_body_l + 4;
    difference() {
        union() {
            cylinder(h=h, d=od);
            // mount flange
            translate([-12, -od/2 - 3, 0]) cube([24, 4, 6]);
        }
        translate([0,0,2]) cylinder(h=h, d=id);
        // plunger exit
        translate([0,0,-eps]) cylinder(h=3, d=plunger_d + 1.5);
        // wire exit
        translate([0, od/2 - 1, h - 8]) rotate([90,0,0]) cylinder(h=10, d=5);
        // split for clamp flex
        translate([-0.6, 0, -eps]) cube([1.2, od, h + 2*eps]);
        // flange screws
        translate([-8, -od/2 - 4, 3]) rotate([-90,0,0]) cylinder(h=10, d=m3);
        translate([8, -od/2 - 4, 3]) rotate([-90,0,0]) cylinder(h=10, d=m3);
    }
}

module servo_mount() {
    // Alternate tip: holds SG90/MG90S with horn pushing the key
    difference() {
        cube([servo_l + 8, servo_w + 10, servo_h + 4]);
        translate([4, 5, 2])
            cube([servo_l + 0.4, servo_w + 0.4, servo_h + 2]);
        // flange slots
        translate([2, 1, servo_h]) cube([3, servo_w + 8, 3]);
        translate([servo_l + 3, 1, servo_h]) cube([3, servo_w + 8, 3]);
        // mount to bridge
        translate([servo_l/2 + 2, 2, -eps]) cylinder(h=10, d=m3);
        translate([servo_l/2 + 2, servo_w + 8, -eps]) cylinder(h=10, d=m3);
        // horn sweep clearance underside opening
        translate([servo_l/2 - 4, -eps, -eps])
            cube([10, 6, 8]);
    }
}

if (part == "tower") arm_tower();
else if (part == "bridge") arm_bridge();
else if (part == "solenoid_clamp") solenoid_clamp();
else if (part == "servo_mount") servo_mount();
else {
    arm_tower();
    translate([base_l/2 - 9, base_w/2 - 9, base_t + 20 + key_height])
        arm_bridge();
    translate([base_l/2 - 9 + reach + 20, base_w/2 - 9, base_t + 28 + key_height])
        solenoid_clamp();
    translate([0, -60, 0]) servo_mount();
}
