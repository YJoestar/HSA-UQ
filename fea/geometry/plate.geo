// HSA-UQ Gmsh geometry: welded plate, single volume, explicit tags.
// Parameters can be overridden on the gmsh command line:
//   gmsh plate.geo -setnumber h 2.0 -setnumber fillet 1 -o plate.msh
//
// Thesis parameters:
//   Plate: L=200 x H=50 x t=10  (mm)
//   Weld toe at x=30 on top surface (y=H), mid-thickness z=5.
//   Weld leg length = 8 mm.
//   Reference sample points: x = weld_toe + 0.4t, 0.9t, 1.0t, 1.4t  (y=H, z=t/2)

if (!exists("h")) h = 2.0;
if (!exists("fillet")) fillet = 0;
if (!exists("L")) L = 200.0;
if (!exists("H")) H = 50.0;
if (!exists("t")) t = 10.0;
if (!exists("weld_toe")) weld_toe = 30.0;
if (!exists("leg")) leg = 8.0;

// ---------- Main plate corners (z=0 face) ----------
p1 = newp; Point(p1) = {0, 0, 0, h};
p2 = newp; Point(p2) = {L, 0, 0, h};
p3 = newp; Point(p3) = {L, H, 0, h};
p4 = newp; Point(p4) = {0, H, 0, h};
p5 = newp; Point(p5) = {0, 0, t, h};
p6 = newp; Point(p6) = {L, 0, t, h};
p7 = newp; Point(p7) = {L, H, t, h};
p8 = newp; Point(p8) = {0, H, t, h};

// ---------- Lines ----------
l1 = newl; Line(l1) = {p1, p2};   // bottom front
l2 = newl; Line(l2) = {p2, p3};   // right front
l3 = newl; Line(l3) = {p3, p4};   // top front
l4 = newl; Line(l4) = {p4, p1};   // left front
l5 = newl; Line(l5) = {p5, p6};   // bottom back
l6 = newl; Line(l6) = {p6, p7};   // right back
l7 = newl; Line(l7) = {p7, p8};   // top back
l8 = newl; Line(l8) = {p8, p5};   // left back
l9 = newl; Line(l9) = {p1, p5};   // left vertical front
l10 = newl; Line(l10) = {p2, p6}; // right vertical front
l11 = newl; Line(l11) = {p3, p7}; // right vertical back
l12 = newl; Line(l12) = {p4, p8}; // left vertical back

// ---------- Front face (z=0) ----------
s1 = news; Plane Surface(s1) = {l1, l2, l3, l4};

// ---------- Extrude front face along +z by t -> plate volume ----------
// Extrude returns: surface s1, new side surfaces, back surface, and volume.
// We capture the volume tag via newv.
newv;
Volume{} = Extrude {0, 0, t} {
  Surface{s1};
};
// After extrusion, the last created volume tag is the plate. Find it:
// Gmsh assigns tags sequentially; we reference via a physical group by coordinates below.

// ---------- Optional weld fillet bead on top surface ----------
if (fillet == 1) {
  // bead box corners on top face
  bp1 = newp; Point(bp1) = {weld_toe - leg/2, H, 0, h};
  bp2 = newp; Point(bp2) = {weld_toe + leg/2, H, 0, h};
  bp3 = newp; Point(bp3) = {weld_toe + leg/2, H + leg, 0, h};
  bp4 = newp; Point(bp4) = {weld_toe - leg/2, H + leg, 0, h};
  bp5 = newp; Point(bp5) = {weld_toe - leg/2, H, t, h};
  bp6 = newp; Point(bp6) = {weld_toe + leg/2, H, t, h};
  bp7 = newp; Point(bp7) = {weld_toe + leg/2, H + leg, t, h};
  bp8 = newp; Point(bp8) = {weld_toe - leg/2, H + leg, t, h};

  bl1 = newl; Line(bl1) = {bp1, bp2};
  bl2 = newl; Line(bl2) = {bp2, bp3};
  bl3 = newl; Line(bl3) = {bp3, bp4};
  bl4 = newl; Line(bl4) = {bp4, bp1};
  bl5 = newl; Line(bl5) = {bp5, bp6};
  bl6 = newl; Line(bl6) = {bp6, bp7};
  bl7 = newl; Line(bl7) = {bp7, bp8};
  bl8 = newl; Line(bl8) = {bp8, bp5};
  bl9 = newl; Line(bl9) = {bp1, bp5};
  bl10 = newl; Line(bl10) = {bp2, bp6};
  bl11 = newl; Line(bl11) = {bp3, bp7};
  bl12 = newl; Line(bl12) = {bp4, bp8};

  bs1 = news; Plane Surface(bs1) = {bl1, bl2, bl3, bl4};
  newv;
  Volume{} = Extrude {0, 0, t} { Surface{bs1}; }
  // Fuse bead with plate: fuse all volumes
  boolean = newb;
  BooleanFuse = { Volume{3, 4, 5, 6}; Delete; };
}

// ---------- Sample reference points (top surface, mid thickness z=t/2) ----------
sp1 = newp; Point(sp1) = {weld_toe + 0.4*t, H, t/2, h};
sp2 = newp; Point(sp2) = {weld_toe + 0.9*t, H, t/2, h};
sp3 = newp; Point(sp3) = {weld_toe + 1.0*t, H, t/2, h};
sp4 = newp; Point(sp4) = {weld_toe + 1.4*t, H, t/2, h};

// ---------- Physical groups (assigned by coordinate after geometry built) ---------
// These will be set in the CalculiX deck generator by scanning elements/nodes.
// Here we create named physical groups for surfaces detected by the deck generator.

// Mesh settings
Mesh.CharacteristicLengthMax = h;
Mesh.CharacteristicLengthMin = h * 0.25;
Mesh.Algorithm3D = 4;
Mesh.SecondOrderIncomplete = 0;

// Save a .geo with all variables resolved for reproducibility
