#!/usr/bin/env python3
"""Compiles src/*.cpp the way the original game was built: clang 3.5 with -O3. Objects go to build/.
docs/BUILD-TARGET.md says how these settings were found."""
import glob
import os
import subprocess
import sys
from fnmatch import fnmatch
from concurrent.futures import ThreadPoolExecutor

NDK = "toolchain/android-ndk-r10e"
QSORT = "toolchain/shim/libwindows-qsort.so"      # the original was very probably compiled on Windows, see BUILD-TARGET.md
CLANG = NDK + "/toolchains/llvm-3.5/prebuilt/linux-x86_64/bin/clang++"
FLAGS = ("-target armv7-none-linux-androideabi -mfloat-abi=softfp -mfpu=neon -marm -mcpu=cortex-a8 -O3 "
         "-fomit-frame-pointer -fpic -fno-exceptions -fno-rtti -Iinclude -Wno-everything").split()
FLAGS += ["--sysroot=" + NDK + "/platforms/android-16/arch-arm"]
for folder in ("include", "libs/armeabi-v7a/include"):
    FLAGS += ["-isystem", NDK + "/sources/cxx-stl/gnu-libstdc++/4.8/" + folder]

# clang 3.5 stops duplicating loops (loop unswitching) when it has done it often enough in one source file. In the original
# AppMain.cpp and all menu pages were one file, and that limit was used up early, so here they are compiled without it.
NO_LOOP_COPIES = ["-mllvm", "-loop-unswitch-threshold=0"]
FILE_FLAGS = {"src/AppMain.cpp": NO_LOOP_COPIES, "src/Menu*.cpp": NO_LOOP_COPIES}


def flags_for(src):
    return FLAGS + [flag for pattern, flags in FILE_FLAGS.items() if fnmatch(src, pattern) for flag in flags]


def compile_one(src):
    base = "build/" + os.path.splitext(os.path.basename(src))[0]
    env = dict(os.environ, LD_LIBRARY_PATH="toolchain/shim", LD_PRELOAD=os.path.abspath(QSORT))
    r = subprocess.run([CLANG, *flags_for(src), "-c", src, "-o", base + ".o"], env=env, capture_output=True, text=True)
    if r.returncode:
        return src, r.stderr
    return src, None


def build(sources=None):
    os.makedirs("build", exist_ok=True)
    if not os.path.exists(QSORT):
        sys.exit("The compiler is not set up, run scripts/setup-toolchain.sh")
    if not sources:
        sources = sorted(glob.glob("src/*.cpp"))
        for old in glob.glob("build/*.o"):                   # no leftovers of removed source files
            os.remove(old)
    with ThreadPoolExecutor() as pool:
        bad = [x for x in pool.map(compile_one, sources) if x[1]]
    for src, err in bad:
        print("FAILED", src, "\n", err, file=sys.stderr)
    return not bad


if __name__ == "__main__":
    sys.exit(0 if build(sys.argv[1:]) else 1)
