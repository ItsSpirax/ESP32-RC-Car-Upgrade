// Stand-in models of the sensor boards, used to design the mount around them.
// MEASURED = taken from the real board with calipers.
// PHOTO    = scaled from photos/mount_09..13 using the measured board outline (about +-0.5 mm).
// ASSUMED  = standard part size or estimate, not yet checked against the real board.

$fn = 48;
pcb_t = 1.6;            // ASSUMED  standard PCB thickness
pin_pitch = 2.54;       // ASSUMED  standard header pitch

// ---- IR obstacle sensor, HW-201 (FC-51 type), 3 pins: VCC GND OUT ----
ir_len = 30.92;         // MEASURED PCB length
ir_w = 14.18;           // MEASURED PCB width
ir_hole_d = 3.0;        // MEASURED
ir_hole_from_led_end = 22.7 + ir_hole_d / 2;  // MEASURED 22.7 from the hole's edge to the LED-end edge of the board; hole is centred across the width (5.6 each side)
ir_led_d = 5.0;         // ASSUMED  5 mm LEDs
ir_led_pitch = 8.5;     // PHOTO    centre to centre
ir_led_out = 31.5 - 22.7;  // MEASURED 31.5 from the hole's edge to the LED tips
ir_led_axis_z = 3.0;    // ASSUMED  LED centreline above the PCB top face
ir_pot = [6.8, 6.8, 5.0];    // ASSUMED  blue trimmer body
ir_pot_from_led_end = 15.6;  // PHOTO    pot centre to the LED-end edge
ir_header_out = 7.5;    // PHOTO    pins reaching past the PCB edge (right-angle header)

// ---- Colour sensor, TCS3200/TCS230 type, 4 LEDs, 4 + 4 pins ----
col_len = 31.72;        // MEASURED PCB length
col_w = 24.0;           // MEASURED PCB width
col_led_d = 5.0;        // ASSUMED  LED diameter
col_led_h = 8.2;        // PHOTO    LED height above the PCB top face
col_led_rect = [16.3, 19.5];  // PHOTO    LED centres: along the length, across the width
col_chip = [5.0, 4.0, 1.6];  // ASSUMED  sensor chip (SOIC-8) at the board centre
col_header_inset = 1.75; // PHOTO    header row centre to the short edge (rows 28.2 apart)
col_pins_down = true;   // PHOTO    pins leave on the side opposite the LEDs
col_pin_len = 8.5;      // PHOTO    pin length past the PCB, plastic included
col_hole_d = 2.0;       // PHOTO    four small corner holes; too small for M2.5, so the mount does not use them
col_hole_spacing = [28.6, 20.7];  // PHOTO    hole pattern: along the length, across the width

module led(d, len) {
  // lies along +X, base at the origin
  color("white", 0.85) union() {
    rotate([0, 90, 0]) cylinder(d = d, h = len - d / 2);
    translate([len - d / 2, 0, 0]) sphere(d = d);
    rotate([0, 90, 0]) cylinder(d = d + 0.8, h = 1);
  }
}

// Origin: header-end edge, centred on the width, PCB bottom face at z = 0.
module ir_sensor() {
  color("royalblue") difference() {
    translate([0, -ir_w / 2, 0]) cube([ir_len, ir_w, pcb_t]);
    translate([ir_len - ir_hole_from_led_end, 0, -1]) cylinder(d = ir_hole_d, h = pcb_t + 2);
  }
  for (side = [-1, 1])
    translate([ir_len - 1.5, side * ir_led_pitch / 2, pcb_t + ir_led_axis_z])
      led(ir_led_d, ir_led_out + 1.5);
  color("dodgerblue")
    translate([ir_len - ir_pot_from_led_end - ir_pot[0] / 2, -ir_pot[1] / 2, pcb_t]) cube(ir_pot);
  // right-angle header: plastic block on the board, pins past the edge
  color("dimgray") translate([0, -1.5 * pin_pitch, pcb_t]) cube([2.54, 3 * pin_pitch, 2.54]);
  color("gold") for (i = [-1, 0, 1])
    translate([-ir_header_out, i * pin_pitch - 0.32, pcb_t + 0.95]) cube([ir_header_out + 1, 0.64, 0.64]);
}

// Origin: board centre, PCB bottom face at z = 0, LEDs point +Z.
module color_sensor() {
  color("royalblue") difference() {
    translate([-col_len / 2, -col_w / 2, 0]) cube([col_len, col_w, pcb_t]);
    if (col_hole_d > 0)
      for (sx = [-1, 1], sy = [-1, 1])
        translate([sx * col_hole_spacing[0] / 2, sy * col_hole_spacing[1] / 2, -1])
          cylinder(d = col_hole_d, h = pcb_t + 2);
  }
  color("black") translate([-col_chip[0] / 2, -col_chip[1] / 2, pcb_t]) cube(col_chip);
  for (sx = [-1, 1], sy = [-1, 1])
    translate([sx * col_led_rect[0] / 2, sy * col_led_rect[1] / 2, pcb_t])
      rotate([0, -90, 0]) led(col_led_d, col_led_h);
  for (end = [-1, 1]) {
    x = end * (col_len / 2 - col_header_inset);
    color("dimgray") translate([x - 1.27, -2 * pin_pitch, col_pins_down ? -2.54 : pcb_t])
      cube([2.54, 4 * pin_pitch, 2.54]);
    color("gold") for (i = [-1.5 : 1 : 1.5])
      translate([x - 0.32, i * pin_pitch - 0.32, col_pins_down ? -col_pin_len : pcb_t])
        cube([0.64, 0.64, col_pin_len]);
  }
}

// Preview layout: three IR sensors and the colour sensor side by side.
part = "all";  // "all", "ir" or "color"
if (part == "ir") ir_sensor();
else if (part == "color") color_sensor();
else if (part == "all") {
  for (i = [0 : 2]) translate([0, i * 20, 0]) ir_sensor();
  translate([col_len / 2, -25, 0]) color_sensor();
}
