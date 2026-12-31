# Build target

Only this exact build is supported.

| | |
| --- | --- |
| Game | Run Sackboy! Run! 1.0.4 (version code 42) for Android, `com.playstation.runsackboyrun` |
| Library | `lib/armeabi-v7a/libRSBR.so` (32-bit ARM, the only one in the APK) |
| Size | 2262148 bytes |
| SHA-1 | `aa86ba22925a2edf993df80af26204b2783c91e6` |
| SHA-256 | `80ccb30e7f0db7c565bbef40653c8499786fc026178bace1664d4216cec77b09` |

## How the original library was compiled

Worked out from the library itself and confirmed by functions that come out identical:

- **clang 3.5**, named in the library's `.comment` section. The copy in Android NDK r10e reproduces the code.
- ARM (not Thumb) code for Cortex-A8 with NEON, soft-float calling convention, position independent, no frame pointer.
- **`-O3`**, without run-time type information (the vtables of the original have none), without exceptions and without fast math. Settled in two rounds: 11 setups (`-O2`,
  `-O3`, one or two passes, link-time optimization) on about 900 matched functions, then 14 variations of `-O3` on 997. `-O3`
  in one pass came first both times. Only three functions preferred another setup, which points to their source.
- **Very probably compiled on Windows.** clang sorts some lists with the `qsort` of the computer it runs on, and equal
  elements come out in another order on Windows than on Linux. `tools/windows-qsort.c` gives the compiler the Windows order.
  Tested on five versions of the source that were written without it: 7 more functions matched and none stopped matching.
  A third order, as a control, gained 2 and lost 2.
- **The menu pages were probably compiled as one big source file.** clang 3.5 duplicates loops (loop unswitching) only until
  a limit for the whole file is used up, and the original's menu pages look as if it was. Here they are separate files, so
  `tools/build.py` turns that step off for `src/Menu*.cpp`: 2 more functions match, none stops matching. This is an
  explanation that fits, not a proven one.
- The standard library is GNU libstdc++ 4.8 (`std::string` with a shared empty string).

The library still has the names of its exported functions and global variables, so those names are the original ones.
Names of parameters, local variables, most class fields and all enum values are not in it. They are worked out from
what the code does.
