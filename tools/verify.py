#!/usr/bin/env python3
"""Compares every rebuilt function with the retail one, instruction by instruction.

A function matches only if
  * it has the same size,
  * every instruction word is identical, except the address field of calls, where the *named* target must be the same,
  * every constant in its literal pool is identical, and every pool entry that refers to a symbol, a string or a
    static variable refers to the same one in the retail library.
usage: tools/verify.py [--diff regex] [--no-build]"""
import glob
import json
import re
import struct
import sys

from capstone import CS_ARCH_ARM, CS_MODE_ARM, Cs
from elftools.elf.elffile import ELFFile

import build
from elf import Retail, demangle

CALLS = {1, 28, 29}                # R_ARM_PC24, CALL, JUMP24 (and PLT32 below)
CALLS.add(27)
md = Cs(CS_ARCH_ARM, CS_MODE_ARM)
md.skipdata = True


class Obj:
    def __init__(self, path):
        self.path, self.elf = path, ELFFile(open(path, "rb"))
        self.syms = list(self.elf.get_section_by_name(".symtab").iter_symbols())
        self.relocs, self.data = {}, {}
        for i, s in enumerate(self.elf.iter_sections()):
            self.data[i] = s.data() if s["sh_type"] != "SHT_NOBITS" else b"\0" * s["sh_size"]
            if s["sh_type"] == "SHT_REL":
                self.relocs[s["sh_info"]] = {r["r_offset"]: (r["r_info_type"], self.syms[r["r_info_sym"]])
                                             for r in s.iter_relocations()}

    def functions(self):
        for s in self.syms:
            if s["st_info"]["type"] == "STT_FUNC" and isinstance(s["st_shndx"], int) and s["st_size"]:
                yield s.name, s["st_shndx"], s["st_value"], s["st_size"]


def sym_text(obj, sym, addend):
    """Bytes a relocated local reference points to, for comparing strings and constant tables."""
    if not isinstance(sym["st_shndx"], int):
        return None
    return obj.data[sym["st_shndx"]][sym["st_value"] + addend:]


def compare(retail, obj, name, sec, start, size, statics):
    """None if the function matches, otherwise the reason."""
    addr, want = retail.funcs[name]
    if size != want:
        return "size %d, retail %d" % (size, want)
    code, rel = obj.data[sec][start:start + size], obj.relocs.get(sec, {})
    pending = {}
    for i in range(0, size, 4):
        mine, theirs = struct.unpack_from("<I", code, i)[0], retail.word(addr + i)
        if theirs is None:
            return "+0x%x is outside the original library" % i
        kind, sym = rel.get(start + i, (None, None))
        if kind is None:
            if mine != theirs:
                return "differs at +0x%x" % i
        elif kind in CALLS:
            if mine >> 24 != theirs >> 24:
                return "differs at +0x%x" % i
            off = theirs & 0xFFFFFF
            target = addr + i + 8 + 4 * (off - ((off >> 23) << 24))
            names = [retail.target(target)] + retail.names.get(target, [])
            if sym.name not in names:
                if sym["st_info"]["bind"] != "STB_LOCAL" or names[0][0] != "@":
                    return "+0x%x calls %s, retail %s" % (i, sym.name, names[0])
                if pending.setdefault(sym.name, target) != target or statics.get(sym.name, target) != target:
                    return "+0x%x static function %s is somewhere else" % (i, sym.name)
        elif kind == 25 or kind == 3 and sym.name == "_GLOBAL_OFFSET_TABLE_":  # BASE_PREL / REL32 to the GOT
            if (theirs - mine + addr + i) & 0xFFFFFFFF != retail.got:
                return "+0x%x GOT base" % i
        elif kind == 26:                                     # R_ARM_GOT_BREL
            entry = retail.got_names.get(retail.got + theirs)
            if entry is None:
                return "+0x%x not a GOT entry" % i
            if entry != sym.name:
                if entry[0] != "@" or sym["st_info"]["bind"] != "STB_LOCAL":
                    return "+0x%x uses %s, retail %s" % (i, sym.name, entry)
                if statics.setdefault(obj.path + sym.name, entry) != entry:
                    return "+0x%x static %s is somewhere else" % (i, sym.name)
        elif kind == 24:                                     # R_ARM_GOTOFF32: local data
            target = (retail.got + theirs) & 0xFFFFFFFF
            addend = mine - (1 << 32) if mine >> 31 else mine
            section = obj.elf.get_section(sym["st_shndx"]).name
            if section.startswith(".rodata"):
                body = sym_text(obj, sym, addend)
                n = body.index(b"\0") + 1 if ".str" in section else (sym["st_size"] or 4)
                if retail.bytes(target, n) != body[:n]:
                    return "+0x%x constant data differs: %r" % (i, body[:n][:40])
            else:
                key = obj.path + (sym.name or section)
                base = target - addend
                if statics.setdefault(key, base) != base:
                    return "+0x%x static %s is somewhere else" % (i, sym.name)
        else:
            return "+0x%x unsupported relocation %d" % (i, kind)
    statics.update(pending)
    return None


def lines(code, address):
    out = []
    for q in md.disasm(code, address):
        op = q.op_str
        if q.mnemonic[0] == "b" and op.startswith("#0x"):
            op = "%+d" % (int(op[1:], 16) - address)
        out.append(q.mnemonic + " " + op)
    return out


def verify(paths=None):
    retail = Retail("game/libRSBR.so")
    game = retail.game_functions()
    results = {}                                             # address -> (reason or None, object, symbol)
    for path in paths or sorted(glob.glob("build/*.o")):
        obj, statics = Obj(path), {}
        for name, sec, start, size in obj.functions():
            if name not in retail.funcs or retail.funcs[name][0] not in game:
                continue
            a = retail.funcs[name][0]
            why = compare(retail, obj, name, sec, start, size, statics)
            if a not in results or results[a][0]:
                results[a] = (why, obj, (name, sec, start, size))
    return retail, game, results


def main():
    args = sys.argv[1:]
    if "--no-build" in args:
        args.remove("--no-build")
    elif not build.build():
        return 1
    retail, game, results = verify()
    ok = [a for a in results if results[a][0] is None]
    if args[:1] == ["--diff"]:
        import difflib
        for a, (why, obj, (name, sec, start, size)) in sorted(results.items()):
            if why and re.search(args[1], game[a][2]):
                print("\n== %s: %s" % (game[a][2], why))
                x = lines(retail.bytes(a, game[a][0]), a)
                y = lines(obj.data[sec][start:start + size], start)
                print("\n".join(difflib.unified_diff(x, y, "retail", "rebuilt", lineterm="", n=2)))
        return 0
    total_bytes = sum(v[0] for v in game.values())
    ok_bytes = sum(game[a][0] for a in ok)
    for a in sorted(results):
        if results[a][0]:
            print("  no match  %-70s %s" % (game[a][2][:70], results[a][0]))
    print("%d of %d functions match (%.2f%%), %d of %d bytes (%.2f%%); %d written but not matching"
          % (len(ok), len(game), 100 * len(ok) / len(game), ok_bytes, total_bytes, 100 * ok_bytes / total_bytes,
             len(results) - len(ok)))
    json.dump({"functions": len(ok), "total": len(game), "bytes": ok_bytes, "total_bytes": total_bytes,
               "matched": sorted("%x" % a for a in ok),
               "nonmatching": {game[a][2]: results[a][0] for a in sorted(results) if results[a][0]}},
              open("build/report.json", "w"), indent=1)
    return 0


if __name__ == "__main__":
    sys.exit(main())
