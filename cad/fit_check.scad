// ============================================================
// Peko Actuator — fit / clearance model (v2.7.1)
// Every real part (printed + bought) placed where it goes, so the
// verifier (tools/verify_3d.py) can export each one and intersect them.
//   openscad -o x.stl -D 'part="sol1"' -D 'pose=1' fit_check.scad
// part = <name> | "all" (colored preview) ; pose = 0 rest | 1 full stroke
// ============================================================
$peko_lib_only = true;
include <peko_square_fingers.scad>
use <peko_switch_stem_adapter.scad>

part = "all";
pose = 0;
hover = 0.5;            // tip face above the adapter deck at rest

// MX switch + std adapter under each tip (adapter deck top = tip_z − hover)
adapter_top = 4.4 + 2.4;  // from the boss bottom (= MX housing top)
function key_y() = axle_y - L_out;
module ghost_keys(p = 0) for (i = [0:2])
    translate([ch_x(i), key_y(), tip_z - hover - adapter_top]) {
        press = max(0, p*tip_travel - hover);
        translate([0, 0, -press]) stem_adapter();
        // switch housing (static) + stem (moves with the adapter)
        difference() { translate([-7.8, -7.8, -6.6]) cube([15.6, 15.6, 6.6]); translate([-3.5, -3.5, -5]) cube([7, 7, 6]); }   // slider opening (approx.)
    }
module ghost_key_stems(p = 0) for (i = [0:2])
    translate([ch_x(i), key_y(), tip_z - hover - adapter_top]) {
        press = max(0, p*tip_travel - hover);
        translate([0, 0, -press]) { translate([-1.95, -0.55, 0]) cube([3.9, 1.1, 3.6]); translate([-0.55, -1.95, 0]) cube([1.1, 3.9, 3.6]); }
    }

module pick(n) {
    if (n == "body") square_body();
    else if (n == "lid") translate([0, 0, ceil_z]) case_lid();
    else if (n == "lev0") placed_lever(0, pose);
    else if (n == "lev1") placed_lever(1, pose);
    else if (n == "lev2") placed_lever(2, pose);
    else if (n == "yoke0") placed_yoke(0, pose);
    else if (n == "yoke1") placed_yoke(1, pose);
    else if (n == "yoke2") placed_yoke(2, pose);
    else if (n == "sol0") ghost_412(0, pose);
    else if (n == "sol1") ghost_412(1, pose);
    else if (n == "sol2") ghost_412(2, pose);
    else if (n == "ins0") placed_insert(0);
    else if (n == "ins1") placed_insert(1);
    else if (n == "ins2") placed_insert(2);
    else if (n == "spc0") placed_spacers(0);
    else if (n == "spc1") placed_spacers(1);
    else if (n == "spc2") placed_spacers(2);
    else if (n == "pin0") ghost_pin(0, pose);
    else if (n == "pin1") ghost_pin(1, pose);
    else if (n == "pin2") ghost_pin(2, pose);
    else if (n == "tips") ghost_tips(pose);
    else if (n == "axle") ghost_axle();
    else if (n == "pcb") ghost_pcb();
    else if (n == "pcbscrews") ghost_pcb_screws();
    else if (n == "devkit") ghost_devkit();
    else if (n == "usbplug") ghost_usb_plug();
    else if (n == "barrel") ghost_barrel();
    else if (n == "barrelplug") ghost_barrel_plug();
    else if (n == "terminals") ghost_terminals();
    else if (n == "sd") ghost_sd();
    else if (n == "oled") ghost_oled();
    else if (n == "buttons") ghost_buttons();
    else if (n == "keys") ghost_keys(pose);
}

if (part == "all") {
    assembly_preview(pose);
    color("CornflowerBlue") ghost_keys(pose);
    color("DarkOrange", 0.6) { ghost_barrel(); ghost_terminals(); }
    color("Gray", 0.6) { ghost_usb_plug(); ghost_barrel_plug(); }
    color("Tan") for (i = [0:2]) placed_spacers(i);
} else if (part == "section") {
    // side section through channel 1 (keeps x > ch_x(1))
    difference() {
        union() { color("SteelBlue", 0.6) square_body(); placed_lever(1, pose); color("Orange") placed_yoke(1, pose);
                  color("Goldenrod") ghost_412(1, pose); color("SlateGray") placed_insert(1); color("Tan") placed_spacers(1);
                  color("Silver") ghost_pin(1, pose); color("DimGray") ghost_tips(pose); color("CornflowerBlue") ghost_keys(pose);
                  color("ForestGreen") ghost_pcb(); color("Black") ghost_devkit(); color("Black") ghost_oled(); color("DarkSlateGray") ghost_buttons();
                  color("LightSkyBlue", 0.5) translate([0, 0, ceil_z]) case_lid(); }
        translate([-200, -200, -50]) cube([200 + ch_x(1), 500, 200]);
    }
} else pick(part);
