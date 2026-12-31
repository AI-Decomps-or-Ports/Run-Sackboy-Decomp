#!/usr/bin/env python3
"""Joins our object files with the libraries of the original to build/libRSBR.so. Start it with scripts/link.sh, which
downloads the libraries first.

Left out:
  * CompanionUtilTokenUtil_sceConvert and _sceInvert, see the end of docs/MATCHING.md. Nothing in the library needs them; only the
    login of the PlayStation companion app in Java would call them.
  * parts of the libraries that the game never uses: minizip, NVIDIA's nv_apk and MD5.

usage: scripts/link.sh [--no-build]"""
import glob
import os
import shutil
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

import build
from elf import LIBRARY, Retail, demangle

OUT = "build/libRSBR.so"
ORIGINAL = "game/libRSBR.so"
SOURCES = "toolchain/libraries/"
PREBUILT = build.NDK + "/toolchains/arm-linux-androideabi-4.8/prebuilt/linux-x86_64"
SYSTEM = build.NDK + "/platforms/android-16/arch-arm/usr/lib"
CPP_LIBRARY = build.NDK + "/sources/cxx-stl/gnu-libstdc++/4.8/libs/armeabi-v7a/libgnustl_static.a"

FREETYPE = """base/ftsystem base/ftinit base/ftdebug base/ftbase base/ftbbox base/ftbdf base/ftbitmap base/ftcid base/ftfstype
base/ftgasp base/ftglyph base/ftgxval base/ftlcdfil base/ftmm base/ftotval base/ftpatent base/ftpfr base/ftstroke base/ftsynth
base/fttype1 base/ftwinfnt base/ftxf86 autofit/autofit bdf/bdf cache/ftcache cff/cff cid/type1cid gxvalid/gxvalid gzip/ftgzip
lzw/ftlzw otvalid/otvalid pcf/pcf pfr/pfr psaux/psaux pshinter/pshinter psnames/psnames raster/raster sfnt/sfnt smooth/smooth
truetype/truetype type1/type1 type42/type42 winfonts/winfnt"""
ZLIB = "adler32 compress crc32 deflate infback inffast inflate inftrees trees uncompr zutil"
JPEG = """jaricom jcapimin jcapistd jcarith jccoefct jccolor jcdctmgr jchuff jcinit jcmainct jcmarker jcmaster jcomapi jcparam jcprepct
jcsample jctrans jdapimin jdapistd jdarith jdatadst jdatasrc jdcoefct jdcolor jddctmgr jdhuff jdinput jdmainct jdmarker jdmaster
jdmerge jdpostct jdsample jdtrans jerror jfdctflt jfdctfst jfdctint jidctflt jidctfst jidctint jmemmgr jmemnobs jquant1 jquant2
jutils cdjpeg rdbmp rdcolmap rdppm rdswitch rdtarga transupp wrbmp wrgif wrppm wrtarga"""


def library_sources():
    """(source file, object file, flags). The flags follow from the functions that the original has and has not."""
    for name in FREETYPE.split():
        yield (SOURCES + "freetype/src/%s.c" % name, "build/lib/freetype-%s.o" % name.split("/")[1],
               ["-I" + SOURCES + "freetype/include", "-DFT2_BUILD_LIBRARY"])
    for name in ZLIB.split():
        # Without files and without its own zcalloc: that is why the game hands over its own.
        yield SOURCES + "zlib/%s.c" % name, "build/lib/zlib-%s.o" % name, ["-I" + SOURCES + "zlib", "-DZ_SOLO"]
    for name in JPEG.split():
        yield SOURCES + "jpeg/%s.c" % name, "build/lib/jpeg-%s.o" % name, ["-I" + SOURCES + "jpeg"]


def compile_libraries():
    os.makedirs("build/lib", exist_ok=True)
    if not os.path.exists(SOURCES + "jpeg/jconfig.h"):
        shutil.copy(SOURCES + "jpeg/jconfig.txt", SOURCES + "jpeg/jconfig.h")
    env = dict(os.environ, LD_LIBRARY_PATH="toolchain/shim", LD_PRELOAD=os.path.abspath(build.QSORT))
    flags = [f for i, f in enumerate(build.FLAGS) if "gnu-libstdc" not in f and f not in ("-isystem", "-Iinclude", "-fno-rtti")]

    def one(job):
        source, target, extra = job
        if os.path.exists(target) and os.path.getmtime(target) > os.path.getmtime(__file__):
            return None
        done = subprocess.run([build.CLANG[:-2], *flags, *extra, "-c", source, "-o", target], env=env, capture_output=True,
                              text=True)
        return done.returncode and source + "\n" + done.stderr
    jobs = list(library_sources())
    with ThreadPoolExecutor() as pool:
        errors = [e for e in pool.map(one, jobs) if e]
    if errors:
        sys.exit("\n".join(errors))
    return [target for _, target, _ in jobs]


def link(libraries):
    done = subprocess.run(
        [PREBUILT + "/bin/arm-linux-androideabi-ld", "-shared", "--no-undefined", "-soname", "libRSBR.so", "-o", OUT + ".new",
         "-L" + SYSTEM, SYSTEM + "/crtbegin_so.o", *sorted(glob.glob("build/*.o")), *libraries,
         # The memory functions come from Android's own small libstdc++.so, as in the original, and std::string from GNU's.
         "-lstdc++", CPP_LIBRARY, "-lc", "-lm", "-llog", "-ldl", "-lGLESv2", "-lEGL", "-lOpenSLES", "-lz", "-landroid",
         PREBUILT + "/lib/gcc/arm-linux-androideabi/4.8/armv7-a/libgcc.a", SYSTEM + "/crtend_so.o"],
        capture_output=True, text=True)
    if done.returncode:
        sys.exit(done.stderr)
    os.replace(OUT + ".new", OUT)                            # at once, since tools/play.py may be running


def exports(library):
    symbols = library.elf.get_section_by_name(".dynsym").iter_symbols()
    return {s.name: s["st_info"]["type"] for s in symbols if s["st_shndx"] != "SHN_UNDEF" and s["st_value"]}


def check():
    """Which names of the original does ours not have?"""
    if not os.path.exists(ORIGINAL):
        return
    theirs, ours = exports(Retail(ORIGINAL)), exports(Retail(OUT))
    theirs = {n: t for n, t in theirs.items() if n and not n.strip("_").endswith(("bss_start", "bss_end", "end"))}
    missing = sorted(n for n in theirs if n not in ours)
    readable = dict(zip(missing, demangle(missing)))
    game = [n for n in missing if not LIBRARY.match(readable[n])]
    print("%d of %d names of the original are there" % (len(theirs) - len(missing), len(theirs)))
    print("Missing, from the game: " + (", ".join(readable[n] for n in game) or "none"))
    print("Missing, from libraries: " + (", ".join(readable[n] for n in missing if n not in game) or "none"))


def main():
    if "--no-build" not in sys.argv and not build.build():
        return 1
    link(compile_libraries())
    print("%s: %d bytes" % (OUT, os.path.getsize(OUT)))
    check()
    return 0


if __name__ == "__main__":
    sys.exit(main())
