// ============================================================
// Peko Actuator — switch stem adapter (v2.6.2)
// Replaces a keycap: pushes onto Cherry MX (or Kailh Choc v1) stem.
// Finger tip lands in a shallow socket / dish so it cannot slip off.
//
// MX stem (nominal):
//   Cross outer ≈ 4.0 × 4.0 mm
//   Arm width   ≈ 1.17–1.30 mm  (tolerance via fit=)
//   Boss OD     ≈ 5.5 mm
//   Socket depth≈ 3.6–4.0 mm
//
// Height (MX std):
//   Socket depth 3.8 + top stack 3.6 ≈ 7.4 mm overall
//   Bare MX stem top is ~8–11 mm lower than a typical keycap top —
//   this adapter recovers part of that; use height_shim_2mm under the
//   presser feet if the fingertip sits high, or remove shims / lower
//   the box if it sits low. Finger travel ≈ 3.9 mm still covers MX
//   actuation (~2 mm) and near-bottom (~4 mm).
// ============================================================

/* [Stem family] */
// "mx" | "choc"
stem = "mx";

/* [Fit tolerance] */
// "tight" | "std" | "loose"  — FDM often wants loose; resin often tight/std
fit = "std";

/* [Top style] */
// "socket" = low cup the soft tip sits in (anti-slip)
// "dish"   = flat slightly dished landing pad
top_style = "socket";

/* [Export] */
// "adapter" | "preview" | "preview_under_finger"
part = "preview";

eps = 0.05;
$fn = 64;

function fit_delta() =
    (fit == "tight") ? -0.08 :
    (fit == "loose") ?  0.12 : 0.0;

// --- MX geometry ---
mx_cross = 4.0 + fit_delta();       // overall cross tip-to-tip
mx_arm_w = 1.22 + fit_delta();      // arm thickness
mx_boss_od = 5.5;
mx_socket_depth = 3.8;
mx_top_od = 11.0;
mx_top_h = 3.6;
mx_tip_socket_d = 5.4;              // soft tip / foam disc seats here
mx_tip_socket_h = 2.0;
mx_dish_r = 18.0;
mx_dish_depth = 0.7;

// --- Choc v1 geometry (approximate; ± stem) ---
choc_cross = 3.0 + fit_delta();
choc_arm_w = 1.05 + fit_delta();
choc_boss_od = 4.6;
choc_socket_depth = 2.8;
choc_top_od = 10.0;
choc_top_h = 3.2;

module mx_cross_cut(depth, cross, arm) {
    // Plus-shaped void for Cherry MX stem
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

module stem_adapter() {
    is_mx = (stem == "mx");
    cross = is_mx ? mx_cross : choc_cross;
    arm = is_mx ? mx_arm_w : choc_arm_w;
    boss = is_mx ? mx_boss_od : choc_boss_od;
    sock_d = is_mx ? mx_socket_depth : choc_socket_depth;
    top_od = is_mx ? mx_top_od : choc_top_od;
    top_h = is_mx ? mx_top_h : choc_top_h;

    difference() {
        union() {
            // Stem boss
            cylinder(h = sock_d + 0.6, d = boss);
            // Top landing / cup
            translate([0, 0, sock_d])
                cylinder(h = top_h, d = top_od);
            // Slight fillet ring
            translate([0, 0, sock_d - 0.4])
                cylinder(h = 0.8, d1 = boss, d2 = top_od - 1.5);
        }
        // Stem socket
        if (is_mx) mx_cross_cut(sock_d, cross, arm);
        else choc_cross_cut(sock_d, cross, arm);
        // Vent / dust hole through center
        translate([0, 0, -eps])
            cylinder(h = sock_d + top_h + 1, d = 1.2);
        // Top feature
        if (top_style == "socket") {
            // Cup for soft tip / foam disc (anti-slip)
            translate([0, 0, sock_d + top_h - mx_tip_socket_h])
                cylinder(h = mx_tip_socket_h + eps, d = mx_tip_socket_d);
        } else {
            // Spherical dish
            translate([0, 0, sock_d + top_h + mx_dish_r - mx_dish_depth])
                sphere(r = mx_dish_r);
        }
    }
}

// Ghost MX switch for previews (not to scale of internals — silhouette)
module ghost_mx_switch() {
    color("DimGray") {
        translate([-7.5, -7.5, -11.5]) cube([15, 15, 11.5]); // body
        translate([-6.5, -6.5, 0]) cube([13, 13, 3.5]);     // housing top
    }
    color("Silver")
        translate([0, 0, 3.5]) {
            // stem cross
            translate([-2, -0.55, 0]) cube([4, 1.1, 4]);
            translate([-0.55, -2, 0]) cube([1.1, 4, 4]);
        }
}

module ghost_finger_tip() {
    color("MediumSeaGreen")
        translate([0, 0, mx_socket_depth + mx_top_h - 1.5]) {
            cylinder(h = 6, d = 5.0);
            translate([0, 0, 6]) sphere(d = 6);
        }
}

module preview_adapter_only() {
    color("SteelBlue") stem_adapter();
}

module preview_under_finger() {
    ghost_mx_switch();
    translate([0, 0, 3.5])
        color("CornflowerBlue") stem_adapter();
    translate([0, 0, 3.5])
        ghost_finger_tip();
}

if (part == "adapter") stem_adapter();
else if (part == "preview_under_finger") preview_under_finger();
else preview_adapter_only();
