// =============================================================================
//  SmartShunt Telemetry Bridge - Low-profile snap-fit mount for Waveshare ESP32-S3-ETH (+ PoE)
// =============================================================================
//  - Board sits component-side UP (RJ45 / PoE module exposed).
//  - Low profile: small gap (pcb_z) under the PCB, plus a floor window for
//    extra clearance under the USB-C housing and bottom-side components.
//  - Retained by 4 corner side snap clips:
//      * Front pair (x = 2..7 mm): right beside the front of the RJ45 jack,
//        clearing the side RESET/BOOT button zone (x = 8..18 mm).
//      * Rear pair (x = 68.5..72.5 mm): at the antenna-end corners, behind the
//        GPIO headers, with NO top lip over the back edge so the diode/chip
//        antenna and u.FL connector are completely clear.
//  - Long sides are open from x = 8..68 mm so side buttons are accessible and
//    terminal-block wires can exit sideways unobstructed.
//  - Two M3 countersunk mounting ears, one on each end (90.3 mm centre-to-centre).
//
//  Coordinate system:
//    X = along the board. x = 0 at the RJ45/USB-C end edge, x = pcb_len at the
//        antenna end.
//    Y = across the board, centred.
//    Z = 0 at the top face of the base plate. The PCB underside sits at z = pcb_z.
//
//  Recommended material: PETG (more forgiving clips than PLA). No supports
//  needed when printed flat as modelled.
// =============================================================================

/* [Board - MEASURE THESE] */
pcb_len     = 72.8;  // PCB length (Waveshare spec: 72.8 mm)
pcb_w       = 21.0;  // PCB width  (Waveshare spec: 21.0 mm)
pcb_t       = 1.6;   // PCB thickness
// Small gap between PCB underside and top of base plate (USB-C sits in floor window)
pcb_z       = 3.5;
// Width of the RJ45 jack on top of the board (end stops clear it)
rj45_w      = 16.0;
// Width of the USB-C plug overmold under the RJ45 end (end stops clear it)
usbc_plug_w = 12.5;

/* [Fit & clearances] */
fit_xy      = 0.25;  // Gap between the PCB edge and the walls/clips
fit_z       = 0.20;  // Extra height in the clip above the PCB

/* [Base plate] */
base_t      = 2.4;   // Base plate thickness (still fits flush M3 countersink)
side_margin = 1.2;   // Extra plate width outside the clips
floor_window = true; // Floor cut-out under USB-C & bottom components for extra clearance

/* [Corner snap clips] */
// Front clips sit beside the front of the RJ45 (clears side RESET button at x ~10..16 mm)
front_clip_x = 4.5;  // Front clip centre from RJ45-end edge
front_clip_w = 5.0;  // Front clip width along X (covers x = 2.0..7.0 mm)
// Rear clips sit behind the last GPIO pin (clears terminal blocks & back-edge diode/antenna)
rear_clip_x  = 70.5; // Rear clip centre from RJ45-end edge (covers x = 68.5..72.5 mm)
rear_clip_w  = 4.0;  // Rear clip width along X
clip_t       = 1.4;  // Clip arm thickness (thinner = softer snap)
hook_d       = 0.7;  // Hook reach from clip inner face (reaches ~0.45 mm over PCB edge)
hook_h       = 1.5;  // Height of the hook's lead-in ramp

/* [End stops & corner ledges] */
front_ledge_len = 7.0;  // Bottom support ledge at RJ45 end (stops before side buttons!)
rear_ledge_len  = 4.5;  // Bottom support ledge at antenna end
ledge_w         = 2.0;  // Width of corner support ledges in from PCB edge
stop_t          = 2.0;  // End stops beyond the RJ45-end edge
end_block_t     = 3.0;  // Back stop wall thickness beyond the antenna-end edge
back_notch_w    = 11.0; // Relief notch width in back wall (clears diode / antenna overhang)

/* [Zip-tie loops (above base)] */
zip_x_positions = [24.0, 52.0]; // X centres along the board for each pair of zip-tie loops
zip_slot_w      = 3.6;  // Slot width along X (fits 2.5–3.0 mm small zip ties)
zip_slot_h      = 1.8;  // Slot height above base plate
zip_wall_t      = 1.4;  // Loop arch wall thickness (sides & top bridge)
zip_depth_y     = 2.4;  // Loop thickness in Y along the outer rail

/* [Mounting ears (M3)] */
ear_len     = 11.0;  // Ear length beyond the base
ear_w       = 12.0;  // Ear width
screw_d     = 3.4;   // M3 clearance hole
head_style  = "countersink"; // [countersink, counterbore, none]
csk_d       = 6.6;   // Countersink diameter (ISO 10642 / DIN 7991 M3)
cbore_d     = 6.5;   // Counterbore diameter (M3 socket cap / pan head)
cbore_depth = 1.6;

/* [Preview] */
show_board     = true;   // Show a ghost of the board in preview (F5 only)
test_print_end = false;  // Only print the RJ45 end, to check the clip fit

$fn = 48;
eps = 0.01;

// ----------------------------------------------------------------------------
// Derived dimensions
// ----------------------------------------------------------------------------
clip_y_in   = pcb_w/2 + fit_xy;               // inner face of the clip arm
base_w      = 2*(clip_y_in + clip_t + side_margin);
x_min       = -(fit_xy + stop_t);             // RJ45-end base edge
x_max       = pcb_len + fit_xy + end_block_t; // antenna-end base edge
pcb_top     = pcb_z + pcb_t;

// ----------------------------------------------------------------------------
// Modules
// ----------------------------------------------------------------------------
module ear(at_x, dir) {
    // dir = -1 for the RJ45 end, +1 for the antenna end
    hole_x = at_x + dir*(ear_len - ear_w/2 + 1);
    difference() {
        hull() {
            translate([at_x - 1, -ear_w/2, -base_t]) cube([2, ear_w, base_t]);
            translate([hole_x, 0, -base_t]) cylinder(d=ear_w, h=base_t);
        }
        screw_hole(hole_x);
    }
}

module screw_hole(hx) {
    translate([hx, 0, -base_t - eps]) cylinder(d=screw_d, h=base_t + 2*eps);
    if (head_style == "countersink") {
        csk_h = (csk_d - screw_d)/2;
        translate([hx, 0, -csk_h + eps]) cylinder(d1=screw_d, d2=csk_d, h=csk_h);
    } else if (head_style == "counterbore") {
        translate([hx, 0, -cbore_depth]) cylinder(d=cbore_d, h=cbore_depth + eps);
    }
}

module base_plate() {
    difference() {
        translate([x_min, -base_w/2, -base_t]) cube([x_max - x_min, base_w, base_t]);
        if (floor_window) {
            // Extends under USB-C (front) and bottom components for extra vertical clearance
            wx0 = 1.0;
            wx1 = pcb_len - rear_ledge_len - 1.5;
            ww  = pcb_w - 2*ledge_w - 3.0;
            translate([wx0, -ww/2, -base_t - eps])
                linear_extrude(base_t + 2*eps) offset(r=2) offset(delta=-2)
                    square([wx1 - wx0, ww]);
        }
    }
    ear(x_min, -1);
    ear(x_max, +1);
}

module snap_clip(cx, cw, side) {
    // cx = clip centre along X, cw = clip width, side = +1 / -1
    arm_h = pcb_top + fit_z + hook_h;
    y0 = side > 0 ? clip_y_in : -clip_y_in - clip_t;
    // Arm
    translate([cx - cw/2, y0, -eps]) cube([cw, clip_t, arm_h + eps]);
    // Hook: flat underside at PCB top, lead-in ramp on top
    hz = pcb_top + fit_z;
    translate([cx - cw/2, 0, 0])
        rotate([90, 0, 90])
            linear_extrude(cw)
                polygon(side > 0
                    ? [[clip_y_in + eps, hz], [clip_y_in - hook_d, hz], [clip_y_in + eps, hz + hook_h]]
                    : [[-clip_y_in - eps, hz], [-clip_y_in + hook_d, hz], [-clip_y_in - eps, hz + hook_h]]);
}

module front_supports_and_stops() {
    for (s = [-1, 1]) {
        // Short corner ledges directly under the front clips (stops at x = 8 mm, clear of side buttons)
        translate([1.0, s > 0 ? pcb_w/2 - ledge_w : -pcb_w/2, -eps])
            cube([front_ledge_len, ledge_w, pcb_z + eps]);
        // Front end stops outside both the RJ45 overhang and USB-C plug
        sy = max(rj45_w/2 + 0.5, usbc_plug_w/2 + 0.5);
        translate([x_min, s > 0 ? sy : -pcb_w/2 - fit_xy - clip_t, -eps])
            cube([stop_t, (pcb_w/2 + fit_xy + clip_t) - sy, pcb_top + eps]);
    }
}

module rear_supports_and_stop() {
    // Corner support ledges under the rear clips
    for (s = [-1, 1]) {
        translate([pcb_len - rear_ledge_len, s > 0 ? pcb_w/2 - ledge_w : -pcb_w/2, -eps])
            cube([rear_ledge_len + fit_xy + end_block_t, ledge_w, pcb_z + eps]);
    }
    // Flat back stop wall (NO top overhanging lip; notched in centre to clear back-edge diode/antenna)
    difference() {
        translate([pcb_len + fit_xy, -base_w/2, -eps])
            cube([end_block_t, base_w, pcb_top + eps]);
        translate([pcb_len + fit_xy - eps, -back_notch_w/2, pcb_z - 0.5])
            cube([end_block_t + 2*eps, back_notch_w, pcb_t + 1.0]);
    }
}

module zip_tie_loop(cx, side) {
    // Support-free chamfered arch sitting on top of the outer base rail, outside the PCB edge.
    // Inner roof narrows at 45 deg to a tiny flat bridge so it prints cleanly with zero supports.
    roof_c   = min(0.8, zip_slot_w / 3); // 45-deg inner roof chamfer height & inset
    inner_hw = zip_slot_w / 2;
    outer_hw = inner_hw + zip_wall_t;
    outer_h  = zip_slot_h + roof_c + zip_wall_t;
    outer_c  = min(zip_wall_t, 1.2);     // 45-deg outer top chamfer
    y0 = side > 0 ? base_w/2 - zip_depth_y : -base_w/2;
    translate([cx, y0, 0])
        rotate([90, 0, 0])
            translate([0, 0, -zip_depth_y])
                linear_extrude(zip_depth_y)
                    difference() {
                        // Outer body with 45-deg chamfered top corners
                        polygon([
                            [-outer_hw, -eps],
                            [ outer_hw, -eps],
                            [ outer_hw, outer_h - outer_c],
                            [ outer_hw - outer_c, outer_h],
                            [-outer_hw + outer_c, outer_h],
                            [-outer_hw, outer_h - outer_c],
                        ]);
                        // Inner zip-tie slot with 45-deg self-supporting roof
                        polygon([
                            [-inner_hw, -eps],
                            [ inner_hw, -eps],
                            [ inner_hw, zip_slot_h],
                            [ inner_hw - roof_c, zip_slot_h + roof_c],
                            [-inner_hw + roof_c, zip_slot_h + roof_c],
                            [-inner_hw, zip_slot_h],
                        ]);
                    }
}

module mount() {
    base_plate();
    front_supports_and_stops();
    rear_supports_and_stop();
    // 4 corner side snap clips (open middle clears side buttons & GPIO terminal blocks)
    snap_clip(front_clip_x, front_clip_w, +1);
    snap_clip(front_clip_x, front_clip_w, -1);
    snap_clip(rear_clip_x,  rear_clip_w,  +1);
    snap_clip(rear_clip_x,  rear_clip_w,  -1);
    // Pairs of zip-tie loops along both outer rails
    for (zx = zip_x_positions) {
        zip_tie_loop(zx, +1);
        zip_tie_loop(zx, -1);
    }
}

module board_ghost() {
    // Rough stand-in for the board: PCB, RJ45 on top, USB-C + RESET button below, PoE module
    color("green", 0.5) translate([0, -pcb_w/2, pcb_z]) cube([pcb_len, pcb_w, pcb_t]);
    color("silver", 0.5) translate([-2, -rj45_w/2, pcb_top]) cube([21, rj45_w, 13.5]);
    color("gray", 0.6) translate([-0.5, -4.5, pcb_z - 3.2]) cube([7.5, 9, 3.2]);
    // Side RESET button on bottom at x ~12.5 mm
    color("red", 0.7) translate([11, -pcb_w/2 - 1.2, pcb_z - 2.5]) cube([4, 3.5, 2.5]);
    // Back-edge diode / ceramic antenna
    color("red", 0.7) translate([pcb_len - 3.0, -3.5, pcb_top]) cube([3.0, 5.0, 1.8]);
    color("black", 0.4) translate([12, -pcb_w/2 + 1, pcb_top + 9]) cube([34, pcb_w - 2, 1.6]);
}

// ----------------------------------------------------------------------------
// Build
// ----------------------------------------------------------------------------
if (test_print_end) {
    intersection() {
        mount();
        translate([x_min - ear_len - 1, -50, -50]) cube([front_clip_x + front_clip_w + 5 - x_min + ear_len + 1, 100, 100]);
    }
} else {
    mount();
}
if (show_board) %board_ghost();
