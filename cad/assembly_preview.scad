// Assembled overview for PNG render (not for printing)
use <peko_enclosure.scad>
use <peko_arm.scad>
use <peko_key_adapter.scad>
use <peko_sensor_holder.scad>

module assembly() {
    // Electronics box (ESP32 carrier)
    color("SteelBlue") case_base();
    translate([0, 0, 40]) color("LightSkyBlue") case_lid();

    // 3-channel rail arm
    translate([130, 5, 0]) {
        color("Orange") arm_tower();
        translate([34, 19, 42]) color("Gold") arm_rail();
        for (i = [0:2])
            translate([34 + 90 + 20 + i * 19.05, 19 + 11, 38])
                color(i==0?"Tomato":i==1?"Coral":"Salmon") solenoid_clamp();
    }

    // Three key saddles under clamps
    for (i = [0:2])
        translate([280 + i * 19.05, -35, 10])
            color("MediumSeaGreen") key_saddle();

    // Quiet tips
    for (i = [0:2])
        translate([280 + i * 19.05, -35, 22])
            color("DimGray") quiet_plunger_tip();

    // Optical sensor holder (as if on screen)
    translate([40, -55, 20]) color("SlateGray") sensor_holder();

    // Optional servo mount aside
    translate([130, -60, 0]) color("Plum") servo_mount();
}

assembly();
