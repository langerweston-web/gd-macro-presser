// Assembled overview for PNG render (not for printing) — v2.6 square fingers
use <peko_square_fingers.scad>
use <peko_key_adapter.scad>
use <peko_sensor_holder.scad>

module assembly() {
    color("SteelBlue") square_body();
    translate([0, 0, floor_t + inner_h]) color("LightSkyBlue") case_lid();

    // Levers + solenoids + axle
    for (i = [0:2]) {
        ghost_solenoid(i);
        ghost_lever(i, -10);
    }
    color("DimGray")
        translate([wall - 2, axle_y, floor_t + axle_z])
            rotate([0, 90, 0]) cylinder(h = outer_size - 2*wall + 4, d = 3, $fn=24);

    // Tips on finger stubs (shown under front)
    for (i = [0:2]) {
        cx = ch_x(i);
        translate([cx, wall - 6, 2])
            rotate([70, 0, 0])
                color("DimGray") quiet_plunger_tip();
        translate([cx, -28, -2])
            color("MediumSeaGreen") key_saddle();
    }

    // Optional shims + sensor
    for (i = [0:3])
        translate([-22, 14 + i * 16, 0])
            color("Gainsboro") height_shim();
    translate([40, outer_size + 20, 10]) color("SlateGray") sensor_holder();
}

assembly();
