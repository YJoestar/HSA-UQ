// Minimal test: hardcoded box 200x50x10
p1 = newp; Point(p1) = {0, 0, 0, 2.0};
p2 = newp; Point(p2) = {200, 0, 0, 2.0};
p3 = newp; Point(p3) = {200, 50, 0, 2.0};
p4 = newp; Point(p4) = {0, 50, 0, 2.0};
p5 = newp; Point(p5) = {0, 0, 10, 2.0};
p6 = newp; Point(p6) = {200, 0, 10, 2.0};
p7 = newp; Point(p7) = {200, 50, 10, 2.0};
p8 = newp; Point(p8) = {0, 50, 10, 2.0};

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
newv; Volume{99} = Extrude {0, 0, 10} { Surface{s1}; };

Mesh.CharacteristicLengthMax = 2.0;
Mesh.CharacteristicLengthMin = 0.5;
Mesh.Algorithm3D = 4;
