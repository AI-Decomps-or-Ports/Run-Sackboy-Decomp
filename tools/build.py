#!/usr/bin/env python3
"""Compiles src/*.cpp the way the retail game was built: clang 3.5, then the optimizer a second time
(the retail code shows both passes, as link-time optimization does). Objects go to build/."""
import glob
import os
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

NDK = "toolchain/android-ndk-r10e"
CLANG = NDK + "/toolchains/llvm-3.5/prebuilt/linux-x86_64/bin/clang++"
FLAGS = ("-target armv7-none-linux-androideabi -mfloat-abi=softfp -mfpu=neon -marm -mcpu=cortex-a8 -O2 "
         "-fomit-frame-pointer -fpic -fno-exceptions -Iinclude -Wno-everything").split()
FLAGS += ["--sysroot=" + NDK + "/platforms/android-16/arch-arm"]


def compile_one(src):
    base = "build/" + os.path.splitext(os.path.basename(src))[0]
    env = dict(os.environ, LD_LIBRARY_PATH="toolchain/shim")
    for cmd in ([CLANG, *FLAGS, "-emit-llvm", "-c", src, "-o", base + ".bc"],
                [CLANG, *FLAGS, "-c", base + ".bc", "-o", base + ".o"]):
        r = subprocess.run(cmd, env=env, capture_output=True, text=True)
        if r.returncode:
            return src, r.stderr
    return src, None


def build(sources=None):
    os.makedirs("build", exist_ok=True)
    sources = sources or sorted(glob.glob("src/*.cpp"))
    with ThreadPoolExecutor() as pool:
        bad = [x for x in pool.map(compile_one, sources) if x[1]]
    for src, err in bad:
        print("FAILED", src, "\n", err, file=sys.stderr)
    return not bad


if __name__ == "__main__":
    sys.exit(0 if build(sys.argv[1:]) else 1)
