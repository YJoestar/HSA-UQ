#!/usr/bin/env python3
"""Inspect a gmsh msh: element types, counts, nodes (correct parser)."""
import re, sys

path = sys.argv[1]
data = open(path).read()
m = re.search(r"\$Nodes\n(.*?)\$EndNodes", data, re.S)
nnodes = 0
if m:
    # first line of node block: numNodes minTag maxTag ...
    nnodes = int(m.group(1).splitlines()[0].split()[0])
m = re.search(r"\$Elements\n(.*?)\$EndElements", data, re.S)
nel = 0
types = {}
if m:
    lines = m.group(1).splitlines()
    nel = int(lines[0].split()[0])
    for line in lines[1:]:
        parts = line.split()
        if len(parts) >= 2 and parts[0].isdigit() and parts[1].isdigit():
            etype = int(parts[1])
            types[etype] = types.get(etype, 0) + 1
print(f"file: {path}")
print(f"nodes: {nnodes}, elements: {nel}")
print("element type counts (gmsh type -> count):")
for k in sorted(types):
    print(f"  type {k}: {types[k]}")
print("Gmsh type codes: 1=line,2=tri,3=quad,4=tet,5=hex,6=pris,7=pyr, 15=quad2,16=hex2(20-node)")
