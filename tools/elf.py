"""Reads the retail library: function symbols, call targets and global-offset-table entries."""
import re
import struct
import subprocess

from elftools.elf.elffile import ELFFile

LIBRARY = re.compile(
    r"^(FT_|FTC_|ft_|af_|TT_|tt_|PS_Conv|ps_|j[a-z]+_|jpeg|jround|unz|call_z|fill_|inflate|deflate|adler|crc32"
    r"|compress|uncompress|zlib|zError|get_crc|_Unwind|___Unwind|__|std::|operator|MD5|NV|Nv|keymatch|read_"
    r"|set_qu|set_sa|write_|restore_core|void std|app_dummy)")


# Two pieces of libstdc++'s std::string that lost their names in the library. How they were identified: the code at 0x1dd350
# is a single jump to operator delete, as _Rep::_M_destroy is; the function after it (_Rep::_M_dispose) returns early when its
# argument is the address 0x331820, as it does for the shared empty string.
# The others were identified by comparing their bytes with every std::string function of the NDK's libgnustl_static.a.
UNNAMED = {0x331820: "_ZNSs4_Rep20_S_empty_rep_storageE", 0x1DD350: "_ZNSs4_Rep10_M_destroyERKSaIcE",
           0x1DD510: "_ZNSs12_M_leak_hardEv", 0x1DDA08: "_ZNSs6assignEPKcj", 0x1DEED8: "_ZNSsC1EPKcRKSaIcE",
           0x1DD3AC: "_ZNSs9_M_mutateEjjj", 0x1DDEF4: "_ZNSs7reserveEj", 0x1DDFAC: "_ZNSs6appendERKSs",
           0x1DE134: "_ZNSs6appendEPKcj", 0x1DE510: "_ZNSsC1ERKSs", 0x1DE598: "_ZNSs6assignERKSs",
           0x1DD074: "_ZNKSs7compareEPKc"}


def demangle(names):
    out = subprocess.run(["c++filt"], input="\n".join(names), text=True, capture_output=True, check=True).stdout
    return out.split("\n")[:len(names)]


class Retail:
    def __init__(self, path):
        self.data = open(path, "rb").read()
        self.elf = ELFFile(open(path, "rb"))
        dyn = self.elf.get_section_by_name(".dynsym")
        self.funcs = {}      # mangled -> (address, size)
        self.names = {}      # address -> [mangled]
        self.objects = {}    # address -> mangled data symbol
        for s in dyn.iter_symbols():
            if not s["st_value"]:
                continue
            kind = s["st_info"]["type"]
            if kind == "STT_FUNC":
                self.funcs[s.name] = (s["st_value"], s["st_size"])
                self.names.setdefault(s["st_value"], []).append(s.name)
            elif kind == "STT_OBJECT":
                self.objects[s["st_value"]] = s.name
        self.got = self.elf.get_section_by_name(".got")["sh_addr"]
        self.got_names = {}  # GOT entry address -> symbol name, or "@address" for a local one
        for sec in (".rel.dyn", ".rel.plt"):
            for r in self.elf.get_section_by_name(sec).iter_relocations():
                sym = r["r_info_sym"]
                if sym:
                    self.got_names[r["r_offset"]] = dyn.get_symbol(sym).name
                else:
                    address = self.word(r["r_offset"])
                    self.got_names[r["r_offset"]] = UNNAMED.get(address, "@%x" % address)
        self.plt = self._plt()

    def offset(self, address):
        for seg in self.elf.iter_segments():
            if seg["p_type"] == "PT_LOAD" and seg["p_vaddr"] <= address < seg["p_vaddr"] + seg["p_filesz"]:
                return address - seg["p_vaddr"] + seg["p_offset"]
        return None

    def word(self, address):
        o = self.offset(address)
        return struct.unpack_from("<I", self.data, o)[0] if o is not None else None

    def bytes(self, address, size):
        o = self.offset(address)
        return self.data[o:o + size] if o is not None else b""

    def _plt(self):
        sec = self.elf.get_section_by_name(".plt")
        base, code, out = sec["sh_addr"], sec.data(), {}

        def imm(w):
            v, r = w & 255, 2 * ((w >> 8) & 15)
            return ((v >> r) | (v << (32 - r))) & 0xFFFFFFFF if r else v
        i = 0
        while i <= len(code) - 12:
            a, b, c = struct.unpack_from("<3I", code, i)
            if a >> 12 == 0xE28FC and b >> 12 == 0xE28CC and c >> 12 == 0xE5BCF:
                slot = base + i + 8 + imm(a) + imm(b) + (c & 0xFFF)
                if slot in self.got_names:
                    out[base + i] = self.got_names[slot]
                i += 12
            else:
                i += 4
        return out

    def target(self, address):
        """Name of a branch target: an import/export through the PLT, a symbol, or a bare address."""
        if address in self.plt:
            return self.plt[address]
        if address in self.names:
            return self.names[address][0]
        return UNNAMED.get(address, "@%x" % address)

    def game_functions(self):
        """address -> (size, mangled, demangled), leaving out FreeType, libjpeg, zlib, the C++ runtime and so on."""
        items = [(a, self.funcs[n[0]][1], n[0]) for a, n in self.names.items()]
        out = {}
        for (a, z, m), d in zip(items, demangle([i[2] for i in items])):
            if z and not LIBRARY.match(d):
                out[a] = (z, m, d)
        return out
