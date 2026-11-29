// Assembled overview for PNG render (not for printing)
use <peko_enclosure.scad>
use <peko_arm.scad>
use <peko_key_adapter.scad>

module assembly() {
    // Electronics box
    color("SteelBlue") case_base();
    translate([0, 0, 34]) color("LightSkyBlue") case_lid();

    // Arm to the right of the box
    translate([110, 10, 0]) {
        color("Orange") arm_tower();
        translate([26, 16, 40]) color("Gold") arm_bridge();
        translate([140, 16, 38]) color("Tomato") solenoid_clamp();
    }

    // Key saddle in front as strike target
    translate([200, -40, 12]) color("MediumSeaGreen") key_saddle();
    translate([200, -40, 22]) color("Gray") plunger_tip();

    // Servo mount shown off to the side (alternate)
    translate([110, -50, 0]) color("Plum") servo_mount();
}

assembly();
