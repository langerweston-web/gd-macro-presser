// ============================================================
// Peko Actuator — SQUARE finger-lever body (v2.7.1)
// One ~120×120 box: carrier PCB + ESP32 + SD + rear OLED pod +
// 3× Adafruit #412 solenoids driving 3 long bell-crank fingers.
//
// v2.7.1 — independent 3D verification found the v2.7.0 drive could
// not work and several parts collided. See docs/VERIFY_3D.md.
//
// DRIVE (side view, one channel)
//   The #412 PULLS its spring-end plunger INTO the coil when powered
//   (0.5 N at the start of stroke, ≥5 N at the end). It lies flat on the
//   floor, plunger pointing at the front. A printed YOKE screws onto the
//   plunger (4-40 thread in the plunger end) and carries an M3 cross-pin
//   that rides in a horizontal slot in the finger's vertical CRANK.
//
//        axle (M3/3 mm rod) ●────────────── finger ───────────▼ tip
//                           │  ← crank, h_in = 31.5 mm
//      yoke pin  ⊙═slot═    │
//      plunger  ←══════[#412]
//
//   Pulling the crank bottom backwards rotates the finger tip DOWN.
//   Vertical tip travel = (stroke − slack) × L_out / h_in
//                       = (5.5 − 3.5) × 62 / 31.5 ≈ 3.9 mm
//   Tip force ≈ F_plunger × 31.5/62 ≈ 0.51 × F (plunger already moving,
//   in its strong last 2 mm: ≈ 1–5 N → ≈ 50–260 gf; MX needs 45–60 gf).
//   The 3.5 mm slack lets the plunger get moving before it picks the
//   finger up (solenoids are weakest at the start of their stroke).
//   Return: the #412's own spring pushes the plunger out; the pin pushes
//   the crank forward; the key's own spring helps lift the tip.
//   End stops: the #412 bottoms out (down) / full extension (rest).
//   Rest tip height: add/remove 1 mm printed spacers between the floor
//   stop and the insert (0–6, nominal 3) → ±3 mm slide ≈ ±5.9 mm at the tip.
//
// Exports: body | lid | finger | insert | yoke | soft_tip | foam_mat |
//          shim | preview | cutaway | print_orient
// ============================================================

/* [Case] */
outer_size = 120.0;
wall = 2.6;
floor_t = 2.8;
lid_t = 2.4;
inner_h = 52.0;
corner_r = 10.0;
top_chamfer = 1.0;         // v2.7.1: was 2.2 → knife-edge wall top, lid had nothing to sit on
lip = 1.4;

/* [Carrier PCB (pcb/peko_carrier.kicad_pcb)] */
pcb_l = 100.0;
pcb_w = 70.0;
pcb_t = 1.6;
pcb_hole_xy = [[4,4],[4,66],[96,4],[96,66]];   // KiCad coords (Y down)
pcb_bottom_z = 29.8;        // standoff top = PCB underside
// Board mounts silkscreen-up, text readable with the fingers toward you:
// KiCad +X → case +X (right wall), KiCad +Y → case −Y (toward front).
pcb_origin = [wall + 6, outer_size - wall - pcb_w - 9.5];   // 9.5: rear corner clears the lid boss   // case XY of KiCad (0, 70)
function pcb2case(p) = [pcb_origin[0] + p[0], pcb_origin[1] + pcb_w - p[1]];
pcb_top_z = pcb_bottom_z + pcb_t;

foot_recess = 1.6;           // v2.7.1: was 2.4 → left a 0.4 mm skin over the recess
foot_inset = 10.0;           // v2.7.1: on the corner-radius centre (at 7.0 the Ø12 recess broke out of the R10 corner)
rubber_foot_d = 12.0;
foam_mat_inset = 4.0;
foam_mat_recess = false;    // v2.7.1: OFF — a 0.8 mm recess over the whole
                            // underside was a 112 mm unsupported bridge
foam_mat_t = 0.8;
m3 = 3.3;                   // M3 clearance (lid)
boss_od = 9.5;
boss_id = 2.6;              // M3 self-tap pilot (lid screws)
screw_xy_inset = 7.0;
heatset_d = 4.1;            // M3 short heat-set insert pocket
heatset_depth = 5.0;
standoff_od = 7.5;

/* [Right-wall ports — derived from PCB part positions] */
// ESP32 DevKit (38-pin) on J_ESP_L/R: pad1 (USB end) at KiCad X 48.
devkit_len = 55.0;
devkit_w = 28.2;
devkit_hdr_h = 8.5;         // female header height
devkit_usb_pcb = [51.5, 24.7];
devkit_board_z = pcb_top_z + devkit_hdr_h;          // DevKit PCB underside
devkit_usb_z = devkit_board_z + pcb_t + 1.5;        // micro-USB centre ≈ 43.0
// USB: the DevKit's USB socket is ~57 mm from the right wall, so the cable
// is plugged in inside and laid into an open-top notch in the right wall.
usb_notch_y = pcb_origin[1] + pcb_w - devkit_usb_pcb[1] - 6.7;   // ≈ 76.5, cable exit
usb_notch_w = 8.0;
usb_notch_z0 = 40.0;
// DC-044A barrel J_BARREL (pads at KiCad (95,18)/(95,22.5), faces +X)
barrel_case = pcb2case([95, 20.25]);
barrel_z = pcb_top_z + 6.5;
barrel_d = 11.5;            // lets a Ø9–10 plug overmold pass the wall
// microSD module (common 42×24 SPI board) on a shelf over the PCB front strip
sd_mod = [42.0, 24.0, 1.6];
sd_y0 = 26.0;
sd_z = 34.4;                // module underside
sd_slot_w = 14.0;
sd_slot_h = 3.4;
cable_slot_w = 14.0;        // left wall: optical sensor lead
cable_slot_h = 8.0;

vent_slot_l = 18.0;
vent_slot_w = 1.8;
vent_pitch = 4.5;

/* [Rear OLED + button pod] */
pod_tilt = 25.0;            // face leans back 25° → screen faces up/back
pod_d = 24.0;               // depth behind the rear wall at the desk
pod_x0 = 33.5;
pod_x1 = 86.5;
pod_wall = 2.0;
pod_face_t = 2.4;
pod_floor_t = 1.6;
oled_board = [27.3, 27.8];  // 0.96" SSD1306 I2C board
oled_v0 = 22.0;             // board bottom edge, along the face (mm)
oled_win = [24.0, 14.0];
oled_win_v = 37.6;          // active area centre (pins at the TOP edge)
btn_d = 8.2;                // 12×12 tactile actuator hole
btn_pitch = 16.0;
btn_v = 13.0;
btn_body = 12.0;

/* [Adafruit #412] */
sol_W = 14.0;
sol_H = 17.0;
sol_body_L = 30.0;
sol_axis_h = 8.5;           // plunger axis above frame underside
plunger_d = 5.0;
stroke = 5.5;
sol_pull_ext = 20.9;        // datasheet: 15.4 mm out when energised (+5.5 off)
key_pitch = 19.05;

/* [Solenoid insert] */
ins_base_t = 3.0;
ins_clear = 0.3;
ins_rail = 1.4;
ins_rail_h = 10.0;
ins_adj = 3.0;              // ± slide for rest-height trim (printed spacers)
spacer_nom = 3.0;           // spacers between floor stop and insert at nominal
spacer_t = 1.0;

/* [Lever / bell crank] */
axle_y = 12.0;
axle_z = 43.0;              // above floor top
L_out = 62.0;               // axle → tip centre (horizontal)
tip_z = 32.0;               // TPU tip face at rest, above the desk
lever_t = 3.6;
pivot_d = 3.2;              // 3 mm rod / M3 threaded rod
hub_r = 5.0;
arm_tip_r = 3.0;
stub = 3.6;                 // square tip stub (press-fits Ø5.0 TPU boot)
stub_len = 5.0;
boot_d = 8.0;
boot_h = 7.0;
boot_socket = 4.6;
crank_w = 12.0;
pin_d = 3.0;
slot_h = 3.8;
slack = 3.5;
beam_y0 = 4.0;
beam_y1 = 20.0;

/* [Yoke] */
yk_gap = 6.0;
yk_cheek = 2.0;
yk_h = 9.0;
yk_front = 3.5;
yk_body_off = 9.5;
yk_body_t = 4.0;

/* [Height shim] */
shim_t = 2.0;
shim_foot_d = 14.0;

/* [Export] */
part = "preview";
pose = 0;                   // 0 = rest, 1 = full stroke (previews/checks)

eps = 0.05;
$fn = 48;

inner_size = outer_size - 2*wall;
outer_h = floor_t + inner_h + lid_t;
ceil_z = floor_t + inner_h;

function ch_x(i) = outer_size/2 + (i - 1)*key_pitch;

// ---- derived drive geometry ----
Za = floor_t + axle_z;                       // 45.8
sol_z0 = floor_t + ins_base_t;               // frame underside 5.8
plunger_z = sol_z0 + sol_axis_h;             // 14.3
h_in = Za - plunger_z;                       // 31.5
slot_len = pin_d + 0.4 + slack;
pin_rest_ly = -slot_len/2 + (pin_d + 0.4)/2; // pin sits at slot front at rest
pin_rest_y = axle_y + pin_rest_ly;
plunger_end_rest_y = pin_rest_y + yk_body_off + yk_body_t;
frame_front_y = plunger_end_rest_y + sol_pull_ext;
paddle_travel = stroke - slack;
pull_ang = asin(paddle_travel / h_in);       // ≈3.64°
tip_travel = L_out * sin(pull_ang);          // ≈3.9 mm
tip_lz = tip_z - Za;                         // tip face, lever local Z
stub_bot_lz = tip_lz + (boot_h - boot_socket);
arm_bot_lz = stub_bot_lz + stub_len;
arm_tip_lz = arm_bot_lz + arm_tip_r;

function screw_pts() = [
    [screw_xy_inset, screw_xy_inset],
    [outer_size - screw_xy_inset, screw_xy_inset],
    [screw_xy_inset, outer_size - screw_xy_inset],
    [outer_size - screw_xy_inset, outer_size - screw_xy_inset]
];
function standoff_pts() = [for (h = pcb_hole_xy) pcb2case(h)];

module rounded_square(s, h, r) {
    hull() for (x = [r, s-r], y = [r, s-r])
        translate([x, y, 0]) cylinder(h=h, r=r);
}
module chamfered_rounded_square(s, h, r, ch) {
    hull() {
        rounded_square(s, max(eps, h - ch), r);
        translate([ch, ch, h - ch]) rounded_square(s - 2*ch, ch, max(0.8, r - ch));
    }
}
// Horizontal hole along X with a 45° teardrop top (prints without support)
module teardrop_x(d, h) {
    r = d/2;
    rotate([90, 0, 90]) linear_extrude(height = h) union() {
        circle(r = r);
        polygon([[-r*cos(45), r*sin(45)], [r*cos(45), r*sin(45)], [0, r*sqrt(2)]]);
    }
}

module case_shell() {
    difference() {
        chamfered_rounded_square(outer_size, ceil_z, corner_r, top_chamfer);
        translate([wall, wall, floor_t])
            rounded_square(inner_size, inner_h + eps, max(0.5, corner_r - wall));
    }
}

module lid_bosses() {
    for (p = screw_pts())
        translate([p[0], p[1], floor_t - eps])
            difference() {
                cylinder(h = inner_h + eps, d = boss_od);
                translate([0, 0, -eps]) cylinder(h = inner_h + 1, d = boss_id);
            }
}

function foot_pts() = [for (x = [foot_inset, outer_size - foot_inset], y = [foot_inset, outer_size - foot_inset]) [x, y]];
module foot_recesses() {
    for (p = foot_pts())
        translate([p[0], p[1], -eps]) cylinder(h = foot_recess + eps, d = rubber_foot_d);
}

module foam_mat_outline_cut() {
    if (foam_mat_recess)
        translate([foam_mat_inset, foam_mat_inset, -eps])
            rounded_square(outer_size - 2*foam_mat_inset, foam_mat_t + eps,
                           max(1.0, corner_r - foam_mat_inset));
}

module foam_base_mat() {
    difference() {
        rounded_square(outer_size - 2*foam_mat_inset, 1.5, max(1.0, corner_r - foam_mat_inset));
        for (p = foot_pts())
            translate([p[0] - foam_mat_inset, p[1] - foam_mat_inset, -eps])
                cylinder(h = 2, d = rubber_foot_d + 1.5);
    }
}

// ---------------- PCB standoffs (now grounded on the floor) ----------------
module pcb_standoffs() {
    st_h = pcb_bottom_z - floor_t;
    for (p = standoff_pts())
        translate([p[0], p[1], floor_t - eps])
            difference() {
                cylinder(h = st_h + eps, d = standoff_od);
                translate([0, 0, -eps]) cylinder(h = st_h + 2, d = boss_id);
                translate([0, 0, st_h + eps - heatset_depth]) cylinder(h = heatset_depth + 1, d = heatset_d);
            }
}

// ---------------- Pivot beam + posts ----------------
beam_z0 = Za - 6;
beam_z1 = Za + 5;
beam_x1 = 91.6;
function post_xs() = [15.5, ch_x(0) - 9.5, (ch_x(0)+ch_x(1))/2, (ch_x(1)+ch_x(2))/2];
module pivot_beam() {
    difference() {
        union() {
            translate([wall - eps, beam_y0, beam_z0]) cube([beam_x1 - wall + eps, beam_y1 - beam_y0, beam_z1 - beam_z0]);
            for (x = post_xs())
                translate([x - 1.2, beam_y0, floor_t - eps]) cube([2.4, beam_y1 - beam_y0, beam_z0 - floor_t + 2*eps]);
            translate([beam_x1 - 3, beam_y0, floor_t - eps]) cube([3, beam_y1 - beam_y0, beam_z0 - floor_t + 2*eps]);
        }
        for (i = [0:2])
            translate([ch_x(i) - (lever_t + 0.4)/2, beam_y0 - 1, beam_z0 - 1])
                cube([lever_t + 0.4, beam_y1 - beam_y0 + 2, beam_z1 - beam_z0 + 2]);
        // axle bore (blind 1 mm before the end post's far face)
        translate([-1, axle_y, Za]) rotate([0, 90, 0]) cylinder(h = beam_x1, d = pivot_d);
    }
}

// ---------------- Solenoid guides + front stops ----------------
ins_w = sol_W + 2*ins_clear + 2*ins_rail;    // 17.4
ins_y0 = -2;                                 // local (frame front = 0)
ins_y1 = sol_body_L + 2*ins_clear + 2;
stop_y1 = frame_front_y + ins_y0 - spacer_nom;   // stop face (insert pushes on it)
module insert_guides() {
    gx = [ch_x(0) - key_pitch/2, (ch_x(0)+ch_x(1))/2, (ch_x(1)+ch_x(2))/2, ch_x(2) + key_pitch/2];
    for (x = gx)
        translate([x - 0.6, stop_y1 - 3, floor_t - eps])
            cube([1.2, ins_y1 - ins_y0 + spacer_nom + ins_adj + 3, 3 + eps]);
    // front stop blocks: the pull reaction pushes the insert against these
    for (i = [0:2])
        translate([ch_x(i) - 7, stop_y1 - 3, floor_t - eps]) cube([14, 3, 6 + eps]);
}
module insert_spacer() {
    // stack 0–6 of these between the stop and the insert front wall
    difference() {
        translate([-7, 0, 0]) cube([14, spacer_t, 5.5]);
    }
}

// ---------------- SD module support ----------------
module sd_support() {
    // column in front of the PCB edge
    translate([93, sd_y0 - 3, floor_t - eps]) cube([outer_size - wall - 93 + eps, pcb_origin[1] - 0.5 - (sd_y0 - 3), sd_z - floor_t + eps]);
    // ledge on the right wall above the PCB (outside the PCB footprint) + 45° gusset
    x0 = pcb_origin[0] + pcb_l + 0.6;
    translate([0, pcb_origin[1] - 0.6, 0])
        rotate([90, 0, 0]) mirror([0,0,1])
            linear_extrude(height = sd_y0 + sd_mod[1] - pcb_origin[1] + 0.6)
                polygon([[x0, sd_z], [outer_size - wall + eps, sd_z],
                         [outer_size - wall + eps, sd_z - 2 - (outer_size - wall - x0)],
                         [x0, sd_z - 2]]);
    // side fences so the module can't slide toward the front
    translate([93, sd_y0 - 3, sd_z - eps]) cube([outer_size - wall - 93 + eps, 1.6, 2.5]);
}

// ---------------- Ports & vents ----------------
module port_cuts() {
    xr = outer_size - wall - eps;
    // USB cable notch (open top — lid closes it)
    translate([xr, usb_notch_y - usb_notch_w/2, usb_notch_z0])
        cube([wall + 2*eps, usb_notch_w, ceil_z - usb_notch_z0 + 1]);
    // barrel jack (teardrop so it prints)
    translate([xr, barrel_case[1], barrel_z]) teardrop_x(barrel_d, wall + 2*eps);
    // microSD slot (card end of the module against the wall)
    translate([xr, sd_y0 + sd_mod[1]/2 - sd_slot_w/2, sd_z + sd_mod[2] - 0.4])
        cube([wall + 2*eps, sd_slot_w, sd_slot_h]);
    // left side cable slot (optical sensor lead)
    translate([-eps, outer_size/2 - cable_slot_w/2, floor_t + 10])
        cube([wall + 2*eps, cable_slot_w, cable_slot_h]);
    // vents: left side 5, right side 3 (clear of SD/USB/barrel)
    for (i = [0:4]) translate([-eps, wall + 28 + i*vent_pitch, floor_t + 26])
        cube([wall + 2*eps, vent_slot_w, vent_slot_l]);
    for (i = [0:2]) translate([xr, 96 + i*vent_pitch, floor_t + 26])
        cube([wall + 2*eps, vent_slot_w, vent_slot_l]);
}

module finger_notches() {
    for (i = [0:2])
        translate([ch_x(i) - (lever_t + 2)/2, -eps, Za - 8.8])
            cube([lever_t + 2, wall + 2*eps, ceil_z - (Za - 8.8) + 1]);
}

// ---------------- Rear OLED / button pod ----------------
ps = sin(pod_tilt); pc = cos(pod_tilt);
pod_y = outer_size + pod_d;        // face meets the desk here
// face-local frame: u = X, v = up the face, w = outward normal
module face_frame() multmatrix([[1,0,0,0],[0,-ps,pc,pod_y],[0,pc,ps,0],[0,0,0,1]]) children();
module pod_solid() {
    ztop = (pod_y - (outer_size - 0.2)) * pc / ps;
    translate([pod_x0, 0, 0]) rotate([90, 0, 90])
        linear_extrude(height = pod_x1 - pod_x0)
            polygon([[outer_size - 0.2, 0], [pod_y, 0], [outer_size - 0.2, ztop]]);
}
module pod_cavity() {
    // below the face's inner surface, above the pod floor; extends through the rear wall
    y_in = outer_size - wall - eps;
    yb = pod_y - (pod_face_t + pod_floor_t*ps)/pc;
    zt = (-pod_face_t - (y_in - pod_y)*pc)/ps;
    translate([pod_x0 + pod_wall, 0, 0]) rotate([90, 0, 90])
        linear_extrude(height = pod_x1 - pod_x0 - 2*pod_wall)
            polygon([[y_in, pod_floor_t], [yb, pod_floor_t], [y_in, zt]]);
}
module pod_face_cuts() {
    face_frame() {
        translate([outer_size/2 - oled_win[0]/2, oled_win_v - oled_win[1]/2, -pod_face_t - 1])
            cube([oled_win[0], oled_win[1], pod_face_t + 2]);
        for (i = [0:2])
            translate([outer_size/2 + (i-1)*btn_pitch, btn_v, -pod_face_t - 1])
                cylinder(h = pod_face_t + 2, d = btn_d);
    }
}
module pod_inner_features() {
    face_frame() {
        // OLED side rails (glass touches the plate; PCB 1.4 behind; rails 3.2 tall)
        for (s = [-1, 1])
            translate([outer_size/2 + s*(oled_board[0]/2 + 0.3) + (s > 0 ? 0 : -1.2),
                       oled_v0 - 0.3, -pod_face_t - 3.2])
                cube([1.2, oled_board[1] + 0.6, 3.2 + eps]);
        // bottom ledge, chamfered underneath
        translate([outer_size/2 - oled_board[0]/2, oled_v0 - 0.3, -pod_face_t + eps])
            rotate([0, 90, 0]) linear_extrude(height = oled_board[0])
                polygon([[0, 0], [3.2, 0], [0, -1.2], [0, -3.2]]);
        // button side locators (12×12 bodies)
        for (i = [0:2]) for (s = [-1, 1])
            translate([outer_size/2 + (i-1)*btn_pitch + s*(btn_body/2 + 0.2) + (s > 0 ? 0 : -1.0),
                       btn_v - btn_body/2, -pod_face_t - 2.0])
                cube([1.0, btn_body, 2.0 + eps]);
    }
}

// ---------------- Body ----------------
module square_body() {
    difference() {
        union() {
            case_shell();
            lid_bosses();
            pcb_standoffs();
            pivot_beam();
            insert_guides();
            sd_support();
            difference() { pod_solid(); pod_cavity(); }
            intersection() {
                pod_inner_features();
                pod_solid();
            }
        }
        foot_recesses();
        foam_mat_outline_cut();
        port_cuts();
        finger_notches();
        pod_cavity_wall_cut();
        pod_face_cuts();
        // axle access hole, left wall only (rod slides in from the left)
        translate([-eps, axle_y, Za]) rotate([0, 90, 0]) cylinder(h = wall + 2*eps, d = pivot_d + 0.2);
        // lid-screw pilots re-cut last: the pivot beam overlaps the front-left boss
        for (p = screw_pts()) translate([p[0], p[1], floor_t]) cylinder(h = inner_h + 1, d = boss_id);
        // axle path also through the front-left lid boss (it sits on the axle line)
        translate([wall - eps, axle_y, Za]) rotate([0, 90, 0]) cylinder(h = beam_x1 - 1 - wall, d = pivot_d);
    }
}
module pod_cavity_wall_cut() { pod_cavity(); }

// ---------------- Lid ----------------
module case_lid() {
    difference() {
        union() {
            chamfered_rounded_square(outer_size, lid_t, corner_r, 1.2);
            translate([wall + 0.15, wall + 0.15, -lip])
                rounded_square(inner_size - 0.3, lip, max(0.5, corner_r - wall));
        }
        for (p = screw_pts()) {
            translate([p[0], p[1], -lip - eps]) cylinder(h = lid_t + lip + 1, d = m3);
            // v2.7.1: clear the lid lip around the 4 screw bosses
            translate([p[0], p[1], -lip - eps]) cylinder(h = lip + eps, d = boss_od + 1.0);
        }
        translate([outer_size/2 - 8, outer_size - 22, -lip - eps])
            cube([16, 6, lid_t + lip + 1]);
    }
}

// ---------------- Finger lever (bell crank) ----------------
// Local: axle at origin, assembled REST pose; prints lying on its side.
module finger_profile() {
    difference() {
        union() {
            circle(r = hub_r);
            hull() { circle(r = hub_r); translate([-L_out, arm_tip_lz]) circle(r = arm_tip_r); }
            hull() { circle(r = hub_r); translate([-crank_w/2, -h_in - 4.1]) square([crank_w, 8.2]); }
            translate([-L_out - stub/2, stub_bot_lz]) square([stub, stub_len + arm_tip_r]);
        }
        circle(d = pivot_d);
        hull() for (y = [-slot_len/2 + slot_h/2, slot_len/2 - slot_h/2])
            translate([y, -h_in]) circle(d = slot_h);
    }
}
module finger_lever() {
    // profile drawn in (Y, Z); extrude along X, centred
    rotate([90, 0, 90]) translate([0, 0, -lever_t/2])
        linear_extrude(height = lever_t) finger_profile();
}

// ---------------- Yoke (screws onto the #412 plunger) ----------------
// Local: pin centre at origin, +Y toward the solenoid.
module solenoid_yoke() {
    difference() {
        union() {
            for (s = [-1, 1])
                translate([s > 0 ? yk_gap/2 : -yk_gap/2 - yk_cheek, -yk_front, -yk_h/2])
                    cube([yk_cheek, yk_front + yk_body_off + yk_body_t, yk_h]);
            translate([-yk_gap/2 - yk_cheek, yk_body_off, -yk_h/2])
                cube([yk_gap + 2*yk_cheek, yk_body_t, yk_h]);
        }
        rotate([0, 90, 0]) cylinder(h = 20, d = 3.3, center = true);          // M3 cross-pin
        translate([0, yk_body_off - eps, 0]) rotate([-90, 0, 0]) cylinder(h = yk_body_t + 1, d = 3.0);   // 4-40 clearance
        translate([0, yk_body_off - eps, 0]) rotate([-90, 0, 0]) cylinder(h = 2.2, d = 5.8);           // head counterbore
    }
}

// ---------------- Solenoid insert ----------------
// Local: frame front face centre at the floor; +Y toward the rear.
module solenoid_insert_412() {
    cw = sol_W + 2*ins_clear;
    cl = sol_body_L + 2*ins_clear;
    difference() {
        union() {
            translate([-ins_w/2, -2, 0]) cube([ins_w, cl + 4, ins_base_t]);          // base
            for (s = [-1, 1])
                translate([s > 0 ? cw/2 : -cw/2 - ins_rail, 0, ins_base_t - eps])
                    cube([ins_rail, cl, ins_rail_h]);
            translate([-ins_w/2, -2, 0]) cube([ins_w, 2, ins_base_t + ins_rail_h]);     // front wall
            translate([-ins_w/2, cl, 0]) cube([ins_w, 2, ins_base_t + ins_rail_h]);     // rear wall
        }
        // plunger + spring pass the front wall (U slot open at top)
        translate([-5.25, -3, ins_base_t + sol_axis_h - 5.25]) cube([10.5, 4, 20]);
        // rear push pin
        translate([-3.5, cl - 1, ins_base_t + sol_axis_h - 3.5]) cube([7, 4, 20]);
    }
}

// ---------------- Soft TPU tip boot ----------------
module soft_tip_tpu() {
    difference() {
        cylinder(h = boot_h, d = boot_d);
        translate([0, 0, boot_h - boot_socket]) cylinder(h = boot_socket + eps, d = 5.0);
    }
}

module height_shim() {
    difference() {
        cylinder(h = shim_t, d = shim_foot_d);
        translate([0, 0, -eps]) cylinder(h = shim_t + 2*eps, d = 3.2);
    }
}

// ---------------- Ghost hardware for previews / checks ----------------
function lever_ang(p) = p * pull_ang;
function plunger_dy(p) = p * stroke;
module placed_lever(i, p = 0)
    translate([ch_x(i), axle_y, Za]) rotate([lever_ang(p), 0, 0]) finger_lever();
module placed_yoke(i, p = 0)
    translate([ch_x(i), pin_rest_y + plunger_dy(p), plunger_z]) solenoid_yoke();
module placed_insert(i)
    translate([ch_x(i), frame_front_y, floor_t]) solenoid_insert_412();
module placed_spacers(i)
    for (k = [0:round(spacer_nom/spacer_t)-1]) translate([ch_x(i), stop_y1 + k*spacer_t, floor_t]) insert_spacer();
module ghost_412(i, p = 0) {
    cx = ch_x(i);
    translate([cx - sol_W/2, frame_front_y + ins_clear, sol_z0]) cube([sol_W, sol_body_L, sol_H]);
    // pull-end plunger + head (Ø7), spring end
    translate([cx, frame_front_y + ins_clear + eps, plunger_z]) rotate([90, 0, 0])
        cylinder(h = sol_pull_ext + ins_clear - plunger_dy(p), d = plunger_d);
    translate([cx, plunger_end_rest_y + plunger_dy(p) + 2, plunger_z]) rotate([90, 0, 0])
        cylinder(h = 2, d = 7);
    // rear push pin (Ø3) pokes out when energised
    translate([cx, frame_front_y + ins_clear + sol_body_L - eps, plunger_z]) rotate([-90, 0, 0])
        cylinder(h = 1 + plunger_dy(p), d = 3);
}
module ghost_pin(i, p = 0) {
    translate([ch_x(i), pin_rest_y + plunger_dy(p), plunger_z]) {
        rotate([0, 90, 0]) cylinder(h = yk_gap + 2*yk_cheek + 1, d = pin_d, center = true);
        translate([-(yk_gap/2 + yk_cheek) - 2, 0, 0]) rotate([0, 90, 0]) cylinder(h = 2, d = 5.5);
        translate([(yk_gap/2 + yk_cheek), 0, 0]) rotate([0, 90, 0]) cylinder(h = 2.4, d = 6.4, $fn = 6);
    }
}
module ghost_axle() translate([wall - 2.0, axle_y, Za]) rotate([0, 90, 0]) cylinder(h = beam_x1 - 1 - (wall - 2.0) - 1, d = 3.0);
module ghost_tips(p = 0) for (i = [0:2])
    translate([ch_x(i), axle_y, Za]) rotate([lever_ang(p), 0, 0])
        translate([0, -L_out, tip_lz]) soft_tip_tpu();

module ghost_pcb() {
    translate([pcb_origin[0], pcb_origin[1], pcb_bottom_z]) cube([pcb_l, pcb_w, pcb_t]);
}
module ghost_devkit() {
    a = pcb2case([devkit_usb_pcb[0] - devkit_len, devkit_usb_pcb[1]]);
    translate([a[0], a[1] - devkit_w/2, devkit_board_z]) cube([devkit_len, devkit_w, pcb_t + 3.4]);
    // two female headers
    for (yy = [12, 37.4]) {
        b = pcb2case([2.28 - 1.27, yy]);
        translate([b[0], b[1] - 1.27, pcb_top_z]) cube([45.72 + 2.54, 2.54, devkit_hdr_h]);
    }
    // micro-USB receptacle
    u = pcb2case(devkit_usb_pcb);
    translate([u[0] - 5, u[1] - 4, devkit_board_z + pcb_t]) cube([6, 8, 3]);
}
module ghost_usb_plug() {
    u = pcb2case(devkit_usb_pcb);
    hull() {
        translate([u[0] + 1, u[1] - 5.5, devkit_usb_z - 3.5]) cube([18, 11, 7]);
    }
    // cable to the notch
    hull() {
        translate([u[0] + 19, u[1], devkit_usb_z]) sphere(d = 4);
        translate([outer_size + 3, usb_notch_y, devkit_usb_z]) sphere(d = 4);
    }
}
module ghost_barrel() {
    // DC-044A body: KiCad X ≈ 88 … 102.2 (front overhangs the board edge by 2.2)
    translate([barrel_case[0] - 7, barrel_case[1] - 4.5, pcb_top_z]) cube([14.2, 9, 11]);
}
module ghost_barrel_plug() {
    // plug fully home: overmold (Ø9.5) from the jack face out through the wall
    translate([barrel_case[0] + 7.2, barrel_case[1], barrel_z]) rotate([0, 90, 0]) cylinder(h = 25, d = 9.5);
}
module ghost_terminals() {
    for (p = [[78,50],[86,50],[94,50],[94,40]]) {
        c = pcb2case([p[0], p[1] + 2.5]);
        translate([c[0] - 3.75, c[1] - 5.1, pcb_top_z]) cube([7.5, 10.2, 10]);
    }
    // C1 100 µF under the DevKit
    c1 = pcb2case([48, 30]);
    translate([c1[0] - 3.3, c1[1] - 3.3, pcb_top_z]) cube([6.6, 6.6, 7.7]);
}
module ghost_sd() {
    translate([outer_size - wall - 0.4 - sd_mod[0], sd_y0, sd_z]) {
        cube(sd_mod);
        translate([sd_mod[0] - 14, sd_mod[1]/2 - 7, sd_mod[2]]) cube([14, 14, 2.0]);   // socket
        translate([2, sd_mod[1]/2 - 7.6, sd_mod[2]]) cube([2.54, 15.2, 2.5 + 6]);      // 6-pin header (up)
        translate([5, 4, sd_mod[2]]) cube([10, 16, 3.5]);                               // regulator etc.
    }
}
module ghost_pcb_screws() for (p = standoff_pts())
    translate([p[0], p[1], pcb_top_z]) cylinder(h = 2.2, d = 5.6);
module ghost_oled() {
    face_frame() {
        translate([outer_size/2 - oled_board[0]/2, oled_v0, -pod_face_t - 1.4 - pcb_t]) cube([oled_board[0], oled_board[1], pcb_t]);
        translate([outer_size/2 - oled_board[0]/2 + 0.3, oled_v0 + 4.3, -pod_face_t - 1.4]) cube([26.7, 19.3, 1.4]);
        // 4-pin header pointing in, with a Dupont plug
        translate([outer_size/2 - 5.1, oled_v0 + oled_board[1] - 2.54, -pod_face_t - 1.4 - pcb_t - 2.5 - 14]) cube([10.2, 2.54, 2.5 + 14]);
    }
}
module ghost_buttons() face_frame() for (i = [0:2])
    translate([outer_size/2 + (i-1)*btn_pitch, btn_v, 0]) {
        translate([-btn_body/2, -btn_body/2, -pod_face_t - 3.6]) cube([btn_body, btn_body, 3.6]);
        translate([0, 0, -pod_face_t - eps]) cylinder(h = pod_face_t + 1.2, d = 6.8);
        translate([-btn_body/2 + 0.5, -btn_body/2 + 0.5, -pod_face_t - 3.6 - 3.5]) cube([btn_body - 1, btn_body - 1, 3.5]);  // legs + wires
    }

module assembly_preview(p = pose) {
    color("SteelBlue") square_body();
    translate([0, 0, ceil_z]) color("LightSkyBlue", 0.5) case_lid();
    for (i = [0:2]) {
        color("MediumSeaGreen") placed_lever(i, p);
        color("Orange") placed_yoke(i, p);
        color("Goldenrod", 0.8) ghost_412(i, p);
        color("SlateGray") placed_insert(i);
        color("Silver") ghost_pin(i, p);
    }
    color("DimGray") ghost_tips(p);
    color("DimGray") ghost_axle();
    color("ForestGreen", 0.8) ghost_pcb();
    color("Black", 0.8) ghost_devkit();
    color("DarkGreen") ghost_sd();
    color("Black") ghost_oled();
    color("DarkSlateGray") ghost_buttons();
}

module cutaway_preview() {
    difference() {
        assembly_preview();
        translate([-eps, -80, -eps]) cube([ch_x(1), outer_size + 120, outer_h + 20]);
    }
}

// ---------------- Print-ready orientations ----------------
module finger_print() rotate([0, 90, 0]) translate([-lever_t/2, 0, 0]) finger_lever();
module lid_print() translate([0, outer_size, lid_t]) rotate([180, 0, 0]) case_lid();
module yoke_print() translate([0, 0, yk_body_off + yk_body_t]) rotate([-90, 0, 0]) solenoid_yoke();

if (is_undef($peko_lib_only)) {
    if (part == "body") square_body();
    else if (part == "lid") lid_print();
    else if (part == "finger") finger_print();
    else if (part == "insert") solenoid_insert_412();
    else if (part == "yoke") yoke_print();
    else if (part == "shim") height_shim();
    else if (part == "spacer") rotate([90, 0, 0]) insert_spacer();
    else if (part == "soft_tip") soft_tip_tpu();
    else if (part == "foam_mat") foam_base_mat();
    else if (part == "cutaway") cutaway_preview();
    else if (part == "print_orient") {
        square_body();
        translate([130, 0, 0]) lid_print();
        for (i = [0:2]) translate([300 + i*44, 70, 0]) finger_print();   // 40.6 × 71 each
        for (i = [0:2]) translate([130 + i*22, 140, 0]) solenoid_insert_412();
        for (i = [0:2]) translate([200 + i*14, 140, 0]) yoke_print();
    }
    else assembly_preview();
}
