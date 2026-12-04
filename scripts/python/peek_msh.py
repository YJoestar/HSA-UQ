#!/usr/bin/env python3
import re, sys
path = sys.argv[1]
data = open(path).read()
for sec in ("Nodes", "Elements"):
    m = re.search(rf"\${sec}\n(.*?)\$End{sec}", data, re.S)
    if not m:
        print(sec, "NOT FOUND"); continue
    lines = m.group(1).splitlines()
    print(f"=== ${sec} ===")
    print("header:", repr(lines[0]))
    print("line1:", repr(lines[1] if len(lines)>1 else ""))
    print("line2:", repr(lines[2] if len(lines)>2 else ""))
    print("line3:", repr(lines[3] if len(lines)>3 else ""))
    print("...")
