#!/usr/bin/env bash
# Downloads the compiler the retail game was built with: clang 3.5 from Android NDK r10e.
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p toolchain/shim
if [ ! -d toolchain/android-ndk-r10e ]; then
  curl -fL -o toolchain/ndk.zip https://dl.google.com/android/repository/android-ndk-r10e-linux-x86_64.zip
  unzip -q toolchain/ndk.zip 'android-ndk-r10e/toolchains/llvm-3.5/*' \
    'android-ndk-r10e/toolchains/arm-linux-androideabi-4.8/*' \
    'android-ndk-r10e/platforms/android-16/arch-arm/*' \
    'android-ndk-r10e/sources/cxx-stl/gnu-libstdc++/4.8/*' -d toolchain
  rm toolchain/ndk.zip
fi
# clang 3.5 wants the old ncurses 5 names; the version 6 libraries work in their place.
for lib in ncurses tinfo; do
  found=$(ls /usr/lib/x86_64-linux-gnu/lib$lib.so.6 /lib/x86_64-linux-gnu/lib$lib.so.6 2>/dev/null | head -1 || true)
  [ -n "$found" ] && ln -sf "$found" "toolchain/shim/lib$lib.so.5"
done
# The original was very probably compiled on Windows, whose sort puts equal elements in another order.
gcc -O2 -shared -fPIC -o toolchain/shim/libwindows-qsort.so tools/windows-qsort.c
LD_LIBRARY_PATH=toolchain/shim toolchain/android-ndk-r10e/toolchains/llvm-3.5/prebuilt/linux-x86_64/bin/clang --version | head -1
