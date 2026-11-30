// ============================================================
// Peko Actuator — switch stem adapter (v2.7.0)
// Keycap-style: square ~1u low-profile skirt + MX/+ Choc stem
// socket opening downward (like a real keycap) + finger cup/dish on top.
//
// MX stem socket (measured from this file, fit=std):
//   Cross tip-to-tip  = 4.00 mm
//   Arm thickness    = 1.22 mm
//   Boss OD          = 5.50 mm (underside stem housing)
//   Socket depth     = 3.80 mm
// fit=tight → cross 3.92 / arm 1.14; fit=loose → 4.12 / 1.34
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
    (fit == "tight") ? -0.08 :
    (fit == "loose") ?  0.12 : 0.0;

// --- MX ---
mx_cross = 4.0 + fit_delta();
mx_arm_w = 1.22 + fit_delta();
mx_boss_od = 5.5;
mx_socket_depth = 3.8;
mx_cap = 14.5;
mx_skirt = 1.5;
mx_skirt_h = 3.2;           // short skirt (clears switch top housing)
mx_deck_h = 2.4;            // ceiling above socket
mx_cup_d = 6.0;
mx_cup_h = 1.5;
mx_dish_r = 22.0;
mx_dish_depth = 0.85;

// --- Choc v1 ---
choc_cross = 3.0 + fit_delta();
choc_arm_w = 1.05 + fit_delta();
choc_boss_od = 4.6;
choc_socket_depth = 2.8;
choc_cap = 14.0;
choc_skirt = 1.4;
choc_skirt_h = 2.4;
choc_deck_h = 2.2;

module mx_cross_cut(depth, cross, arm) {
    translate([-cross/2, -arm/2, -eps])
        cube([cross, arm, depth + 2*eps]);
    translate([-arm/2, -cross/2, -eps])
        cube([arm, cross, depth + 2*eps]);
}

module choc_cross_cut(depth, cross, arm) {
    translate([-cross/2, -arm/2, -eps])
        cube([cross, arm, depth + 2*eps]);
    translate([-arm/2, -cross/2, -eps])
        cube([arm, cross, depth + 2*eps]);
}

module rounded_cap_square(s, h, r) {
    hull() for (x = [r, s - r], y = [r, s - r])
        translate([x - s/2, y - s/2, 0]) cylinder(h = h, r = r);
}

module stem_adapter() {
    is_mx = (stem == "mx");
    cross = is_mx ? mx_cross : choc_cross;
    arm = is_mx ? mx_arm_w : choc_arm_w;
    boss = is_mx ? mx_boss_od : choc_boss_od;
    sock_d = is_mx ? mx_socket_depth : choc_socket_depth;
    cap = is_mx ? mx_cap : choc_cap;
    skirt = is_mx ? mx_skirt : choc_skirt;
    skirt_h = is_mx ? mx_skirt_h : choc_skirt_h;
    deck_h = is_mx ? mx_deck_h : choc_deck_h;
    total_h = max(skirt_h + deck_h, sock_d + deck_h);
    // Z=0 = open underside (faces switch). Stem enters +Z into + socket.
    // Center boss holds the +; skirt ring is hollow around it (real keycap).

    difference() {
        union() {
            rounded_cap_square(cap, total_h, 1.2);
            // Stem boss from underside up into the deck
            cylinder(h = sock_d + 0.8, d = boss);
        }
        // Skirt hollow — ring only, protect boss
        difference() {
            translate([0, 0, -eps])
                rounded_cap_square(cap - 2*skirt, skirt_h + eps, 0.7);
            translate([0, 0, -eps])
                cylinder(h = skirt_h + 1, d = boss + 0.3);
        }
        // + socket opens at Z=0
        if (is_mx) mx_cross_cut(sock_d, cross, arm);
        else choc_cross_cut(sock_d, cross, arm);
        translate([0, 0, -eps])
            cylinder(h = total_h + 1, d = 1.2);
        if (top_style == "socket") {
            translate([0, 0, total_h - mx_cup_h])
                cylinder(h = mx_cup_h + eps, d = mx_cup_d);
        } else {
            translate([0, 0, total_h + mx_dish_r - mx_dish_depth])
                sphere(r = mx_dish_r);
        }
    }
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
        translate([0, 0, mx_skirt_h + mx_deck_h + 1.5]) {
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

if (part == "adapter") stem_adapter();
else if (part == "preview_bottom") preview_bottom();
else if (part == "preview_section") preview_section();
else if (part == "preview_on_switch") preview_on_switch();
else if (part == "preview_on_keyboard") preview_on_keyboard();
else if (part == "preview_under_finger") preview_under_finger();
else preview_adapter_only();
