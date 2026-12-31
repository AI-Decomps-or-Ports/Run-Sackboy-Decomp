# Run Sackboy! Run! Decompilation

> **🚧 Work in progress.** Live numbers are in the chart below and in [docs/PROGRESS.md](docs/PROGRESS.md).

A decompilation of **Run Sackboy! Run!** for Android (Firesprite / Sony, 2014), version 1.0.4: C++ source that compiles
back to the same machine code as the retail game.

![Progress](docs/progress.svg)

The count covers the game's own 1,735 named functions. Libraries built into the game (FreeType, libjpeg, zlib, the C++
runtime) and small internal functions whose names were stripped are not counted.

## Clean-room policy

- Built **only** from a legally owned copy of the retail game.
- **No leaked source code** is used or referenced. The function and global variable names are the ones left in the retail
  library's own symbol table. All other names come from what the code does.
- **No game files** are included: no APK, OBB, pictures, models, levels, music or text. You need your own copy.

## Building and verifying

Only one exact build is supported: see [docs/BUILD-TARGET.md](docs/BUILD-TARGET.md).

You need 64-bit Linux, Python 3, `c++filt` (binutils), `curl`, `unzip` and ncurses 6.

```sh
pip install -r tools/requirements.txt
scripts/setup-toolchain.sh                                    # downloads clang 3.5 (Android NDK r10e, 1.1 GB)
mkdir -p game
unzip -j /path/to/your.apk lib/armeabi-v7a/libRSBR.so -d game
python3 tools/verify.py                                       # compile src/ and compare every function
python3 tools/verify.py --diff 'AppMain::GetGame'             # show what differs, by name
python3 tools/show.py '^AppMain::GetGame'                     # read the original as annotated assembly
```

## How correctness is checked

Every function is compiled with the compiler the game was built with and compared with the retail library, instruction by
instruction (`tools/verify.py`). A function counts as matched only when:

- it is the same size and every instruction is identical;
- every call goes to the same function, checked by name;
- every global variable, string and constant it uses is the same one.

So "matches" means the same instructions using the same things. It does not mean a whole library that is identical byte
for byte: addresses differ, and nothing has been linked or run yet.

## AI disclosure

**This decompilation is made with heavy AI assistance.** Claude (Anthropic) writes the source, the tools and the
documentation. The project's owner directs it, reviews it and decides what goes public. Commits with AI-made changes
carry an `AI-assisted:` trailer naming the model. AI output is not trusted on its own: every function is checked as
described above, and the ones that don't match are listed.

## Credits

- **Firesprite**: developer of Run Sackboy! Run!
- **Sony Interactive Entertainment** (formerly Sony Computer Entertainment): publisher, and owner of LittleBigPlanet and
  Sackboy.
- **Capstone**, **pyelftools** and the **Android NDK**.

This is an unofficial fan project. It is not affiliated with or endorsed by Firesprite or Sony. It is not for sale and
never will be.

## License

- `tools/` and `scripts/` are MIT-licensed (see `LICENSE-tools`).
- The documentation is licensed CC BY 4.0 (see `LICENSE-docs`).
- No license is claimed over the reconstructed game code in `src/` and `include/`. The original game and all of its data
  belong to their owners and are not included here.
