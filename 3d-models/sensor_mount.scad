// Front sensor bracket.
//
// A flange bolts to the two front holes, runs forward over the nose and on past it, and
// carries a vertical plate at its front end. The three IR line sensors screw flat to the
// plate's front face with their LEDs pointing at the floor. The colour sensor hangs under a
// shelf behind the plate, in the open space ahead of the nose, so nothing is above its plugs.
//
// Fasteners: M2.5 screws and nuts only.
//   car:    2 screws up through the car's holes into nuts in hex pockets on top of the flange
//   IR:     1 screw per board, in a vertical slot; the nut rides in a groove behind the plate
//   colour: the board's own holes are too small, so two strap clamps hold it up against the shelf;
//           their screws come up from below into nuts that drop into hex pockets on top of the shelf
// No nut has to be held where fingers cannot reach: every nut drops or slides into an open pocket.
//
// Prints with the plate's front face on the bed; flange and shelf stand up. No supports.
//
// Axes: X = across the car, Y = forward, Z = up. Z = 0 is the floor, Y = 0 the plate's front face.

include <parts.scad>
part = "none";  // do not draw the parts preview layout

// ---- car (MEASURED) ----
car_hole_d = 2.5;                 // the holes take M2.5
mount_pitch = 35.0 + car_hole_d;  // 35.0 between hole edges
mount_top_z = 46.5;               // hole tops above the floor, suspension at rest
nose_ahead = 18.0;                // car in front of the hole centres; nothing there is taller than the hole tops
nose_under_z = 36.0;              // underside of the nose above the floor
car_plastic = 4.0;                // thickness at the holes, "not more than 4 mm"

// ---- how the sensors sit ----
ir_gap = 12;             // IR LED tips above the floor at the middle of the slot (suspension travel eats a few mm)
ir_adjust = 5;           // slot lets each IR board move up or down by this much
ir_pitch = 17;           // IR boards centre to centre (boards are 14.2 wide)
col_gap = 9;             // colour sensor LED tips above the floor

// ---- fasteners and print ----
screw_len = 7.5;         // M2.5, "at most 8 mm"
m25 = 3.1;               // clearance hole, 0.3 per side
nut_af = 5.0;            // nut across flats (measured)
nut_h = 2.0;
nut_fit = 0.6;           // pocket wider than the nut by this much
t = 2.4;                 // wall thickness
plate_t = 3.0;           // vertical plate; thicker to take the nut grooves
groove = 1.6;            // depth of the nut groove
air = 2.0;               // flange underside above the nose top
floor_t = 1.2;           // plastic between the car and each car nut
gap = 2.0;               // general air gap between parts that must not touch
open_ahead = 14.0;       // the steering motor bulges up between the two car holes: the flange is two separate
                         // arms there, and only becomes one piece this far ahead of the hole centres
arm_in = mount_pitch / 2 - (nut_af + nut_fit) / cos(30) / 2 - 1.0;   // inner edge of each arm: 1 mm of wall beside the nut pocket

// ---- derived layout ----
plate_w = 2 * ir_pitch + ir_w + 6;
ir_led_edge_z = ir_gap + ir_led_out;                 // LED-end edge of the IR boards
ir_hole_z = ir_led_edge_z + ir_hole_from_led_end;    // IR mounting hole, mid-slot
col_top_z = col_gap + col_led_h + pcb_t;             // top (pin side) of the colour board = underside of the shelf
col_y = -plate_t - gap - col_w / 2;                  // colour board centre; its long side runs across the car
shelf_end_y = col_y - col_w / 2 - gap;
nose_front_y = shelf_end_y - gap;                    // the nose starts here
hole_y = nose_front_y - nose_ahead;                  // the car's mounting holes
flange_z = mount_top_z + air;                        // flange underside over the nose
flange_top = flange_z + t;
flange_w = mount_pitch + 9.5;
flange_end_y = hole_y - 5.5;
clamp_x = col_len / 2 + 0.75 + 3.6;                  // clamp screws, past each end of the colour board; far enough out
                                                     // that the nut pocket keeps a 1 mm wall to the pin window
shelf_w = 2 * (clamp_x + 3.5);
plate_bottom_z = col_top_z;
plate_top_z = max(flange_top, ir_hole_z + ir_adjust + 5);
rib_h = 6;

echo(str("plate front face is ", -hole_y, " mm ahead of the mounting holes and ", -nose_front_y, " mm ahead of the nose"));
echo(str("car screw stack: ", car_plastic + floor_t + nut_h, " mm of ", screw_len,
         "; IR: ", pcb_t + plate_t - groove + nut_h, "; clamp: ", clamp_t + pcb_t + 1.0 + nut_h));
assert(car_plastic + floor_t + nut_h <= screw_len, "car screws too short");
assert(clamp_t + pcb_t + 1.0 + nut_h <= screw_len, "clamp screws too short");

module hex(af, h) { cylinder(d = af / cos(30), h = h, $fn = 6); }

module bracket() {
  difference() {
    union() {
      // vertical plate
      translate([-plate_w / 2, -plate_t, plate_bottom_z]) cube([plate_w, plate_t, plate_top_z - plate_bottom_z]);
      // flange: raised over the nose, stepping down at 45 degrees to pads that sit on the car
      translate([flange_w / 2, 0, 0]) rotate([0, -90, 0]) linear_extrude(flange_w)
        polygon([[flange_top, -plate_t + 0.01], [flange_z, -plate_t + 0.01], [flange_z, hole_y + 6.5 + air],
                 [mount_top_z, hole_y + 6.5], [mount_top_z, flange_end_y], [flange_top, flange_end_y]]);
      // stiffening rib along each edge of the flange, on top
      for (s = [-1, 1]) translate([s > 0 ? flange_w / 2 - t : -flange_w / 2, hole_y + 7, flange_top - 0.01])
        cube([t, -plate_t - (hole_y + 7) + 0.01, min(rib_h, plate_top_z - flange_top)]);
      // shelf for the colour sensor
      translate([-shelf_w / 2, shelf_end_y, col_top_z]) cube([shelf_w, -plate_t - shelf_end_y + 0.01, t]);
    }
    // open between the two arms, over the steering motor
    translate([-arm_in, flange_end_y - 1, mount_top_z - 1]) cube([2 * arm_in, hole_y + open_ahead - flange_end_y + 1, flange_top - mount_top_z + rib_h + 2]);
    // car screws: hole through the pad, hex pocket for the nut on top
    for (s = [-1, 1]) translate([s * mount_pitch / 2, hole_y, 0]) {
      translate([0, 0, mount_top_z - 1]) cylinder(d = m25, h = flange_top - mount_top_z + 2);
      translate([0, 0, mount_top_z + floor_t]) rotate([0, 0, 30]) hex(nut_af + nut_fit, flange_top - mount_top_z);
    }
    for (i = [-1, 0, 1]) translate([i * ir_pitch, 0, 0]) {
      // IR height slot through the plate
      hull() for (s = [-1, 1]) translate([0, 1, ir_hole_z + s * ir_adjust]) rotate([90, 0, 0]) cylinder(d = m25, h = plate_t + 2);
      // nut groove on the back face, open at the top so the nut drops in
      translate([-(nut_af + nut_fit) / 2, -plate_t - 0.01, ir_hole_z - ir_adjust - nut_af / 2 - 1]) cube([nut_af + nut_fit, groove, plate_top_z]);
      // notch in the flange so the nut and screw end can pass it
      translate([-(nut_af + nut_fit) / 2 - 0.5, -plate_t - 4.5, flange_z - 1]) cube([nut_af + nut_fit + 1, 4.5, t + rib_h + 2]);
    }
    // colour sensor: a window for each pin row, and the two clamp screws
    for (s = [-1, 1]) {
      translate([s * (col_len / 2 - col_header_inset) - 1.9, col_y - 2 * pin_pitch - 0.6, col_top_z - 1]) cube([3.8, 4 * pin_pitch + 1.2, t + 2]);
      translate([s * clamp_x, col_y, col_top_z - 1]) cylinder(d = m25, h = t + 2);
      translate([s * clamp_x, col_y, col_top_z + 1.0]) hex(nut_af + nut_fit, t);   // nut pocket, open on top of the shelf
    }
  }
}

// Strap clamp, one at each end of the colour board. Two corner pads press the board up
// against the shelf; a heel at the outer end bears on the shelf; the screw sits between them.
// The middle is relieved so nothing touches the pin solder joints. Drawn for the +X end.
clamp_t = t;
clamp_len = 4.2 + 0.75 + 3.6 + 3.5;   // from 4.2 under the board out to the heel
module clamp() {
  board_under = col_top_z - pcb_t;
  x0 = col_len / 2 - 4.2;
  difference() {
    union() {
      translate([x0, col_y - col_w / 2, board_under - clamp_t]) cube([clamp_len, col_w, clamp_t]);
      translate([x0 + clamp_len - 2, col_y - col_w / 2, board_under - 0.01]) cube([2, col_w, pcb_t + 0.01]);   // heel
    }
    // relief under the pin solder joints, between the corner pads
    translate([x0 - 1, col_y - col_w / 2 + 5.5, board_under - 1.6]) cube([4.2 + 1.3, col_w - 11, 1.61]);
    // screw, head underneath
    translate([clamp_x, col_y, board_under - clamp_t - 1]) cylinder(d = m25, h = clamp_t + 2);
  }
}

module sensors() {
  for (i = [-1, 0, 1]) translate([i * ir_pitch, 0, ir_led_edge_z + ir_len]) rotate([0, 90, 0]) rotate([90, 0, 0]) mirror([0, 0, 1]) ir_sensor();
  translate([0, col_y, col_top_z]) mirror([0, 0, 1]) color_sensor();
}

module car_ghost() {
  color("royalblue", 0.5) translate([-8, hole_y - 12, mount_top_z - 2]) cube([16, 16, 6]);   // steering motor bump, size guessed
  color("gray", 0.35) {
    translate([-19, hole_y, nose_under_z]) cube([38, nose_ahead, mount_top_z - nose_under_z]);          // nose
    translate([-29, hole_y - 40, nose_under_z - 4]) cube([58, 40, mount_top_z - nose_under_z + 4]);     // chassis behind it
  }
  color("tan", 0.4) translate([-60, hole_y - 45, -1]) cube([120, 75 - hole_y, 1]);
}

show = "fitted";  // "fitted" = everything in place; "print" = bracket and both clamps laid out for printing;
                  // "bracket" = bracket alone in print orientation; "none" = modules only
if (show == "print") {
  rotate([-90, 0, 0]) bracket();                                                   // plate front face on the bed
  for (s = [0, 1]) translate([plate_w / 2 + 8 + s * (clamp_len + 5) - (col_len / 2 - 4.2), -col_y, -(col_top_z - pcb_t - clamp_t)]) clamp();
} else if (show == "bracket") {
  rotate([-90, 0, 0]) bracket();
} else if (show == "fitted") {
  bracket(); color("orange") { clamp(); mirror([1, 0, 0]) clamp(); } sensors(); car_ghost();
}
