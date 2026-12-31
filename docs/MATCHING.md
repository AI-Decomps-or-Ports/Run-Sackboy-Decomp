# Matching notes

What has been learned about how the original was written and compiled. Add to this when you learn something new.

## Tools

| Command | Use |
| --- | --- |
| `tools/brief.py '<regex>' 0 40 --todo` | One line per function: find the easy ones |
| `tools/show.py '<regex>'` | A function as annotated assembly |
| `tools/vtable.py '<regex>'` | The virtual functions of a class, in order |
| `tools/verify.py` | Build and compare everything |
| `tools/verify.py --no-build --diff '<regex>'` | What still differs |

## Patterns

- **The compiler setting is `-O3`, one pass.** An early theory, that the optimizer ran twice, was wrong: it only happened to
  fit the first function tried.
- **Order matters.** Statements usually come out in source order. If two stores or loads are swapped, swap the lines.
  The order of `a + b` follows which one is loaded first.
- **`== true`**: `cmp r0, #1` on a `bool` means the source compared it with `true`. A plain `if (x)` gives `cmp r0, #0`.
- **A value loaded again** after a store usually means the two may overlap for the compiler: a `union`, a `char*` or `u8*`,
  or a global that is really used twice in the source.
- **`x | y` on bools** gives `orr` with both loaded; `||` gives two branches.
- **Copies of `FVec3`** are one 8-byte and one 4-byte move (`vldr`/`ldr`); `FVec4` is one `vld1.32`. Copy the struct as a
  whole, not field by field.
- **Loops over a small constant count** are unrolled: repeated blocks at a fixed distance are a loop over an array.
- **`mov r0, #0x..; mul`** or `add rX, rX, rX, lsl #n` before a load is an array index; the factor is the element size.
- **Weak functions** (`nm -D` shows `W`) were defined inside a class or in a header. Mark them `EMIT` when nothing in the
  source file uses them, so that the compiler keeps a copy.
- **`vmov.i32 d16, #0; vstr`** zeroes two neighbouring 4-byte fields; `vst1` with `q8` zeroes four, or is part of a
  `memset`.
- **Two copies of a destructor** (`D2` and `D0`) come from one virtual destructor.
- **Local statics** without an exported name are reached as `GOTOFF`; several in one file are merged into one block, so
  all of the file's statics have to be declared, in the right order, before those functions match.
