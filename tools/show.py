#!/usr/bin/env python3
"""Prints original functions as assembly with call targets, globals and strings filled in.
usage: tools/show.py <regex over demangled names> [...]"""
import re
import struct
import sys

from capstone import CS_ARCH_ARM, CS_MODE_ARM, Cs

from elf import Retail, demangle

r = Retail("game/libRSBR.so")
md = Cs(CS_ARCH_ARM, CS_MODE_ARM)
md.skipdata = True
cache = {}


def nice(n):
    if n not in cache:
        cache[n] = demangle([n])[0]
    return cache[n]


def text(address):
    b = r.bytes(address, 120).split(b"\0")[0]
    return repr(b.decode("latin1")) if len(b) > 1 and all(9 <= c < 127 or c > 160 for c in b) else None


for pattern in sys.argv[1:]:
    for a, (z, m, d) in sorted(r.game_functions().items()):
        if not re.search(pattern, d):
            continue
        print("\n== %s  [%s] 0x%x size %d" % (d, m, a, z))
        code = r.bytes(a, z)
        pool = set()
        for i in md.disasm(code, a):
            k = re.search(r"\[pc, #(-?0x[0-9a-f]+|-?\d+)\]", i.op_str)
            if k and "ldr" in i.mnemonic or k and "vld" in i.mnemonic:
                for x in range(2 if re.match(r"d\d", i.op_str) else 1):
                    pool.add(i.address + 8 + int(k.group(1), 0) + 4 * x)
        for i in range(0, z, 4):
            p, w = a + i, struct.unpack_from("<I", code, i)[0]
            if p in pool:
                note = "float %g" % struct.unpack("<f", struct.pack("<I", w))[0]
                s = w - (1 << 32) if w >> 31 else w
                if (r.got + s) in r.got_names and s >= 0:
                    n = r.got_names[r.got + s]
                    note = "GOT " + (n if n[0] == "@" else nice(n))
                elif r.offset(r.got + s) or r.got + s in range(0x228010, 0x33675C):
                    note += " | GOTOFF 0x%x %s" % (r.got + s, text(r.got + s) or "")
                print("  %x  .word 0x%08x  ; %s" % (p, w, note))
                continue
            for q in md.disasm(code[i:i + 4], p):
                note = ""
                if re.match(r"b(l|x)?(eq|ne|lt|gt|le|ge|lo|hs|hi|ls|mi|pl)?$", q.mnemonic) and q.op_str.startswith("#"):
                    t = int(q.op_str[1:], 16)
                    if not a <= t < a + z:
                        n = r.target(t)
                        note = " ; " + (n if n[0] == "@" else nice(n))
                print("  %x  %s %s%s" % (p, q.mnemonic, q.op_str, note))
