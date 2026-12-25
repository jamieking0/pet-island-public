// Pet Island desk companion housing - parametric
// Board: Waveshare ESP32-S3-Touch-LCD-4 (480x480)
// Published dims (verify with calipers when board arrives):
//   glass 84.2 x 84.2 mm, display area 71.86 x 70.18 mm
//   PCB 74.5 x 76.5 mm, mounting holes 66.5 x 68.5 mm spacing
//   overall depth ~15 mm incl. rear screw terminal
// Print: PETG, 0.2mm layers, 3 walls, 15% infill.
// Parts: set part = "bezel" / "shell" / "both" (preview).

part = "both";
$fn = 48;

// ---- board ----
glass = 84.2;          // square glass
disp_w = 71.86; disp_h = 70.18;
hole_x = 66.5; hole_y = 68.5;   // mounting hole spacing
board_depth = 16;      // glass front to rear terminal, +clearance
fit = 0.6;             // clearance around glass

// ---- housing ----
tilt = 20;             // degrees back from vertical
wall = 3;
bezel_outer = 98;      // square face
bezel_t = 4;
window = 74;           // bezel opening (overlaps glass edge ~5mm)
shell_depth_bot = 58;  // front-to-back at desk
shell_depth_top = 30;
corner_r = 8;

module rounded_square(s, r) {
  hull() for (x=[-1,1], y=[-1,1])
    translate([x*(s/2-r), y*(s/2-r)]) circle(r);
}

module bezel() {
  difference() {
    linear_extrude(bezel_t) rounded_square(bezel_outer, corner_r);
    // window
    translate([0,0,-1]) linear_extrude(bezel_t+2)
      rounded_square(window, 5);
    // glass pocket on back face
    translate([0,0,bezel_t-1.6]) linear_extrude(1.7)
      rounded_square(glass+fit, 4);
    // screw holes M3 clearance at corners
    for (x=[-1,1], y=[-1,1])
      translate([x*(bezel_outer/2-7), y*(bezel_outer/2-7), -1])
        cylinder(h=bezel_t+2, d=3.4);
  }
}

module shell() {
  // wedge body: profile in YZ, extruded across X
  w = bezel_outer;
  difference() {
    rotate([0,90,0]) linear_extrude(w, center=true)
      polygon(points=[
        [0,0],[0,shell_depth_bot],
        [w*0.92, shell_depth_top],[w*0.92,0]]);
    // hollow interior
    rotate([0,90,0]) linear_extrude(w-2*wall, center=true)
      polygon(points=[
        [wall,wall],[wall,shell_depth_bot-wall],
        [w*0.92-wall, shell_depth_top-wall+6],[w*0.92-wall,wall]]);
    // rear cable exit (USB-C lead routes inside from board left edge)
    translate([0, shell_depth_bot-2, 10]) rotate([90,0,0])
      cylinder(h=8, d=11);
    // vent slots in back
    for (i=[-2:2])
      translate([i*14, shell_depth_bot-14, 34])
        cube([8, 16, 22], center=true);
  }
  // board mounting bosses (M2.5 self-tap into board holes pattern)
  for (x=[-1,1], y=[-1,1])
    translate([x*hole_x/2, 6, w*0.46 + y*hole_y/2])
      rotate([90,0,0]) cylinder(h=8, d=6);
}

if (part=="bezel" || part=="both") bezel();
if (part=="shell" || part=="both")
  translate([0, 8, -bezel_outer*0.46]) rotate([tilt-90,0,0]) shell();
