// ============================================================
// Peko Actuator — automated fit / clearance checks (v2.7.0)
// Open with: openscad -o /tmp/fit.echo --export-format echo fit_check.scad
// Or render part=report|lid_off|exploded|section|oled|ports|finger_mx
// ============================================================

$peko_lib_only = true;
include <peko_square_fingers.scad>
use <peko_switch_stem_adapter.scad>

/* [View] */
// report | lid_off | exploded | section | oled | ports | finger_mx | collisions
part = "lid_off";

$fn = 24;
eps_c = 0.02;

// ---- Real-world reference sizes (datasheets / common modules) ----
real_412_L = 34.4;   // DigiKey envelope L (tabs + body)
real_412_W = 14.0;
real_412_H = 17.0;
real_412_body_L = 30.0; // Adafruit "≈30 mm body"
real_oled = 27.0;    // 0.96" SSD1306 board ≈ 27×27
real_btn_d = 6.0;    // 6 mm tactile cap through 8.2 hole
real_esp32 = [51.5, 28.2, 13.0]; // DevKit body + pins (approx)
real_sd = [42.0, 24.0, 4.0];     // common SPI microSD breakout
real_barrel_od = 10.5;
real_usb_keep = [12.0, 8.0, 10.0];

module ghost_pcb() {
    origin = [wall + 6, outer_size - wall - pcb_w - 14, floor_t + 4 + 6];
    color("ForestGreen", 0.55)
        translate(origin) cube([pcb_l, pcb_w, 1.6]);
    // ESP32 on left of PCB, USB toward +X (right wall)
    color("DimGray", 0.7)
        translate([origin[0] + 8, origin[1] + 20, origin[2] + 1.6])
            cube([real_esp32[1], real_esp32[0], real_esp32[2]]);
}

module ghost_oled_board() {
    cx = outer_size/2;
    z0 = floor_t + 14;
    color("DarkGreen", 0.8)
        translate([cx - real_oled/2, outer_size - wall - 5, z0 + 10])
            cube([real_oled, 1.6, real_oled]);
}

module ghost_sd_breakout() {
    color("DarkGreen", 0.7)
        translate([outer_size - wall - 8, wall + 8, floor_t + 3])
            rotate([0, 0, 90]) cube([real_sd[0], real_sd[1], real_sd[2]]);
}

module assembly_lid_off() {
    ghost_feet_and_mat();
    color("SteelBlue", 0.55) square_body();
    for (i = [0:2]) {
        ghost_solenoid(i);
        ghost_lever(i, -6);
        ghost_felt_pads(i, -6);
    }
    ghost_rear_oled();
    ghost_oled_board();
    ghost_pcb();
    ghost_sd_breakout();
    color("DimGray")
        translate([wall - 2, axle_y, floor_t + axle_z])
            rotate([0, 90, 0]) cylinder(h = outer_size - 2*wall + 4, d = 3);
}

module assembly_exploded() {
    color("SteelBlue", 0.45) square_body();
    translate([0, 0, 55]) color("LightSkyBlue", 0.7) case_lid();
    for (i = [0:2]) {
        translate([0, 0, 8 + i]) ghost_solenoid(i);
        translate([0, -15 - i*8, 20]) ghost_lever(i, 0);
    }
    translate([0, 30, 25]) ghost_pcb();
    translate([0, 20, 40]) ghost_oled_board();
    translate([0, -40, 0]) ghost_sd_breakout();
}

module section_solenoid_lever() {
    difference() {
        union() {
            color("SteelBlue", 0.5) square_body();
            ghost_solenoid(1);
            ghost_lever(1, -6);
            ghost_felt_pads(1, -6);
        }
        // Keep +X half of channel 1
        translate([-eps_c, -eps_c, -eps_c])
            cube([ch_x(1) + eps_c, outer_size + 40, outer_h + 20]);
    }
}

module oled_closeup() {
    translate([-outer_size/2 + 10, -outer_size + 30, -floor_t]) {
        color("SteelBlue", 0.6) square_body();
        ghost_rear_oled();
        ghost_oled_board();
    }
}

module ports_closeup() {
    translate([-outer_size + 30, -outer_size/2, -floor_t]) {
        color("SteelBlue", 0.55) square_body();
        ghost_pcb();
        ghost_sd_breakout();
        // highlight ports
        color("Orange", 0.5) {
            translate([outer_size - wall - 1, outer_size/2 - usb_w/2, floor_t + 6])
                cube([4, usb_w, usb_h]);
            translate([outer_size - wall - 1, outer_size/2 + 18, floor_t + 7])
                rotate([0, 90, 0]) cylinder(h = 4, d = barrel_d);
            translate([outer_size - wall - 1, wall + 10, floor_t + 4])
                cube([4, sd_slot_w, sd_slot_h + 1.6]);
        }
    }
}

module finger_on_mx() {
    // Tip of channel-1 lever + MX switch + adapter at key plane
    cx = ch_x(1);
    ang = -6;
    // Key plane: tip lands ~ reach past front
    translate([0, -8, 0]) {
        color("SteelBlue", 0.35) square_body();
        ghost_lever(1, ang);
    }
    // MX under tip
    tip_y = - (L_out - axle_y); // approx past front — use geometry from lever
    translate([cx, axle_y - L_out - 6, 0]) {
        // put switch so stem top ~ tip height
        translate([0, 0, 8]) mx_switch_model();
        translate([0, 0, 8 + 0.8 + 3.6 - 3.8 + 0.15])
            color("CornflowerBlue") stem_adapter();
    }
}

// Collision probes: non-empty intersection ⇒ problem
module probe_pcb_vs_solenoid() {
    intersection() {
        // PCB volume
        translate([wall + 6, outer_size - wall - pcb_w - 14, floor_t + 4 + 6])
            cube([pcb_l, pcb_w, 1.6]);
        // Solenoid bodies (3×)
        for (i = [0:2])
            translate([ch_x(i) - sol_W/2, sol_body_y0 + 4, sol_body_z0])
                cube([sol_W, sol_body_L, sol_H]);
    }
}

module probe_lever_vs_bay(i = 1, ang = -6) {
    intersection() {
        translate([ch_x(i), axle_y, floor_t + axle_z])
            rotate([ang, 0, 0]) finger_lever();
        translate([ch_x(i) - bay_w/2, sol_body_y0 - 2, floor_t + bay_floor])
            cube([bay_w, bay_l, bay_h]);
    }
}

module probe_412_in_insert() {
    // Real 34.4 envelope vs insert cavity length
    intersection() {
        // oversized body representing DigiKey envelope
        translate([-real_412_W/2, -real_412_L/2, 8])
            cube([real_412_W, real_412_L, real_412_H]);
        // insert solid as blocker — use cavity inverse approx: keep envelope outside cav_l
        difference() {
            translate([-20, -25, 0]) cube([40, 50, 30]);
            // cavity of insert (body_L based)
            translate([-(sol_W + 2*cavity_clear)/2, -(sol_body_L + 2*cavity_clear)/2, 7])
                cube([sol_W + 2*cavity_clear, sol_body_L + 2*cavity_clear, 25]);
        }
    }
}

module collision_report_geom() {
    color("Red", 0.85) probe_pcb_vs_solenoid();
    color("Orange", 0.85) probe_lever_vs_bay(1, -6);
    color("Orange", 0.85) probe_lever_vs_bay(1, 10); // full stroke-ish
}

// Echo numeric report (openscad echo export)
module echo_report() {
    echo("=== PEKO FIT CHECK v2.7.0 ===");
    echo(str("case inner: ", inner_size, " x ", inner_size, " x ", inner_h));
    echo(str("412 DigiKey envelope: ", real_412_L, "x", real_412_W, "x", real_412_H));
    echo(str("CAD sol_body_L=", sol_body_L, " bay_l=", bay_l, " insert cav_l=", sol_body_L + 2*cavity_clear));
    echo(str("412 body vs cavity clearance L: ", (sol_body_L + 2*cavity_clear) - real_412_body_L));
    echo(str("412 envelope vs bay_l clearance: ", bay_l - real_412_L));
    echo(str("PCB ", pcb_l, "x", pcb_w, " origin Y=", outer_size - wall - pcb_w - 14,
             " bay rear Y=", sol_body_y0 - 2 + bay_l));
    echo(str("OLED real ", real_oled, " window ", oled_win_w, "x", oled_win_h, " bezel ", oled_bezel_w, "x", oled_bezel_h));
    echo(str("btn hole ", btn_d, " vs tactile ~", real_btn_d));
    echo(str("USB cut ", usb_w, "x", usb_h, " barrel_d=", barrel_d, " sd=", sd_slot_w, "x", sd_slot_h));
    echo(str("lever_t=", lever_t, " pitch=", key_pitch, " neighbor gap=", key_pitch - lever_t));
    echo(str("adapter cap 14.5 vs pitch gap=", key_pitch - 14.5));
    echo(str("sol top Z=", sol_body_z0 + sol_H, " ceiling=", floor_t + inner_h,
             " clear=", floor_t + inner_h - (sol_body_z0 + sol_H)));
    echo(str("axle Z=", floor_t + axle_z, " pivot_d=", pivot_d));
    echo(str("reach_past_front≈", L_out - axle_y));
    echo(str("MX socket: cross=", 4.0, " arm=", 1.22, " boss=", 5.5, " depth=", 3.8));
}

echo_report();

if (part == "lid_off") assembly_lid_off();
else if (part == "exploded") assembly_exploded();
else if (part == "section") section_solenoid_lever();
else if (part == "oled") oled_closeup();
else if (part == "ports") ports_closeup();
else if (part == "finger_mx") finger_on_mx();
else if (part == "collisions") collision_report_geom();
else assembly_lid_off();
