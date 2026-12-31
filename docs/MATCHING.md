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
- **`X::X()` called as `C2`** (`_ZN..C2Ev`) means that the constructor was inline and visible to the caller: the compiler then
  replaces `C1` by `C2`. A call to `C1` means it is defined in another file.
- **A value returned as a constant 0 or 1** by a function in the same file is known to its callers. If the original still
  carries the value around, the function was in another file, or can return both.
- **`x += (b - x) * t`** through an `operator+=` of a struct reads the old value a second time, `x = x + (b - x) * t` once. That
  changes the order of the operands of the last addition.
- **A template or inline function instead of a macro**: in `if (a) { DELETE(p) }` the compiler joins both conditions; if the
  test and the delete come from an inline function, it does not.
- **`FVec2` parameters by value or by reference** to an inline constructor: by value they can become pairs of integers, which
  gives plain `str` and `stm`; a helper that then reads the members back gives one vector constant.
- **`if (a) .. else if (b)` or `switch`**: the order of the blocks at the end follows the order of the tests. Turning round two
  `else if` branches that exclude each other is worth a try before anything else.
- **`while (cond) { if (i >= n) break; i++; }`** compares the old `i` in the loop's last test; `while (cond && i++ < n)` does so
  too, but leaves `i` one further.
- **The order of `a + b` and `a * b` for floats** is set by the compiler, not only by the source: what became known first goes
  to the left. Every load, call and division counts one further, every calculation is one more than its latest input. Only a
  tie keeps the source order. If operands are the wrong way round, a load is in the wrong place, or a value is stored and
  read again (`p.x += scroll; old = p; ... p += step`).
- **`x -= y * 5.0f`** comes out as `x + y * -5.0f` with `x` first; `x += y * -5.0f` puts the product first.
- **`vld1.64 {..}, [r:0x80]` on a global** (instead of `vld1.32`) means that the file defines the global, not only declares it.
- **Why something was or wasn't inlined:** compile the file with `-Rpass-analysis=inline`; it prints the cost and the limit of
  every call. `inline` raises the limit, one block without branches raises it, and so do many vector instructions.
- **Two struct copies of one value** (`a = m; b = m`) load it again; copied row by row they don't.
- **A clamp and a branch on one comparison** come from `if (x >= 1) x = 1; if (x >= 1) ...`.
- **Unnamed functions of the standard library:** `tools/library_names.py` finds out which one an address is.
- **Loop unswitching has a budget for the whole source file.** The original compiled `AppMain.cpp` and all menu pages as
  one file, so the later functions there have loops with a constant condition left inside, which the compiler moves out
  in our smaller files. `-mllvm -loop-unswitch-threshold=0` on such a file gives the original's form.
- **`if (!call())`** gives `cmp #0; beq`, `if (call() == true)` gives `cmp #1; bne`. `cmp #0` on a flag right after branches
  join means that the variable is an `int`, not a `bool`.
- **`!found && count < 4` and `count < 4 && !found`** come out differently (`eor #1; tst #1` against `tst; addeq`): try
  both orders of `&&`.
- **`else if` chains** often come out with the blocks in reverse order. `cmp #4; cmpne #3` means two cases of a `switch` that
  hold the same code twice. The order of `case` blocks decides the order of the literal pool and which tails are merged.
- **Loops that are unrolled completely** are visible: the temporaries of all rounds share one place on the stack, and
  addresses such as `this + 0xb14` are worked out anew instead of being kept. Four calls in a row may be a loop.
- **A pointer kept in a register** over several statements is a local `Widget* w`; a pointer loaded each time is
  `member->` each time. A member loaded before the value to store is worked out: the store is in a small inline function.
- **Copies of a `FVec2`** through integer registers come from copying the struct, those through `s` registers from its
  fields. `FVec2 p = w->GetPosition(); p.y -= 1; w->SetPosition(p)` mixes both.
- **`x < 0 ? -x : x`** gives `vnegmi`, `fabsf` gives `vabs`. `x > c` jumps with `ble`, `!(x <= c)` with `bls`.
- **Constants that are off by one bit** were calculated: `6.2831807f / 360.0f`, `12.0f * (1.0f / 60.0f)`.
- **An array of constants stored one by one on the stack** was filled with calls of an inline function
  (`{MakeColour(1, 2, 3), ...}`); with plain numbers the compiler copies it from read-only data.
- **A static variable of an inline function** is reached over the GOT, that of a normal function is merged with the other
  statics of the file. If a member function's static has a name in the library, mark the function
  `__attribute__((used)) inline`.
- **`strlen` and `memcpy(length + 1)`** is the game's own copy function; `strcpy` stays a call.
- **Loops over arrays** use `u32 i`; with `int` the compiler chooses other index registers.
- **Two values set to the same constant** (`vmov s18, #1; vmov s16, s18`), or two `vmovgt` in a row in the wrong order: swap
  the *declarations* of the two variables. The order of the assignments changes nothing.
- **A result that another block writes** (`subs`, then `movlt r2, #0` in front of one call) came from the same call in both
  branches of an `if`, which the compiler joined: `if (n >= 0) x = f(n); else x = f(0);` instead of `x = f(n >= 0 ? n : 0)`.
- **Loop unswitching can also stop halfway:** the inner loop has two copies, but the loop around it doesn't. The budget was
  then partly used by earlier functions of the file. `-mllvm -loop-unswitch-threshold=50` shows whether that is the reason
  (World::PropExistsInQueue).
- **Reading all fields into named variables first** and calculating afterwards gives another order of loads than using them
  in place (AnimBlend::GetCurrentMatrix).
- **A named matrix and a temporary one are not the same:** big named variables get their own place on the stack for a limited
  time. Which one of two matrices has a name, and which is made first, decides the whole stack layout.
- **`static` variables that nothing in a file reads** still take their place among the others if they come from a header whose
  inline functions read them: see the menu colours at the top of `src/Player.cpp`.
- **Copying a matrix row by row** (`a.Row(0) = b.Row(0); ...`) loads and stores in turns; `a = b` loads several rows first.
- **A clamp with a second result** (`fade > 1` also sets `alpha = 255`): the value is worked out first and overwritten in the
  `if`. With an `else` the compiler moves everything that depends on it into the two branches.
- **`(colour & 0xffffff) | (alpha << 24)`** comes out as `uxtb; strb` to the fourth byte. Writing the byte through a `u8*`
  drops the `uxtb` and makes later fields load again.
- **`u16 a = f * 255.0f`** needs no `uxth` when `a` is passed on, `u16 a = (int)(f * 255.0f)` does.
- **A struct copied through integer registers next to one field that changes** (`FVec2 place(x, 38); place.x += 80; a = place`)
  keeps the changing field in an `r` register over the loop.
- **`c ? items[a].widget : items[b].widget`** picks between two addresses (`addne`), `items[c ? a : b]` calculates the index
  (`mla`). `c ? F(a) : F(b)` has two loads and one call, `F(c ? a : b)` one load.
- **A comparison used by every `case`** (`bool early = time < 1.0f;` before the `switch`) is done in each case, but its load
  comes once, before the jump.
- **Branches with the same start are merged at the top.** If the original repeats the first instructions in both, one side
  starts with something else, often a float calculation that comes out later.
- **The `inline` keyword** raises the limit for inlining (325 instead of 275); a definition inside the class doesn't. A big
  constructor in a class without the keyword stays a call.
- **An unused `this`** is still passed (`mov r0, r4`) to weak functions, not to those defined in the same file as strong ones.
