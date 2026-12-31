#!/usr/bin/env python3
"""Prints the virtual functions of original classes, in order. usage: tools/vtable.py <regex over class names>"""
import re
import sys

from elf import Retail, demangle

r = Retail("game/libRSBR.so")
for a, n in sorted(r.objects.items()):
    if n.startswith("_ZTV") and re.search(sys.argv[1], demangle([n])[0]):
        print(demangle([n])[0])
        i = 8  # after the offset-to-top and type information words
        while True:
            m = r.got_names.get(a + i)
            if m is None:
                break
            print("  +%-3x %s" % (i - 8, m if m[0] == "@" else demangle([m])[0]))
            i += 4
