# Contributing

These rules apply to everyone, including AI assistants.

## Clean-room policy

- Work **only** from the retail game you own, the exact build in [docs/BUILD-TARGET.md](docs/BUILD-TARGET.md).
- **Never** use, open or reference leaked source code. Function and global variable names come from the retail library's
  own symbol table; every other name must come from what the code does.
- **Never** commit game files: the APK, the OBB files, the library, or anything extracted from them (pictures, models,
  levels, music, text, tuning files, shaders). Keep them in the ignored `game/` folder or outside the checkout.
  `tools/guard.py` catches known file types; it does not detect all game content, so review what you stage.

## Zero logic drift

- Do not change game logic, even where it looks redundant or odd. Mark oddities with an `// ORIGINAL BEHAVIOR:` comment
  instead of fixing them. Removing or improving things belongs in a port, not here.
- A change may never make a matching function stop matching.
- A function that is written but doesn't match stays listed in [docs/PROGRESS.md](docs/PROGRESS.md) with the reason.
- A *matching aid* (code that exists only to make the compiler produce the same instructions) is allowed only when no
  real reconstruction is found, and must be marked `MATCHING AID (not original code)` with why it is needed.

## Names

- Keep the original names of functions and global variables exactly.
- Fields, parameters and locals: `camelCase`, named for what the code does with them. Constants and enum values:
  `UPPER_SNAKE_CASE`.
- If a meaning is inferred but not confirmed, say "probably" in the comment. If it is unknown, use a plain name with the
  offset (`counterF38`) or `UNKNOWN(from, to)`. Never invent a meaning.

## Before committing

```sh
python3 tools/progress.py   # builds, verifies, refreshes the progress files
python3 tools/guard.py      # no game files
```

Work in small batches, one logical change per commit. Mark AI-made commits with an `AI-assisted: <model>` trailer.

## License of contributions

By contributing you agree that code in `tools/` and `scripts/` is released under the MIT license (`LICENSE-tools`), and
documentation under CC BY 4.0 (`LICENSE-docs`). No license is claimed over `src/` and `include/`.
