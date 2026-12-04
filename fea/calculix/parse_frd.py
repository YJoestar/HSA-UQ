#!/usr/bin/env python3
"""Parse CalculiX .frd: find STRESS at given node tags."""
import re, sys

path = sys.argv[1]
want_nodes = [int(x) for x in sys.argv[2:]]
data = open(path).read()
# Find the nodal stress section
results = {}
# .frd format: look for 'STRESS' then node blocks
# Simple approach: scan for lines like '  23442  S11=...' is complex.
# Instead print the whole STRESS section header area.
idx = data.find("STRESS")
print("STRESS found at", idx)
if idx >= 0:
    print(data[idx:idx+2000])
