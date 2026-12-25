# Housing

Wedge desk housing for the Waveshare ESP32-S3-Touch-LCD-4,
inspired by the orange-framed square display that started the
project. Parametric OpenSCAD: `pet-island-housing.scad`.

Board dimensions used (published; VERIFY with calipers on the
actual board before printing a full set - revisions differ):
- Glass 84.2 x 84.2 mm, display area 71.86 x 70.18 mm
- PCB 74.5 x 76.5 mm, mounting holes 66.5 x 68.5 mm
- Depth ~15 mm including rear screw terminal
- USB-C on left edge (rear), microSD left, screw terminal top rear

Design:
- Two parts: front bezel (98 mm square, 74 mm window overlapping
  glass edge) + wedge shell, 20 degree tilt
- Bezel in pet colour, shell dark; PETG recommended
- M3 corner screws bezel-to-shell; board on M2.5 bosses
- USB-C cable routes inside, exits rear bottom (11 mm port)
- Rear vent slots; antenna area stays plastic (no metal inserts
  near top edge)
- Rubber feet on base; optional steel weight plate inside base
  for tap stability

Print: PETG, 0.2 mm, 3 walls, 15% infill, bezel face-down,
shell on its back. First print = fit test: check glass pocket,
hole pattern, USB-C clearance, then adjust `fit`/params.
