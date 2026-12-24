# Decompiling

How our C++ is compiled and checked against the original.

## The compiler

Visual C++ 6. `tools/get_vc6.sh DISC.iso` copies it from a disc into
`$VC6_DIR`, outside the repository; `tools/vc6.sh` runs it under Wine. We
use **12.00.8168**, the release build.

The Rich headers count the objects each compiler build made:

| module | C++ | C | the CRT's |
| --- | --- | --- | --- |
| `lle` | 8168 (153 objects) | 8799 (44: libjpeg's files, exactly) | 8168 |
| `dx7`, `dx7tnl`, `rmap`, `tcp`, `mss` | 8799 (3 to 16 objects each) | | 8797 |
| the expansion's executable | 8168 (684) | 8168 (57) | 8168 |
| `ee` | no Rich header | | |

So `lle` was linked on a machine with the release build, and libjpeg came
to it as a library built with a later one. The plug-ins' own code is 8799's;
8797 is only their C runtime's.

`ee` is **8168**, as far as code can show it: all 320 functions of its zlib,
libpng and libjpeg match byte for byte with it. In Moon2510 a later build
(8447) laid out 14 of zlib's 39 functions differently at `/O2`. The
expansion's executable, a later version of the same program, says 8168 too.
This isn't proof on its own: `lle`'s libjpeg is 8799's work by the Rich
header, and 8168 reproduces that exactly as well, at `/O1`. For the same
reason 8168 should do for the plug-ins, which hasn't been tried.

### The flags

| code | flags |
| --- | --- |
| the game's own, `ee` and `lle` | `/O1 /G6 /MD /GR`, no `/GX` |
| zlib 1.1.3, libpng 1.0.12, libjpeg 6b in `ee` | `/O2 /MD` |
| libjpeg 6b in `lle` | `/O1 /G6 /MD` |
| WON's API and lobby in `ee` | `/O2 /GX /MD`, by its look: not tried |

- **`/O1`**: optimised for size. `push 1; pop eax`, `and [x], 0`, functions
  not aligned. A function gets an `ebp` frame where that makes it smaller,
  so frames come and go; `/Oy-` is wrong.
- **`/G6`**: scheduled for the Pentium Pro. It decides the order of nearly
  everything: without it 8 of 61 functions of a libjpeg sample match, with
  it 56, and the other 5 aren't in the module. It shows in float compares:
  `fnstsw ax; sahf`, where the default has `test ah, N`. The plug-ins have
  `sahf` too, so they're `/G6` as well.
- **`/MD`**: imports are called through the import table. `strcmp`,
  `strlen`, `memcpy`, `sqrt` aren't declared `dllimport` in VC6's headers,
  so they go through a jump in the module, with `/MD` as well.
- **`/D_MBCS`**: `<tchar.h>`'s functions are the multibyte ones
  (`_mbslen`, `_mbsicmp`) in `UWideString` and `URegistry`.
- **No `/GX`**: no function of the game's has an exception frame, in any
  module, though they use the STL and have destructors to run. In `ee` all
  2,397 frames are WON's.
- **`/GR`**: the classes have RTTI. It changes no function's code but
  `dynamic_cast`.
- The default calling convention (`/Gd`), no `/Op`.
- **`/O1` implies `/Ob1`**: only `inline` functions and those defined in the
  class are inlined, and then not always (`GEVector::Normalize` calls
  `GetMagnitude`).
- The linker folds identical functions (`/OPT:ICF`): one address can be many
  functions. `lle:1000215e` is `GE2DPoint::SetX`, `URandom::SetSeed` and
  more, by its export table.

The proof is in `src/`: `make match MOD=lle` compiles 52 functions of
`UString`, `GEVector`, `GE2DPoint` and `URandom` that match byte for byte,
`make match MOD=ee` six of the game's. Changing the flags for `lle`'s: `/O1
/G5` matches 42 of the 54, `/O2 /G6` 32, `/O1 /Oy- /G6` 17.

### The STL

Dinkumware's library for VC++ 2.33 (`sxlrt233.dll`), not VC6's own: its
headers aren't VC6's, and code of its templates (`vector`, `map`, `deque`,
in every module) isn't expected to match with VC6's headers. We don't
decompile it. It reports errors with `std::_Throw`, its way without `/GX`.

`src/dinkum/` has stand-ins of our own for the headers, close enough that
code which uses them inline matches. The port uses its compiler's. Include
them as `<vector>`, `<map>`; VC6's own must not come in. What
differs from VC6's library, as the code shows it:

- Each container begins with its empty allocator, one byte; `map` and `set`
  have the empty compare object after it. Then `vector` has first, last and
  end; `deque` the map of blocks (4096 bytes each), its size, the offset of
  the first element and the count; `map` the head node and the count. A
  node is left, parent, right, the value, its colour, and whether it is
  the head.
- `vector`'s iterators are classes, not pointers, passed by value in memory.
  `push_back(x)` is `insert(end(), x)`, `back()` is `*(end() - 1)`.
- `map::operator[]` is `insert(value_type(key, T())).first`, kept in a local.
- `size() > 0` and `empty()` compile differently (`sar` against `test` with
  a mask), so the original's choice shows.
- `new[]` and `delete[]` call `operator new[]` and `operator delete[]` only
  if these are declared, which the library's headers do and VC6's `<new.h>`
  doesn't. A class whose vector destructor calls `operator delete[]` had
  one of them included before it.
- VC6 stops with an internal error (C1001) at any class with virtual
  functions under `/GR` if `type_info` isn't complete, its private members
  included: `src/dinkum/typeinfo`.
- How many of a container's functions are inlined depends on how much the
  function already has. Where the original calls a constructor or an
  `operator[]` that ours has inline, nothing helped: `equiv.tsv`.

## The libraries

`make libs-check MOD=ee` (and `MOD=lle`) fetches the three libraries' sources
(pinned by sha256) into `build/libs/`, compiles them with the flags above and
compares every function `config/<module>/symbols.tsv` names in their regions.
All 320 in `ee` and 296 in `lle` match. `tools/libs_check.py --find` is how
they were found: it looks for each function's bytes with the addresses
masked, then checks that what a function calls is what was found there.

- libjpeg's `jconfig.h` is its own `jconfig.vc`. `ee` has the `jmemansi.c`
  memory manager, `lle` has `jmemnobs.c`.
- `ee` only reads PNG and JPEG and only inflates; `lle` writes JPEG as well.
- A static function that several files have by one name is `name@file`.
- libjpeg and libpng call back through pointers: error handlers
  (`jpeg_error_mgr`, `png_set_error_fn`), a data source (`png_set_read_fn`,
  `jpeg_source_mgr`), and `setjmp` for errors.

PKWARE's Data Compression Library in `lle` is binary only. `implode` and
`explode` are named by `UDataCompression`, their only caller; the 13
functions under them keep their address names. The Rich header has two
objects without a compiler's record, perhaps those two. Three of its four
MASM objects are the CRT's (`chkstk`, `lldiv`, `llmul`).

`ee` and `lle` have their own `_ftol` (`ee:0053ba92`, `lle:1006207c`) in place
of the CRT's, and the libraries' conversions use it too.

WON's library and the game's lobby code include the same headers. Of an
inline function both have, the linker kept the game's copy, so WON's code
calls 3,500 times into the `game` region: helpers such as its reference
counting (`ee:0041078b`, `ee:0067a8d1`) look like WON's, not the game's.

## The comparer

`tools/fcompare.py` (docs/ANALYSIS.md) reads VC6's COFF objects as they are.
Exported functions are found by their full names, so overloads are told
apart. Strings and floats have no names to compare, so their values are
compared: a wrong constant is `reloc`, not `match`.

## Writing a function

1. A class goes in a header under `src/<module>/`, once, with its fields.
   `lle`'s are `LLE_API` (`src/lle/LLEApi.h`): exported when we build `lle`,
   imported in `ee`. Members at the start of `lle`'s `.text`, together with
   those of other classes, were inline in the headers.
2. `U32` and `S32` (`src/common/Types.h`) for the originals' `unsigned long`
   and `long`.
3. `make match MOD=x V=1`, until it matches or shows why it can't.

What has made VC6's output match:

- **Inline functions leave traces.** Their arguments are evaluated last to
  first, and their result is a value of its own.
- **`if` and `?:` differ in how they store.** `x = x > 0 ? x : 0` always
  stores; `if (x < 0) x = 0` stores only then.
- **The order of a comparison's sides matters**, `other.y > y` or `y <
  other.y`, and the order in which locals are declared (`ee:00409914` takes
  `dy` first).
- **`(float)a / (float)b`** of integers divides with `fidiv`; in `double`,
  `fild` and `fdivp` (`lle:10002117`).
- **A user-written copy constructor or `operator=`** copies by field; the
  compiler's own uses `movsd` from three fields up.

- **A local or a temporary.** `lea` of an object again after its constructor
  is a named local; the constructor's `eax` used at once is a temporary.
- **`if (failed) error; else ...`** puts the error first; the compiler joins
  equal ends of blocks, so the source may repeat them.
- **A result set in each branch**, not up front, where there's no register
  zeroed for it at the start.
- **The order of declarations** gives stack slots and the order in which
  zeroes are stored. A local set after a parameter's last use takes the
  parameter's slot.
- **`x = y` for each member against a constructor's initialiser list**
  changes registers, and a copy constructor or `operator=` written out where
  the compiler's would do changes what is inlined around it.
- **A flag for a loop** (`while (!done)`) and a `break` give different
  loops. So do one `result` for all ways out and a `return` in each.
- **A macro that evaluates twice** (`max`, a sum of a value's bytes) isn't
  the same as a local: the second evaluation is found and shared, but later.
- **A float constant shared by its name** (`static const float`) is loaded
  first and multiplied with memory; a literal is the memory operand.
- **An implicit conversion** and the same one written out differ in whether
  the temporary's address is computed again: `s != ';'` compares with a
  `UString` that has room for 59 characters (`lle:1001c2a6`).
- **Template members outside the class** aren't inlined.
- **`fistp` of a float** is inline assembly in the original (`UFloat.h`):
  casts call `_ftol`.
- **A function that ends with a call** of one that doesn't return ends there
  in the module's map, too. The comparer goes on when the bytes do.

Our `lle` was patched after it was compiled (by whom isn't known; GOG is the
likely one): `TMInitialize` (`lle:1005e7fa`) and `TMPoll`'s constructor
(`lle:1005e868`) always use `timeGetTime`, never the performance counter,
whose code is still there behind a forced jump. Ours has both, with a
constant that chooses as the patch does, and `equiv.tsv` says so.

`sqrt` is `UMFastMath::Sqrt(float)` (`lle:1000194e`), inlined: the sum of
squares goes in as a float argument, and only then to the CRT's `double`.
Written like that, `DistanceTo` (`lle:10001bd4`, `10001d73`) and the length in
`GETransformation::Normalize` (`lle:10046d43`) match. `GEVector::GetMagnitude`
and `GEQuaternion::Normalize` differ by one `push`, scheduled elsewhere.

### The geometry classes

- **A getter and a member differ**: `GetX() - other.GetX()` loads both sides
  (`fld; fld; fsubp`), `mX - other.mX` subtracts from memory.
- **`if (a == b) return true; return false;`** ends in `mov al, 1`; `return a
  == b;` in `push 1; pop eax`.
- **A sum of products** is put in an order of the compiler's own; the order in
  the source changes nothing, but which side is a getter's can.
- **`if`/`else` and `?:` for one member**: with `if` the two stores are joined
  and the value is loaded again, with `?:` it stays in its register.
- **A loop that ends in `jmp` to its test**, not in a second test, is `while
  (true)` with a `break` in ours (`GELODVertex::AddAdjacentPolygon`,
  `lle:1002f847`).
- **How much is inlined depends on what came before**: a call whose result
  isn't used leaves no code, yet makes the compiler stop inlining earlier
  (`GEViewport::GetFrustrumWorldPlanes`, `lle:10048fce`). It's probably what's
  left of an assertion.
- **`#pragma optimize("g", off)`**: `GEVector::GetQuantizedVersion`
  (`lle:10047b6c`) reads each variable from the stack and writes it back.
  Without global optimisation, the stack slots follow a hash of the
  variables' names, 16 values of it, and within one the last declared comes
  first. So the slots say a little about the names, never what they were;
  ours are chosen to fall in the right places.

### Floating point in the simulation

What the engine's geometry relies on, for a port that has to compute the same
(x86-64 has no x87 code by default). None of it is tested in a port yet.

- **Precision.** Sums and products stay in the FPU's registers, at the
  precision its control word sets, and are rounded to a float only when they
  are stored: in a member, in a local the compiler puts on the stack, as an
  argument. A `float` that stays in a register keeps the extra bits.
  The engine keeps the control word at 53 bits: its threads set that when
  they start and again when they find something else (`lle:10051ad8`,
  `1004cc97`, `100526f0`, `10057f9d`, `1005ba83`), and loading a renderer or a
  resource DLL sets it anew (`lle:100575d2`, `1007f4e3`). With 53 bits, SSE2
  in `double`, rounded to `float` where the original stores, computes the
  same, but for numbers too small for a `double`. Not known yet: whether
  Direct3D 7 changes the main thread's when the device is made (it does,
  unless it's asked not to), and what `ee` does about it.
- **Order.** The compiler reorders sums, so the order is that of the machine
  code, not of our source: a port's compiler may choose another.
  `GE3DLine::Intersects` with a sphere (`lle:1002568d`) is the one function
  where ours adds in another order than the original, too.
- **`sqrt`** takes the sum from the register as a `double` and gives a
  `float` (the CRT's `fsqrt`, which is rounded correctly).
- **Sines** are `UMCos(1.5707964f - x)`, with `UMCos` a table of the engine's
  own (`src/lle/UMath.cpp`), so they don't depend on a library.
  `GEQuaternion`'s `Slerp` computes in `double`.
- **Rounding to an integer** (`URound`) is `fistp`, as the
  control word's rounding mode says: to the nearest, a half to the even one,
  which the same threads check.
  `GERectangle::RoundToNearest` adds 0.5 and corrects the result, so that it
  is right in other modes. Casts call `_ftol`, which cuts off.
- **Comparisons** with thresholds (0.001) use the register's value, before it
  is rounded to a float.
