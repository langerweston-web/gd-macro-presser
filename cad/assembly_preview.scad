// Assembled overview for PNG render (not for printing)
use <peko_enclosure.scad>
use <peko_arm.scad>
use <peko_key_adapter.scad>
use <peko_sensor_holder.scad>

module assembly() {
    // Square electronics enclosure
    color("SteelBlue") case_base();
    translate([0, 0, 42]) color("LightSkyBlue") case_lid();

    // Arm + 3× #412 clamps reaching over keyboard (right of box)
    translate([135, 15, 0]) {
        color("Orange") arm_tower();
        translate([34, 19, 48]) color("Gold") arm_rail();
        for (i = [0:2])
            translate([34 + 90 + 24 + i * 19.05, 30, 28])
                color(i == 0 ? "Tomato" : i == 1 ? "Coral" : "Salmon")
                    solenoid_clamp();
    }

    // Key saddles under clamps (19.05 mm pitch)
    for (i = [0:2])
        translate([295 + i * 19.05, -35, 8])
            color("MediumSeaGreen") key_saddle();

    for (i = [0:2])
        translate([295 + i * 19.05, -35, 20])
            color("DimGray") quiet_plunger_tip();

    translate([40, -50, 20]) color("SlateGray") sensor_holder();
}

assembly();
