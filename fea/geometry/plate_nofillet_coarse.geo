// HSA-UQ welded plate mesh geometry (auto-generated)
// mesh_size=2.0 fillet=False
// plate 200.0x50.0x10.0, weld_toe=30.0, leg=8.0

p1 = newp; Point(p1) = {0, 0, 0, 2};
p2 = newp; Point(p2) = {200, 0, 0, 2};
p3 = newp; Point(p3) = {200, 50, 0, 2};
p4 = newp; Point(p4) = {0, 50, 0, 2};
p5 = newp; Point(p5) = {0, 0, 10, 2};
p6 = newp; Point(p6) = {200, 0, 10, 2};
p7 = newp; Point(p7) = {200, 50, 10, 2};
p8 = newp; Point(p8) = {0, 50, 10, 2};

l1 = newl; Line(l1) = {p1, p2};
l2 = newl; Line(l2) = {p2, p3};
l3 = newl; Line(l3) = {p3, p4};
l4 = newl; Line(l4) = {p4, p1};
l5 = newl; Line(l5) = {p5, p6};
l6 = newl; Line(l6) = {p6, p7};
l7 = newl; Line(l7) = {p7, p8};
l8 = newl; Line(l8) = {p8, p5};
l9 = newl; Line(l9) = {p1, p5};
l10 = newl; Line(l10) = {p2, p6};
l11 = newl; Line(l11) = {p3, p7};
l12 = newl; Line(l12) = {p4, p8};

s1 = news; Plane Surface(s1) = {l1, l2, l3, l4};
newv; Volume{100} = Extrude {0, 0, 10} { Surface{s1}; };

// sample reference points (top surface, z=t/2)
sp1 = newp; Point(sp1) = {34, 50, 5, 2};
sp2 = newp; Point(sp2) = {39, 50, 5, 2};
sp3 = newp; Point(sp3) = {40, 50, 5, 2};
sp4 = newp; Point(sp4) = {44, 50, 5, 2};

Mesh.CharacteristicLengthMax = 2;
Mesh.CharacteristicLengthMin = 0.5;
Mesh.Algorithm2D = 6;
Mesh.RecombineAll = 1;
Mesh.SecondOrderIncomplete = 0;
