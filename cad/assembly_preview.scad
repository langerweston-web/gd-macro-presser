// Assembled overview for PNG render (not for printing)
use <peko_unified_body.scad>
use <peko_key_adapter.scad>
use <peko_sensor_holder.scad>

module assembly() {
    // One-piece electronics box + L-bridge with 3× #412 clamps
    color("SteelBlue") unified_body();
    translate([0, 0, 42]) color("LightSkyBlue") case_lid();

    // Optional height shims under feet (shown offset for clarity)
    for (i = [0:3])
        translate([-22, 14 + i * 16, 0])
            color("Gainsboro") height_shim();

    // Key saddles + tips under the three clamp centers
    // reach=95 from box right wall; pitch 19.05; clamps at Y=outer/2
    for (i = [0:2]) {
        cx = 120 + 95 + i * 19.05;
        translate([cx, 60 - 40, 6])
            color("MediumSeaGreen") key_saddle();
        translate([cx, 60 - 40, 18])
            color("DimGray") quiet_plunger_tip();
    }

    translate([40, -55, 20]) color("SlateGray") sensor_holder();
}

assembly();
