// ============================================================
// Peko Actuator — switch stem adapter (v2.7.1)
// Replaces a keycap. A Ø5.5 stem boss with the + socket pushes onto the
// switch; a flat 14.5 mm deck on top is what the finger presses.
//
// v2.7.1 fix: the v2.7.0 version had a 3.2 mm skirt whose 11.5 mm opening
// started level with the switch housing top. A Cherry MX top housing is
// ~15.6 mm wide at the plate and much wider than 11.5 mm just below its top,
// so the skirt rim landed on the housing almost immediately and the key could
// not travel to actuation (2.0 mm) — let alone bottom out (4.0 mm).
// Now everything outside the Ø5.5 boss stays ≥ travel + 0.4 mm above the
// housing top, so the switch can travel its full 4.0 mm.
//
// MX socket (fit=std): cross 4.10 × arm 1.35, 3.8 deep (a real MX stem is
// ≈3.93–4.0 wide with 1.05–1.30 mm arms; FDM holes print ~0.1 small).
// tight: 4.05 × 1.28   loose: 4.20 × 1.45
// Choc v1: the SWITCH stem has two holes; the cap needs two PRONGS
// (≈1.2 × 3.0 mm, 5.7 mm apart). v2.7.0 cut a + socket instead (no fit).
// STL is exported UPSIDE DOWN (deck on the bed) so it prints with no support.
// ============================================================

/* [Stem family] */
stem = "mx"; // "mx" | "choc"

/* [Fit tolerance] */
fit = "std"; // "tight" | "std" | "loose"

/* [Top style] */
top_style = "socket"; // "socket" | "dish"

/* [Export] */
// adapter | preview | preview_bottom | preview_section |
// preview_on_switch | preview_on_keyboard | preview_under_finger
part = "preview";

eps = 0.05;
$fn = 64;

function fit_delta() =
    (fit == "tight") ? -0.06 :
    (fit == "loose") ?  0.10 : 0.0;

// --- MX ---
mx_cross = 4.10 + fit_delta();
mx_arm_w = 1.35 + (fit == "tight" ? -0.07 : fit == "loose" ? 0.10 : 0.0);
mx_boss_od = 5.5;
mx_socket_depth = 3.8;
mx_cap = 14.5;
mx_travel = 4.0;            // MX total travel (actuates at 2.0)
mx_deck_z = mx_travel + 0.4; // deck underside above the boss bottom
mx_deck_h = 2.4;
mx_cup_d = 6.0;
mx_cup_h = 1.0;
mx_dish_r = 22.0;
mx_dish_depth = 0.85;

// --- Choc v1 ---
choc_prong_l = 2.9 - fit_delta();     // male prongs: tight = bigger
choc_prong_w = 1.1 - fit_delta();
choc_prong_h = 3.0;
choc_prong_pitch = 5.7;
choc_socket_depth = 2.8;
choc_cap = 14.0;
choc_travel = 3.0;
choc_deck_z = choc_travel + 0.4;
choc_deck_h = 2.2;

module mx_cross_cut(depth, cross, arm) {
    translate([-cross/2, -arm/2, -eps])
        cube([cross, arm, depth + 2*eps]);
    translate([-arm/2, -cross/2, -eps])
        cube([arm, cross, depth + 2*eps]);
}

module choc_prongs(l, w, h) {
    for (sx = [-1, 1])
        translate([sx*choc_prong_pitch/2 - w/2, -l/2, -h]) cube([w, l, h + eps]);
}

module rounded_cap_square(s, h, r) {
    hull() for (x = [r, s - r], y = [r, s - r])
        translate([x - s/2, y - s/2, 0]) cylinder(h = h, r = r);
}

module stem_adapter() {
    // Z=0 = boss bottom (sits on the switch slider). Deck on top.
    is_mx = (stem == "mx");
    cap = is_mx ? mx_cap : choc_cap;
    deck_z = is_mx ? mx_deck_z : choc_deck_z;
    deck_h = is_mx ? mx_deck_h : choc_deck_h;
    sock_d = is_mx ? mx_socket_depth : choc_socket_depth;
    total_h = deck_z + deck_h;
    difference() {
        union() {
            translate([0, 0, deck_z]) rounded_cap_square(cap, deck_h, 1.2);
            if (is_mx) cylinder(h = deck_z + eps, d = mx_boss_od);
            else {
                // pad that rides on the Choc stem (stays inside the housing opening)
                translate([-(choc_prong_pitch/2 + choc_prong_w/2 + 0.6), -(choc_prong_l/2 + 0.3), 0])
                    cube([choc_prong_pitch + choc_prong_w + 1.2, choc_prong_l + 0.6, deck_z + eps]);
                choc_prongs(choc_prong_l, choc_prong_w, choc_prong_h);
            }
        }
        if (is_mx) mx_cross_cut(sock_d, mx_cross, mx_arm_w);
        if (top_style == "socket") {
            translate([0, 0, total_h - mx_cup_h])
                cylinder(h = mx_cup_h + eps, d = mx_cup_d);
        } else {
            translate([0, 0, total_h + mx_dish_r - mx_dish_depth])
                sphere(r = mx_dish_r);
        }
    }
}

// Upside-down for printing (deck on the bed)
module stem_adapter_print() {
    is_mx = (stem == "mx");
    total_h = is_mx ? mx_deck_z + mx_deck_h : choc_deck_z + choc_deck_h;
    translate([0, 0, total_h]) rotate([180, 0, 0]) stem_adapter();   // prongs/boss point up
}

module mx_switch_model() {
    color([0.15, 0.15, 0.17]) {
        translate([-7.0, -7.0, -11.6]) cube([14.0, 14.0, 5.0]);
        translate([-7.0, -7.0, -6.6]) cube([14.0, 14.0, 6.6]);
        translate([-2.5, 4.5, -1.5]) cube([5, 3, 1.6]);
    }
    color([0.78, 0.78, 0.82]) {
        translate([0, 0, 0]) cylinder(h = 0.6, d = 5.4);
        // + stem ≈ 4.0 × 1.2 × 3.8 above housing
        translate([-2.0, -0.6, 0.6]) cube([4.0, 1.2, 3.8]);
        translate([-0.6, -2.0, 0.6]) cube([1.2, 4.0, 3.8]);
    }
}

module keycap_1u(c = [0.92, 0.92, 0.94]) {
    color(c)
        difference() {
            rounded_cap_square(18.0, 8.0, 1.5);
            translate([0, 0, -eps])
                rounded_cap_square(15.0, 6.5, 1.0);
            translate([0, 0, 8 + 30 - 1.2]) sphere(r = 30);
        }
}

module preview_adapter_only() {
    color([0.35, 0.55, 0.95]) stem_adapter();
}

module preview_bottom() {
    rotate([180, 0, 0])
        color([0.35, 0.55, 0.95]) stem_adapter();
}

module preview_section() {
    difference() {
        color([0.35, 0.55, 0.95]) stem_adapter();
        translate([-eps, -20, -2]) cube([20, 40, 20]);
    }
}

module preview_on_switch() {
    mx_switch_model();
    // Skirt bottom on housing top (Z=0); + stem fills socket
    color([0.35, 0.55, 0.95]) stem_adapter();
    color([0.3, 0.72, 0.45])
        translate([0, 0, mx_deck_z + mx_deck_h + 0.5]) {
            cylinder(h = 5, d = 4.6);
            translate([0, 0, 5]) sphere(d = 5.2);
        }
}

module preview_on_keyboard() {
    for (i = [-1, 1])
        translate([i * 19.05, 0, 0]) {
            mx_switch_model();
            translate([0, 0, 0.1])
                keycap_1u(i < 0 ? [0.88, 0.88, 0.9] : [0.95, 0.95, 0.97]);
        }
    mx_switch_model();
    color([0.35, 0.55, 0.95]) stem_adapter();
    color([0.4, 0.4, 0.42], 0.4)
        translate([-32, -12, -6.6]) cube([64, 24, 1.5]);
}

module preview_under_finger() {
    preview_on_switch();
}

if (part == "adapter") stem_adapter_print();
else if (part == "adapter_upright") stem_adapter();
else if (part == "preview_bottom") preview_bottom();
else if (part == "preview_section") preview_section();
else if (part == "preview_on_switch") preview_on_switch();
else if (part == "preview_on_keyboard") preview_on_keyboard();
else if (part == "preview_under_finger") preview_under_finger();
else preview_adapter_only();
