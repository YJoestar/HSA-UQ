#!/usr/bin/env python3
"""Dump the structure of a gmsh 4.1 msh file: sections and line counts."""
import re, sys

path = sys.argv[1]
data = open(path).read()
sections = re.findall(r"\$(\w+)\n(.*?)\$End\1", data, re.S)
for name, body in sections:
    lines = body.splitlines()
    print(f"${name}: {len(lines)} lines, header='{lines[0] if lines else ''}'")
