#!/usr/bin/env python3
"""Minimal single C3D20 element test to validate connectivity in CalculiX."""
L, H, T = 10.0, 10.0, 10.0
# 8 corner nodes + 12 edge mid nodes = 20 nodes
nodes = {}
def add(x,y,z):
    nodes[len(nodes)+1]=(x,y,z)
    return len(nodes)
# corners
c = []
for zz in (0,T):
    for yy in (0,H):
        for xx in (0,L):
            c.append(add(xx,yy,zz))
# edge mids (in C3D20 edge order)
def mid(a,b):
    x1,y1,z1=nodes[a]; x2,y2,z2=nodes[b]
    return add((x1+x2)/2,(y1+y2)/2,(z1+z2)/2)
m = [
    mid(c[0],c[1]), mid(c[1],c[2]), mid(c[2],c[3]), mid(c[3],c[0]),
    mid(c[4],c[5]), mid(c[5],c[6]), mid(c[6],c[7]), mid(c[7],c[4]),
    mid(c[0],c[4]), mid(c[1],c[5]), mid(c[2],c[6]), mid(c[3],c[7]),
]
conn = c + m
with open("minimal.inp","w") as f:
    f.write("*HEADING\nminimal c3d20 test\n*NODE\n")
    for t,(x,y,z) in sorted(nodes.items()):
        f.write("%d,%g,%g,%g\n"%(t,x,y,z))
    f.write("*ELEMENT, TYPE=C3D20\n")
    vals = [1] + conn
    for i in range(0, len(vals), 16):
        f.write(", ".join(map(str, vals[i:i+16])) + "\n")
    f.write("*ELSET, ELSET=all\n1\n")
    f.write("*MATERIAL, NAME=steel\n*ELASTIC\n210000, 0.3\n")
    f.write("*SOLID SECTION, ELSET=all, MATERIAL=steel\n")
    f.write("*BOUNDARY\n")
    # fix x=0 face (nodes c[0],c[3],c[4],c[7] = x=0 corners) all dofs
    for t in (c[0],c[3],c[4],c[7]):
        f.write("%d,1,3,0.0\n"%t)
    # prescribe ux on x=L face
    ux = 100/210000*10
    for t in (c[1],c[2],c[5],c[6]):
        f.write("%d,1,1,%g\n"%(t,ux))
    f.write("*STEP\n*STATIC\n*NODE FILE\nS\n*END STEP\n")
print("nodes",len(nodes),"conn",conn)
print("ux",ux)
