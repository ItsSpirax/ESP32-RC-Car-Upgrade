// Overview only: the two printed mounts on a ROUGH stand-in for the car.
// The car's proportions are estimated from photos (only the hole spacings are measured),
// so use this picture for layout, not for clearances.
//
// Axes: X = across the car, Y = forward, Z = up, floor at Z = 0.

include <sensor_mount.scad>
show = "none";            // stop the included files drawing themselves
use <esp_mount.scad>

// ---- rough car (all estimated except where marked) ----
wheelbase = 105;
tyre_d = 62;
tyre_w = 30;
tyre_gap = 70;            // PHOTO  between the insides of the tyres
deck_len = 150;
deck_w = 58;
deck_z = mount_top_z;     // top of the chassis, same placeholder as the sensor bracket uses
nose_len = nose_ahead;    // MEASURED nose ahead of the front holes
nose_w = 38;
rear_hole_pitch = 52.5;   // MEASURED 50.0 between hole edges + 2.5 mm holes
rear_y = -wheelbase / 2 - 8;   // where the rear holes are along the car: a guess
front_y = wheelbase / 2 + 22;  // front face of the nose

module wheel() { rotate([0, 90, 0]) cylinder(d = tyre_d, h = tyre_w, center = true, $fn = 40); }

module car() {
  color("dimgray") for (sx = [-1, 1], sy = [-1, 1])
    translate([sx * (tyre_gap / 2 + tyre_w / 2), sy * wheelbase / 2, tyre_d / 2]) wheel();
  color("gray") {
    translate([-deck_w / 2, front_y - nose_len - deck_len, nose_under_z]) cube([deck_w, deck_len, deck_z - nose_under_z]);   // chassis
    translate([-nose_w / 2, front_y - nose_len, nose_under_z]) cube([nose_w, nose_len, deck_z - nose_under_z]);              // nose box
  }
  // the two rear mounting holes
  color("red") for (sx = [-1, 1]) translate([sx * rear_hole_pitch / 2, rear_y, deck_z]) cylinder(d = 2.5, h = 0.6, $fn = 20);
  color("tan", 0.5) translate([-90, -110, -1]) cube([180, 230, 1]);   // floor
}

car();
// sensor bracket: its plate's front face sits just ahead of the nose
translate([0, front_y - nose_front_y, 0]) { bracket(); color("orange") { clamp(); mirror([1, 0, 0]) clamp(); } sensors(); }
// ESP32 tray on the rear holes, USB socket facing backwards
translate([0, rear_y, deck_z]) { color("gold") tray(); esp_board(); }
