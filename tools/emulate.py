"""Runs the original function and ours in an ARM emulator (unicorn) on the same made-up memory, and compares every call with
its arguments, everything written between calls, and the result.
usage: tools/emulate.py REGEX [--runs N] [--seed S] [-v FAILURES] [options below] [build/File.o ...]
"same" proves only the part that was seen: look at "not seen" by hand, or steer the test there with --set.

Memory gets its values when it is first read: pointers, small numbers, floats, bools, depending on how the original reads it,
often numbers that the function compares with, so that many branches are taken. In half of the runs (seed 2 and 3 of every 4)
some words are four small bytes (levels, flags and counters next to each other) and some floats are as large as positions.
In these runs the texts (char* arguments, what GetLoc returns, what sprintf writes) contain characters the function looks for.
In every second run most words and results get a value that the code behind the load or the call compares them with.
The arguments of sprintf and snprintf are found with their format. When the format is made up too (a text from GetLoc), the
registers behind it and the stack words written for the call are compared: a register that holds something left over can then
be a false alarm.
--set 26dc=0,1a0=1|2.5|x : values of fields of `this` by hex offset, one of them per run (x: made up). `e0a=b1` sets one byte,
  `7c=h-1` two bytes. `dd4>90=0.0` goes through a pointer, `AppMain::GetGame>28=b0` starts from what a function returns.
  `arg3=0.0|x` is the fourth word of the arguments (`this` is the first), `@a300004=1` an address.
  `World::CollideVertical()=1.0|x` is what a function returns, `World::CollideVertical#4=0|43` what it writes to its argument 4,
  and `#4+8` 8 bytes behind that; VCALL#1+8 does it for calls through a table of virtual functions.
--one SEED --all: one run with every call printed. --havoc 15: calls change 15% of the memory. --limit: basic blocks per run.
--unmatched: only functions that tools/verify.py found not to match (it must have run before).
--strings runs the functions of std::string for real, --through REGEX others.
--cover FILE adds up the code seen by several tests. --replay FILE.pkl runs the failures of the last test again, --nth one of them,
--again 5: calls the function five times more on the same memory (for static variables that count something).
--behind 1: how many words are compared behind an address of the stack that is stored (4 if left out).
--watch 1234,5678 prints every write to these addresses."""

import sys, os, re, struct, random, glob, hashlib, math

sys.path.insert(0, "tools")
from unicorn import *
from unicorn.arm_const import *
from capstone import *
from capstone.arm import *
from elf import Retail, demangle, UNNAMED
from verify import Obj

BASE = 0x90000000
OBJ = 0x60000000
GOT = 0x60C00000
STUB = 0x60E00000
STACK = 0x7F000000
STKSZ = 0x40000
END = 0x7FF00000
ARENA = 0x10000000
retail = Retail("game/libRSBR.so")
game = retail.game_functions()
RB = {"r%d" % i: getattr(sys.modules[__name__], "UC_ARM_REG_R%d" % i) for i in range(13)}
_dm = {}


def dm(n):
    if n not in _dm:
        _dm[n] = demangle([n])[0]
    return _dm[n]


# --- return types and static methods, from our headers and sources
RET = {}
STATIC = set()
CLASSES = set()
SPACES = {"AppMain", "Resource", "Hud", "AudioFX", "Pak", "VeryRandom", "Shaders", "AsyncFile"}
for f in glob.glob("include/*.h") + glob.glob("src/*.cpp"):
    t = open(f).read()
    t = re.sub(r"//[^\n]*|/\*.*?\*/", "", t, flags=re.S)
    scopes = []
    for m in re.finditer(r"^(?:struct|class|namespace)\s+(\w+)[^;{]*\{", t, re.M):
        scopes.append((m.start(), m[1]))
        if not m[0].startswith("namespace"):
            CLASSES.add(m[1])
    for m in re.finditer(
        r"^[ \t]*((?:(?:static|virtual|inline|extern|EMIT|explicit|const|unsigned|struct)\s+)*)([\w:]+(?:<[^;(){}]*>)?)(\s*[\*&]*\s*(?:const)?\s*[\*&]*\s*)((?:\w+::)*\w+)\s*\(",
        t,
        re.M,
    ):
        q, ty, p, name = m[1], m[2], m[3].strip(), m[4]
        if ty in ("return", "else", "new", "delete", "case", "if", "while", "for"):
            continue
        short = name.split("::")[-1]
        r = ty + ("*" if "*" in p or "&" in p else "")
        if not (ty == "const"):
            RET.setdefault(short, set()).add(r)
        if "static" in q:
            STATIC.add(
                (
                    (
                        name.split("::")[-2]
                        if "::" in name
                        else next((c for a, c in reversed(scopes) if a < m.start()), "")
                    ),
                    short,
                )
            )
SRET = {"FVec2": 2, "FVec3": 3, "FVec4": 4, "Matrix44": 16, "Matrix4": 16, "AABB": 6}


def retkind(d):
    n = d.split("(")[0].split("::")[-1]
    if d.startswith("operator new"):
        return "new"
    r = RET.get(n, set())
    if len(r) > 1:
        r2 = {x for x in r if x != "void"} or r
        r = r2
    r = sorted(r)[0] if r else None
    if r is None:
        return "int"
    if r.endswith("*"):
        return "ptr"
    if r in SRET:
        return r
    if r == "bool":
        return "bool"
    if r == "float":
        return "float"
    if r == "void":
        return "void"
    if r in ("double", "u64", "s64"):
        return "long"
    return "int"


SIZES = {"FVec2": 2, "FVec3": 3, "FVec4": 4, "double": -2, "unsigned long long": -2, "long long": -2}


def params(d):
    i = d.find("(")
    if i < 0 or d.startswith("@"):
        return None
    s = d[i + 1 : d.rfind(")")]
    out = []
    dep = 0
    c = ""
    for ch in s:
        if ch in "<(":
            dep += 1
        if ch in ">)":
            dep -= 1
        if ch == "," and dep == 0:
            out.append(c.strip())
            c = ""
        else:
            c += ch
    if c.strip() and c.strip() != "void":
        out.append(c.strip())
    return out


def ismethod(d):
    q = d.split("(")[0].split("::")
    return (
        len(q) > 1
        and q[-2].split("<")[0] in (CLASSES - SPACES) | {"basic_string", "string"}
        and (q[-2].split("<")[0], q[-1]) not in STATIC
    )


POINTEE = {
    "FVec2": 8,
    "FVec3": 12,
    "FVec4": 16,
    "Matrix44": 64,
    "float": 4,
    "int": 4,
    "unsigned int": 4,
    "bool": 1,
    "unsigned short": 2,
    "short": 2,
    "char": 0,
    "UBNVec4": 4,
}
H = lambda *a: int.from_bytes(hashlib.blake2b(repr(a).encode(), digest_size=8).digest(), "little")
f2i = lambda x: struct.unpack("<I", struct.pack("<f", x))[0]


def i2f(x):
    return struct.unpack("<f", struct.pack("<I", x & 0xFFFFFFFF))[0]


_ignores = {}


def ignores_this(name):
    """True if the original function overwrites r0 before it reads it: a caller in the same file can then pass anything."""
    if name not in _ignores:
        _ignores[name] = False
        if name in retail.funcs:
            a, z = retail.funcs[name]
            for i in _dis(Cs(CS_ARCH_ARM, CS_MODE_ARM), a, min(z, 80)):
                o = i.op_str.split(", ", 1)
                if i.mnemonic[0] == "b" and i.mnemonic[:3] != "bic":
                    break
                if re.search(r"\br0\b", i.op_str):
                    _ignores[name] = (
                        o[0] == "r0"
                        and i.mnemonic in ("mov", "movw", "mvn", "add", "sub", "rsb", "ldr", "and", "orr", "lsl", "ldrb")
                        and not re.search(r"\br0\b", o[1])
                    )
                    break
    return _ignores[name]


class Stop(Exception):
    pass


LIBM = {
    "sinf": math.sin,
    "cosf": math.cos,
    "tanf": math.tan,
    "floorf": math.floor,
    "ceilf": math.ceil,
    "sqrtf": lambda x: math.sqrt(x) if x >= 0 else float("nan"),
    "fabsf": abs,
    "roundf": lambda x: math.floor(abs(x) + 0.5) * (1 if x >= 0 else -1),
}


class Plan:
    """Pool of numbers and per-instruction hints, taken from the retail code."""

    def __init__(s, a, z, extra=()):
        s.ints = [0, 1, 2, 3, -1]
        s.floats = [0.0, 1.0, 0.5, -1.0, 2.0]
        s.hint = {}
        md = Cs(CS_ARCH_ARM, CS_MODE_ARM)
        md.detail = False
        md.skipdata = True
        L = list(md.disasm(retail.bytes(a, z), a))
        s.at = {i.address: i for i in L}
        s.near = {}
        for i in L:
            m = re.match(r"cm[pn]\w*$", i.mnemonic)
            k = re.search(r"#(-?0x[0-9a-f]+|-?\d+)$", i.op_str)
            if m and k:
                v = int(k[1], 0)
                v = -v if i.mnemonic.startswith("cmn") else v
                s.ints += [v, v - 1, v + 1]
            if i.mnemonic.startswith("vmov.f32") and k is None:
                k = re.search(r"#(-?[\d.]+e[+-]\d+)$", i.op_str)
                if k:
                    v = float(k[1])
                    s.floats += [v, v * 1.01, v * 0.99]
            k = re.search(r"\[pc, #(-?0x[0-9a-f]+|-?\d+)\]", i.op_str)
            if i.mnemonic.startswith("vldr") and k and i.op_str[0] == "s":
                w = retail.word(i.address + 8 + int(k[1], 0))
                v = i2f(w)
                if abs(v) < 1e7 and v == v:
                    s.floats += [v, v * 1.01, v * 0.99]
        for n, i in enumerate(L):
            if i.mnemonic.startswith(("ldrb", "ldrsb")):
                # a byte that is counted with or used as an index is no bool
                r = i.op_str.split(",")[0]
                for j in L[n + 1 : n + 30]:
                    if j.mnemonic.startswith(("tst", "cmp", "str", "b")) or re.match(r"%s\b" % r, j.op_str):
                        if not re.search(r"\b%s\b" % r, j.op_str):
                            continue
                        k = re.search(r"#(-?0x[0-9a-f]+|-?\d+)$", j.op_str)
                        if j.mnemonic.startswith("cmp") and k and int(k[1], 0) not in (0, 1):
                            s.hint[i.address] = "bytes"
                        break
                    if re.search(r", %s\b" % r, j.op_str):
                        if j.mnemonic.startswith(("add", "sub", "rsb", "mul", "mla", "lsl", "ldr", "vmov", "uxt")):
                            s.hint[i.address] = "bytes"
                        break
                continue
            if not i.mnemonic.startswith("ldr") or i.mnemonic[3:4] in ("b", "h", "s", "d", "e"):
                continue
            r = i.op_str.split(",")[0]
            for j in L[n + 1 : n + 60]:
                o = j.op_str
                if re.search(r"\[%s\b" % r, o) or (j.mnemonic.startswith(("ldm", "stm")) and o.startswith(r)):
                    s.hint[i.address] = "ptr"
                    break
                if j.mnemonic.startswith("vmov") and re.search(r", %s$" % r, o):
                    s.hint[i.address] = "num"
                    break
                if j.mnemonic.startswith("add") and re.search(r", %s, r\d+(, lsl|$)" % r, o):
                    s.hint[i.address] = "ptr"
                    break
                if j.mnemonic.startswith("add") and re.search(r", %s, #0x[0-9a-f]{3,}" % r, o):
                    s.hint[i.address] = "ptr"
                    break
                if j.mnemonic.startswith(("cmp", "cmn")) and o.startswith(r + ", "):
                    if re.search(r"#0$", o):
                        s.hint[i.address] = "mix"
                    else:
                        s.hint[i.address] = "int"
                    break
                if (
                    j.mnemonic.startswith(("bl", "b"))
                    and r in ("r0", "r1", "r2", "r3", "ip", "lr")
                    and j.mnemonic in ("bl", "blx")
                ):
                    break
                if j.mnemonic == "str" and re.match(r"%s, \[sp" % r, o):
                    s.hint[i.address] = "spill"
                    break
                if re.match(r"%s\b" % r, o) and not j.mnemonic.startswith(("str", "cmp", "b", "v")):
                    break

    def compared(s, place, reg):
        """The numbers that the value in this register is compared with from here on."""
        if (place, reg) not in s.near:
            found = []
            todo = [(place, frozenset([reg]), None)]
            done = set()
            while todo and len(done) < 120:
                x, regs, less = todo.pop(0)
                known = {}  # registers that hold a number
                while x in s.at and (x, regs) not in done and len(done) < 120:
                    done.add((x, regs))
                    i = s.at[x]
                    m, o = i.mnemonic, i.op_str.split(", ")
                    x += 4
                    k = re.match(r"#(-?0x[0-9a-f]+|-?\d+)$", o[-1])
                    k = int(k[1], 0) if k else known.get(o[-1]) if m.startswith("cmp") else None
                    if m in ("mov", "movw"):
                        known[o[0]] = k
                    if m.startswith(("cmp", "cmn")) and len(o) == 2 and k is not None:
                        if o[0] in regs:
                            k = -k if m.startswith("cmn") else k
                            found += [k, k + 1, k - 1, k]
                        elif less and o[0] == less[0]:  # a jump table
                            found += range(less[1], less[1] + min(k, 60) + 2)
                        continue
                    if m.startswith("tst") and o[0] in regs and k is not None:
                        found += [k, 0]
                        continue
                    if m[0] == "b" and m[:3] not in ("bic", "bfc", "bfi"):
                        if m.startswith("bl") and m not in ("ble", "blt", "blo", "bls"):
                            regs = regs - {"r0", "r1", "r2", "r3", "ip", "lr"}
                        elif o[0][0] == "#":
                            todo.append((int(o[0][1:], 16), regs, less))
                            if m == "b":
                                break
                        else:
                            break
                        if not regs:
                            break
                        continue
                    if m.startswith(("str", "vstr", "stm", "push", "pop", "vcmp", "vpush", "vst")):
                        continue
                    if m == "mov" and len(o) == 2 and o[1] in regs:
                        regs = regs | {o[0]}
                    elif m == "sub" and len(o) == 3 and o[1] in regs and k is not None:
                        less = (o[0], k)
                        regs = regs - {o[0]}
                    elif o[0] in regs and len(m) < 5 and m[-2:] not in ("eq", "ne", "lt", "gt", "le", "ge", "hi", "lo"):
                        regs = regs - {o[0]}
                    if not regs and not less:
                        break
            s.near[place, reg] = found
        return s.near[place, reg]


def sometext(seed, key, plan):
    """A text with the characters that the function looks for, numbers and letters."""
    rnd = random.Random(H(seed, key, "text"))
    pool = sorted({v for v in plan.ints if 9 <= v < 256}) or [32]
    out = bytearray()
    want = rnd.choice((0, 3, 8, 30, 80, 200))
    while len(out) < want:
        k = rnd.random()
        if k < 0.35:
            out.append(rnd.choice(pool))
        elif k < 0.6:
            out += b"%d" % rnd.choice((0, 5, 12, 40, 64, 256, 1000))
        else:
            out += bytes(rnd.choice(b"abcdefghijklmnopqrstuvwxyzABCXYZ") for _ in range(rnd.choice((1, 2, 5))))
    return bytes(out)


def istext(t):
    return re.sub(r"\bconst\b", "", t).split() in (["char*"], ["char", "*"], ["unsigned", "char*"], ["unsigned", "char", "*"])


class World:
    """Values of made-up memory for one run: shared by both sides."""

    def __init__(s, seed, plan):
        s.seed = seed
        s.plan = plan
        s.mat = {}
        s.over = {}
        s.rets = {}  # what calls gave back to the original
        s.near = {}  # words and results, with the numbers they are compared with
        s.used = {}
        s.argv = None
        s.argb = set()  # which of them are bools
        s.bools = set()
        s.vals = set()

    def get(s, key, kind):
        v = s.over.get(key)
        if v is None:
            v = s.rets.get(key)
        if v is None:
            v = s.value(key, kind)
        if kind == "bool1":
            v &= 1
        s.used[key] = v
        s.vals.add(v)
        return v

    def child(s, n, plan):
        """The same memory with a few values changed."""
        c = World(s.seed, plan)
        c.mat = dict(s.mat)
        c.over = dict(s.used)
        c.bools = set(s.bools)
        c.argv = list(s.argv)
        c.argb = s.argb
        c.near = dict(s.near)
        rnd = random.Random(n)
        for _ in range(rnd.choice((1, 1, 1, 2, 2, 3, 5))):
            if c.near and rnd.random() < 0.5:
                k = rnd.choice(list(c.near))
                D, shift, mask, near = c.near[k]
                D = c.over if D else c.mat
                if k in D:
                    D[k] = (D[k] & ~(mask << shift) | (rnd.choice(near) & mask) << shift) & 0xFFFFFFFF
                    continue
            where = rnd.random()
            D = c.over if where < 0.25 and c.over else c.mat
            if where > 0.95 and c.argv or not D:
                i = rnd.randrange(len(c.argv)) if c.argv else 0
                if c.argv and not 0x0C000000 <= c.argv[i] < 0x0F000000 and not ARENA <= c.argv[i] < ARENA + 0x20000000:
                    c.argv[i] = c.value(rnd.getrandbits(40), rnd.choice(("int", "float")))
                    if i in s.argb:
                        c.argv[i] &= 1
                continue
            k = rnd.choice(list(D))
            old = D[k]
            if D is c.mat and k in c.bools:
                D[k] = old ^ (1 << (8 * rnd.randrange(4)))
                continue
            ptr = ARENA <= old < ARENA + 0x20000000
            r = rnd.random()
            if r < 0.1:
                v = D[rnd.choice(list(D))]
            elif r < 0.15:
                v = c.value(rnd.getrandbits(40), rnd.choice(("int", "float", "ptr", "bool", "half")))
            elif ptr:
                v = (
                    0
                    if r < 0.5
                    else (
                        c.value(rnd.getrandbits(40), "ptr")
                        if r < 0.7
                        else D.get(k - 4 if isinstance(k, int) else k, old)
                    )
                )
            elif old & ~0x01010101 == 0:
                v = old ^ (1 << (8 * rnd.randrange(4))) if r < 0.7 else c.value(rnd.getrandbits(40), "int")
            elif old < 0x10000 or old > 0xFFFF0000:
                v = (
                    (old + rnd.choice((-1, 1))) & 0xFFFFFFFF
                    if r < 0.35
                    else c.value(rnd.getrandbits(40), "int" if r < 0.7 else "half")
                )
            else:
                v = old ^ 0x80000000 if r < 0.3 else c.value(rnd.getrandbits(40), "float")
            D[k] = v
        return c

    def write(s, at, b):
        """Puts bytes into the made-up memory."""
        b += bytes(-len(b) % 4)
        for k in range(0, len(b), 4):
            s.mat.setdefault(at + k, struct.unpack("<I", b[k : k + 4])[0])

    def value(s, addr, kind, salt=0):
        h = H(s.seed, addr, kind, salt)
        q = (h >> 8) % 100
        c = h >> 20
        P = s.plan
        if s.seed % 4 > 1 and not salt:
            # the other half of the runs: four small bytes in a word, and floats as large as positions on the screen or in the run
            e = H(s.seed, addr, "mix")
            few = 4 if s.seed % 4 == 2 else 6
            if kind == "bytes" or e % 100 < {"int": 35, "any": 12}.get(kind, 0):
                return sum((e >> (8 + 8 * i)) % few << (8 * i) for i in range(4))
            if kind in ("float", "num", "any") and e % 100 < 65 - 20 * (kind == "any"):
                return f2i((e >> 8) % 16000 / 4.0 - 500.0)
        if kind == "bytes":
            kind = "bool"
        if kind == "spill":
            kind = "ptr" if q < 70 else "int"
        if kind == "mix":
            kind = "ptr" if q < 60 else ("zero" if q < 85 else "int")
        if kind == "any":
            kind = "ptr" if q < 40 else "int" if q < 65 else "float" if q < 90 else "zero"
        if kind == "ptr" and q >= 97:
            kind = "zero"
        if kind == "ptr" and q >= 70:
            # empty lists have equal pointers next to each other
            for near in (addr - 4, addr + 4):
                o = s.mat.get(near, 0) if isinstance(near, int) and near < 1 << 32 else 0
                if ARENA <= o < ARENA + 0x20000000:
                    return o
        if kind == "zero":
            return 0
        if kind == "ptr":
            return ARENA + ((c * 0x2000) % 0x20000000) & ~0xF
        if kind == "float":
            if q < 30:
                return f2i(P.floats[c % len(P.floats)])
            return f2i(((c % 20001) - 10000) / (100.0 if q < 60 else 1000.0 if q < 85 else 5000.0))
        if kind == "num":
            return s.value(addr, "float" if q < 70 else "int", salt + 1)
        if kind == "int":
            if q < 60:
                return P.ints[c % len(P.ints)] & 0xFFFFFFFF
            return c % 12
        if kind == "bool1":
            return c & 1
        if kind == "bool":
            return sum(((c >> (4 * i)) & 15 < 6) << (8 * i) for i in range(4))
        if kind == "half":
            g = lambda e: (P.ints[e % len(P.ints)] if e % 10 < 6 else e % 7) & 0xFFFF
            return g(c & 0xFFFF) | g(c >> 16 & 0xFFFF) << 16
        raise 0


NAMED = []  # retail data symbols (address,size) in bss
_dyn = retail.elf.get_section_by_name(".dynsym")
BSS = retail.elf.get_section_by_name(".bss")
SYMV = {}
for s in _dyn.iter_symbols():
    if s["st_value"]:
        SYMV[s.name] = s["st_value"]
    if s["st_value"] >= BSS["sh_addr"] and s["st_info"]["type"] == "STT_OBJECT":
        NAMED.append((s["st_value"], s["st_value"] + max(4, s["st_size"])))
for _a, _n in UNNAMED.items():  # the original's empty string has no name of its own
    if _a >= BSS["sh_addr"]:
        SYMV.setdefault(_n, _a)
NAMED.sort()
import bisect

_NS = [a for a, b in NAMED]


def named(x):
    i = bisect.bisect_right(_NS, x) - 1
    return i >= 0 and x < NAMED[i][1]


def image():
    seg = [g for g in retail.elf.iter_segments() if g["p_type"] == "PT_LOAD"]
    top = max(g["p_vaddr"] + g["p_memsz"] for g in seg)
    im = bytearray((top + 0xFFFF) & ~0xFFFF)
    for g in seg:
        d = g.data()
        im[g["p_vaddr"] : g["p_vaddr"] + len(d)] = d
    for sn in (".rel.dyn", ".rel.plt"):
        for r in retail.elf.get_section_by_name(sn).iter_relocations():
            o = r["r_offset"]
            t = r["r_info_type"]
            w = struct.unpack_from("<I", im, o)[0]
            if t == 23:
                v = w + BASE
            else:
                n = _dyn.get_symbol(r["r_info_sym"]).name
                v = SYMV.get(n, 0)
                v = v + BASE if v else stub(n)
                if t == 2:
                    v += w
            struct.pack_into("<I", im, o, v & 0xFFFFFFFF)
    return bytes(im)


STUBS = []
_stub = {}


def stub(n):
    if n not in _stub:
        _stub[n] = STUB + 16 * len(STUBS)
        STUBS.append(n)
    return _stub[n]


IMAGE = image()
ITOP = BASE + len(IMAGE)


class Own:
    """An address of one side's own data, compared by what lies there. The same number on both sides is also the same: then
    it was a made-up value that only looks like an address."""

    def __init__(s, raw, what, words=None):
        s.raw = raw
        s.what = what
        s.words = words  # what looks like a text can be numbers

    def __eq__(s, o):
        return isinstance(o, Own) and (
            s.raw == o.raw or s.what == o.what or s.what[0] != o.what[0] and s.words == o.words
        )

    def __ne__(s, o):
        return not s == o

    __hash__ = None


class Side:
    original = False

    def __init__(s, world, limit):
        s.w = world
        s.limit = limit
        s.log = []
        s.dirty = {}
        s.cur = {}
        s.nc = {}
        s.allocs = 0
        s.bad = None
        s.exc = set()
        s.skip = set()
        s.low = False
        s.given = set()  # stack words written since the last call

    def setup(s):
        u = s.u = Uc(UC_ARCH_ARM, UC_MODE_ARM)
        u.reg_write(UC_ARM_REG_C1_C0_2, u.reg_read(UC_ARM_REG_C1_C0_2) | (0xF << 20))
        u.reg_write(UC_ARM_REG_FPEXC, 0x40000000)
        u.mem_map(BASE, (len(IMAGE) + 0xFFF) & ~0xFFF)
        u.mem_write(BASE, IMAGE)
        u.mem_map(STUB, 0x100000)
        u.mem_map(STACK, STKSZ)
        u.mem_map(END, 0x1000)
        s.pages = set()
        s.seen = set()
        u.hook_add(UC_HOOK_MEM_READ_UNMAPPED | UC_HOOK_MEM_WRITE_UNMAPPED, s.unmapped)
        u.hook_add(UC_HOOK_MEM_READ, s.read)
        u.hook_add(UC_HOOK_MEM_WRITE, s.write)
        u.hook_add(UC_HOOK_BLOCK, s.block)

    def unmapped(s, u, acc, addr, size, val, ud):
        for p in {addr & ~0xFFF, (addr + size - 1) & ~0xFFF}:
            if p not in s.pages:
                try:
                    u.mem_map(p, 0x1000)
                except UcError:
                    s.bad = "map %x" % p
                    return False
                s.pages.add(p)
        if not s.inside(addr):
            s.mat(addr, size, u.reg_read(UC_ARM_REG_PC))
        return True

    def lazy(s, addr):
        if STACK <= addr < STACK + STKSZ or OBJ <= addr < STUB + 0x100000 or END <= addr < END + 0x1000:
            return False
        if BASE <= addr < ITOP:
            return named(addr - BASE)
        return True

    def mat(s, addr, size, pc=None):
        for wd in range(addr & ~3, addr + size, 4):
            if wd in s.seen:
                continue
            s.seen.add(wd)
            if not s.lazy(wd):
                continue
            v = s.w.mat.get(wd)
            if v is None:
                if size == 1:
                    k = "bytes" if pc and s.w.plan.hint.get(pc - BASE) == "bytes" else "bool"
                elif size == 2:
                    k = "half"
                elif size > 4:
                    k = "float"
                else:
                    k = s.kind(pc)
                if size == 1:
                    s.w.bools.add(wd)
                v = s.w.value(wd, k)
                if pc and s.original and size <= 4 and wd == addr & ~3:
                    i = s.w.plan.at.get(pc - BASE)
                    e = H(s.w.seed, wd, "near")
                    if i and i.mnemonic.startswith("ldr"):
                        near = s.w.plan.compared(i.address + 4, i.op_str.split(",")[0])
                        if size == 1 and set(near) <= {-1, 0, 1, 2}:
                            near = [0, 1] if near else near
                        sh = 8 * (addr & 3)
                        mask = (1 << 8 * size) - 1
                        if near:
                            s.w.near[wd] = (False, sh, mask, near)
                        if near and s.w.seed % 2 and e % 100 < 65:
                            n = near[(e >> 8) % len(near)] & mask
                            v = (v & ~(mask << sh) | n << sh) & 0xFFFFFFFF
                s.w.mat[wd] = v
            s.w.vals.add(v)
            p = wd & ~0xFFF
            if p not in s.pages and not BASE <= wd < ITOP:
                s.u.mem_map(p, 0x1000)
                s.pages.add(p)
            s.u.mem_write(wd, struct.pack("<I", v))

    def kind(s, pc):
        if pc is None:
            return "any"
        k = s.w.plan.hint.get(pc - BASE)
        if k:
            return k
        try:
            ins = struct.unpack("<I", s.u.mem_read(pc, 4))[0]
        except UcError:
            return "any"
        if (ins >> 24) & 0xE == 0xC or (ins >> 25) == 0x7A:
            return "float"
        return "any"

    def read(s, u, acc, addr, size, val, ud):
        s.steps += 1
        if addr & 3 and size == 4:
            s.low = True
        if any(w not in s.seen for w in range(addr & ~3, addr + size, 4)):
            s.mat(addr, size, u.reg_read(UC_ARM_REG_PC))

    def write(s, u, acc, addr, size, val, ud):
        if STACK <= addr < STACK + STKSZ:
            s.given.update(range(addr & ~3, addr + size, 4))
        if any(w not in s.seen for w in range(addr & ~3, addr + size, 4)):
            s.mat(addr, size, None)
        if addr < 0x10000 or addr & 3 and size == 4:
            s.low = True  # a null or crooked pointer: the real game would have crashed
        if addr & 3 and size == 4 and s.own(val & 0xFFFFFFFF):
            s.skip.update(range(addr & ~3, addr + size, 4))  # an address across two words
        if WATCH and any(addr <= x < addr + size for x in WATCH):
            q = u.reg_read(UC_ARM_REG_PC)
            print("   write %x = %s at +%x" % (addr, show(val & 0xFFFFFFFF) if size == 4 else hex(val), q - (s.a)))
        for w in range(addr & ~3, addr + size, 4):
            if s.lazy(w):
                s.dirty[w] = 1

    def block(s, u, addr, size, ud):
        s.blocks += 1
        if s.blocks > s.limit:
            s.bad = "limit"
            u.emu_stop()
            return
        if not s.inside(addr):
            s.out = addr
            u.emu_stop()
        elif s.cover is not None:
            s.cover.update(range(addr - BASE, addr - BASE + size, 4))

    # --- canonical forms
    def content(s, p, n):
        try:
            b = bytes(s.u.mem_read(p, n))
        except UcError:
            return "unreadable"
        return b

    def cstr(s, p):
        b = b""
        while len(b) < 400:
            c = s.content(p + len(b), 1)
            if c == "unreadable" or c == b"\0":
                break
            b += c
        return b

    def own(s, p):
        return OBJ <= p < GOT or (BASE <= p < ITOP and not named(p - BASE))

    def canon(s, v, size=None, depth=0):
        v &= 0xFFFFFFFF
        if 0x7F800000 < v & 0x7FFFFFFF < 0x7FFF0000:
            return "nan"
        if v in s.w.vals:
            return v  # made up, not an address of ours
        if v in STUBADR:
            return "func:" + STUBS[(v - STUB) // 16]
        if s.u_low <= v < STACK + STKSZ and v >= STACK:
            if size:
                return ("stack", s.words(v, size, depth))
            return "stackptr"
        if s.own(v):
            if BASE <= v < ITOP:
                nm = retail.names.get(v - BASE)
                if nm:
                    return "func:" + nm[0]
                if (v - BASE) in SYMR:
                    return "data:" + SYMR[v - BASE]
            elif v in s.osyms:
                return ("func:" if s.osyms[v][1] else "data:") + s.osyms[v][0]
            c = s.cstr(v)
            if len(c) >= 1 and all(32 <= x < 127 or x in (10, 13) or x >= 0x80 for x in c):
                return Own(v, ("str", c), s.words(v, size or 4, depth))
            w = s.words(v, size or 4, depth)
            return Own(v, ("static", w), w)
        return v

    def words(s, p, size, depth=0):
        if depth > 1:
            return "..."
        o = []
        if size < 4:
            return s.content(p, size)
        for i in range(0, size, 4):
            b = s.content(p + i, 4)
            o.append(b if b == "unreadable" else s.canon(struct.unpack("<I", b)[0], None, depth + 1))
        return tuple(o)

    def flush(s):
        out = []
        for w in sorted(s.dirty):
            v = struct.unpack("<I", s.u.mem_read(w, 4))[0]
            old = s.cur.get(w, s.w.mat.get(w))
            if v != old:
                out.append((w, "part of an address" if w in s.skip else s.canon(v, 4 * BEHIND)))
                s.cur[w] = v
        s.dirty = {}
        return tuple(out)

    def args(s, names):
        """argument words by ABI"""
        g = lambda i: (
            s.u.reg_read(RB["r%d" % i]) if i < 4 else struct.unpack("<I", s.u.mem_read(s.sp + 4 * (i - 4), 4))[0]
        )
        out = []
        i = 0
        for n in names:
            z = SIZES.get(n, 1)
            if z < 0:
                i += i & 1
                z = -z
            out.append([g(i + k) for k in range(z)])
            i += z
        return out, i, g

    def fill(s, p, words, kind, key):
        for k in range(words):
            a = (p + 4 * k) & 0xFFFFFFFF
            s.touch(a, 4)
            s.mat(a, 4, None)
            s.u.mem_write(a, struct.pack("<I", s.w.get(H(key, k), kind)))
            if s.lazy(a):
                s.dirty[a] = 1

    def call(s, name):
        u = s.u
        d = dm(name)
        s.sp = u.reg_read(UC_ARM_REG_SP)
        r0 = u.reg_read(UC_ARM_REG_R0)
        base = d.split("(")[0]
        ret = None
        if s.traceall:
            print("   call", d, hex(r0), hex(u.reg_read(UC_ARM_REG_R1)))
        R = lambda i: u.reg_read(RB["r%d" % i])
        if base in LIBM:
            x = i2f(r0)
            try:
                y = float(LIBM[base](x))
            except Exception:
                y = float("nan")
            u.reg_write(UC_ARM_REG_R0, f2i(y) if y == y else 0x7FC00000)
            return
        if base in ("memcpy", "__aeabi_memcpy", "memmove", "__aeabi_memcpy4", "__aeabi_memcpy8"):
            n = R(2)
            if n > 0x20000:
                s.bad = "memcpy"
                return
            for a in (R(1), R(0)):
                if n:
                    s.mat(a, n, None)
            if n:
                s.touch(R(1), n)
                s.touch(R(0), n)
                b = bytes(u.mem_read(R(1), n))
                u.mem_write(R(0), b)
                s.mark(R(0), n)
            return
        if base in ("memset", "__aeabi_memset"):
            n, c = (R(2), R(1)) if base == "memset" else (R(1), R(2))
            if n > 0x20000:
                s.bad = "memset"
                return
            if n:
                s.touch(R(0), n)
                s.mat(R(0), n, None)
                u.mem_write(R(0), bytes([c & 255]) * n)
                s.mark(R(0), n)
            return
        if base == "__cxa_guard_acquire":
            u.reg_write(UC_ARM_REG_R0, 0 if u.mem_read(r0, 1)[0] else 1)
            return
        if base == "__cxa_guard_release":
            u.mem_write(r0, b"\1")
            return
        if base in (
            "__umodsi3",
            "__aeabi_uidivmod",
            "__udivsi3",
            "__aeabi_uidiv",
            "__divsi3",
            "__aeabi_idiv",
            "__modsi3",
            "__aeabi_idivmod",
        ):
            a, b = r0, R(1)
            if b == 0:
                q = m = 0
            elif base in ("__divsi3", "__aeabi_idiv", "__modsi3", "__aeabi_idivmod"):
                sg = lambda x: x - (1 << 32) if x >> 31 else x
                a, b = sg(a), sg(b)
                q = int(abs(a) // abs(b)) * (1 if (a < 0) == (b < 0) else -1)
                m = a - q * b
            else:
                q, m = divmod(a, b)
            u.reg_write(UC_ARM_REG_R0, (m if "mod" in base and "aeabi" not in base else q) & 0xFFFFFFFF)
            u.reg_write(UC_ARM_REG_R1, m & 0xFFFFFFFF)
            return
        if base == "strlen":
            u.reg_write(UC_ARM_REG_R0, len(s.cstr2(r0)))
            return
        if base == "strcmp":
            a, b = s.cstr2(r0), s.cstr2(R(1))
            u.reg_write(UC_ARM_REG_R0, (a > b) - (a < b) & 0xFFFFFFFF)
            return
        s.nc[d] = n = s.nc.get(d, 0) + 1
        key = (name, n)
        ps = params(d)
        rk = retkind(d) if ps is not None else "int"
        if base in CLIB:
            ps, rk = CLIB[base]
        if ps is None:
            ps = ["int"]
        names = []
        if rk in SRET:
            names.append("SRET " + rk)
        if ismethod(d) and base not in CLIB:
            names.append("this")
        va = "..." in ps
        names += [p for p in ps if p != "..."]
        A, wi, g = s.args(names)
        shown = []
        for nm, v in zip(names, A):
            if nm.startswith("SRET"):
                shown.append("sret")
                continue
            if nm == "this" and names[0] == "this" and ignores_this(name):
                shown.append("unused")
                continue
            t = nm.replace("const", "").strip()
            ptr = t.endswith(("*", "&"))
            t2 = t.rstrip("*& ").strip()
            if t.endswith(("**", "*&")):
                z = 4
            elif ptr:
                z = POINTEE.get(t2.split("::")[-1], 16 if "const" in nm else 4)
            else:
                z = None
            if nm in ("bool",):
                v = [v[0] & 255]
            if nm in ("unsigned char",):
                v = [v[0] & 255]
            if nm in ("unsigned short", "short"):
                v = [v[0] & 0xFFFF]
            if ptr and t2 == "char" and "const" in nm:
                c = s.canon(v[0])
                shown.append(("str", s.cstr(v[0])) if (isinstance(c, (str, tuple, Own))) else c)
                continue
            shown.append(tuple(s.canon(x, z) for x in v))
        if va:
            fmt = None
            for nm, v in zip(names, A):
                if "char const*" in nm or "const char*" in nm:
                    fmt = s.cstr(v[0])
                    made = not s.own(v[0]) and b"%" not in fmt
            for sp in re.findall(rb"%[-+ 0#\d.*]*(?:ll|l|h)?([a-zA-Z%])", fmt or b""):
                if sp == b"%":
                    continue
                if sp in b"fgeE":
                    wi += wi & 1
                    shown.append((g(wi), g(wi + 1)))
                    wi += 2
                elif sp == b"s":
                    c = s.canon(g(wi))
                    shown.append(("str", s.cstr(g(wi))) if isinstance(c, (str, tuple, Own)) else c)
                    wi += 1
                else:
                    shown.append(g(wi))
                    wi += 1
            while made and (wi < 4 or s.sp + 4 * (wi - 4) in s.given):
                x = g(wi)
                c = s.canon(x)
                if x >> 16 == 0xDEAD:
                    c = "left over"
                elif isinstance(c, (str, tuple, Own)) and c != "nan":
                    c = ("str", s.cstr(x))
                shown.append(c)
                wi += 1
        s.given = set()
        s.log.append(("CALL", d, tuple(shown), s.flush()))
        # what it gives back
        for ni, (nm, v) in enumerate(zip(names, A)):
            t = nm.strip()
            if SETS and not nm.startswith("SRET"):
                for path, _ in SETS:
                    if path.startswith("%s#%d+" % (base, ni)):
                        q = wanted(s.w, path, n)
                        a = (v[0] + int(path.split("+")[1], 16)) & 0xFFFFFFFF
                        if q is not None:
                            s.touch(a, 4)
                            s.mat(a, 4, None)
                            u.mem_write(a, struct.pack("<I", q))
                            s.mark(a, 4)
                q = wanted(s.w, "%s#%d" % (base, ni), n)
                if q is not None:
                    s.touch(v[0], 4)
                    s.mat(v[0], 4, None)
                    u.mem_write(v[0], struct.pack("<I", q))
                    s.mark(v[0], 4)
                    continue
            if nm.startswith("SRET"):
                s.fill(v[0], SRET[rk], "float", key)
                ret = v[0]
            elif t.endswith(("*&", "**")) and "const" not in t:
                s.fill(v[0], 1, "mix", (key, t))
            elif t.endswith(("&", "*")) and "const" not in t:
                t2 = t.rstrip("*& ")
                if t2 in SRET or t2 == "float":
                    s.fill(v[0], SRET.get(t2, 1), "float", (key, t))
                elif t2 in ("int", "unsigned int"):
                    s.fill(v[0], 1, "int", (key, t))
                elif t2 == "bool":
                    s.touch(v[0], 1)
                    s.mat(v[0], 1, None)
                    u.mem_write(v[0], bytes([H(s.w.seed, key) & 1]))
                    s.mark(v[0], 1)
                elif t2 == "char" and base in ("sprintf", "snprintf", "vsprintf", "vsnprintf", "strcpy", "strcat", "Pak::strcpy"):
                    b = b"text%d" % (n % 7)
                    if s.w.seed % 4 > 1:
                        # some code splits a text where it finds a space, a hyphen or an end of line
                        b = (b, b"a text%d" % (n % 7), b"two-text%d" % (n % 7), b"one\ntext %d" % (n % 7))[
                            H(s.w.seed, key, "text") % 4
                        ]
                        if H(s.w.seed, key, "other") % 3 == 0:
                            b = sometext(s.w.seed, key, s.w.plan)[:100]
                    b = (b[: max(0, A[1][0] - 1)] if base in ("snprintf", "vsnprintf") else b) + b"\0"
                    s.touch(v[0], len(b))
                    s.mat(v[0], len(b), None)
                    u.mem_write(v[0], b)
                    s.mark(v[0], len(b))
        if s.havoc:
            # a call can change any memory that the function has used so far
            L = sorted(w for w in s.w.mat if w in s.seen and s.lazy(w))
            for w in L:
                if H(s.w.seed, key, w) % 100 < s.havoc:
                    old = s.w.mat[w]
                    nv = s.w.value(
                        w,
                        (
                            "float"
                            if not (ARENA <= old < ARENA + 0x20000000) and old > 4096
                            else "ptr" if old > 4096 else "bool"
                        ),
                        H(key),
                    )
                    if ARENA <= old < ARENA + 0x20000000:
                        continue
                    u.mem_write(w, struct.pack("<I", nv))
                    s.cur[w] = nv
        if ret is None and SETS:
            ret = wanted(s.w, base + "()", n)
        if ret is None and rk in ("int", "bool") and s.original:
            e = H(s.w.seed, key, "near")
            near = s.w.plan.compared(u.reg_read(UC_ARM_REG_LR) - BASE, "r0") if rk == "int" else [0, 1]
            if near:
                s.w.near[H(key)] = (True, 0, 0xFFFFFFFF, near)
            if near and rk == "int" and s.w.seed % 2 and e % 100 < 65:
                s.w.rets[H(key)] = near[(e >> 8) % len(near)] & 0xFFFFFFFF
        if ret is None:
            if rk == "new":
                ret = 0x08000000 + 0x4000 * s.allocs
                s.allocs += 1
            elif base in RETP:
                ret = RETP[base]
            elif rk == "ptr":
                ret = s.w.get(H(name) if H(s.w.seed, name) % 4 else H(key), "ptr")
                if s.w.seed % 4 > 1 and ret and "char*" in RET.get(base.split("::")[-1], ()):
                    # one text for both sides, if neither has read there
                    if ret not in s.w.mat:
                        s.w.write(ret, sometext(s.w.seed, ret, s.w.plan) + b"\0")
            elif rk == "float":
                ret = s.w.get(H(key), "float")
            elif rk == "bool":
                ret = s.w.get(H(key), "bool1")
            elif rk == "void":
                ret = None
            else:
                ret = s.w.get(H(key), "int")
        for r in (1, 2, 3):
            u.reg_write(RB["r%d" % r], 0xDEAD0000 + r)
        u.reg_write(UC_ARM_REG_R12, 0xDEAD000C)
        if rk == "long":
            u.reg_write(UC_ARM_REG_R1, 0)
        u.reg_write(UC_ARM_REG_R0, 0xDEAD0000 if ret is None else ret & 0xFFFFFFFF)

    def cstr2(s, p):
        for k in range(0, 64, 4):
            s.touch(p + k, 4)
            s.mat(p + k, 4, None)
        return s.cstr(p)

    def touch(s, a, n):
        for p in range(a & ~0xFFF, a + n, 0x1000):
            if p not in s.pages:
                try:
                    s.u.mem_map(p, 0x1000)
                except UcError:
                    pass
                s.pages.add(p)

    def mark(s, a, n):
        for w in range(a & ~3, a + n, 4):
            if s.lazy(w):
                s.dirty[w] = 1
            s.seen.add(w)

    def run(s, entry, argv, cover=None, havoc=0, traceall=False):
        s.cover = cover
        s.havoc = havoc
        s.traceall = traceall
        s.steps = s.blocks = 0
        u = s.u
        sp = STACK + STKSZ - 0x1000
        s.u_low = STACK
        sp -= 4 * max(0, len(argv) - 4)
        sp &= ~7

        def start():
            for i, v in enumerate(argv):
                if i < 4:
                    u.reg_write(RB["r%d" % i], v)
                else:
                    u.mem_write(sp + 4 * (i - 4), struct.pack("<I", v))
            u.reg_write(UC_ARM_REG_SP, sp)
            u.reg_write(UC_ARM_REG_LR, END)

        start()
        again = AGAIN
        pc = entry
        while 1:
            s.out = None
            try:
                u.emu_start(pc, END, count=0)
            except UcError as e:
                q = u.reg_read(UC_ARM_REG_PC)
                w = struct.unpack("<I", s.content(q, 4))[0] if s.inside(q) else 0
                if w & 0x0FF00FFF == 0x01900F9F and (q, s.steps) not in s.exc:
                    rn = u.reg_read(RB["r%d" % ((w >> 16) & 15)] if (w >> 16) & 15 < 13 else UC_ARM_REG_LR)
                    s.exc.add((q, s.steps))
                    if rn & 3 == 0:
                        s.touch(rn, 4)
                        s.mat(rn, 4, None)
                        pc = q
                        s.exc.add((q, s.steps))
                        continue
                if (
                    not s.inside(q)
                    and not s.bad
                    and s.out is None
                    and not STACK <= q < STACK + STKSZ
                    and "FETCH" in str(e) + repr(e)
                    or (
                        not s.inside(q)
                        and s.out is None
                        and not s.bad
                        and q >= 0x1000
                        and not BASE <= q < ITOP
                        and not OBJ <= q < STUB + 0x100000
                    )
                ):
                    s.out = q
                else:
                    s.bad = s.bad or "error %s at %x" % (e, u.reg_read(UC_ARM_REG_PC))
            if s.bad:
                break
            if s.out == END and again:
                again -= 1
                s.log.append(("AGAIN", None, s.flush()))
                start()
                pc = entry
                continue
            if s.out is None or s.out == END:
                break
            a = s.out
            lr = u.reg_read(UC_ARM_REG_LR)
            u.reg_write(UC_ARM_REG_CPSR, u.reg_read(UC_ARM_REG_CPSR) & ~0x20)
            nm = s.nameof(a)
            if STRINGS and nm in UNNAMED_AT:
                # the library's own std::string, which lies in one piece of code without names
                pc = UNNAMED_AT[nm] + BASE
                s.extra.append((0x1DCF00 + BASE, 0x1DEFAC + BASE))
                continue
            if nm in THROUGH and nm in SYMV:
                pc = SYMV[nm] + BASE
                s.extra.append((pc, pc + retail.funcs[nm][1]))
                continue
            if nm:
                s.call(nm)
            else:
                s.given = set()
                s.nc["v"] = s.nc.get("v", 0) + 1
                # how many arguments it has is not known, so a register that holds something left over can be a false alarm
                va = [u.reg_read(RB["r%d" % r]) for r in range(4)]
                s.log.append(
                    (
                        "VCALL",
                        hex(a),
                        s.canon(va[0], 16),
                        tuple("left over" if x >> 16 == 0xDEAD else s.canon(x, 4) for x in va[1:]),
                        s.flush(),
                    )
                )
                for path, _ in SETS:
                    m = re.match(r"VCALL#(\d)\+(\w+)$", path)
                    q = wanted(s.w, path, s.nc["v"]) if m else None
                    if q is not None:
                        x = (va[int(m[1])] + int(m[2], 16)) & 0xFFFFFFFF
                        s.touch(x, 4)
                        s.mat(x, 4, None)
                        u.mem_write(x, struct.pack("<I", q))
                        s.mark(x, 4)
                u.reg_write(UC_ARM_REG_R0, s.w.get(H("v", a, s.nc["v"]), "int"))
                for r in (1, 2, 3):
                    u.reg_write(RB["r%d" % r], 0xDEAD0000 + r)
            if s.bad:
                break
            pc = lr
            if pc == END and again:
                again -= 1
                s.log.append(("AGAIN", None, s.flush()))
                start()
                pc = entry
            if pc == END:
                break
        s.log.append(("END", s.bad.split()[0] if s.bad else None, s.flush()))
        s.result = u.reg_read(UC_ARM_REG_R0)


CLIB = {
    "sprintf": (["char*", "char const*", "..."], "int"),
    "snprintf": (["char*", "unsigned int", "char const*", "..."], "int"),
    "vsprintf": (["char*", "char const*", "int"], "int"),
    "vsnprintf": (["char*", "unsigned int", "char const*", "int"], "int"),
    "strcpy": (["char*", "char const*"], "ptr"),
    "strcat": (["char*", "char const*"], "ptr"),
    "fopen": (["char const*", "char const*"], "ptr"),
    "feof": (["int"], "bool"),
    "fgetc": (["int"], "int"),
    "fclose": (["int"], "int"),
    "lrand48": ([], "int"),
    "abs": (["int"], "int"),
    "glEnable": (["int"], "void"),
    "glDisable": (["int"], "void"),
    "glDepthMask": (["bool"], "void"),
    "strncmp": (["char const*", "char const*", "int"], "int"),
    "fmodf": (["float", "float"], "float"),
    "atan2f": (["float", "float"], "float"),
    "powf": (["float", "float"], "float"),
    "usleep": (["int"], "void"),
    "time": (["int"], "int"),
    "operator new": (["unsigned int"], "new"),
    "operator new[]": (["unsigned int"], "new"),
    "operator delete": (["int"], "void"),
    "operator delete[]": (["int"], "void"),
}
THROUGH = set()
BEHIND = 4
AGAIN = 0
STRINGS = False
UNNAMED_AT = {n: a for a, n in UNNAMED.items()}
TA = False
ONE = None
COVER = None
WATCH = []
REPLAY = None
LIMIT = 4000
SETS = []
SYMR = {v: k for k, v in SYMV.items()}
STUBADR = set()


class RetailSide(Side):
    original = True

    def __init__(s, w, l, a, z):
        super().__init__(w, l)
        s.setup()
        s.a = BASE + a
        s.z = s.a + z
        s.extra = []
        s.osyms = {}

    def inside(s, x):
        return s.a <= x < s.z or (
            any(a <= x < b for a, b in s.extra) and not (BASE <= x < ITOP and STRINGS and (x - BASE in retail.names))
        )

    def nameof(s, x):
        if BASE <= x < ITOP:
            n = retail.target(x - BASE)
            return n
        if STUB <= x < STUB + 16 * len(STUBS):
            return STUBS[(x - STUB) // 16]


class Image:
    """One of our object files, laid out in memory and linked to the retail library's data."""

    def __init__(s, o):
        s.o = o
        s.sec = {}
        at = OBJ
        s.osyms = {}
        for i, sh in enumerate(o.elf.iter_sections()):
            if sh["sh_flags"] & 2 and sh["sh_type"] != "SHT_ARM_EXIDX" and not sh.name.startswith(".ARM.ex"):
                al = max(16, sh["sh_addralign"])
                at = (at + al - 1) & ~(al - 1)
                s.sec[i] = at
                at += len(o.data[i])
        s.top = at
        s.mem = bytearray(at - OBJ)
        s.got = {}
        for i, a in s.sec.items():
            s.mem[a - OBJ : a - OBJ + len(o.data[i])] = o.data[i]
        s.localtext = []
        for y in o.syms:
            if isinstance(y["st_shndx"], int) and y["st_shndx"] in s.sec:
                a = s.sec[y["st_shndx"]] + y["st_value"]
                # a function that the original doesn't have is run, not compared as a call
                if y["st_info"]["type"] == "STT_FUNC" and (
                    y["st_info"]["bind"] == "STB_LOCAL" or y.name not in retail.funcs
                ):
                    s.localtext.append((a, a + y["st_size"]))
        for i, rel in o.relocs.items():
            if i not in s.sec:
                continue
            for off, (t, y) in rel.items():
                P = s.sec[i] + off
                w = struct.unpack_from("<I", s.mem, P - OBJ)[0]
                S = s.addr(y)
                if t in (1, 28, 29, 27):
                    A = (w & 0xFFFFFF) << 2
                    A = A - (1 << 26) if A >> 25 else A
                    v = (w & 0xFF000000) | (((S + A - P) >> 2) & 0xFFFFFF)
                elif t == 2 or t == 38:
                    v = S + w
                elif t == 3:
                    v = S + w - P
                elif t == 24:
                    v = S + w - GOT
                elif t == 25:
                    v = GOT + w - P
                elif t == 26:
                    if S not in s.got:
                        s.got[S] = GOT + 4 * len(s.got)
                    v = s.got[S] - GOT + w
                elif t in (40, 42, 0):
                    continue
                else:
                    raise Exception("reloc %d" % t)
                struct.pack_into("<I", s.mem, P - OBJ, v & 0xFFFFFFFF)
        s.gotb = b"".join(struct.pack("<I", a) for a in s.got)

    def addr(s, y):
        n = y.name
        loc = isinstance(y["st_shndx"], int) and y["st_shndx"] in s.sec
        if y["st_info"]["bind"] != "STB_LOCAL":
            if n in retail.funcs or y["st_info"]["type"] == "STT_FUNC" and not loc:
                return stub(n)
            if n in SYMV:
                return SYMV[n] + BASE
            if not loc:
                return GOT if n == "_GLOBAL_OFFSET_TABLE_" else stub(n)
        if loc:
            a = s.sec[y["st_shndx"]] + y["st_value"]
            return a
        return stub(n)


class OurSide(Side):
    def __init__(s, w, l, im, a, z):
        super().__init__(w, l)
        s.setup()
        s.im = im
        s.a = a
        s.z = a + z
        s.extra = []
        s.osyms = im.osyms
        s.u.mem_map(OBJ, (len(im.mem) + 0xFFFF) & ~0xFFF)
        s.u.mem_write(OBJ, bytes(im.mem))
        s.u.mem_map(GOT, 0x10000)
        s.u.mem_write(GOT, im.gotb)

    def inside(s, x):
        return (
            s.a <= x < s.z
            or any(a <= x < b for a, b in s.im.localtext)
            or (
                any(a <= x < b for a, b in s.extra)
                and not (BASE <= x < ITOP and STRINGS and (x - BASE in retail.names))
            )
        )

    def nameof(s, x):
        if STUB <= x < STUB + 16 * len(STUBS):
            return STUBS[(x - STUB) // 16]
        if BASE <= x < ITOP:
            return retail.target(x - BASE)


def code_of(a, z):
    """addresses that can be reached from the start (jump tables: everything after them that disassembles)"""
    md = Cs(CS_ARCH_ARM, CS_MODE_ARM)
    L = {i.address: i for i in _dis(md, a, z)}
    seen = set()
    st = [a]
    while st:
        x = st.pop()
        while x in L and x not in seen and a <= x < a + z:
            seen.add(x)
            i = L[x]
            m = i.mnemonic
            if re.match(r"b(l?[ot]|[gl][et]|eq|ne|hi|ls|hs|lo|mi|pl|cc|cs|vs|vc)?$", m) and i.op_str[0] == "#":
                t = int(i.op_str[1:], 16)
                st.append(t)
                if m == "b":
                    break
            elif m == "add" and i.op_str.startswith("pc,") or m == "ldr" and i.op_str.startswith("pc,"):
                # jump table: words after it
                k = x + 8 if (x + 8) in L or True else x + 4
                for q in range(x + 4, min(x + 4 + 4 * 140, a + z), 4):
                    w = retail.word(q)
                    t = (q0(x) + w) & 0xFFFFFFFF if q0(x) else 0
                break
            elif m in ("bx",) or (m == "pop" and "pc" in i.op_str) or (m.startswith("ldm") and "pc" in i.op_str):
                break
            x += 4
    return seen


def q0(x):
    return 0


def _dis(md, a, z):
    for o in range(0, z, 4):
        for i in md.disasm(retail.bytes(a + o, 4), a + o):
            yield i
            break


def show(x):
    if isinstance(x, Own):
        return show(x.what)
    if isinstance(x, int):
        f = i2f(x)
        return "%x" % x + ("(%.6g)" % f if 1e-6 < abs(f) < 1e8 else "")
    if isinstance(x, tuple):
        return "(" + " ".join(show(y) for y in x) + ")"
    return str(x)


def norm(n):
    return re.sub(r"C[12]E", "C1E", re.sub(r"D[12]E", "D1E", n))


RETP = {}


def setup(w, seed):
    """the values that the user asked for with --set"""
    for path, vs in SETS:
        v = vs[H(seed, path) % len(vs)]
        if v == "x" or path.startswith("arg") or "(" in path or "#" in path:
            continue
        steps = path.split(">")
        at = 0x0D000000
        for n, t in enumerate(steps):
            if t[0] == "@":
                at = int(t[1:], 16)
                t = "0"
            if not re.match(r"[0-9a-f]+$", t):  # what a function returns
                at = RETP.setdefault(t, 0x0B000000 + 0x10000 * (len(RETP) + 1))
                continue
            at += int(t, 16)
            if n < len(steps) - 1:
                at = w.mat.setdefault(at, 0x0B800000 + 0x8000 * (H(path.rsplit(">", len(steps) - 1 - n)[0]) % 200))
        if v[0] == "b":
            wd = at & ~3
            o = w.mat.get(wd)
            o = w.value(wd, "bool") if o is None else o
            w.bools.add(wd)
            w.mat[wd] = o & ~(255 << (8 * (at & 3))) | int(v[1:]) << (8 * (at & 3))
        elif v[0] == "h":
            wd = at & ~3
            o = w.mat.get(wd, 0)
            sh = 8 * (at & 2)
            w.mat[wd] = o & ~(0xFFFF << sh) | (int(v[1:], 0) & 0xFFFF) << sh
        else:
            w.mat[at] = (f2i(float(v)) if "." in v else int(v, 0)) & 0xFFFFFFFF


def num(v):
    return (f2i(float(v)) if "." in v else int(v, 0)) & 0xFFFFFFFF


def wanted(w, what, n):
    """--set for what a function returns or gives back, or None"""
    for path, vs in SETS:
        if path == what:
            v = w.over.get(H(what, n))
            if v is None:
                v = vs[H(w.seed, what, n) % len(vs)]
                v = None if v == "x" else num(v)
            if v is not None:
                w.used[H(what, n)] = v
            return v


def test(name, im, sec, start, size, runs, seed0, verbose, havoc):
    a, z = retail.funcs[name]
    d = dm(name)
    plan = Plan(a, z)
    cover = set()
    res = []
    tl = 0
    ok = 0
    full = 0
    null = 0
    ps = params(d) or []
    corpus = []
    rnd = random.Random(seed0)
    bad = []
    if REPLAY:
        runs = len(REPLAY)
    for r in (range(runs) if ONE is None else [ONE - seed0 * 100000]):
        seed = seed0 * 100000 + r
        w = World(seed, plan)
        limit = LIMIT
        kid = False
        if REPLAY:
            w = REPLAY[r]
            RETP.update(getattr(w, "retp", {}))
            w.plan = plan
            w.over = w.used
            w.used = {}
            kid = True
            seed = r
        elif corpus and ONE is None and r >= max(20, runs // 5) and rnd.random() < 0.8:
            w = rnd.choice(corpus[-rnd.choice((5, 20, 1000)) :]).child(seed, plan)
            kid = True
        if not kid:
            setup(w, seed)
        argv = []
        if kid:
            argv = w.argv
        if not kid and retkind(d) in SRET:
            argv.append(0x0C000000)
        if not kid and ismethod(d):
            argv.append(0x0D000000)
        last = None  # the length of a text, for the argument behind it
        for p in ps if not kid else ():
            n = SIZES.get(p, 1)
            t = p.replace("const", "").strip()
            if n < 0:
                argv += [0] * (len(argv) & 1)
                n = -n
            t2, last = last, None
            for k in range(n):
                if t == "bool":
                    w.argb.add(len(argv))
                kd = (
                    "ptr"
                    if t.endswith(("*", "&"))
                    else "float" if t in ("float", "FVec2", "FVec3", "FVec4") else "bool1" if t == "bool" else "int"
                )
                if t2 is not None and kd == "int" and H(seed, "length") & 1:
                    argv.append(t2)
                    continue
                argv.append(
                    H(seed, "arg", len(argv)) & 1
                    if kd == "bool1"
                    else w.value(0xA000 + len(argv) * 4, kd) or (0x0E000000 if kd == "ptr" else 0)
                )
            if seed % 4 > 1 and istext(p) and argv[-1] >= 0x0E000000 and argv[-1] not in w.mat:
                b = sometext(seed, argv[-1], plan)
                w.write(argv[-1], b + b"\0")
                last = len(b)
        for path, vs in SETS if not kid else ():
            if path.startswith("arg"):
                v = vs[H(seed, path) % len(vs)]
                if v != "x":
                    argv[int(path[3:])] = (f2i(float(v)) if "." in v else int(v, 0)) & 0xFFFFFFFF
        w.argv = argv
        before = len(cover)
        A = RetailSide(w, limit, a, z)
        A.run(BASE + a, argv, cover, havoc, TA)
        B = OurSide(w, limit, im, im.sec[sec] + start, size)
        B.run(im.sec[sec] + start, argv, None, havoc, TA)
        la, lb = A.log, B.log
        if len(cover) > before:
            corpus.append(w)
        n = min(len(la), len(lb))
        k = next((i for i in range(n) if la[i] != lb[i]), None)
        if A.bad == "limit" or B.bad == "limit":
            # both are cut off: only the common part counts
            if k is not None and (la[k][0] == "END" or lb[k][0] == "END"):
                k = None
        elif k is None and len(la) != len(lb):
            k = n
        if A.bad is None:
            full += 1
        tl += len(la)
        if (
            k is None
            and A.bad is None
            and (retkind(d) in ("int", "bool", "float", "ptr"))
            and A.canon(A.result) != B.canon(B.result)
            and not (retkind(d) == "bool" and A.result & 255 == B.result & 255)
        ):
            k = len(la)
            la = la + [("RESULT", A.canon(A.result))]
            lb = lb + [("RESULT", B.canon(B.result))]
        if k is not None and (A.low or B.low):
            null += 1
        elif k is not None:
            res.append((seed, k, la, lb, A.bad, B.bad))
            bad.append(w)
        else:
            ok += 1
    if bad and not REPLAY:
        import pickle

        for w in bad:
            w.plan = None
            w.retp = dict(RETP)
        pickle.dump(bad[:20], open("/tmp/emulate_%s.pkl" % re.sub(r"\W+", "_", d)[:60], "wb"))
    if COVER:
        import json

        try:
            C = json.load(open(COVER))
        except Exception:
            C = {}
        now = {x - a for x in cover} | set(C.get(d, [[], 0])[0])
        C[d] = [sorted(now), C.get(d, [[], 0])[1] + runs]
        json.dump(C, open(COVER, "w"))
        cover = {x + a for x in now}
    allc = code_of(a, z)
    un = sorted(allc - cover)
    print(
        "%-62s runs %d same %d%s, to the end %d, calls %d, code seen %d%%"
        % (
            d[:62],
            runs,
            ok,
            ", %d used a bad pointer" % null if null else "",
            full,
            tl,
            100 * len(allc & cover) // len(allc),
        ),
        flush=True,
    )
    if un and verbose:
        R = []
        for x in un:
            if R and x == R[-1][1] + 4:
                R[-1][1] = x
            else:
                R.append([x, x])
        print("     not seen:", " ".join("%x-%x" % (p - a, q - a) for p, q in R)[:300])
    if res and verbose:
        for seed, k, la, lb, ba, bb in res[:verbose]:
            print("  seed", seed, "call", k, "of", len(la), len(lb), "ends", ba, bb)
            for i in range(max(0, k - 2), k):
                print("     both  ", la[i][0], la[i][1] and str(la[i][1])[:80])
            x = la[k] if k < len(la) else ("none",)
            y = lb[k] if k < len(lb) else ("none",)
            if len(x) == len(y) == 4 and x[:3] == y[:3]:
                da, db = dict(x[3]), dict(y[3])
                print("     at", x[1][:80], "memory:")
                for q in sorted(set(da) | set(db)):
                    if da.get(q) != db.get(q):
                        print("        %x retail %s ours %s" % (q, show(da.get(q)), show(db.get(q))))
            elif x[0] == y[0] == "END":
                da, db = dict(x[2]), dict(y[2])
                print("     at end memory:", x[1], y[1])
                for q in sorted(set(da) | set(db)):
                    if da.get(q) != db.get(q):
                        print("        %x retail %s ours %s" % (q, show(da.get(q)), show(db.get(q))))
            else:
                print("     retail", show(x[:3])[:900])
                print("     ours  ", show(y[:3])[:900])
    return res


if __name__ == "__main__":
    import argparse

    ap = argparse.ArgumentParser()
    ap.add_argument("regex")
    ap.add_argument("--runs", type=int, default=60)
    ap.add_argument("--seed", type=int, default=1)
    ap.add_argument("-v", type=int, default=2)
    ap.add_argument("--havoc", type=int, default=0)
    ap.add_argument("--through", default="")
    ap.add_argument("--one", type=int)
    ap.add_argument("--replay")
    ap.add_argument("--cover")
    ap.add_argument("--unmatched", action="store_true")
    ap.add_argument("--behind", type=int, default=4)
    ap.add_argument("--again", type=int, default=0)
    ap.add_argument("--strings", action="store_true")
    ap.add_argument("--watch", default="")
    ap.add_argument("--nth", type=int)
    ap.add_argument("--limit", type=int, default=4000)
    ap.add_argument("--set", default="")
    ap.add_argument("--all", action="store_true")
    ap.add_argument("objs", nargs="*")
    o = ap.parse_args()
    seen = set()
    TA = o.all
    ONE = o.one
    COVER = o.cover
    STRINGS = o.strings
    BEHIND = o.behind
    AGAIN = o.again
    WATCH = [int(x, 16) for x in o.watch.split(",") if x]
    REPLAY = __import__("pickle").load(open(o.replay, "rb")) if o.replay else None
    REPLAY = REPLAY[o.nth : o.nth + 1] if o.nth is not None else REPLAY
    LIMIT = o.limit
    SETS = [(x.split("=")[0], x.split("=")[1].split("|")) for x in o.set.split(",") if x]
    if o.through:
        THROUGH |= {n for n in retail.funcs if re.search(o.through, dm(n))}
    only = set(__import__("json").load(open("build/report.json"))["nonmatching"]) if o.unmatched else None
    for p in o.objs or sorted(glob.glob("build/*.o")):
        ob = Obj(p)
        fs = [
            f
            for f in ob.functions()
            if f[0] in retail.funcs
            and f[0] not in seen
            and retail.funcs[f[0]][0] in game
            and re.search(o.regex, dm(f[0]))
            and (only is None or dm(f[0]) in only)
        ]
        if not fs:
            continue
        im = Image(ob)
        STUBADR.update(range(STUB, STUB + 16 * len(STUBS), 16))
        for n, sec, st, sz in fs:
            seen.add(n)
            test(n, im, sec, st, sz, o.runs, o.seed, o.v, o.havoc)
    if not seen:
        sys.exit("NOTHING TESTED: no function that fits %r is in %s" % (o.regex, ", ".join(o.objs) or "build/*.o"))
