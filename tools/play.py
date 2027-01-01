#!/usr/bin/env python3
"""Plays the game in an emulated phone, once with the original library and once with ours, and compares everything they do.

The whole library runs, from android_main on: it loads the real archives, draws frames and reacts to touches. Android itself is
replaced by the small functions below. Every OpenGL, sound and Java call is written down with its arguments and with a
checksum of the data it is given (textures, vertices, shaders). At the end the two lists must be equal, and so must all named
variables and the whole memory of the game.

Not real here: shaders don't run and nothing is drawn; the clock goes on by 1/60 second with every frame; the second
thread runs only while the first one waits. The archives are not part of this repository.

usage: tools/play.py folder [--frames 600] [--touch script | --touch player [--seed 1]] [--android43] [--language en] [--country US] [--size 1280x720]
                     [--friends] [--saves folder] [--poke changes] [--reached file] [--only original|ours] [--logs folder]
       tools/play.py folder --script name    a run from tools/play-scripts.txt
       tools/play.py --reached file      which functions no run with this file has reached
  folder    holds main.25.com.playstation.runsackboyrun.obb and patch.42....obb
  --touch   what the player does, by frame: "300:tap 640,360; 400:swipe 600,400 600,100; 450:drag 600,400 600,100; 500:down 10,10; 510:up; 520:back;
            530:pause; 560:resume; 600:quit" ("player" touches buttons and swipes by itself; --seed gives other games, --also adds steps of your own)
Build first with scripts/link.sh."""
import argparse
import calendar
import ctypes
import itertools
import json
import math
import os
import random
import re
import shlex
import shutil
import struct
import subprocess
import sys
import tempfile
import time
import zlib

from elftools.elf.elffile import ELFFile
from unicorn.unicorn_py3.unicorn import uclib
from unicorn import UC_ARCH_ARM, UC_HOOK_CODE, UC_MODE_ARM, Uc, UcError, arm_const as arm

import build
from elf import Retail, demangle

LIBRARIES = {"original": "game/libRSBR.so", "ours": "build/libRSBR.so"}
BASE = 0x70000000
IMPORTS, END = 0x60000000, 0x6FFFF000
HEAP, HEAP_SIZE = 0x10000000, 0x40000000
STACK, STACK_SIZE = 0x68000000, 0x200000
REGISTERS = [arm.UC_ARM_REG_R0, arm.UC_ARM_REG_R1, arm.UC_ARM_REG_R2, arm.UC_ARM_REG_R3]
PC, LR, SP = arm.UC_ARM_REG_PC, arm.UC_ARM_REG_LR, arm.UC_ARM_REG_SP
SAVED = [arm.UC_ARM_REG_R4 + i for i in range(8)] + [SP, LR] + [arm.UC_ARM_REG_D8 + i for i in range(8)]


def quick_registers(uc):
    """Reads and writes registers with less work than unicorn's own functions; every call of the game needs several."""
    box = ctypes.c_uint64()
    place, handle = ctypes.byref(box), uc._uch

    def read(register):
        box.value = 0
        uclib.uc_reg_read(handle, register, place)
        return box.value

    def write(register, value):
        box.value = value & 0xFFFFFFFFFFFFFFFF
        uclib.uc_reg_write(handle, register, place)
    uc.reg_read, uc.reg_write = read, write


# The functions that are called most run inside the emulator, which is several times faster. OpenGL calls with nothing but numbers
# go to a list in its memory, which Python reads now and then.
FAST, FAST_LIST, FAST_ROOM = 0x58000000, 0x58100000, 0x100000
FAST_SOURCE = """
typedef unsigned int u32;
typedef unsigned char u8;
#define NEXT (*(u32**)0x58080000)
#define CALL(name, id) u32 name(u32 a, u32 b, u32 c, u32 d, u32 e, u32 f) { \\
    u32* p = NEXT; p[0] = id; p[1] = a; p[2] = b; p[3] = c; p[4] = d; p[5] = e; p[6] = f; NEXT = p + 8; \\
    if (p + 8 >= (u32*)0x58200000) ((void (*)())0x60000000)(); return 0; }
void* memcpy(void* to, const void* from, u32 size) {
    u8* a = to; const u8* b = from;
    if (!(((u32)a | (u32)b) & 3)) for (; size >= 4; size -= 4, a += 4, b += 4) *(volatile u32*)a = *(const u32*)b;
    for (; size; size--) *(volatile u8*)a++ = *b++;
    return to; }
void __aeabi_memcpy(void* to, const void* from, u32 size) { memcpy(to, from, size); }
void* memset(void* to, int value, u32 size) {
    u8* a = to; u32 all = (value & 255) * 0x01010101u;
    if (!((u32)a & 3)) for (; size >= 4; size -= 4, a += 4) *(volatile u32*)a = all;
    for (; size; size--) *(volatile u8*)a++ = value;
    return to; }
void __aeabi_memset(void* to, u32 size, int value) { memset(to, value, size); }
u32 strlen(const char* text) { u32 n = 0; while (((volatile const char*)text)[n]) n++; return n; }
int strcmp(const char* a, const char* b) { while (*a && *a == *b) a++, b++; return (u8)*a < (u8)*b ? -1 : (u8)*a > (u8)*b; }
int tolower(int c) { return c >= 65 && c <= 90 ? c + 32 : c; }
float sqrtf(float x) { register float y __asm__("s0") = x; __asm__("vsqrt.f32 s0, s0" : "+w"(y)); return y; }
static double wave(double x, int quarter) {
    double turns = x * 0.63661977236758134308;
    if (!(turns < 1e9 && turns > -1e9)) return x - x;
    int n = (int)(turns < 0 ? turns - 0.5 : turns + 0.5);
    double r = x - n * 1.57079632679489661923, q = r * r;
    if ((n + quarter) & 1) r = 1 + q * (-1.0 / 2 + q * (1.0 / 24 + q * (-1.0 / 720 + q * (1.0 / 40320 + q * (-1.0 / 3628800 + q / 479001600)))));
    else r = r * (1 + q * (-1.0 / 6 + q * (1.0 / 120 + q * (-1.0 / 5040 + q * (1.0 / 362880 + q * (-1.0 / 39916800))))));
    return (n + quarter) & 2 ? -r : r; }
float sinf(float x) { return wave(x, 0); }
float cosf(float x) { return wave(x, 1); }
u32 glGetError() { return 0; }
"""


def fast_functions():
    """Compiles them; returns the code and where each function is."""
    calls = sorted(n for n in GL if GL[n] <= 6)
    source = FAST_SOURCE + "".join("CALL(%s, %d)\n" % (n, i) for i, n in enumerate(calls))
    with tempfile.TemporaryDirectory() as folder:
        path = os.path.join(folder, "fast")
        open(path + ".c", "w").write(source)
        env = dict(os.environ, LD_LIBRARY_PATH="toolchain/shim")
        flags = "-target armv7-none-linux-androideabi -mfloat-abi=softfp -mfpu=neon -marm -O2 -fno-builtin -Wno-everything".split()
        subprocess.run([build.CLANG[:-2], *flags, "-c", path + ".c", "-o", path + ".o"], check=True, env=env)
        tools = build.NDK + "/toolchains/arm-linux-androideabi-4.8/prebuilt/linux-x86_64"
        subprocess.run([tools + "/bin/arm-linux-androideabi-ld", "-Ttext=0x%x" % FAST, "-e", "0", path + ".o", "-o", path,
                        tools + "/lib/gcc/arm-linux-androideabi/4.8/armv7-a/libgcc.a", "--unresolved-symbols=ignore-all"], check=True)
        elf = ELFFile(open(path, "rb"))
        pieces = [(x["sh_addr"], x.data()) for x in elf.iter_sections() if x["sh_flags"] & 2 and x["sh_type"] == "SHT_PROGBITS"]
        places = {x.name: x["st_value"] for x in elf.get_section_by_name(".symtab").iter_symbols()
                  if x["st_info"]["type"] == "STT_FUNC" and x["st_info"]["bind"] == "STB_GLOBAL" and "aeabi_" not in x.name
                  or x.name in ("__aeabi_memcpy", "__aeabi_memset")}
    return pieces, places, calls


class Stop(Exception):
    pass


def to_float(word):
    return struct.unpack("<f", struct.pack("<I", word & 0xFFFFFFFF))[0]


def to_word(value):
    try:
        return struct.unpack("<I", struct.pack("<f", value))[0]
    except OverflowError:
        return 0x7F800000 if value > 0 else 0xFF800000


def signed(word):
    return word - (1 << 32) if word >> 31 else word


def java_functions(name):
    """The order of the functions in JNI's tables, from the header in the NDK."""
    text = open(build.NDK + "/platforms/android-16/arch-arm/usr/include/jni.h").read()
    body = re.search(r"struct %s \{(.*?)\n\};" % name, text, re.S)[1]
    body = re.sub(r"/\*.*?\*/", "", body, flags=re.S)
    return re.findall(r"void\*\s+(reserved\d)\s*;|\(\*(\w+)\)\s*\(", body)


class Phone:
    def __init__(self, path, options, list_path):
        self.options = options
        self.list, self.calls = open(list_path, "w"), 0      # everything the game asks the system to do
        self.uc = Uc(UC_ARCH_ARM, UC_MODE_ARM)
        self.elf = ELFFile(open(path, "rb"))
        self.imports, self.number = [], {}
        self.frame, self.ticks = 0, 0
        self.heap, self.free_blocks, self.sizes = HEAP + 64, {}, {}
        self.files, self.open_files = {}, {}
        if options.saves and os.path.isdir(options.saves):
            for name in os.listdir(options.saves):
                self.files["/data/save/" + name] = open(os.path.join(options.saves, name), "rb").read()
        self.java, self.methods, self.strings, self.unknown = {}, {}, {}, set()
        self.gl_names, self.shaders, self.programs = 0, {}, {}
        self.random = random.Random(1)
        self.threads, self.running, self.error, self.switch = [], None, None, False
        self.drawn, self.touched = True, {}
        self.seen, self.busy, self.own_events, self.player = {}, 0, {}, random.Random(options.seed)
        self.load()

    # The library in memory

    def load(self):
        uc, symbols = self.uc, list(self.elf.get_section_by_name(".dynsym").iter_symbols())
        top = max(s["p_vaddr"] + s["p_memsz"] for s in self.elf.iter_segments() if s["p_type"] == "PT_LOAD")
        self.top = BASE + top
        pieces, self.fast, self.fast_calls = self.options.fast
        self.stub("@flush")
        for start, size in ((FAST, FAST_LIST + FAST_ROOM - FAST), (BASE, top + 0xFFFF), (IMPORTS, 0x10000), (HEAP, HEAP_SIZE), (STACK, 2 * STACK_SIZE), (END, 0x1000)):
            uc.mem_map(start, size & ~0xFFF)
        for address, piece in pieces:
            uc.mem_write(address, piece)
        self.put(FAST + 0x80000, FAST_LIST)
        for s in self.elf.iter_segments():
            if s["p_type"] == "PT_LOAD":
                uc.mem_write(BASE + s["p_vaddr"], s.data())
        self.symbols = {s.name: (BASE + s["st_value"], s["st_size"], s["st_info"]["type"]) for s in symbols
                        if s["st_shndx"] != "SHN_UNDEF" and s.name}
        data = [n for n, s in self.symbols.items() if s[2] == "STT_OBJECT"]
        self.variables = {readable: self.symbols[n][0] for n, readable in zip(data, demangle(data))}
        self.places = sorted((a, z, n) for n, (a, z, _) in self.symbols.items() if z)
        for name in (".rel.dyn", ".rel.plt"):
            for r in self.elf.get_section_by_name(name).iter_relocations():
                place, kind = BASE + r["r_offset"], r["r_info_type"]
                old = self.word(place)
                if kind == 23:
                    value = BASE + old
                else:
                    symbol = symbols[r["r_info_sym"]]
                    known = symbol["st_shndx"] != "SHN_UNDEF"
                    value = (BASE + symbol["st_value"] if known else self.stub(symbol.name)) + (old if kind == 2 else 0)
                self.put(place, value)
        uc.reg_write(arm.UC_ARM_REG_C1_C0_2, uc.reg_read(arm.UC_ARM_REG_C1_C0_2) | 0xF << 20)
        uc.reg_write(arm.UC_ARM_REG_FPEXC, 1 << 30)
        quick_registers(uc)
        uc.hook_add(UC_HOOK_CODE, self.enter, begin=IMPORTS, end=IMPORTS + 0xFFFF)
        self.reached, self.used_hooks, hooks = set(), [], {}
        if self.options.reached:
            def arrive(uc, address, size, _):                # only once for each function
                if address in hooks:
                    self.reached.add(address)
                    self.used_hooks.append(hooks.pop(address))   # taken away when the emulator stands still
            for address in {a for a, z, kind in self.symbols.values() if kind == "STT_FUNC" and z}:
                hooks[address] = uc.hook_add(UC_HOOK_CODE, arrive, begin=address, end=address)

    def stub(self, name):
        if name in self.fast:
            return self.fast[name]
        if name not in self.number:
            self.number[name] = len(self.imports)
            self.imports.append((name, getattr(self, "do_" + name, None)))
        return IMPORTS + 8 * self.number[name]

    def word(self, address):
        return struct.unpack("<I", self.uc.mem_read(address, 4))[0]

    def put(self, address, *words):
        self.uc.mem_write(address, struct.pack("<%dI" % len(words), *[w & 0xFFFFFFFF for w in words]))

    def read(self, address, size):
        return bytes(self.uc.mem_read(address, size)) if size > 0 else b""

    def text(self, address):
        out = b""
        while True:
            step = 64 - (address + len(out)) % 64
            piece = bytes(self.uc.mem_read(address + len(out), step))
            if b"\0" in piece:
                return out + piece[:piece.index(b"\0")]
            out += piece

    def new_text(self, text):
        data = text.encode("utf-8") if isinstance(text, str) else text
        address = self.allocate(len(data) + 1)
        self.uc.mem_write(address, data + b"\0")
        return address

    def allocate(self, size):
        size = (max(size, 1) + 23) & ~15
        self.sizes_free = self.free_blocks.setdefault(size, [])
        if self.sizes_free:
            address = self.sizes_free.pop()
            self.uc.mem_write(address, bytes(size))
        else:
            address, self.heap = self.heap, self.heap + size
            if self.heap > HEAP + HEAP_SIZE:
                raise Stop("the emulated memory is full")
        self.sizes[address] = size
        return address

    def release(self, address):
        if address:
            size = self.sizes.pop(address, None)
            if size is None:
                self.write("free of a block that isn't in use")
            else:
                self.free_blocks.setdefault(size, []).append(address)

    def name_of(self, word):
        """A number for the list; addresses in the library by name, since they differ between the two."""
        if BASE <= word < self.top:
            import bisect
            i = bisect.bisect_right(self.places, (word, 1 << 32, "")) - 1
            while i >= 0 and word - self.places[i][0] < 0x100000:
                start, size, name = self.places[i]
                if start <= word < start + size:
                    return "%s+%d" % (name, word - start)
                i -= 1
            return "library"
        if IMPORTS <= word < IMPORTS + 8 * len(self.imports):
            return self.imports[(word - IMPORTS) // 8][0]
        if FAST <= word < FAST_LIST:
            return next((n for n, place in self.fast.items() if place == word), "system")
        if STACK <= word < STACK + 2 * STACK_SIZE:
            return "stack"                                   # the compiler decides where on it
        return word

    def flush(self):
        """Takes over the calls that were written down inside the emulator."""
        end = self.word(FAST + 0x80000)
        if end > FAST_LIST:
            lines = []
            for call, *arguments, _ in struct.iter_unpack("<8I", self.read(FAST_LIST, end - FAST_LIST)):
                name = self.fast_calls[call]
                if name == "glVertexAttribPointer":
                    index, size, kind, normalised, stride, place = arguments
                    lines.append("%s %d %d %d %d %d %s\n" % (name, index, size, kind, normalised & 255, stride, self.name_of(place)))
                else:
                    lines.append(" ".join([name, *map(str, arguments[:GL[name]])]) + "\n")
            self.calls += len(lines)
            self.list.writelines(lines)
            self.put(FAST + 0x80000, FAST_LIST)

    def write(self, *parts):
        self.flush()
        self.calls += 1
        self.list.write(" ".join(str(p) for p in parts) + "\n")

    # Calls

    def argument(self, i):
        if i < 4:
            return self.uc.reg_read(REGISTERS[i])
        return self.word(self.uc.reg_read(SP) + 4 * (i - 4))

    def arguments(self, count):
        return [self.argument(i) for i in range(count)]

    def enter(self, uc, address, size, _):
        name, function = self.imports[(address - IMPORTS) // 8]
        back = uc.reg_read(LR)
        try:
            if function:
                result = function()
            elif name == "@flush":
                result = self.flush()
            elif name.startswith("@java:"):
                result = self.java_call(name[6:])
            elif name.startswith("@sound:"):
                result = self.sound_call(name[7:])
            elif name[:2] == "gl" and name in GL:
                self.write(name, *self.arguments(GL[name]))
                result = 0
            else:
                raise Stop("%s is not known here" % name)
        except (Stop, UcError) as error:
            self.error = "%s: %s (called from %s)" % (name, error, self.name_of(back))
            uc.emu_stop()
            return
        if result == "jump":
            return
        if isinstance(result, tuple):                        # a double or a long
            uc.reg_write(REGISTERS[1], result[1] & 0xFFFFFFFF)
            result = result[0]
        uc.reg_write(REGISTERS[0], (result or 0) & 0xFFFFFFFF)
        uc.reg_write(PC, back)
        if self.switch:
            uc.emu_stop()

    def call(self, function, *arguments):
        """Runs a function on the first thread; the second one gets its turn whenever the first waits."""
        uc = self.uc
        uc.reg_write(SP, STACK + STACK_SIZE - 0x1000)
        for register, value in zip(REGISTERS, arguments):
            uc.reg_write(register, value)
        uc.reg_write(LR, END)
        address = function
        while True:
            self.switch = False
            try:
                uc.emu_start(address, END)
            except UcError as error:
                self.error = self.error or str(error)
            if self.error:
                here = uc.reg_read(PC)
                raise Stop("%s; at %s, called from %s" % (self.error, self.name_of(here), self.name_of(uc.reg_read(LR))))
            address = uc.reg_read(PC)
            while self.used_hooks:
                uc.hook_del(self.used_hooks.pop())
            if self.switch and self.running is None:
                first = uc.context_save()
                for thread in self.threads:
                    self.running, self.switch = thread, False
                    if thread["context"] is None:
                        uc.reg_write(SP, STACK + 2 * STACK_SIZE - 0x1000)
                        uc.reg_write(LR, END)
                        uc.reg_write(REGISTERS[0], thread["argument"])
                        thread["pc"] = thread["function"]
                    else:
                        uc.context_restore(thread["context"])
                    try:
                        uc.emu_start(thread["pc"], END)
                    except UcError as error:
                        self.error = self.error or str(error)
                    if self.error:
                        raise Stop("second thread: %s; at %s" % (self.error, self.name_of(uc.reg_read(PC))))
                    thread["context"], thread["pc"] = uc.context_save(), uc.reg_read(PC)
                self.threads = [t for t in self.threads if t["pc"] != END]
                self.running = None
                uc.context_restore(first)
                continue
            return uc.reg_read(REGISTERS[0])

    def wait(self):
        """The thread that calls this has nothing to do: the other one goes on."""
        if self.running is not None or self.threads:
            self.switch = True
        self.ticks += 1

    # Memory and text

    def do_malloc(self):
        return self.allocate(self.argument(0))
    do__Znwj = do__Znaj = do_malloc

    def do_free(self):
        self.release(self.argument(0))
    do__ZdlPv = do__ZdaPv = do_free

    def do_realloc(self):
        old, size = self.arguments(2)
        new = self.allocate(size)
        if old:
            self.uc.mem_write(new, self.read(old, min(self.sizes[old] - 8, size)))
            self.release(old)
        return new

    def do_memcpy(self):
        to, source, size = self.arguments(3)
        if size:
            self.uc.mem_write(to, self.read(source, size))
        return to
    do_memmove = do___aeabi_memcpy = do___aeabi_memmove = do___aeabi_memcpy4 = do___aeabi_memcpy8 = do_memcpy

    def do_memset(self):
        to, value, size = self.arguments(3)
        self.uc.mem_write(to, bytes([value & 255]) * size)
        return to

    def do___aeabi_memset(self):
        to, size, value = self.arguments(3)
        self.uc.mem_write(to, bytes([value & 255]) * size)

    def do_memcmp(self):
        a, b = self.read(self.argument(0), self.argument(2)), self.read(self.argument(1), self.argument(2))
        return (a > b) - (a < b)

    def do_memchr(self):
        at = self.read(self.argument(0), self.argument(2)).find(bytes([self.argument(1) & 255]))
        return self.argument(0) + at if at >= 0 else 0

    def do_strlen(self):
        return len(self.text(self.argument(0)))

    def do_strcmp(self):
        a, b = self.text(self.argument(0)), self.text(self.argument(1))
        return (a > b) - (a < b)

    def do_strncmp(self):
        n = self.argument(2)
        a, b = self.text(self.argument(0))[:n], self.text(self.argument(1))[:n]
        return (a > b) - (a < b)

    def do_strcpy(self):
        self.uc.mem_write(self.argument(0), self.text(self.argument(1)) + b"\0")
        return self.argument(0)

    def do_strncpy(self):
        n = self.argument(2)
        self.uc.mem_write(self.argument(0), self.text(self.argument(1))[:n].ljust(n, b"\0"))
        return self.argument(0)

    def do_strcat(self):
        to = self.argument(0)
        self.uc.mem_write(to + len(self.text(to)), self.text(self.argument(1)) + b"\0")
        return to

    def do_strstr(self):
        at = self.text(self.argument(0)).find(self.text(self.argument(1)))
        return self.argument(0) + at if at >= 0 else 0

    def do_strrchr(self):
        at = (self.text(self.argument(0)) + b"\0").rfind(bytes([self.argument(1) & 255]))
        return self.argument(0) + at if at >= 0 else 0

    def do_tolower(self):
        c = self.argument(0)
        return c + 32 if 65 <= c <= 90 else c

    def do_isupper(self):
        return 65 <= self.argument(0) <= 90

    def do_isspace(self):
        return self.argument(0) in (9, 10, 11, 12, 13, 32)

    def do_atoi(self):
        found = re.match(rb"\s*([+-]?\d+)", self.text(self.argument(0)))
        return int(found[1]) if found else 0
    do_atol = do_atoi

    def do_strtod(self):
        text, end = self.text(self.argument(0)), self.argument(1)
        found = re.match(rb"\s*[+-]?(\d+\.?\d*|\.\d+)([eE][+-]?\d+)?", text)
        if end:
            self.put(end, self.argument(0) + (len(found[0]) if found else 0))
        return struct.unpack("<II", struct.pack("<d", float(found[0]) if found else 0.0))

    def format(self, template, words, doubles):
        out, at = b"", 0
        for k in re.finditer(rb"%([-+ 0#]*)(\*|\d*)(?:\.(\*|\d+))?(hh|h|ll|l|z)?([diuxXcsfgeEGp%])", template):
            out += template[at:k.start()]
            at, kind = k.end(), k[5]
            if kind == b"%":
                out += b"%"
                continue
            width = str(signed(words())).encode() if k[2] == b"*" else k[2]
            precision = str(signed(words())).encode() if k[3] == b"*" else k[3]
            spec = b"%" + k[1] + width + (b"." + precision if precision is not None else b"")
            if kind in b"fgeEG":
                value = doubles()
            elif k[4] == b"ll":
                value = struct.unpack("<q" if kind in b"di" else "<Q", struct.pack("<d", doubles()))[0]
            elif kind == b"s":
                value = self.text(words())
            elif kind == b"c":
                value = bytes([words() & 255])
            else:
                value = signed(words()) if kind in b"di" else words()
                kind = {b"u": b"d", b"p": b"x", b"i": b"d"}.get(kind, kind)
            out += (spec + kind) % value
        return out + template[at:]

    def formatted(self, first):
        """The text of a printf function whose template is argument number `first`."""
        state = [first + 1]

        def word():
            state[0] += 1
            return self.argument(state[0] - 1)

        def double():
            state[0] += state[0] % 2
            state[0] += 2
            return struct.unpack("<d", struct.pack("<II", self.argument(state[0] - 2), self.argument(state[0] - 1)))[0]
        return self.format(self.text(self.argument(first)), word, double)

    def do_sprintf(self):
        text = self.formatted(1)
        self.uc.mem_write(self.argument(0), text + b"\0")
        return len(text)

    def do_snprintf(self):
        text, size = self.formatted(2), self.argument(1)
        if size:
            self.uc.mem_write(self.argument(0), text[:size - 1] + b"\0")
        return len(text)

    def do_vsprintf(self):
        state = [self.argument(2)]

        def word():
            state[0] += 4
            return self.word(state[0] - 4)

        def double():
            state[0] = (state[0] + 7 & ~7) + 8
            return struct.unpack("<d", self.read(state[0] - 8, 8))[0]
        text = self.format(self.text(self.argument(1)), word, double)
        self.uc.mem_write(self.argument(0), text + b"\0")
        return len(text)

    def do_sscanf(self):
        text, template, slot, count = self.text(self.argument(0)), self.text(self.argument(1)), 2, 0
        for piece in re.findall(rb"%(\*?)(\d*)(l?)([dixufsc])|(\s+)|([^%\s]+)", template):
            if piece[4]:
                text = text.lstrip()
                continue
            if piece[5]:
                if not text.startswith(piece[5]):
                    break
                text = text[len(piece[5]):]
                continue
            pattern = {b"d": rb"\s*([+-]?\d+)", b"i": rb"\s*([+-]?\d+)", b"u": rb"\s*(\d+)", b"x": rb"\s*(?:0x)?([0-9a-fA-F]+)",
                       b"f": rb"\s*([+-]?(?:\d+\.?\d*|\.\d+)(?:[eE][+-]?\d+)?)", b"s": rb"\s*(\S+)", b"c": rb"(.)"}[piece[3]]
            found = re.match(pattern, text)
            if not found:
                break
            value = found[1][:int(piece[1])] if piece[1] else found[1]
            text = text[found.start(1) + len(value):]
            if piece[0]:
                continue
            to = self.argument(slot)
            slot, count = slot + 1, count + 1
            if piece[3] == b"s":
                self.uc.mem_write(to, value + b"\0")
            elif piece[3] == b"c":
                self.uc.mem_write(to, value)
            elif piece[3] == b"f":
                self.uc.mem_write(to, struct.pack("<d" if piece[2] else "<f", float(value)))
            else:
                self.put(to, int(value, 16 if piece[3] == b"x" else 10))
        return count

    def do_strerror(self):
        return self.new_text("error")

    def do___android_log_print(self):
        self.write("message:", self.formatted(2))

    def do___errno(self):
        if "errno" not in self.java:
            self.java["errno"] = self.allocate(4)
        return self.java["errno"]

    def do_qsort(self):
        """Insertion sort; the comparison runs in the emulator."""
        start, count, size, compare = self.arguments(4)
        saved = self.uc.context_save()
        scratch = self.allocate(2 * size)
        items = [self.read(start + i * size, size) for i in range(count)]

        def order(a, b):
            self.uc.mem_write(scratch, a + b)
            self.uc.reg_write(REGISTERS[0], scratch)
            self.uc.reg_write(REGISTERS[1], scratch + size)
            self.uc.reg_write(LR, END)
            self.uc.emu_start(compare, END)
            return signed(self.uc.reg_read(REGISTERS[0]))
        for i in range(1, count):
            j = i
            while j and order(items[j - 1], items[j]) > 0:
                items[j - 1], items[j] = items[j], items[j - 1]
                j -= 1
        self.uc.mem_write(start, b"".join(items))
        self.release(scratch)
        self.uc.context_restore(saved)

    def do_setjmp(self):
        buffer = self.argument(0)
        self.uc.mem_write(buffer, b"".join(struct.pack("<Q", self.uc.reg_read(r)) for r in SAVED[:10]))
        self.java["jump", buffer] = [self.uc.reg_read(r) for r in SAVED]

    def do_longjmp(self):
        buffer, value = self.arguments(2)
        for register, content in zip(SAVED, self.java["jump", buffer]):
            self.uc.reg_write(register, content)
        self.uc.reg_write(REGISTERS[0], value or 1)
        self.uc.reg_write(PC, self.uc.reg_read(LR))
        return "jump"

    # Numbers

    def do_lrand48(self):
        return self.random.getrandbits(31)

    def do_sin(self):
        x = struct.unpack("<d", struct.pack("<II", *self.arguments(2)))[0]
        return struct.unpack("<II", struct.pack("<d", math.sin(x)))

    def do_difftime(self):
        return struct.unpack("<II", struct.pack("<d", float(signed(self.argument(0)) - signed(self.argument(1)))))

    # Files

    def path(self, address):
        return re.sub("/+", "/", self.text(address).decode())

    def do_fopen(self):
        path, mode = self.path(self.argument(0)), self.text(self.argument(1)).decode()
        self.write("fopen", path, mode)
        if "w" in mode:
            self.files[path] = b""
            file = {"path": path, "data": bytearray(), "at": 0, "write": True}
        else:
            real = os.path.join(self.options.folder, os.path.basename(path))
            if path in self.files:
                file = {"path": path, "data": self.files[path], "at": 0, "write": False}
            elif path.endswith(".obb") and os.path.exists(real):
                handle = open(real, "rb")
                file = {"path": path, "real": handle, "size": os.path.getsize(real), "at": 0, "write": False}
            else:
                return 0
        address = self.allocate(16)
        self.open_files[address] = file
        return address

    def size(self, file):
        return file["size"] if "size" in file else len(file["data"])

    def do_fclose(self):
        file = self.open_files.pop(self.argument(0))
        if file["write"]:
            self.files[file["path"]] = bytes(file["data"])
            self.write("saved", file["path"], len(file["data"]), "%08x" % zlib.crc32(bytes(file["data"])))
        self.release(self.argument(0))

    def do_fread(self):
        to, size, count, handle = self.arguments(4)
        file = self.open_files[handle]
        if "real" in file:
            file["real"].seek(file["at"])
            data = file["real"].read(size * count)
        else:
            data = file["data"][file["at"]:file["at"] + size * count]
        if data:
            self.uc.mem_write(to, bytes(data))
        file["at"] += len(data)
        return len(data) // size if size else 0

    def do_fwrite(self):
        source, size, count, handle = self.arguments(4)
        file = self.open_files[handle]
        file["data"][file["at"]:file["at"] + size * count] = self.read(source, size * count)
        file["at"] += size * count
        return count

    def do_fseek(self):
        file, offset, origin = self.open_files[self.argument(0)], signed(self.argument(1)), self.argument(2)
        file["at"] = offset + (0, file["at"], self.size(file))[origin]

    def do_ftell(self):
        return self.open_files[self.argument(0)]["at"]

    def do_fgetc(self):
        file = self.open_files[self.argument(0)]
        file["at"] += 1
        return file["data"][file["at"] - 1] if file["at"] <= self.size(file) else -1

    def do_remove(self):
        path = self.path(self.argument(0))
        self.write("remove", path)
        return 0 if self.files.pop(path, None) is not None else -1

    # Time and threads

    def now(self):
        return 5000.0 + self.frame / 60.0 + self.ticks / 100000.0

    def do_clock_gettime(self):
        now = self.now()
        self.put(self.argument(1), int(now), int((now - int(now)) * 1e9))

    def do_time(self):
        now = self.options.date + self.frame // 60
        if self.argument(0):
            self.put(self.argument(0), now)
        return now

    def do_localtime(self):
        t = time.gmtime(self.word(self.argument(0)))
        if "tm" not in self.java:
            self.java["tm"] = self.allocate(44)
        self.put(self.java["tm"], t.tm_sec, t.tm_min, t.tm_hour, t.tm_mday, t.tm_mon - 1, t.tm_year - 1900, (t.tm_wday + 1) % 7,
                 t.tm_yday - 1, 0, 0, 0)
        return self.java["tm"]

    def do_mktime(self):
        second, minute, hour, day, month, year = (signed(self.word(self.argument(0) + 4 * i)) for i in range(6))
        return calendar.timegm((year + 1900 + month // 12, month % 12 + 1, day, hour, minute, second))

    def do_usleep(self):
        self.wait()
    do_sched_yield = do_usleep

    def do_pthread_create(self):
        self.put(self.argument(0), 0x77)
        self.threads.append({"function": self.argument(2), "argument": self.argument(3), "context": None, "pc": 0})
        self.write("pthread_create", self.name_of(self.argument(2)))

    def do_sem_init(self):
        self.put(self.argument(0), self.argument(2))

    def do_sem_post(self):
        self.put(self.argument(0), self.word(self.argument(0)) + 1)

    def do_sem_wait(self):
        value = self.word(self.argument(0))
        if not value:
            raise Stop("waits for a semaphore that nobody will raise")
        self.put(self.argument(0), value - 1)

    def do_sem_trywait(self):
        value = self.word(self.argument(0))
        if not value:
            return -1
        self.put(self.argument(0), value - 1)

    def do_nothing(self):
        return 0
    for name in """pthread_mutex_init pthread_mutex_destroy pthread_mutex_lock pthread_mutex_unlock pthread_setschedparam
        pthread_attr_init pthread_attr_setdetachstate pthread_cond_init pthread_cond_destroy pthread_cond_broadcast __cxa_atexit
        __aeabi_atexit __cxa_finalize __cxa_guard_release fflush fputs fprintf fputc putc AConfiguration_delete
        pthread_key_create pthread_key_delete pthread_setspecific pthread_getspecific AConfiguration_fromAssetManager eglDestroyContext eglDestroySurface eglTerminate""".split():
        locals()["do_" + name] = do_nothing

    def do___cxa_guard_acquire(self):
        guard = self.argument(0)
        if self.read(guard, 1)[0]:
            return 0
        self.uc.mem_write(guard, b"\1")
        return 1

    def do___cxa_guard_release(self):
        self.uc.mem_write(self.argument(0), b"\1")

    # Android

    def do_AConfiguration_new(self):
        return self.allocate(4)

    def do_AConfiguration_getLanguage(self):
        self.uc.mem_write(self.argument(1), self.options.language.encode()[:2])

    def do_AConfiguration_getCountry(self):
        self.uc.mem_write(self.argument(1), self.options.country.encode()[:2].ljust(2, b"\0"))

    def do_ANativeWindow_setBuffersGeometry(self):
        self.write("ANativeWindow_setBuffersGeometry", *self.arguments(4)[1:])

    def do_ALooper_pollAll(self):
        """One event after the other, and then -1: the game draws a frame."""
        self.wait()
        if not self.events and not self.drawn:               # it doesn't draw, for example in the background: time goes on
            self.next_frame()
        self.drawn = False
        if self.events:
            kind, value = self.events.pop(0)
            self.event = value
            if kind == "command":
                self.put(self.app + 0x24, 0x7777 if value != 2 else 0)
                if value in (11, 13):                        # APP_CMD_RESUME and APP_CMD_PAUSE stay as the activity's state
                    self.put(self.app + 0x38, value)
            elif kind == "quit":
                self.put(self.app + 0x3C, 1)
            elif kind == "java":
                pass
            self.put(self.argument(3), self.sources[kind])
            return 1
        return -1

    def do_process_command(self):
        """The glue code would call this for the event; it calls the game's own function."""
        self.uc.reg_write(REGISTERS[1], self.event)
        self.uc.reg_write(PC, self.word(self.app + 4))
        return "jump"

    def do_process_touch(self):
        self.uc.reg_write(REGISTERS[1], 0x1234)
        self.uc.reg_write(PC, self.word(self.app + 8))
        return "jump"

    def do_process_java(self):
        self.uc.reg_write(REGISTERS[0], self.environment)
        self.uc.reg_write(REGISTERS[1], 0)
        self.uc.reg_write(PC, self.symbols["Java_com_playstation_runsackboyrun_JNI_" + self.event][0])
        return "jump"

    def do_process_nothing(self):
        return 0

    def do_AInputEvent_getType(self):
        return 2

    def do_AMotionEvent_getAction(self):
        return self.event[0]

    def do_AMotionEvent_getPointerCount(self):
        return 1

    def do_AMotionEvent_getPointerId(self):
        return 0

    def do_AMotionEvent_getX(self):
        return to_word(float(self.event[1]))

    def do_AMotionEvent_getY(self):
        return to_word(float(self.event[2]))

    # The screen

    def do_eglGetDisplay(self):
        return 1

    def do_eglInitialize(self):
        return 1

    def do_eglChooseConfig(self):
        attributes, at = [], self.argument(1)
        while self.word(at) != 0x3038:
            attributes += [self.word(at), self.word(at + 4)]
            at += 8
        self.write("eglChooseConfig", *attributes)
        self.put(self.argument(2), 5)
        self.put(self.argument(4), 1)
        return 1

    def do_eglGetConfigAttrib(self):
        self.put(self.argument(3), 4)
        return 1

    def do_eglCreateWindowSurface(self):
        return 6

    def do_eglCreateContext(self):
        self.write("eglCreateContext", self.word(self.argument(3) + 4))
        return 7

    def do_eglMakeCurrent(self):
        self.write("eglMakeCurrent", *self.arguments(4))
        return 1

    def do_eglQuerySurface(self):
        self.put(self.argument(3), self.options.width if self.argument(2) == 0x3057 else self.options.height)
        return 1

    def do_eglSwapBuffers(self):
        self.drawn = True
        self.next_frame()
        return 1

    def next_frame(self):
        self.frame += 1
        place = self.where()
        self.write("=== frame %d %s" % (self.frame, place))
        self.seen[place] = self.seen.get(place, 0) + 1
        if place == "Game - -":
            place = "running through theme %s" % self.theme()
            self.seen[place] = self.seen.get(place, 0) + 1
        for place, size, value in self.options.pokes.get(self.frame, []):
            name, _, distance = place.partition("+")
            self.uc.mem_write(self.variables[name] + int(distance or "0", 0), value.to_bytes(size, "little"))
        self.events += self.plan(self.frame)                 # the game may draw while it still has events
        if self.options.progress and self.frame % 60 == 0:
            print("  frame %d, %d calls, %d MB" % (self.frame, self.calls, (self.heap - HEAP) >> 20), file=sys.stderr, flush=True)

    def where(self):
        """The screen and the page in each layer, by the names of their classes."""
        out = []
        layers = self.symbols["_ZN4Menu8g_layersE"][0]
        for pointer in (self.symbols["_ZN7AppMain16g_pCurrentScreenE"][0], layers + 0x80, layers + 140 + 0x80):
            thing = self.word(pointer)
            name = str(self.name_of(self.word(thing))) if thing else "-"
            out.append(re.sub(r"^_ZTV(N4Menu)?\d+|E?\+8$", "", name))
        return " ".join(out)

    def theme(self):
        """The theme that the player is running through, by its number in Config/PrefabQueue."""
        game = self.word(self.symbols["_ZN7AppMain7g_pGameE"][0])
        world = self.word(game + 0x3B0) if game else 0
        return signed(self.word(world + 0xC8)) if world else "none"

    def buttons(self):
        """Where the things are that can be touched on the page in front. Offsets as in include/Menu.h."""
        layers = self.symbols["_ZN4Menu8g_layersE"][0]
        page = self.word(layers + 140 + 0x80) or self.word(layers + 0x80)
        scale = 1.0 / to_float(self.word(self.symbols["_ZN7AppMain18g_resolutionScalarE"][0]))
        out, widget = [], self.word(page + 0xC) if page else 0
        while widget:
            flags = self.word(widget)
            low_x, low_y, high_x, high_y = struct.unpack("<4f", self.read(widget + 0x70, 16))
            x, y = (low_x + high_x) / 2, (low_y + high_y) / 2
            if flags & 1 << 9:                               # in a slider
                slide = struct.unpack("<2f", self.read(self.word(widget + 0x120) + 0x1C, 8))
                x, y = x + slide[0], y + slide[1]
            x, y = x * scale, y * scale
            if flags & 0x30 == 0x30 and flags & 0x401 and 0 <= x < self.options.width and 0 <= y < self.options.height:
                out.append((int(x), int(y), widget))
            widget = self.word(widget + 0x11C)
        return out

    def play(self, frame):
        """--touch player: mostly touches something that can be touched, sometimes anything else.
        --touch runner: the same until the run begins, and then it only jumps, dashes and ducks."""
        if frame < self.options.first or frame < self.busy:
            return
        if self.options.touch == "runner" and self.where() in ("Game - -", "Game MissionOverlay -", "Game InGameTutorial -"):
            x, y = self.player.randrange(300, 900), self.options.height // 2
            move = self.player.choice(((0, -250), (0, -250), (0, -250), (0, 250), (250, 0)))
            self.busy = frame + self.player.choice((14, 25, 40))
            for at, events in read_steps("%d:swipe %d,%d %d,%d" % (frame, x, y, x + move[0], y + move[1])).items():
                self.own_events.setdefault(at, []).extend(events)
            return
        r, buttons = self.player, self.buttons()
        chance = r.random()
        x, y = r.randrange(self.options.width), r.randrange(self.options.height)
        if buttons and chance < 0.7:
            least = min(self.touched.get(b[2], 0) for b in buttons)   # what it has touched least so far: so it gets everywhere
            x, y, widget = r.choice([b for b in buttons if self.touched.get(b[2], 0) == least])
            self.touched[widget] = least + 1
            steps = "%d:tap %d,%d" % (frame, x, y)
        elif chance < 0.94:
            move = r.choice(((300, 0), (-300, 0), (0, 300), (0, -300), (0, -300)))
            steps = "%d:swipe %d,%d %d,%d" % (frame, x, y, x + move[0], y + move[1])
        elif chance < 0.97:
            steps = "%d:back" % frame
        else:
            steps = "%d:tap %d,%d" % (frame, x, y)
        self.busy = frame + r.choice((14, 25, 40, 70))
        for at, events in read_steps(steps).items():
            self.own_events.setdefault(at, []).extend(events)

    def plan(self, frame):
        if self.options.touch in ("player", "runner"):
            self.play(frame)
            return self.own_events.pop(frame, []) + self.options.events.get(frame, [])
        return list(self.options.events.get(frame, []))

    # OpenGL ES

    def do_glGetString(self):
        text = {0x1F02: "OpenGL ES 3.0" if self.options.android43 else "OpenGL ES 2.0", 0x1F03: self.options.extensions,
                0x1F00: "Emulator", 0x1F01: "Emulator"}[self.argument(0)]
        return self.java.setdefault(("gl", text), 0) or self.java.update({("gl", text): self.new_text(text)}) or self.java["gl", text]

    def do_glGetError(self):
        return 0

    def do_glCheckFramebufferStatus(self):
        return 0x8CD5

    def generate(self, name):
        count, to = self.arguments(2)
        for i in range(count):
            self.gl_names += 1
            self.put(to + 4 * i, self.gl_names)
        self.write(name, count, self.gl_names)

    def do_glGenBuffers(self):
        self.generate("glGenBuffers")

    def do_glGenTextures(self):
        self.generate("glGenTextures")

    def do_glGenFramebuffers(self):
        self.generate("glGenFramebuffers")

    def delete(self, name):
        count, names = self.arguments(2)
        self.write(name, *[self.word(names + 4 * i) for i in range(count)])

    def do_glDeleteBuffers(self):
        self.delete("glDeleteBuffers")

    def do_glDeleteTextures(self):
        self.delete("glDeleteTextures")

    def do_glDeleteFramebuffers(self):
        self.delete("glDeleteFramebuffers")

    def data(self, address, size):
        if not address:
            return "none"
        return "%d:%08x" % (size, zlib.crc32(self.read(address, size)))

    def do_glBufferData(self):
        target, size, data, usage = self.arguments(4)
        self.write("glBufferData", target, usage, size, self.data(data, size))

    def do_glBufferSubData(self):
        target, offset, size, data = self.arguments(4)
        self.write("glBufferSubData", target, offset, self.data(data, size))

    def picture(self, name, first, width, height, kind, format_, data):
        bytes_ = {0x1908: 4, 0x1907: 3, 0x1909: 1, 0x1906: 1, 0x190A: 2, 0x1902: 4, 0x80E1: 4}.get(format_, 4)
        bytes_ = {0x8033: 2, 0x8034: 2, 0x8363: 2, 0x1403: 2, 0x1405: 4, 0x84FA: 4}.get(kind, bytes_)
        self.write(name, *first, width, height, format_, kind, self.data(data, width * height * bytes_))

    def do_glTexImage2D(self):
        target, level, inner, width, height, border, format_, kind, data = self.arguments(9)
        self.picture("glTexImage2D", (target, level, inner, border), width, height, kind, format_, data)

    def do_glTexSubImage2D(self):
        target, level, x, y, width, height, format_, kind, data = self.arguments(9)
        self.picture("glTexSubImage2D", (target, level, x, y), width, height, kind, format_, data)

    def do_glCompressedTexImage2D(self):
        target, level, format_, width, height, border, size, data = self.arguments(8)
        self.write("glCompressedTexImage2D", target, level, format_, width, height, border, self.data(data, size))

    def do_glReadPixels(self):
        x, y, width, height, format_, kind, data = self.arguments(7)
        self.write("glReadPixels", x, y, width, height, format_, kind)
        self.uc.mem_write(data, bytes(width * height * 4))

    def do_glCreateShader(self):
        self.gl_names += 1
        self.shaders[self.gl_names] = b""
        self.write("glCreateShader", self.argument(0))
        return self.gl_names

    def do_glShaderSource(self):
        shader, count, texts, lengths = self.arguments(4)
        source = b""
        for i in range(count):
            part = self.text(self.word(texts + 4 * i))
            length = signed(self.word(lengths + 4 * i)) if lengths else -1
            source += part[:length] if length >= 0 else part
        self.shaders[shader] = source
        self.write("glShaderSource", shader, len(source), "%08x" % zlib.crc32(source))

    def do_glCreateProgram(self):
        self.gl_names += 1
        self.programs[self.gl_names] = {"shaders": [], "uniforms": [], "attributes": []}
        self.write("glCreateProgram")
        return self.gl_names

    def do_glAttachShader(self):
        program, shader = self.arguments(2)
        self.programs[program]["shaders"].append(shader)
        self.write("glAttachShader", program, shader)

    def do_glLinkProgram(self):
        """Finds the inputs in the source, because there is no real compiler here. Those that are not used count as well."""
        program = self.programs[self.argument(0)]
        source = b"\n".join(self.shaders[s] for s in program["shaders"])
        source = re.sub(rb"/\*.*?\*/|//[^\n]*", b"", source, flags=re.S).decode("latin1")
        precision = r"(?:lowp|mediump|highp)?\s*"
        kinds = {"float": 0x1406, "vec2": 0x8B50, "vec3": 0x8B51, "vec4": 0x8B52, "mat4": 0x8B5C, "mat3": 0x8B5B, "sampler2D": 0x8B5E,
                 "samplerCube": 0x8B60, "int": 0x1404, "sampler2DShadow": 0x8B62}
        for kind, name, size in re.findall(r"uniform\s+" + precision + r"(\w+)\s+(\w+)\s*(?:\[\s*(\d+)\s*\])?\s*;", source):
            if name not in [u[0] for u in program["uniforms"]]:
                program["uniforms"].append((name, kinds.get(kind, 0x1406), int(size or 1)))
        for name in re.findall(r"attribute\s+" + precision + r"\w+\s+(\w+)\s*;", source):
            if name not in program["attributes"]:
                program["attributes"].append(name)
        self.write("glLinkProgram", self.argument(0))

    def do_glGetShaderiv(self):
        self.put(self.argument(2), 1 if self.argument(1) == 0x8B81 else 0)

    def do_glGetProgramiv(self):
        program, what = self.programs[self.argument(0)], self.argument(1)
        self.put(self.argument(2), {0x8B82: 1, 0x8B86: len(program["uniforms"]), 0x8B89: len(program["attributes"]),
                                    0x8B87: 64, 0x8B8A: 64}.get(what, 0))

    def do_glGetShaderInfoLog(self):
        self.uc.mem_write(self.argument(3), b"\0")
    do_glGetProgramInfoLog = do_glGetShaderInfoLog

    def do_glGetActiveUniform(self):
        program, index, room, length, size, kind, name = self.arguments(7)
        text, type_, count = self.programs[program]["uniforms"][index]
        text = text.encode()[:max(room - 1, 0)]
        for place, value in ((length, len(text)), (size, count), (kind, type_)):
            if place:
                self.put(place, value)
        self.uc.mem_write(name, text + b"\0")

    def do_glGetUniformLocation(self):
        name = self.text(self.argument(1)).decode()
        names = [u[0] for u in self.programs[self.argument(0)]["uniforms"]]
        return names.index(name) if name in names else -1

    def do_glGetAttribLocation(self):
        name = self.text(self.argument(1)).decode()
        names = self.programs[self.argument(0)]["attributes"]
        return names.index(name) if name in names else -1

    def numbers(self, name, each):
        place, count, values = self.arguments(3)
        self.write(name, signed(place), count, *["%.9g" % to_float(w) for w in struct.unpack(
            "<%dI" % (each * count), self.read(values, 4 * each * count))])

    def do_glUniform1fv(self):
        self.numbers("glUniform1fv", 1)

    def do_glUniform2fv(self):
        self.numbers("glUniform2fv", 2)

    def do_glUniform3fv(self):
        self.numbers("glUniform3fv", 3)

    def do_glUniform4fv(self):
        self.numbers("glUniform4fv", 4)

    def do_glUniformMatrix4fv(self):
        place, count, turned, values = self.arguments(4)
        self.write("glUniformMatrix4fv", signed(place), count, turned & 255,
                   *["%.9g" % x for x in struct.unpack("<%df" % (16 * count), self.read(values, 64 * count))])

    # Sound: every object is a table of functions that write down their call

    def sound_object(self, kind):
        table, functions = self.allocate(160), self.allocate(4)
        self.put(table, *[self.stub("@sound:%s.%d" % (kind, i)) for i in range(40)])
        self.put(functions, table)
        return functions

    def do_slCreateEngine(self):
        self.put(self.argument(0), self.sound_object("object"))

    def sound_call(self, name):
        kind, number = name.split(".")
        number = int(number)
        if kind == "object":
            if number == 3:                                  # GetInterface
                interface = self.word(self.argument(1)) if self.argument(1) else 0
                self.put(self.argument(2), self.sound_object(SOUND_INTERFACES.get(self.interface(self.argument(1)), "other")))
                return 0
            self.write("sound object", number)
            return 0
        if kind == "engine" and number in (2, 7):            # CreateAudioPlayer, CreateOutputMix
            self.put(self.argument(1), self.sound_object("object"))
            if number == 2:
                source = self.word(self.argument(2) + 4)
                self.write("sound CreateAudioPlayer", *struct.unpack("<7I", self.read(source, 28)))
            return 0
        if kind == "capabilities" and number == 1:           # QueryAvailableVoices
            self.uc.mem_write(self.argument(2), struct.pack("<h", 24))
            self.put(self.argument(3), 1)
            self.uc.mem_write(self.argument(4), struct.pack("<h", 24))
            return 0
        if kind == "play" and number == 1:                   # GetPlayState: always finished
            self.put(self.argument(1), 1)
            return 0
        if kind == "volume" and number == 2:                 # GetMaxVolumeLevel
            self.uc.mem_write(self.argument(1), struct.pack("<h", 0))
            return 0
        if kind == "rate" and number in (3, 4):              # GetCapabilitiesOfRate, GetRateRange
            if number == 4:
                self.uc.mem_write(self.argument(2), struct.pack("<h", 500))
                self.uc.mem_write(self.argument(3), struct.pack("<h", 2000))
                self.uc.mem_write(self.argument(4), struct.pack("<h", 0))
            return 0
        if kind == "queue" and number == 0:                  # Enqueue
            self.write("sound Enqueue", self.data(self.argument(1), self.argument(2)))
            return 0
        value = self.name_of(self.argument(1))
        self.write("sound", kind, number, signed(value) if isinstance(value, int) else value)
        return 0

    def interface(self, address):
        """SL_IID_... are pointers in the system's library; here each one is the address of its own stub."""
        for name in SOUND_INTERFACES:
            if name in self.number and address in (self.stub(name), self.word(self.stub(name))):
                return name
        return None

    # Java

    def java_string(self, handle):
        return self.strings.get(handle)

    def new_string(self, text):
        handle = 0x500000 + 4 * len(self.strings)
        self.strings[handle] = text
        return handle

    def java_call(self, name):
        a = self.arguments(4)
        if name == "AttachCurrentThread":
            self.put(a[1], self.environment)
            return 0
        if name in ("FindClass", "NewGlobalRef", "NewLocalRef"):
            return 0x400004 if name == "FindClass" else a[1]
        if name in ("GetMethodID", "GetStaticMethodID"):
            method = 0x600000 + 4 * len(self.methods)
            self.methods[method] = (self.text(a[2]).decode(), self.text(a[3]).decode())
            return method
        if name == "NewStringUTF":
            return self.new_string(self.text(a[1]))
        if name == "GetStringUTFChars":
            return self.new_text(self.strings.get(a[1], b""))
        if name == "ReleaseStringUTFChars":
            return self.release(a[2])
        if name == "GetArrayLength":
            return 0
        if name == "NewByteArray":
            return 0x400008
        if name == "GetIntArrayElements":
            return self.allocate(50 * 50 * 4 + 64)
        if name in ("ExceptionOccurred", "ExceptionDescribe", "ExceptionClear", "DeleteLocalRef", "DetachCurrentThread",
                    "DeleteGlobalRef", "SetByteArrayRegion", "ExceptionCheck"):
            return 0
        if name.startswith("Call") and name.endswith("MethodV"):
            return self.java_method(name, a[2], a[3])
        raise Stop("Java's %s is not known here" % name)

    def java_method(self, how, method, at):
        name, signature = self.methods[method]
        values = []
        for kind in re.findall(r"\[*(?:L[^;]*;|[A-Z])", signature[1:signature.index(")")]):
            if kind in "FDJ":
                at = at + 7 & ~7
                values.append("%.9g" % struct.unpack("<d", self.read(at, 8))[0] if kind != "J" else
                              struct.unpack("<q", self.read(at, 8))[0])
                at += 8
            else:
                word = self.word(at)
                values.append(self.strings.get(word, word) if kind == "Ljava/lang/String;" else signed(word))
                at += 4
        self.write("Java", name, *values)
        result = self.answer(name, values)
        if isinstance(result, (str, bytes)):
            result = self.new_string(result.encode() if isinstance(result, str) else result)
        if isinstance(result, float):
            result = to_word(result)
        return result

    def answer(self, name, values):
        """What Java would say. Everything that isn't here is 0, no or nothing."""
        friends = 6 if self.options.friends else 0
        if name == "facebook_GetLeaderboardName":
            return "Friend %d" % values[0]
        if name == "facebook_GetLeaderboardScore":
            return 1000 * (friends - values[0])
        if name == "facebook_GetLeaderboardID":
            return 100 + values[0]
        if name == "RenderTextWidth":
            return int(len(values[0]) * float(values[2]) / 2)
        if name == "iap_FindProduct":
            return zlib.crc32(values[0]) % 20
        if name.startswith("iap_") and self.options.buys:    # every purchase goes well
            if name in ("iap_RequestPurchase", "iap_PurchaseSucceeded"):
                return 1
        if name in ("advert_isReady", "advert_getReward"):
            return int(self.options.adverts)
        if name in ("droid_NetRequestVoucherSucceeded", "droid_PSNGetLoginState"):
            return 2 * self.options.signed_in if name == "droid_PSNGetLoginState" else int(self.options.signed_in)
        return {"getPath": "/sdcard", "getClassLoader": 0x40000C, "loadClass": 0x400010, "GetDisplayDensity": 2.0,
                "getExternalStorageDirectory": 0x400014, "droid_GetRegion": self.options.country, "iap_PurchaseAvailable": 1,
                "iap_RequestProductData": 1, "iap_ProductDataAvailable": 1, "iap_GetProductCount": 20,
                "iap_GetProductPriceString": "$0.99", "droid_CheckAndroid43": int(self.options.android43), "PlayMusic": 1,
                "IsInternetAvailableAndroid": 1, "GetServerTime": self.options.date + self.frame // 60,
                "facebook_HasConnection": int(bool(friends)), "facebook_GotLeaderboard": int(bool(friends)),
                "facebook_GetNumLeaderBoardResults": friends, "facebook_GetMyLeaderboardPosition": 3,
                "droid_NetRequestGetVoucherData": "ABCD-EFGH-JKLM" if self.options.signed_in else "", "facebook_HasPublishPermissions": 1}.get(name, 0)

    # The whole run

    def start(self):
        for i, (kind, functions) in enumerate((("environment", java_functions("JNINativeInterface")),
                                               ("machine", java_functions("JNIInvokeInterface")))):
            table = self.allocate(4 * len(functions))
            self.put(table, *[self.stub("@java:" + (a or b)) for a, b in functions])
            pointer = self.allocate(4)
            self.put(pointer, table)
            setattr(self, kind, pointer)
        for name in SOUND_INTERFACES:                        # variables of the system's library, not functions
            self.put(self.stub(name), self.stub(name) + 4)
        section = self.elf.get_section_by_name(".init_array")
        for i in range(0, section["sh_size"], 4):
            function = self.word(BASE + section["sh_addr"] + i)
            if function:
                self.call(function)
        for function, texts in (("SetFilesDir", ["/data/save", "/data/cache"]), ("SetUniqueDeviceID", ["0123456789abcdef"])):
            self.call(self.symbols["Java_com_playstation_runsackboyrun_JNI_" + function][0], self.environment, 0,
                      *[self.new_string(t.encode()) for t in texts])
        self.app, activity = self.allocate(0x100), self.allocate(0x40)
        self.put(activity, 0, self.machine, self.environment, 0x400018)
        self.put(activity + 0x20, 0x8888)
        self.put(self.app + 12, activity)
        self.sources = {}
        for kind in ("command", "touch", "java", "nothing"):
            self.sources[kind] = self.allocate(12)
            self.put(self.sources[kind], 1, self.app, self.stub("process_" + kind))
        self.sources["quit"] = self.sources["nothing"]
        self.events = [("command", 10), ("command", 11), ("command", 1), ("command", 6)]
        self.call(self.symbols["android_main"][0], self.app)

    def run(self):
        started = time.time()
        try:
            self.start()
            end = "came to its end"
        except Stop as error:
            end = str(error)
        self.write("END:", end)
        self.list.close()
        pages = ", ".join("%s: %d" % i for i in self.seen.items())
        return "%d frames, %d calls, %.0f seconds; %s\n    frames in each screen and page: %s" % (
            self.frame, self.calls, time.time() - started, end, pages)


# Functions with nothing but numbers as arguments, and how many of them
GL = {"glActiveTexture": 1, "glBindBuffer": 2, "glBindFramebuffer": 2, "glBindTexture": 2, "glBlendEquation": 1, "glBlendFunc": 2,
      "glClear": 1, "glClearColor": 4, "glColorMask": 4, "glCompileShader": 1, "glCullFace": 1, "glDeleteProgram": 1,
      "glDeleteShader": 1, "glDepthFunc": 1, "glDepthMask": 1, "glDisable": 1, "glDisableVertexAttribArray": 1, "glDrawArrays": 3,
      "glDrawElements": 4, "glEnable": 1, "glEnableVertexAttribArray": 1, "glFramebufferRenderbuffer": 4,
      "glFramebufferTexture2D": 5, "glStencilMask": 1, "glTexParameteri": 3, "glTexParameterf": 3, "glUniform1f": 2,
      "glUniform1i": 2, "glUniform3f": 4, "glUniform4f": 5, "glUseProgram": 1, "glVertexAttribPointer": 6, "glViewport": 4}
SOUND_INTERFACES = {"SL_IID_ENGINE": "engine", "SL_IID_ENGINECAPABILITIES": "capabilities", "SL_IID_PLAY": "play",
                    "SL_IID_BUFFERQUEUE": "queue", "SL_IID_VOLUME": "volume", "SL_IID_PLAYBACKRATE": "rate",
                    "SL_IID_EFFECTSEND": "effect"}


def _math(name, function):
    def do(self):
        x = to_float(self.argument(0))
        try:
            return to_word(function(x))
        except (ValueError, OverflowError):
            return 0x7FC00000
    setattr(Phone, "do_" + name, do)


for _name, _function in (("sinf", math.sin), ("cosf", math.cos), ("tanf", math.tan), ("sqrtf", math.sqrt),
                         ("log10f", math.log10), ("floorf", math.floor), ("ceilf", math.ceil)):
    _math(_name, _function)


def _math2(name, function):
    def do(self):
        try:
            return to_word(function(to_float(self.argument(0)), to_float(self.argument(1))))
        except (ValueError, OverflowError, ZeroDivisionError):
            return 0x7FC00000
    setattr(Phone, "do_" + name, do)


_math2("atan2f", math.atan2)
_math2("powf", math.pow)


def read_pokes(text):
    """--poke "300:AppMain::g_bGodMode=1; 300:AppMain::g_playerState+0x8=50000/4": frame, variable, value and its size."""
    pokes = {}
    for step in text.split(";"):
        if step.strip():
            frame, what = step.strip().split(":", 1)
            place, value = what.split("=")
            value, _, size = value.partition("/")
            pokes.setdefault(int(frame), []).append((place.strip(), int(size or 1), int(value, 0)))
    return pokes


def unreached(path):
    """Which functions of the game no run has reached so far."""
    retail = Retail(LIBRARIES["original"])
    game, seen = retail.game_functions(), set(json.load(open(path)))
    left = [a for a in sorted(game) if a not in seen]
    print("%d of %d functions of the game were reached, not these:" % (len(game) - len(left), len(game)))
    for a in left:
        print("  %06x %5d  %s" % (a, game[a][0], game[a][2]))


def read_steps(text):
    """The events by frame: ("touch", (action, x, y)), ("command", number), ("java", name) or ("quit", 0)."""
    events = {}

    def add(frame, kind, value):
        events.setdefault(frame, []).append((kind, value))
    for step in text.split(";"):
        if not step.strip():
            continue
        frame, what = step.strip().split(":", 1)
        frame, words = int(frame), what.split()
        points = [tuple(int(v) for v in w.split(",")) for w in words[1:]] if words[0] != "java" else []
        if words[0] == "tap":
            add(frame, "touch", (0, *points[0]))
            add(frame + 4, "touch", (1, *points[0]))
        elif words[0] == "swipe":
            (x0, y0), (x1, y1) = points
            add(frame, "touch", (0, x0, y0))
            for i in range(1, 7):
                add(frame + i, "touch", (2, x0 + (x1 - x0) * i // 6, y0 + (y1 - y0) * i // 6))
            add(frame + 8, "touch", (1, x1, y1))
        elif words[0] == "drag":                             # slower than a swipe, and it stops before it lets go: it moves a list
            (x0, y0), (x1, y1) = points
            add(frame, "touch", (0, x0, y0))
            for i in range(1, 25):
                add(frame + i, "touch", (2, x0 + (x1 - x0) * i // 24, y0 + (y1 - y0) * i // 24))
            add(frame + 36, "touch", (1, x1, y1))
        elif words[0] in ("down", "move"):
            add(frame, "touch", (0 if words[0] == "down" else 2, *points[0]))
        elif words[0] == "up":
            add(frame, "touch", (1, *(points[0] if points else (0, 0))))
        elif words[0] == "back":
            add(frame, "java", "Back")
        elif words[0] == "pause":                            # another app comes to the front ...
            for command in (13, 7, 2):
                add(frame, "command", command)
        elif words[0] == "resume":                           # ... and the game again
            for command in (11, 1, 6):
                add(frame, "command", command)
        elif words[0] == "java":                             # one of the functions that Java calls, without arguments
            add(frame, "java", words[1])
        elif words[0] == "quit":
            add(frame, "quit", 0)
        else:
            sys.exit("unknown step: " + step)
    return events


def compare_memory(first, second):
    """The named variables and everything the game has allocated. Addresses in the library count by name."""
    found = []

    def words(a, b, what, start):
        for i in range(0, len(a) & ~3, 4):
            if a[i:i + 4] != b[i:i + 4]:
                x, y = struct.unpack_from("<I", a, i)[0], struct.unpack_from("<I", b, i)[0]
                x, y = first.name_of(x), second.name_of(y)
                if x != y and not (isinstance(x, str) and isinstance(y, str) and "library" in (x, y)):
                    found.append("%s +0x%x: original %s, ours %s" % (what, start + i, x, y))
    names = [n for n, (_, z, kind) in first.symbols.items() if kind == "STT_OBJECT" and z and n in second.symbols
             and second.symbols[n][1] == z and "__cxxabiv1" not in n]
    readable = dict(zip(names, demangle(names)))
    for n in names:
        size = first.symbols[n][1]
        a, b = first.read(first.symbols[n][0], size), second.read(second.symbols[n][0], size)
        if a != b:
            words(a.ljust((size + 3) & ~3, b"\0"), b.ljust((size + 3) & ~3, b"\0"), readable[n], 0)
    # Bytes that nobody has set: the tips' unused text is what was on the stack, and FreeType's work space is never read again.
    found = [x for x in found if not x.startswith("AppMain::g_ToolTipManager")]
    space = first.word(first.word(first.symbols["g_ftLibrary"][0]) + 0xA4) if first.word(first.symbols["g_ftLibrary"][0]) else 0
    if first.heap != second.heap:
        found.append("they used %d and %d bytes of memory" % (first.heap - HEAP, second.heap - HEAP))
    for at in range(HEAP, min(first.heap, second.heap), 0x10000):
        a, b = first.read(at, 0x10000), second.read(at, 0x10000)
        if a != b:
            words(a, b, "memory", at - HEAP)
    found = [x for x in found if not (x.startswith("memory") and 0 <= int(x.split()[1][1:-1], 16) + HEAP - space < 0x4000)]
    return found


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("folder", nargs="?")
    parser.add_argument("--frames", type=int, default=600)
    parser.add_argument("--touch", default="")
    parser.add_argument("--first", type=int, default=200, help="when --touch player begins")
    parser.add_argument("--also", default="", help="steps to add to --touch player")
    parser.add_argument("--seed", type=int, default=1)
    parser.add_argument("--android43", action="store_true", help="a phone with OpenGL ES 3")
    parser.add_argument("--language", default="en")
    parser.add_argument("--country", default="US")
    parser.add_argument("--size", default="1280x720")
    parser.add_argument("--extensions", default="GL_EXT_shadow_samplers GL_OES_depth_texture")
    parser.add_argument("--date", type=int, default=1430000000, help="seconds since 1970; the season depends on it")
    parser.add_argument("--friends", action="store_true", help="signed in to Facebook, with six friends")
    parser.add_argument("--poke", default="", help="change variables while it runs, as in read_pokes")
    parser.add_argument("--saves", help="a folder with the save files; they are read at the start and written at the end")
    parser.add_argument("--reached", help="a file that collects which functions were reached; without a folder: list the others")
    parser.add_argument("--only", choices=list(LIBRARIES))
    parser.add_argument("--logs", help="where to put the two lists of calls (outside the repository)")
    parser.add_argument("--progress", action="store_true")
    parser.add_argument("--buys", action="store_true", help="purchases for real money go well")
    parser.add_argument("--adverts", action="store_true", help="there are video adverts, and they are watched to the end")
    parser.add_argument("--signed-in", action="store_true", help="signed in to PlayStation; the server gives vouchers")
    parser.add_argument("--script", help="a run from tools/play-scripts.txt, or all of them, one after the other")
    options = parser.parse_args()
    if options.script:
        return scripts(parser, options)
    return compare(options)


def scripts(parser, options):
    """Runs from the list. Options from the command line that aren't in the list still count."""
    result = 0
    for line in open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "play-scripts.txt")):
        words = shlex.split(line, comments=True)
        if words and options.script in (words[0], "all"):
            print("--- " + words[0], flush=True)
            run = parser.parse_args([options.folder] + words[1:], argparse.Namespace(**dict(vars(options), script=None)))
            result |= compare(run)
    return result


def compare(options):
    if not options.folder:
        return unreached(options.reached)
    options.pokes = read_pokes(options.poke)
    options.fast = fast_functions()
    options.width, options.height = (int(v) for v in options.size.split("x"))
    options.events = read_steps(options.touch if options.touch not in ("player", "runner") else options.also)
    options.events.setdefault(options.frames, []).append(("quit", 0))
    phones, lists = {}, options.logs or tempfile.mkdtemp()
    os.makedirs(lists, exist_ok=True)
    for name in [options.only] if options.only else LIBRARIES:
        phones[name] = Phone(LIBRARIES[name], options, os.path.join(lists, name + ".txt"))
        print("%s: %s" % (name, phones[name].run()), flush=True)
        if options.reached and name == "original":
            before = json.load(open(options.reached)) if os.path.exists(options.reached) else []
            json.dump(sorted(set(before) | {a - BASE for a in phones[name].reached}), open(options.reached, "w"))
    if options.saves:
        os.makedirs(options.saves, exist_ok=True)
        for path, data in phones[name].files.items():
            if path.startswith("/data/save/"):
                open(os.path.join(options.saves, os.path.basename(path)), "wb").write(data)
    if options.only:
        return 0
    first, second = phones["original"], phones["ours"]
    before, frame = [], 0
    with open(os.path.join(lists, "original.txt")) as one, open(os.path.join(lists, "ours.txt")) as two:
        for i, (a, b) in enumerate(itertools.zip_longest(one, two, fillvalue="nothing more")):
            if a != b:
                print("The calls differ from number %d on, after frame %d:" % (i, frame))
                print("   both      " + "   both      ".join(x[:300].rstrip("\n") + "\n" for x in before))
                print("   original  %s\n   ours      %s" % (a[:300].strip(), b[:300].strip()))
                return 1
            before = before[-4:] + [a]
            frame += a.startswith("===")
    if not options.logs:
        shutil.rmtree(lists)
    print("All %d calls are the same." % first.calls)
    found = compare_memory(first, second)
    print("\n".join("  " + x for x in found[:40]))
    print("%d differences in the memory at the end." % len(found) if found else "The memory at the end is the same.")
    return bool(found)


if __name__ == "__main__":
    sys.exit(main())
