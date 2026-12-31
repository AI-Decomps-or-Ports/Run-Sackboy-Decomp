#!/usr/bin/env python3
"""Looks for real mistakes in functions that don't match: calls, constants and member offsets that only one side has.

A function that differs from the original only in registers or in the order of instructions still does the same. A wrong
number, a missing call or another member doesn't, and that is easy to overlook in a long diff. This prints, for every
function that doesn't match:
  calls        functions that are called from a different number of places: (original, ours)
  original/ours only: numbers and members that appear on one side only
     1.5(3fc00000)  a constant with its bits; i12 an integer; cmp12 an integer in a comparison;
     ldr@0x18, str@.., vld@.., vst@..  a load or store at this offset from a pointer that isn't the stack
How to read it: a number that differs in the last bit is a mistake (write the calculation as the original did). Offsets
can differ because one side adds up the address first. A call that ends two branches may be there once or twice.
Nothing listed doesn't prove that the function is right: look at conditions and at the order of calls too (--calls).

usage: tools/audit.py [--calls] [regex] [objects]      build first, for example with tools/verify.py"""
import difflib
import glob
import re
import struct
import sys
from collections import Counter

import verify
from elf import Retail, demangle

POOL = re.compile(r"\[pc, #(-?0x[0-9a-f]+|-?\d+)\]")
short_names = {}


def short(name):
    if name not in short_names:
        short_names[name] = demangle([name])[0].split("(")[0]
    return short_names[name]


def as_float(word):
    return struct.unpack("<f", struct.pack("<I", word))[0]


def readable(code, constant, call):
    """The function as text; constant(offset) tells what lies in the literal pool, call(offset, target) names a call."""
    rows = [(i, next(verify.md.disasm(code[i:i + 4], i), None)) for i in range(0, len(code), 4)]
    rows = [(i, q) for i, q in rows if q]
    pool = set()
    for i, q in rows:
        k = POOL.search(q.op_str)
        if k:
            place = i + 8 + int(k.group(1), 0)
            pool |= {place, place + 4} if q.op_str[0] == "d" else {place}
    out = []
    for i, q in rows:
        if i in pool:
            continue
        text, k = q.op_str, POOL.search(q.op_str)
        if k:
            text = text.split("[")[0] + constant(i + 8 + int(k.group(1), 0))
        elif q.mnemonic[0] == "b" and text.startswith("#") and q.mnemonic[:3] not in ("bic", "bfc"):
            text = call(i, int(text[1:], 16)) or "@label"
        out.append(q.mnemonic + " " + text)
    return out


def number(word):
    return "{%x}" % word


def original_text(retail, address, size):
    def constant(place):
        word = retail.word(address + place)
        distance = word - (1 << 32) if word >> 31 else word
        entry = retail.got_names.get(retail.got + distance) if 0 <= distance < 0x3000 else None
        if entry:
            return "&" + short(entry)
        # The distance to the global offset table, or from there to private data: an address, not a number.
        if 0x50000 < word < 0x240000 or word >> 20 == 0xFFF and retail.offset(retail.got + distance):
            return "&"
        if 0 <= distance < 0x40000 and as_float(word) < 1e-30 and word > 0x3000:
            return "&"
        return number(word)

    def call(_, target):
        return None if 0 <= target < size else short(retail.target((address + target) & 0xFFFFFFFF))
    return readable(retail.bytes(address, size), constant, call)


def our_text(obj, section, start, size):
    code, relocations = obj.data[section][start:start + size], obj.relocs.get(section, {})

    def constant(place):
        kind, symbol = relocations.get(start + place, (None, None))
        if kind is None:
            return number(struct.unpack_from("<I", code, place)[0])
        return "&" + short(symbol.name) if kind == 26 else "&"

    def call(place, _):
        symbol = relocations.get(start + place, (None, None))[1]
        return short(symbol.name) if symbol else None
    return readable(code, constant, call)


def is_call(line):
    name, _, target = line.partition(" ")
    return name[0] == "b" and name[:3] not in ("bic", "bfc", "bfi") and not name.startswith("bx") and target != "@label" \
        and not target.startswith("r")


def features(text):
    """Counts the calls, and the numbers and member offsets."""
    calls, found, low = Counter(), Counter(), {}
    for line in text:
        name, _, rest = line.partition(" ")
        if is_call(line):
            calls[rest] += 1
            continue
        k = re.search(r"\{([0-9a-f]+)\}", rest)
        if k:
            found["f" + k.group(1).zfill(8)] += 1
            continue
        k = re.match(r"(\S+), #(-?[\dx.a-fe+-]+)$", rest)
        if k and name.startswith("vmov"):
            try:
                found["f%08x" % struct.unpack("<I", struct.pack("<f", float(k.group(2))))[0]] += 1
            except ValueError:
                pass
        elif k and name.startswith("movw"):
            low[k.group(1)] = int(k.group(2), 0)
            found["i%x" % low[k.group(1)]] += 1
        elif k and name.startswith("movt") and k.group(1) in low:
            half = low[k.group(1)]
            found["i%x" % half] -= 1
            found["f%08x" % (int(k.group(2), 0) << 16 | half)] += 1
        elif k and name.startswith("mvn"):
            found["f%08x" % (~int(k.group(2), 0) & 0xFFFFFFFF)] += 1
        elif k and name.startswith("mov"):
            value = int(k.group(2), 0)
            found[("f%08x" if value > 0xFFFF else "i%x") % value] += 1
        elif k and name[:3] in ("cmp", "cmn"):
            found[name[:3] + k.group(2)] += 1
        else:
            k = re.search(r"\[(\w+), #(0x[0-9a-f]+|\d+)\]", rest)
            if k and k.group(1) != "sp":
                found[name[:3] + "@" + k.group(2)] += 1
    return calls, found


def shown(item):
    if item[0] == "f":
        word = int(item[1:], 16)
        return "%g(%s)" % (as_float(word), item[1:])
    return item


def only(first, second):
    return " ".join(shown(x) for x in sorted(first) if first[x] > 0 and second.get(x, 0) <= 0)


def main():
    args = sys.argv[1:]
    order = "--calls" in args
    if order:
        args.remove("--calls")
    pattern, paths = args[0] if args else "", args[1:] or sorted(glob.glob("build/*.o"))
    retail, game, results = verify.verify(paths)
    for address, (why, obj, (_, section, start, size)) in sorted(results.items()):
        if not why or not re.search(pattern, game[address][2]):
            continue
        theirs = original_text(retail, address, game[address][0])
        mine = our_text(obj, section, start, size)
        (calls1, found1), (calls2, found2) = features(theirs), features(mine)
        print("\n== %x %s: original %d bytes, ours %d" % (address, game[address][2][:90], game[address][0], size))
        for name in sorted(set(calls1) | set(calls2)):
            if calls1[name] != calls2[name]:
                print("  calls %s (%d, %d)" % (name, calls1[name], calls2[name]))
        print("  original only:", only(found1, found2))
        print("  ours only:    ", only(found2, found1))
        if order:
            a, b = ([x.partition(" ")[2] for x in text if is_call(x)] for text in (theirs, mine))
            print("\n".join("  " + x for x in list(difflib.unified_diff(a, b, lineterm="", n=1))[2:]))


if __name__ == "__main__":
    main()
