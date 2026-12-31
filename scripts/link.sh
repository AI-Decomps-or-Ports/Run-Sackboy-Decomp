#!/usr/bin/env bash
# Builds a complete libRSBR.so out of our source and the libraries that the original contains.
# The versions are the ones that the original names itself: FreeType 2.5.3 (FT_Library_Version), "libjpeg 9a 19-Jan-2014" and
# "inflate 1.2.6" of zlib. Their source is downloaded to toolchain/libraries and never goes into the repository.
set -euo pipefail
cd "$(dirname "$0")/.."
[ -d toolchain/android-ndk-r10e ] || scripts/setup-toolchain.sh
mkdir -p toolchain/libraries

fetch() {  # name, address, checksum
  [ -d "toolchain/libraries/$1" ] && return
  local pack="toolchain/libraries/$1.tar.gz"
  curl -fL -o "$pack" "$2"
  echo "$3  $pack" | sha256sum -c -
  mkdir "toolchain/libraries/$1.new"
  tar xzf "$pack" -C "toolchain/libraries/$1.new" --strip-components=1
  mv "toolchain/libraries/$1.new" "toolchain/libraries/$1"
  rm "$pack"
}
fetch freetype https://github.com/freetype/freetype/archive/refs/tags/VER-2-5-3.tar.gz \
  4afed45b1ebd5b7f5cd763faf83e1f4eb5288169d47f874081371566ba1b44bb
fetch zlib https://github.com/madler/zlib/archive/refs/tags/v1.2.6.tar.gz \
  cc75a8cbc35a124ce1b0e37c412e9b61c61b5e36c57cf2aa5cd48b75a7bfa91f
fetch jpeg https://www.ijg.org/files/jpegsrc.v9a.tar.gz \
  c133068c1adebed7c36b95445fca78cf74849cd3fed0d05c5d211c8325b22740

python3 tools/link.py "$@"
