// Assembled overview for PNG render (not for printing)
use <peko_enclosure.scad>
use <peko_arm.scad>
use <peko_key_adapter.scad>
use <peko_sensor_holder.scad>

module assembly() {
    color("SteelBlue") case_base();
    translate([0, 0, 40]) color("LightSkyBlue") case_lid();

    translate([130, 5, 0]) {
        color("Orange") arm_tower();
        translate([34, 19, 48]) color("Gold") arm_rail();
        for (i = [0:2])
            translate([34 + 90 + 24 + i * 19.05, 30, 28])
                color(i==0?"Tomato":i==1?"Coral":"Salmon") solenoid_clamp();
    }

    for (i = [0:2])
        translate([280 + i * 19.05, -40, 8])
            color("MediumSeaGreen") key_saddle();

    for (i = [0:2])
        translate([280 + i * 19.05, -40, 20])
            color("DimGray") quiet_plunger_tip();

    translate([40, -55, 20]) color("SlateGray") sensor_holder();
    translate([130, -70, 0]) color("Plum") servo_mount();
}

assembly();
