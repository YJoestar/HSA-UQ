#!/usr/bin/env python3
import re, sys
path = sys.argv[1]
data = open(path).read()
m = re.search(r"\$Nodes\n(.*?)\$EndNodes", data, re.S)
if m:
    lines = m.group(1).splitlines()
    print("header:", lines[0])
    print("first 6 data lines:")
    for line in lines[1:7]:
        print("  ", line)
    print("last 6 data lines:")
    for line in lines[-6:]:
        print("  ", line)
