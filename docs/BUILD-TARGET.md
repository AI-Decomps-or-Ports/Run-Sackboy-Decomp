# Build target

Only this exact retail build is supported.

| | |
| --- | --- |
| Game | Run Sackboy! Run! 1.0.4 (version code 42) for Android, `com.playstation.runsackboyrun` |
| Library | `lib/armeabi-v7a/libRSBR.so` (32-bit ARM, the only one in the APK) |
| Size | 2262148 bytes |
| SHA-1 | `aa86ba22925a2edf993df80af26204b2783c91e6` |
| SHA-256 | `80ccb30e7f0db7c565bbef40653c8499786fc026178bace1664d4216cec77b09` |

## How the retail library was compiled

Worked out from the library itself and confirmed by functions that come out identical:

- **clang 3.5**, named in the library's `.comment` section. The copy in Android NDK r10e reproduces the code.
- ARM (not Thumb) code for Cortex-A8 with NEON, soft-float calling convention, position independent, no frame pointer.
- **The optimizer ran twice**, as link-time optimization does. With one pass, `PlayerState::AddBubbles` differs by one
  branch; with two it is identical. `tools/build.py` compiles to LLVM bitcode and then optimizes that again.
- `-O2` and `-O3` gave the same result on the functions compared so far, so which one was used is not known yet.
  `-Os` does not match (it doesn't unroll loops the way the retail code does).

The library still has the names of its exported functions and global variables, so those names are the original ones.
Names of parameters, local variables, most class fields and all enum values are not in it. They are worked out from
what the code does.
