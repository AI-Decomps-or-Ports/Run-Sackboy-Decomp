#!/usr/bin/env python3
"""Names functions of the C++ library that lost their names in the game's library.

The game contains a copy of the NDK's libgnustl_static.a. An address gets a name only if every instruction there is identical
to that function in the NDK (except the address fields that the linker fills in), and no differently coded function fits too.
usage: tools/library_names.py <hex address>..."""
import glob
import os
import struct
import subprocess
import sys
import tempfile

import verify

NDK = "toolchain/android-ndk-r10e/"
ARCHIVE = NDK + "sources/cxx-stl/gnu-libstdc++/4.8/libs/armeabi-v7a/libgnustl_static.a"


def fits(retail, obj, address, section, start, size):
    relocations, code = obj.relocs.get(section, {}), obj.data[section]
    for i in range(0, size & ~3, 4):
        mine, theirs = struct.unpack_from("<I", code, start + i)[0], retail.word(address + i)
        if start + i in relocations:
            if relocations[start + i][0] in verify.CALLS and (theirs is None or mine >> 24 != theirs >> 24):
                return False
        elif mine != theirs:
            return False
    return True


def main():
    retail = verify.Retail("game/libRSBR.so")
    archiver = glob.glob(NDK + "toolchains/arm-linux-androideabi-4.8/prebuilt/*/bin/*-ar")[0]
    archive = os.path.abspath(ARCHIVE)
    with tempfile.TemporaryDirectory() as folder:
        subprocess.run([os.path.abspath(archiver), "x", archive, "string-inst.o"], cwd=folder, check=True)
        obj = verify.Obj(folder + "/string-inst.o")
        for text in sys.argv[1:]:
            address = int(text, 16)
            names = [name for name, section, start, size in obj.functions() if fits(retail, obj, address, section, start, size)]
            print("%x %s" % (address, " ".join(names) or "?"))


if __name__ == "__main__":
    main()
