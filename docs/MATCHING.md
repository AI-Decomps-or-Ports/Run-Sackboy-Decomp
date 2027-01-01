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
| `tools/audit.py '<regex>'` | Wrong numbers, calls and members in functions that don't match |
| `tools/verify_data.py` | Compare all variables, tables and vtables, with the values set at the start |
| `tools/verify_data.py --show '<name>'` | The content of one variable in the original |
| `tools/file_map.py [--check]` | Which source file of the original each function was in, and what is elsewhere here |
| `tools/sort_functions.py src/X.cpp` | Puts the functions of a file in the original's order |

## Patterns

- **The compiler setting is `-O3`, one pass.** An early theory, that the optimizer ran twice, was wrong: it only happened to
  fit the first function tried.
- **Order matters.** Statements usually come out in source order. If two stores or loads are swapped, swap the lines.
  The order of `a + b` follows which one is loaded first.
- **`eor r0, #1; cmp r0, #1; bne`** after the test of a counter: the source left with `if (paused) return;` before
  `for (i = 0; i < count; i++)`. As a part of the loop's condition (`i < count && !paused`) it becomes `cmp r0, #0`.
- **`cmp r0, #1; movne r0, #a; moveq r0, #b; bl F`**: both branches of an `if` hold their own call (`x = F(b)`, `x = F(a)`), and
  the compiler joined them. A variable for the number, or `F(c ? b : a)`, gives `mov r1, #a; cmp r0, #0; movwne r1, #b`.
- **A value loaded before a test of a flag, or loaded again after it**, although nothing seems to write in between: the flag is
  `volatile` (`Prefab::pending`, which the loading thread changes). The compiler treats reading it like a write.
- **An address worked out before an `if` that alone uses it** (`&current` in `PrefabSequence::Next`): the source read the
  variable before the `if` (`int next = current + 1; if (...) current = next;`); the read moves into the `if`, the address stays.
- **Items of an array as `Item& item = items[i]` or as `items[i]`** also decides which variables are spilled to the stack.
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
  The budget is 100 and each duplicated loop takes its size away. It can also be used up in part:
  `World::PropExistsInQueue` matches when 25 to 66 are left at that point (and `Prefab::FindProp` is one loop with the
  test of `visibleOnly` inside, which compares the type as a `u16`). So another function of World.cpp has a loop that the
  compiler duplicated, and ours has that loop written twice or in another form. To test a function, try limits from 15 to
  90 with that option.
- **`if (!call())`** gives `cmp #0; beq`, `if (call() == true)` gives `cmp #1; bne`. `cmp #0` on a flag right after branches
  join means that the variable is an `int`, not a `bool`.
- **`!found && count < 4` and `count < 4 && !found`** come out differently (`eor #1; tst #1` against `tst; addeq`): try
  both orders of `&&`.
- **`else if` chains** often come out with the blocks in reverse order. `cmp #4; cmpne #3` means two cases of a `switch` that
  hold the same code twice. The order of `case` blocks decides the order of the literal pool and which tails are merged.
  Copies of the same clean-up code in several `case`s are kept as a jump table, shared labels become a bit test.
- **`items[i + N].x` every time or `Item& item = items[i + N]`** changes the size of a loop: the compiler keeps a pointer
  for the reference and works out the address again for the other form.
- **The order of the operands of `&`** decides which one is loaded first, also when one of them is a call.
- **A default value before an `if`** and a value set only in the `else` part give different registers and moves.
- **A function that doesn't match can hide a real mistake.** Compare the constants, member offsets and calls of both sides
  before calling a difference harmless: two wrong positions in the costume shop were found that way.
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
  inline functions read them: see `include/MenuColours.h`, which `Player.cpp` and `GameConfig.cpp` include.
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
- **A page inside a screen**: `Game` and `FrontEnd` contain the real pages, so page headers include `AppMainBase.h`, never
  `AppMain.h` or `AppMainInline.h`. What needs `Game` goes into `MenuPagesInline.h`; the `.cpp` includes `AppMainInline.h`.
- **A default argument of a constructor** (`Boosts(FVec2 position = FVec2(0, 0)) : position(position)`) stores the pair as one
  vector (`vstr d16`); an initializer with numbers stores two integers.
- **`i > 1` and `i - 1 > 0`** are not the same to the compiler: the second one keeps the smaller number in a register of its own.

## Left out on purpose

`Java_com_playstation_companionutil_CompanionUtilTokenUtil_sceConvert` (0x1c5ec0) and `..._sceInvert` (0x1c60d4) are not part of
this project. They belong to Sony's library for the companion login, not to the game, and contain a secret key of that login.
Writing them down would publish the key. Nothing in the library calls them; only Java could. Please don't add them.

## Source files of the original

The linker puts the functions of one source file next to each other: first its normal functions, in the order of the
source, then its inline functions (weak symbols), but only those that no earlier file has brought already. So a normal
function after an inline one starts a new file. More signs: all private variables of a file are in one block per section,
start-up functions and data follow the same order, a file with vector constants starts at a multiple of 16, and the files
of a folder are in alphabetical order (the folders: common, game, Android, engine).

`tools/file_map.py` holds the table, `tools/file_map.py --check` lists what stands in another file or in another order here.
The names are ours: they come from the classes and from the alphabet.

| Addresses | File | Border | Notes |
| --- | --- | --- | --- |
| 04a44c-04c5ec | AsyncFile | certain | Pak::* are inline functions that it brings |
| 04c5ec-04cd50 | BezierMesh | certain |  |
| 04cd50-04ed44 | FreeTypeFont | certain | brings `UTF8toUTF32` as an inline function |
| 04ed44-04f480 | FreeTypeFormat | certain |  |
| 04f480-10b958 | (FreeType and libjpeg) | certain |  |
| 10b958-10c718 | GetLoc | certain | our Locale.cpp; the name fits the alphabet better |
| 10c718-10ca58 | JPG | certain |  |
| 10ca58-10cfac | RemoteConfig | certain |  |
| 10cfac-10d5f0 | Ribbon | likely |  |
| 10d5f0-10d93c | VeryRandom | certain |  |
| 10d93c-10e410 | DailyPlayTime | certain | brings `PlayerState::SaveState` |
| 10e410-10e744 | Analytics | certain |  |
| 10e744-10e8f0 | AudioFX | likely |  |
| 10e8f0-115c70 | FrontEnd | certain | brings the functions of AnimBlend, GenericModel and SerialiseObject |
| 115c70-17e7e0 | AppMain | certain | brings all menu pages, PlayerState, `Matrix44::LookAt`; see below |
| 17e7e0-184394 | Game | certain | brings `ResetTutorialValues` and `PlayerState::SetMissionStat(int, float)` |
| 184394-1843d8 | GameCamera | certain |  |
| 1843d8-1866c0 | GameConfig | likely |  |
| 1866c0-186990 | GameMission | certain | only `Game::UpdateMission` |
| 186990-18730c | IntroStickers | certain |  |
| 18730c-188070 | Leaderboard | likely |  |
| 188070-188e00 | LeaderboardMain | certain |  |
| 188e00-189080 | LeaderboardManager | certain |  |
| 189080-18aa70 | Negativitron | likely | members of Player |
| 18aa70-18b8c0 | Parallax | certain |  |
| 18b8c0-198e60 | Player | certain |  |
| 198e60-1992a0 | PlayerAnim | certain | our AnimClip.cpp; it stands between Player and Prefab |
| 1992a0-19c2c0 | Prefab | certain |  |
| 19c2c0-1a0860 | PrefabProps | certain |  |
| 1a0860-1a1fb0 | PrefabRender | certain | brings `Matrix44::PointYAt` |
| 1a1fb0-1a21c0 | StickerBook | certain |  |
| 1a21c0-1a2c10 | Tether | certain |  |
| 1a2c10-1a354c | ToolTipManager | likely |  |
| 1a354c-1a3fc0 | VoucherServiceURL | likely |  |
| 1a3fc0-1aff50 | World | certain |  |
| 1aff50-1b1b94 | Audio (OpenSL) | certain |  |
| 1b1b94-1b4080 | Jni | certain |  |
| 1b4080-1baa54 | AndroidMain | certain |  |
| 1baa54-1beed0 | (zlib's minizip) | certain |  |
| 1beed0-1c0650 | android_native_app_glue | certain |  |
| 1c0650-1c1538 | nv_dds | likely | NVIDIA's sample library |
| 1c1538-1c18f0 | nv_apk | likely | NVIDIA's sample library |
| 1c18f0-1c19a0 | Obb | likely |  |
| 1c19a0-1c5ec0 | Resource | certain | brings `GenericModel::Init` and `Pak::Archive` |
| 1c5ec0-1c628c | CompanionUtil | certain | C and JNI code |
| 1c628c-1c6524 | Font | likely |  |
| 1c6524-1c78ec | GenericMesh | likely |  |
| 1c78ec-1cb888 | Particle | certain |  |
| 1cb888-1cc108 | PostEffects | certain |  |
| 1cc108-1d03f8 | PrimitiveBuffer | likely |  |
| 1d03f8-1d0da8 | Profile | certain | `CpuProfile` |
| 1d0da8-1d14bc | Program | certain | joined with Shaders, two functions of Shaders stop matching |
| 1d14bc-1d1d70 | Shaders | certain |  |
| 1d1d70-1d35fc | Texture | certain |  |
| 1d35fc-1d3f4c | VertexBuffer | likely | our BufferObject.cpp |
| 1d3f4c-1d73a0 | Hud | likely |  |
| 1d73a0-1db608 | Menu | likely |  |
| 1db608-1dba34 | Transition | likely |  |

What follows from this:

- **All menu pages were compiled in AppMain.cpp**, as classes in headers with the functions inside the class. The proof:
  their colours are private variables in AppMain's block (0x2419f0), next to the variables of the special stickers, the
  loading picture, the save symbol and the text of `GetCantAffordNeedBubblesString`. That is why small functions of AppMain
  are inlined in the pages, why loops there are not duplicated (see loop unswitching), and why arguments that a page
  function doesn't use are still passed (the compiler drops them for normal functions, not for inline ones).
- **The colours are objects with a constructor** (`static Colour COLOUR_BLUE(51, 166, 253);`), not numbers: unused ones
  would be gone otherwise. A copy of such an object is a small memcpy, as in `SetWidgetColour`.
- **`include/MenuColours.h`** has the list of all colours once. `Player.cpp` and `GameConfig.cpp` get separate objects from it, and
  the start-up function of `GameConfig.cpp` then fills them at the same places as the original's. AppMain.cpp and the pages
  share one block (`g_menuColours`, the hidden member of a template, so that the linker keeps only one). The colour of the
  string is not a menu colour: it stands in `Tether.h`, and every file that includes that has a copy.
- **AppMain.cpp shares its variables with the pages.** Here `MenuColours` stands for the block. In the original they are
  separate private variables. Tried in a scratch copy with all pages in one file (the colours as objects, the
  functions of AppMain.cpp in the original order by `tools/sort_functions.py`), the whole block comes out right, with one
  exception: the variables for the sticker groups and the save symbol have to be used earlier in the file than their
  functions stand (the original mentioned them there, probably in code that did nothing). What is still open and matched there:
  - `SetReflectParams`: only with separate variables, because the mark "already set" of its static `s_recipScreen` lies
    in the same block;
  - `TouchTestRect` and `TouchGetDragDelta`: AppMain.cpp without loop unswitching, like the menu pages; nothing is lost.
- **Menu.cpp is a file of its own** in the engine folder, so it doesn't need the menu pages' setting for loop unswitching.
- **The keyword `inline` was used rarely.** The compiler inlines functions with the keyword up to a cost of 325, others up
  to 275, also when they are inside a class. With a limit of 275 for all, only seven functions stop matching:
  `FrontEnd::RenderFrame3D`, `World::RenderShadowBuffer`, `FreeTypeFont::RenderWithCache` and `GetMetrics`,
  `GameConfig::LoadCache`, `PlayerState::LoadState` and `SaveState`.
- Sorting the functions of the other files changes nothing. Joining files that the map keeps apart makes functions stop
  matching: Program with Shaders, Prefab with PrefabProps, Player with Negativitron.
- **A register that is not set again in one branch of a loop** is a variable declared outside the loop (the colour in
  `Game::RenderSpecialsSelection2D`). Such a thing is a difference in behaviour, not only in registers.

## What the comparison with the emulator showed

- **Look at the code that no run has reached.** In the menu pages two real mistakes were left in exactly those places after 400
  equal runs (the order of the stars of a mission with three, a line that started at the wrong place).
- **A test is only worth what it finds when a mistake is planted.** Three mistakes in functions of the shop that came out "same" 300
  times of 300 before: `GetPickupTime(i + 1)` instead of `(i)` was only visible in the number after
  a format from `GetLoc`; comparing those arguments finds it, other made-up memory alone does not. A `length = 0` that was missing
  after a space was not found because the emulator's `snprintf` wrote nothing; now it writes texts, some with a space, a hyphen or
  an end of line. `-2` instead of `-1` was found with the old memory as well.
- **Steer the test to the code it has not seen**: `--set` with the fields and results that the branch before it reads,
  `--again 5` for static counters, `--through 'Matrix44::LookAt' --behind 1` for `AppMain::Render3D` (the original calls LookAt, ours
  has it inline, and a parameter keeps the address of one float on the stack). A difference that stays is a false alarm if the number
  that caused it can't occur: an index outside its table (`ShopCostumes::OnRelease` with `1520` above 12).
- **A `bool` that is neither 0 nor 1** gives false alarms: the original tests one bit (`tst #1`), ours the whole byte.
- **Two calls that only one side makes** at the end of a run usually mean that both ran into a bad pointer, one a little later.
