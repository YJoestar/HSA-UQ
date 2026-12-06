// HSA-UQ welded plate geometry
// lc=2.0 fillet=0

L = 200.0;
H = 50.0;
t = 10.0;
weld_toe = 30.0;
leg = 8.0;
lc = 2.0;

Mesh.ElementOrder = 2;
Mesh.RecombineAll = 1;
Mesh.Algorithm3D = 4;
Mesh.CharacteristicLengthMax = lc;
Mesh.CharacteristicLengthMin = lc * 0.25;

// Case B: without weld fillet
Point(1) = {0, 0, 0, lc};
Point(2) = {L, 0, 0, lc};
Point(3) = {L, H, 0, lc};
Point(4) = {0, H, 0, lc};

Line(1) = {1, 2};
Line(2) = {2, 3};
Line(3) = {3, 4};
Line(4) = {4, 1};

Curve Loop(9) = {1, 2, 3, 4};
Plane Surface(10) = {9};

// Extrude along +z by t
Extrude {0, 0, t} {
  Surface{10};
  Layers{1};
  Recombine;
};
Recombine Surface = {11, 12, 13, 14, 15, 16};

// Reference points
Point(51) = {weld_toe + 0.4*t, H, t/2, lc};
Point(52) = {weld_toe + 0.9*t, H, t/2, lc};
Point(53) = {weld_toe + 1.0*t, H, t/2, lc};
Point(54) = {weld_toe + 1.4*t, H, t/2, lc};

Physical Volume(100) = {1};
Physical Point(3000) = {51, 52, 53, 54};
