#!/usr/bin/env python3
"""Compares every variable, table and vtable of the original library with ours.

verify.py compares the code; this compares the data the code works on. Start values that are only set when the library is
loaded (constructors of global objects, `Colour x = f();`) count too: both libraries are loaded into an emulator, which
runs their start-up functions, and the memory is compared afterwards. So this needs `pip install unicorn`.

What is compared:
  * every variable with a name in the original: does it exist here, is it as large, does it have the same content;
  * private variables, which have no name in the original: found through the functions that match, because those use them
    at the same place in the code.
A pointer is the same if it leads to the same named thing, or to the same text or constant.

usage: tools/verify_data.py [regex]            build first, for example with tools/verify.py
       tools/verify_data.py --linked [regex]   the finished library of scripts/link.sh instead of our objects alone
       tools/verify_data.py --show name        the original's content of one variable, as numbers"""
import glob
import json
import math
import os
import re
import struct
import subprocess
import sys

from elftools.elf.elffile import ELFFile
from unicorn import UC_ARCH_ARM, UC_HOOK_CODE, UC_MODE_ARM, Uc, UcError, arm_const as arm

import build
import verify
from elf import LIBRARY, demangle

LD = build.NDK + "/toolchains/arm-linux-androideabi-4.8/prebuilt/linux-x86_64/bin/arm-linux-androideabi-ld"
ORIGINAL, OURS = "game/libRSBR.so", "build/libours.so"

# FreeType, libjpeg, zlib and the C++ library, as far as elf.LIBRARY (which is for functions) doesn't know them.
LIBRARY_DATA = re.compile(r"^(z_|bdf_|ftc_|cff_|t1|t42_|gxv_|otv_|pcf_|pfr_|afm_|ps|sfnt_|winfnt_|autofit_|\w+_copyright$|std::"
                          r"|(vtable|typeinfo|typeinfo name) for (std::|__cxxabiv1|__gnu))")

BASE = 0x70000000                      # an address that is unlikely as a number, to tell pointers from numbers
IMPORTS, HEAP, STACK, END = 0x60000000, 0x61000000, 0x6F000000, 0x6E000000
HEAP_SIZE, STACK_SIZE = 0x1000000, 0x100000


class Library:
    """A shared library in the emulator, after its start-up functions have run."""

    def __init__(self, path):
        self.elf = ELFFile(open(path, "rb"))
        self.uc = Uc(UC_ARCH_ARM, UC_MODE_ARM)
        self.sections = [(s.name, s["sh_addr"], s["sh_size"]) for s in self.elf.iter_sections() if s["sh_addr"]]
        self.symbols, self.imports, self.problems = {}, [], []
        self.heap = HEAP
        symbols = list(self.elf.get_section_by_name(".dynsym").iter_symbols())
        for s in symbols:
            if s["st_shndx"] != "SHN_UNDEF" and s.name:
                self.symbols[s.name] = (s["st_value"], s["st_size"], s["st_info"]["type"])
        self.places = sorted((a, z, n) for n, (a, z, _) in self.symbols.items() if z)
        self.load(symbols)
        self.start()

    def load(self, symbols):
        uc = self.uc
        top = max(s["p_vaddr"] + s["p_memsz"] for s in self.elf.iter_segments() if s["p_type"] == "PT_LOAD")
        uc.mem_map(BASE, (top + 0xFFFF) & ~0xFFF)
        uc.mem_map(IMPORTS, 0x10000)
        uc.mem_map(HEAP, HEAP_SIZE)
        uc.mem_map(STACK, STACK_SIZE)
        uc.mem_map(END, 0x1000)
        for s in self.elf.iter_segments():
            if s["p_type"] == "PT_LOAD":
                uc.mem_write(BASE + s["p_vaddr"], s.data())
        for name in (".rel.dyn", ".rel.plt"):
            for r in self.elf.get_section_by_name(name).iter_relocations():
                place, kind = BASE + r["r_offset"], r["r_info_type"]
                old = struct.unpack("<I", uc.mem_read(place, 4))[0]
                if kind == 23:                               # R_ARM_RELATIVE
                    value = BASE + old
                else:                                        # R_ARM_ABS32 has a distance, GLOB_DAT and JUMP_SLOT don't
                    value = self.address(symbols[r["r_info_sym"]]) + (old if kind == 2 else 0)
                uc.mem_write(place, struct.pack("<I", value & 0xFFFFFFFF))

    def address(self, symbol):
        if symbol["st_shndx"] != "SHN_UNDEF":
            return BASE + symbol["st_value"]
        if symbol.name not in self.imports:
            self.imports.append(symbol.name)
        return IMPORTS + 16 * self.imports.index(symbol.name)

    def start(self):
        uc = self.uc
        uc.reg_write(arm.UC_ARM_REG_C1_C0_2, uc.reg_read(arm.UC_ARM_REG_C1_C0_2) | 0xF << 20)
        uc.reg_write(arm.UC_ARM_REG_FPEXC, 1 << 30)
        uc.hook_add(UC_HOOK_CODE, lambda uc, address, size, _: self.system(address), begin=IMPORTS, end=IMPORTS + 0xFFFF)
        _, table, size = next(s for s in self.sections if s[0] == ".init_array")
        for i in range(0, size, 4):
            function = self.word(table + i)
            if not function:
                continue
            uc.reg_write(arm.UC_ARM_REG_SP, STACK + STACK_SIZE - 0x100)
            uc.reg_write(arm.UC_ARM_REG_LR, END)
            try:
                uc.emu_start(function, END, count=20000000)
            except UcError as error:
                self.problems.append("start-up function %x: %s" % (function - BASE, error))

    def system(self, address):
        """Stands in for the functions of Android's own libraries that the start-up functions use."""
        uc, name = self.uc, self.imports[(address - IMPORTS) // 16]
        a, b, c = (uc.reg_read(r) for r in (arm.UC_ARM_REG_R0, arm.UC_ARM_REG_R1, arm.UC_ARM_REG_R2))
        result = 0
        if name in ("malloc", "_Znwj", "_Znaj"):
            result = self.heap
            self.heap += (a + 15) & ~15
        elif name in ("memcpy", "memmove", "__aeabi_memcpy", "__aeabi_memcpy4", "__aeabi_memmove"):
            uc.mem_write(a, bytes(uc.mem_read(b, c)))
            result = a
        elif name == "memset":
            uc.mem_write(a, bytes([b & 255]) * c)
            result = a
        elif name.startswith("__aeabi_memset"):
            uc.mem_write(a, bytes([c & 255]) * b)
        elif name.startswith("__aeabi_memclr"):
            uc.mem_write(a, bytes(b))
        elif name == "strlen":
            result = len(self.text(a - BASE))
        elif name == "tolower":
            result = a + 32 if 65 <= a <= 90 else a
        elif name == "__cxa_guard_acquire":
            result = 0 if self.bytes(a - BASE, 1)[0] else 1
        elif name == "__cxa_guard_release":
            uc.mem_write(a, b"\1")
        elif name == "clock_gettime":                        # a clock that stands still, so that both sides agree
            uc.mem_write(b, struct.pack("<II", 1000, 0))
        elif name in ("sinf", "cosf", "tanf", "sqrtf"):
            x = struct.unpack("<f", struct.pack("<I", a))[0]
            result = struct.unpack("<I", struct.pack("<f", getattr(math, name[:-1])(x)))[0]
        elif name not in ("__cxa_atexit", "__aeabi_atexit", "free", "_ZdlPv", "_ZdaPv") and not name.startswith("pthread_"):
            self.problems.append("the start-up functions call %s, which is not known here" % name)
        uc.reg_write(arm.UC_ARM_REG_R0, result)
        uc.reg_write(arm.UC_ARM_REG_PC, uc.reg_read(arm.UC_ARM_REG_LR))

    def bytes(self, address, size):
        return bytes(self.uc.mem_read(BASE + address, size))

    def word(self, address):
        return struct.unpack("<I", self.bytes(address, 4))[0]

    def text(self, address):
        out = b""
        while b"\0" not in out:
            out += self.bytes(address + len(out), 16)
        return out[:out.index(b"\0")]

    def section(self, address):
        return next((n for n, a, z in self.sections if a <= address < a + z), None)

    def meaning(self, word):
        """What a pointer leads to, in words that are the same for both libraries; None if it isn't a pointer."""
        if IMPORTS <= word < IMPORTS + 16 * len(self.imports):
            return self.imports[(word - IMPORTS) // 16]
        if HEAP <= word < self.heap:
            return "allocated memory"
        address = word - BASE
        section = self.section(address) if address >= 0 else None
        if section is None:
            return None
        for start, size, name in self.around(address):
            return "%s+%d" % (name, address - start)
        if section == ".rodata":
            return "text %r" % self.text(address)
        return "something private in " + section

    def around(self, address):
        import bisect
        i = bisect.bisect_right(self.places, (address, 1 << 32, "")) - 1
        while i >= 0 and self.places[i][0] > address - 0x100000:
            start, size, name = self.places[i]
            if start <= address < start + size:
                yield self.places[i]
                return
            if start < address - 0x2000 and size < 0x2000:
                return
            i -= 1


def link():
    """Joins our objects to a library. What is missing stays open: here it only has to be loaded, not to run."""
    done = subprocess.run([LD, "-shared", "--unresolved-symbols=ignore-all", "-o", OURS, *sorted(glob.glob("build/*.o"))],
                          capture_output=True, text=True)
    if done.returncode:
        sys.exit(done.stderr)


def differences(original, ours, first, second, size):
    """The offsets at which two variables have another content."""
    a, b = original.bytes(first, size), ours.bytes(second, size)
    out = []
    if a == b:
        return out
    whole = size & ~3 if first % 4 == 0 else 0
    for i in range(0, whole, 4):
        if a[i:i + 4] != b[i:i + 4]:
            x, y = (struct.unpack_from("<I", t, i)[0] for t in (a, b))
            p, q = original.meaning(x), ours.meaning(y)
            if p is None or p != q:
                out.append((i, p or number(x), q or number(y)))
    out += [(i, a[i], b[i]) for i in range(whole, size) if a[i] != b[i]]
    return out


def number(word):
    value = struct.unpack("<f", struct.pack("<I", word))[0]
    return "0x%x (%g)" % (word, value) if 1e-6 < abs(value) < 1e9 else "0x%x (%d)" % (word, word)


def private_variables(retail, results):
    """Variables without a name in the original: (object, name, section, start, size) -> address in the original."""
    places = {}
    for address, (why, obj, (_, section, start, size)) in results.items():
        if why:
            continue
        for place, (kind, symbol) in obj.relocs.get(section, {}).items():
            if not start <= place < start + size or symbol["st_info"]["bind"] != "STB_LOCAL":
                continue
            theirs = retail.word(address + place - start)
            distance = struct.unpack_from("<I", obj.data[section], place)[0]
            if kind == 24:                                   # R_ARM_GOTOFF32
                target = (retail.got + theirs - distance) & 0xFFFFFFFF
            elif kind == 26:                                 # R_ARM_GOT_BREL
                target = int(retail.got_names[retail.got + theirs][1:], 16)
            else:
                continue
            places[obj.path, symbol["st_shndx"], symbol["st_value"]] = (obj, target)
    out = {}
    for obj in {id(o): o for o, _ in places.values()}.values():
        for s in obj.syms:
            where = (obj.path, s["st_shndx"], s["st_value"])
            if s["st_info"]["type"] == "STT_OBJECT" and s["st_info"]["bind"] == "STB_LOCAL" and where in places:
                out[obj.path, s.name] = (places[where][1], s["st_size"])
    return out


def our_private_addresses():
    """Where the linker put our private variables: (file, name) -> address."""
    out, file = {}, None
    for s in ELFFile(open(OURS, "rb")).get_section_by_name(".symtab").iter_symbols():
        if s["st_info"]["type"] == "STT_FILE":
            file = s.name
        elif s["st_info"]["type"] == "STT_OBJECT" and s["st_info"]["bind"] == "STB_LOCAL":
            out[os.path.basename(file or ""), s.name] = s["st_value"]
    return out


def main():
    args = sys.argv[1:]
    original = Library(ORIGINAL)
    names = [n for n, (_, z, kind) in original.symbols.items() if kind == "STT_OBJECT" and z]
    readable = dict(zip(names, demangle(names)))
    if args[:1] == ["--show"]:
        for n in names:
            if args[1] in (n, readable[n]):
                address, size, _ = original.symbols[n]
                print("%s: %d bytes at 0x%x in %s" % (readable[n], size, address, original.section(address)))
                for i in range(0, size - 3, 4):
                    w = original.word(address + i)
                    print("  +0x%-4x %s" % (i, original.meaning(w) or number(w)))
                print("  last bytes:", original.bytes(address + (size & ~3), size & 3).hex(), sep=" ") if size & 3 else None
        return
    if args[:1] == ["--linked"]:
        global OURS
        args.pop(0)
        OURS = "build/libRSBR.so"
    else:
        link()
    pattern = args[0] if args else ""
    ours = Library(OURS)
    names = [n for n in names if not LIBRARY.match(readable[n]) and not LIBRARY_DATA.match(readable[n])]
    good = 0
    report = {}
    for n in sorted(names, key=lambda n: original.symbols[n]):
        address, size, _ = original.symbols[n]
        if n not in ours.symbols:
            why = "missing (%d bytes, %s)" % (size, original.section(address))
        elif ours.symbols[n][1] != size:
            why = "has %d bytes, original %d" % (ours.symbols[n][1], size)
        else:
            found = differences(original, ours, address, ours.symbols[n][0], size)
            why = "; ".join("+0x%x is %s, original %s" % (i, y, x) for i, x, y in found[:3])
            why += " and %d more" % (len(found) - 3) if len(found) > 3 else ""
            a, b = original.section(address), ours.section(ours.symbols[n][0])
            if not why and a != b:
                why = "is in %s, original %s" % (b, a)
        if why:
            report[readable[n]] = why
        else:
            good += 1
    retail, _, results = verify.verify()
    private, places, same = private_variables(retail, results), our_private_addresses(), 0
    for (path, name), (address, size) in sorted(private.items()):
        place = places.get((os.path.basename(path)[:-2] + ".cpp", name))
        if place is None:
            continue
        found = differences(original, ours, address, place, size)
        if found:
            i, x, y = found[0]
            report["%s, private %s" % (os.path.basename(path), name)] = "+0x%x is %s, original %s (%d differences)" % (
                i, y, x, len(found))
        else:
            same += 1
    for name, why in report.items():
        if re.search(pattern, name):
            print("  %-60s %s" % (name, why))
    for library, problems in (("original", original.problems), ("ours", ours.problems)):
        for problem in dict.fromkeys(problems):
            print("  %s: %s" % (library, problem))
    print("%d of %d variables with a name are the same; %d of %d private ones" % (good, len(names), same, same + sum(
        ", private " in x for x in report)))


if __name__ == "__main__":
    main()
