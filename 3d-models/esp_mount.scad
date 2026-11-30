// Raised frame for the ESP32 dev board (30-pin DevKit type, micro-USB), on two legs that
// bolt to the outer pair of screw bosses along the rear edge of the car.
//
// The board lies upside down on the frame: parts hang through the open middle, header pins
// point up for the jumper wires, the USB socket faces the rear. The frame stands on legs so
// it clears the gearbox and motor, which rise above the bosses just in front of them.
//
// Fasteners: M2.5 only, and no nut ever has to be held where fingers cannot reach.
//   board: four screws come up from underneath; the nuts go on top of the board, in the open.
//   car:    each leg has a slot in its rear side near the bottom. The nut slides in from behind
//           and is trapped there (it cannot turn, lift or drop). The screw comes up through
//           the car's boss into it.
// Fit the board to the frame first, then bolt the frame to the car.
//
// Prints upside down (board face on the bed): every feature rises from that face, no supports.
//
// Axes: X = across the car, Y = forward, Z = up. Origin = midway between the two car
// bosses, at the height of their tops.

$fn = 48;

// ---- board (MEASURED with calipers unless marked) ----
esp_len = 51.6;
esp_w = 29.6;
esp_t = 1.6;             // ASSUMED board thickness
esp_hole_d = 3.0;        // PHOTO
esp_hole_dy = 44.0 + esp_hole_d;   // 44.0 between hole edges, along the length
esp_hole_dx = 20.8 + esp_hole_d;   // 20.8 between hole edges, across the width
esp_row_dx = 25.4;       // PHOTO   distance between the two pin rows
esp_parts_h = 3.2;       // ASSUMED tallest part under the board (the metal can)
usb_w = 8.0;             // PHOTO   micro-USB socket width
button_gap = 1.5;        // frame is cut away from this far inboard of the USB-end holes (buttons start at about 1.9, PHOTO)

// ---- car ----
car_hole_d = 2.5;                  // ASSUMED the bosses take M2.5 screws
car_pitch = 50.0 + car_hole_d;     // MEASURED 50.0 between hole edges
forward_limit = 45.0;              // MEASURED nothing may reach further forward of the boss line than this
raised_h = 12.0;                   // owner's figure: clear 12 mm above the boss tops for the gearbox and motor

// ---- fasteners ----
m25 = 3.1;               // M2.5 clearance hole, 0.3 mm per side on a 0.6 nozzle
leg_bore = 6.0;          // legs are hollow above the nut slot, only to save plastic
head_h = 2.0;            // height of a screw head hanging under each corner
nut_af = 5.0;            // M2.5 nut across flats
nut_fit = 0.6;           // pocket is this much wider than the nut (0.3 per side); still too narrow for it to turn
nut_h = 2.0;             // M2.5 nut thickness
screw_len = 7.5;         // "at most 8 mm, assume slightly less"

// ---- frame ----
plate_t = 2.4;
rail_w = 4.0;            // side rails, just outside the board's solder joints
rail_in = esp_row_dx / 2 + 1.3;    // inner edge of each rail
end_strip = 4.4;         // the board rests on these at each end. Kept narrow: on the real board the last pin's
                         // solder joint at the antenna end sits closer to the end than the photo suggested
end_ext = 2.0;           // frame runs this far past each end of the board
leg_d = 10.5;
leg_floor = 1.2;         // plastic clamped between the nut and the car's boss; thin because the screws are short
clearance = 1.0;         // air between the lowest part of the frame and the gearbox
margin = 1.0;            // gap kept to the forward limit

boss_h = 0;                                   // no pads under the corners: the screw heads bear on the frame itself,
                                              // which leaves the most room beside the pin rows
frame_under = raised_h + clearance + boss_h + head_h;  // underside of the frame above the car bosses
seat_z = frame_under + plate_t;               // where the board sits
board_y = forward_limit - margin - end_ext - esp_len / 2;   // board centre, as far forward as allowed
rail_out = rail_in + rail_w;

echo(str("frame underside ", frame_under, " mm above the car bosses; board sits at ", seat_z,
         " mm; rear edge of the board is ", esp_len / 2 - board_y, " mm behind the boss line"));
assert(boss_h + plate_t + esp_t + nut_h <= screw_len, "board screws too short to reach through the nut on top");
assert(frame_under >= leg_floor + nut_h + 0.4 + 1.6 + 2, "legs too short for the nut slot");
echo(str("a screw from below must stick out ", leg_floor + nut_h, " mm above the car boss, so with a ", screw_len,
         " mm screw the boss can be at most ", screw_len - leg_floor - nut_h, " mm thick"));

module hex(af, h) { cylinder(d = af / cos(30), h = h, $fn = 6); }
module corners() { for (sx = [-1, 1], sy = [-1, 1]) translate([sx * esp_hole_dx / 2, board_y + sy * esp_hole_dy / 2, 0]) children(); }

module tray() {
  y0 = board_y - esp_len / 2;   // USB end
  y1 = board_y + esp_len / 2;   // antenna end
  difference() {
    union() {
      translate([0, 0, frame_under]) {
        // side rails and end strips
        for (sx = [-1, 1]) translate([sx > 0 ? rail_in : -rail_out, y0 - end_ext, 0]) cube([rail_w, esp_len + 2 * end_ext, plate_t]);
        translate([-rail_out, y1 - end_strip, 0]) cube([2 * rail_out, end_strip + end_ext, plate_t]);
        translate([-rail_out, y0 - end_ext, 0]) cube([2 * rail_out, end_strip + end_ext, plate_t]);
        // ears out to the legs
        for (sx = [-1, 1]) hull() {
          translate([sx * (rail_out - 1), -leg_d / 2, 0]) cube([1, leg_d, plate_t], center = false);
          translate([sx * car_pitch / 2, 0, 0]) cylinder(d = leg_d, h = plate_t);
        }
      }
      // stiffening rib under each rail
      for (sx = [-1, 1]) translate([sx > 0 ? rail_out - 2 : -rail_out, y0, frame_under - 4]) cube([2, esp_len, 4]);
      // legs
      for (sx = [-1, 1]) translate([sx * car_pitch / 2, 0, 0]) cylinder(d = leg_d, h = frame_under);
    }
    // board screws and their nuts
    corners() {
      translate([0, 0, frame_under - boss_h - 1]) cylinder(d = m25, h = boss_h + plate_t + 2);
    }
    // USB end: open under the socket and the two buttons. The cut also trims the two nut
    // bosses there to a D shape, so no part of them hangs over the opening when printing.
    translate([-(esp_hole_dx / 2 - button_gap), y0 - end_ext - 1, frame_under - boss_h - 1]) cube([2 * (esp_hole_dx / 2 - button_gap), end_strip + end_ext + 1.01, boss_h + plate_t + 2]);
    // car screws: hole through the leg floor, then a side slot the nut slides into, then a solid cap over it
    for (sx = [-1, 1]) translate([sx * car_pitch / 2, 0, 0]) {
      translate([0, 0, -1]) cylinder(d = m25, h = leg_floor + nut_h + 0.4 + 1.2 + 1);
      hull() for (out = [0, leg_d]) translate([0, -out, leg_floor]) rotate([0, 0, 30]) hex(nut_af + nut_fit, nut_h + 0.4);   // opens to the rear
      translate([0, 0, leg_floor + nut_h + 0.4 + 1.6]) cylinder(d = leg_bore, h = frame_under + plate_t);
    }
  }
}

// Stand-in for the board, upside down: parts down, pins up, USB at the -Y end.
module esp_board() {
  translate([0, board_y, seat_z]) {
    color("black") difference() {
      translate([-esp_w / 2, -esp_len / 2, 0]) cube([esp_w, esp_len, esp_t]);
      for (sx = [-1, 1], sy = [-1, 1]) translate([sx * esp_hole_dx / 2, sy * esp_hole_dy / 2, -1]) cylinder(d = esp_hole_d, h = esp_t + 2);
    }
    color("silver") translate([-8, esp_len / 2 - 25, -esp_parts_h]) cube([16, 18, esp_parts_h]);       // metal can
    color("silver") translate([-usb_w / 2, -esp_len / 2 - 1.5, -2.6]) cube([usb_w, 7, 2.6]);           // USB socket
    color("dimgray") for (sx = [-1, 1]) translate([sx * (esp_hole_dx / 2 - button_gap - 1.7) - 1.7, -esp_hole_dy / 2 - 2, -1.8]) cube([3.4, 4, 1.8]);  // buttons
    color("silver") for (sx = [-1, 1], i = [-7 : 7]) translate([sx * esp_row_dx / 2, i * 2.54, -1.0]) cylinder(d = 1.4, h = 1.0, $fn = 12);  // solder joints
    color("gold") for (sx = [-1, 1], i = [-7 : 7]) translate([sx * esp_row_dx / 2 - 0.32, i * 2.54 - 0.32, esp_t]) cube([0.64, 0.64, 8.5]);
    color("dimgray") for (sx = [-1, 1]) translate([sx * esp_row_dx / 2 - 1.27, -7.5 * 2.54, esp_t]) cube([2.54, 15 * 2.54, 2.54]);
  }
}

// Rough stand-in for what is under the frame, for checking clearances only.
module rear_ghost() {
  color("gray", 0.4) {
    translate([-34, -9, -6]) cube([68, 14, 6]);                                  // rear ledge with the bosses
    translate([-24, 6, -6]) cube([48, forward_limit - 6, 6 + raised_h]);         // gearbox and motor
    translate([-34, forward_limit, -6]) cube([68, 10, 6 + raised_h + 25]);       // battery wall
  }
}

show = "fitted";  // "fitted" = frame, board and car stand-in; "print" = frame alone, upside down; "none" = modules only
if (show == "print") translate([0, 0, seat_z]) rotate([180, 0, 0]) tray();
else if (show == "fitted") { color("gold") tray(); esp_board(); rear_ghost(); }
