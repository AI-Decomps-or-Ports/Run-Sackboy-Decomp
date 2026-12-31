#!/usr/bin/env python3
"""Fails if a tracked or staged file looks like game data. Run before every commit.
Rejects game file types, anything under game/, and any file that is byte for byte inside the retail library or data files
found in game/. It can't recognize every kind of game content: still look at what you commit."""
import glob
import os
import re
import subprocess
import sys
import zipfile

BAD = re.compile(r"\.(apk|obb|so|dex|png|jpe?g|webp|ttf|otf|mp3|ogg|wav|pvr|dds|pkm|fnt|pfb|arsc|bin|zip|o|bc)$", re.I)
files = subprocess.run(["git", "ls-files", "-z"], capture_output=True, text=True, check=True).stdout.split("\0")
inside = set()
for apk in glob.glob("game/*.apk"):
    z = zipfile.ZipFile(apk)
    inside |= {z.read(n) for n in z.namelist() if z.getinfo(n).file_size > 64}
wrong = []
for f in filter(None, files):
    if re.match(r"(game|toolchain|build)(/|$)", f) or os.path.islink(f) or BAD.search(f) or open(f, "rb").read() in inside:
        wrong.append(f)
print("\n".join("game file: " + f for f in wrong) or "guard: %d files, no game files" % (len(files) - 1))
sys.exit(bool(wrong))
