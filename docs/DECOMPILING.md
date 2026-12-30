# Decompiling

How our C++ is compiled and checked against the original. The game's own
code (`src/ee`) has its conventions in [GAMECODE.md](GAMECODE.md).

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
reason 8168 should do for the plug-ins. For `rmap` it does: small functions
match with `ee`'s flags. In bigger ones 8799 inlines the library's templates
by other limits, so which calls are inline differs. `tools/match.py` defines
`DINKUM_INLINE_DEEPER` for `rmap`, `dx7` and `dx7tnl`: with one call less in our `vector`'s
`operator[]` 8168 comes closest. Which calls are inline then still depends on how an
element is written: in `src/dx7/`, `AT(items, index)` and `LAST(items)` stand for `items[index]` and
`items.back()` where that made a function match or come closer. The form of one element can decide about all of a
function's, and so can `items.size()` said for nothing at its top, which uses up some of what may be
inlined. Most functions that differ only in this have a form that matches, often a plain one: the
first few elements in one way and the rest in the other. `lle` is 8168's and matches without.

### The flags

| code | flags |
| --- | --- |
| the game's own, `ee`, `lle` and `rmap` | `/O1 /G6 /MD /GR`, no `/GX` |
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
- **Members that are functions of their own** (`vector::insert` and `reserve`, all of `map` and `set` that changes
  or searches) are only declared for most files, as the bodies would count for the inliner. Their bodies are there
  with `DINKUM_BODIES`, which only the `*Instances.cpp` define: those ask for each type's members by pointers,
  as VC6 ignores `template void Tree::clear();`. `make instances` names what they call in turn. For a new type add
  its typedefs, and its lines to the list. A folded type isn't added.
- **How `vector` was written is known**, not only what it does: `Empire Earth.cpp` ends with optimisation off, so the
  copies of the templates that it made (`ee:0053a5ce` to `ee:0053b3b4`: `operator=`, the copy constructor, `Copy`,
  `Tidy`, `Buy` of the lists of screens and video modes) show each statement, each call and each local's slot, and
  `src/dinkum/vector` gives all of them byte for byte (`src/ee/EmpireEarthParts.cpp`). The allocator is in a base class
  whose constructor takes it by value. Memory is freed through it, items are made and destroyed through it. After each
  loop that makes items stands what cleans up when one throws, which is `if (0)` where exceptions are off; in optimised
  code it leaves nothing, but the inliner counts it. Written so, `insert`, `reserve` and `operator=` of all types match
  from one text (but `EETeam`'s: `TeamVectorInstances.cpp`), and functions that seemed to need `size()` for nothing or
  `begin()[i]` match written plainly. So change `vector` only with these copies as the witness, and match all modules.
  `deque` and `map` have no such copies; how `vector` does it is the best guess for them.
- **A helper that the original calls and ours has inline** can often be made a call: calls of small inline functions
  whose results nobody uses make no code but spend the inliner's budget: `SPEND(9, units.size());`
  (`src/common/Spend.h`), which is nothing at all for the port. How many is found by trying.
- **What an inline function costs isn't what it leaves.** `GE2DPoint(float, float)` has to cost one dead expression more
  than its two assignments, and the copy constructor copies field by field, not by `*this = other`: then all 3,838 bytes
  of `EEUIFMGStatusBox`'s table (`ee:0065329b`) match, and five functions in three modules besides. A table's initialiser
  is the best witness for such a thing, as it shows how many entries are inline before the rest are calls.
- **`push_back`'s and `back()`'s `add eax, -N`** is `back() const`, `sub eax, N` the other one. So a `const` parameter or
  getter decides code far from it. `if (a > b) return true; return false;` and `return a > b;` differ in a comparator,
  as do an `operator()` in its class and one outside it, which stays a call in `find_if`.
- **A point named as a local** (`GE2DPoint topLeft(r.GetTopLeft()); place.SetTopLeft(topLeft);`) or passed right on changes
  the budget, and so what stays a call after it.
- **A deleting destructor that stores its class's vtable first** has `virtual ~X() {}` written out; one that the compiler
  adds has the base's only.
- **What a class exports shows in its instances**: `lle`'s have `LLE_EXPORTS_NOTHING`, as VC6 makes another deleting
  destructor (`??_E`, for arrays too) of exported classes with virtual ones.
- **These bodies tell container types apart** that look alike at the caller: `setg` in a multimap's insert is
  `std::greater`, `setl` or `setb` the key's sign, and `EraseNodes` calls itself, so the linker folds neither it nor
  what calls it. Maps of two types that share a destructor are therefore one type.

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

It compares the starting values of variables too, where their address is known
(exported, or `data` in `config/<module>/symbols.tsv`). For those that have none and are
defined in another source than the function's, a function that matches byte for byte says where the
original has them (`tools/values.py`, part of `make match`). `make match` prints the
number of distinct functions: an inline one is compiled into every object that
uses it.

Where the numbers of a `switch` lead is only in its table, behind the code: with two `case`s
swapped, the code is the same. So the tables are compared as well, and what leads elsewhere is
`reloc`, or `cases` in an equivalent, where it is said only if both places are known to be others.
(Before 2026-12-26 they weren't, and two switches were wrong: the kinds of controls in
`UIControlsTable`, and what a condition of a scenario counts, `ee:005aacc4`.)

A `dynamic_cast` is given two type descriptors, of the class it's from and the one it's to. The original's
have no name of their own, but the class's is in them (`.?AVEEUnit@@`), and that is compared with ours:
`reloc` in a match, `casts` in an equivalent (there, only which classes occur). `differs: the original's
cast has X, ours Y` with `V=1`. If it's the class it's from, the pointer had another type before the cast.

### Helpers without a name

A function that calls a helper of ours, a functor, a comparator, a template's instance, matches
whatever the helper does, as long as the original's callee has no name. So `make match` goes on
from there (`tools/audit.py`): what a matching function calls, place for place, has to match what
the original calls there, and so on down. An equivalent's callees are paired with what the
original calls by likeness, a virtual function by any object's vtable. It fails for

- a helper that differs from the original's;
- one that the original has nowhere, or only inline;
- a function of our own, in a `.cpp` and not inline, that nothing gives an address: it isn't
  compared, and the hook leaves the original's in. It gets a name in `symbols.tsv`, from its caller
  or its vtable. (A static variable's initialiser that the compiler makes, `_$E`, isn't asked for);
- a template's member with a `FUN_` number that isn't where this instance is. The hook would bind
  all instances to that one: name each by its mangled name.

With `SRC=` it only fails for what matching functions of these files call: what is paired by likeness
is surer with all of them, and only printed.

First make it match. If that can't be done, it is a function like any other: its name goes in `symbols.tsv`, and
a row with a proof in `equiv.tsv`. Only what the original has inline, or not at all, is left for
`config/<module>/helpers.tsv`: the symbol (`*` for anything) and where it's inline. It has no column for an
address, so that no row can hide a whole function: a sorter whose only difference was `jae` for `jbe` had passed as
"registers" there, and sorted the wrong way round; a missing `fldz` was a member that nobody set to 0.

A template's or an inline function's copies differ from object to object, by what is inline in them and whether they
are optimised. The linker keeps one; if one of ours is that, the source is right, and the others aren't asked for.

**A call of an address without a name proves nothing by itself**: ours may call an instance for another type, whose body
only seems to be the same. So a `*Instances.cpp` asks for each instance that is called this way, and an
`unwritten.tsv` row that says "another type's is the same code" fails `make match` if no function of ours is that code.

"The same code as X, Y, which the linker folds" in `symbols.tsv` gives an address to X and Y.
A plain name is for all overloads, and every one of them is compared there: if one fails, write
the mangled name of the right one.

Such a row takes the address away from what the tests learn by themselves. A `vector<T>::insert` for one kind of
pointer is folded with those for all others, and a row that names one leaves the rest without an
original ("nobody has written this yet"). Name all of our instances in it, or none.

`make instances` (after a whole `make match`; `WRITE=1` writes) names what is found this way, with all of our types,
in `config/<module>/instances/`, which every tool reads with `symbols.tsv`. Match again after it: a name can show that a
caller has the wrong instance. `sort`'s parts for the docks called another comparator than ours, and
nothing had said so. `GUESSED=1` adds what is paired by likeness
only; a few of these are wrong, and the next `make match` says which. A new file that uses a vector of pointers has its
types added to the rows that are there.

**The plug-ins' containers.** Their compiler, 8799, makes an iterator right where it's passed, 8168 makes
it elsewhere and copies it there, unless its class has a destructor of the user's. So an empty one in
`vector_iterator`, and a copy constructor in `pair` for one that is returned, make the plug-ins' instances
match (`DINKUM_MADE_IN_PLACE`). `tcp` and `mss` have it everywhere (`tools/match.py`, `DEFINES`). In
`rmap` and the renderers only the `*Instances.cpp` do, as the other functions there are written for
`DINKUM_INLINE_DEEPER` and are worse with it. For a type of their own the files are:

| file | for | with |
| --- | --- | --- |
| `VectorInstances.cpp`, `ObjectVectorInstances.cpp` | types that are plain numbers, and the others | `DINKUM_BODIES` |
| `VectorAssigns.cpp` | `operator=` and the copy constructor | `DINKUM_ASSIGN` |
| `TreeInstances.cpp`, `PoolInstances.cpp`, `DequeInstances.cpp` | `map` and `set`; the chunk allocators; `deque`'s assignment | |

The originals have the same `push_back` several times for types of 4 bytes, not folded, so its
address tells `S32` from `U32` and `float`. A copy of the element made just for the call says it too: the
vector is of another type than what is added.

`make audit-check` (part of `make typecheck`) is the self-test.

## Testing equivalents

A row whose reason says "comes and goes with what the headers declare" always stays, whether the function
matches today or not.

An equivalent in `config/<module>/equiv.tsv` is `read` (someone compared the
two) or `tested`: `make difftest MOD=lle` ran both with the same inputs and they
agreed. `differs`: they agree with 53 bits, but with the graphics thread's 24 the
last bits of a float don't; `make difftest` fails if it's any worse. No function is that
now: the last one, `GE3DLine::Intersects` with a sphere, only needed brackets ("Brackets" below).
`emulated`: see "In an emulator" below. Reading alone had passed two that weren't
equivalent (below).

The program (`tests/difftest/`, built by VC6) loads the player's
`Low-Level Engine.dll` (for `ee` see below) and has our objects linked in, the very ones `make match`
compares. Addresses come from the export table and `config/`, for ours from the
linker's map. A test is written once and runs twice, for the original's side and
ours, with the same random numbers. What it `Put`s has to be the same bit for
bit. For each case the program also compares by itself:

- the FPU's control word and whether its stack is empty afterwards. Every test
  runs with 53 bits and with 24, as the physics and the graphics thread do;
- the heap: both modules' `new` and `delete` are replaced. New memory is
  filled with 0xcd, and the number of blocks, their sizes, what isn't freed and
  writes past a block's end have to agree.

The time, the performance counter and Windows' version are the test's to set
(`gSystem`), and it can let a `new` fail. Each test has its own process, so one
that crashes or hangs says where and the others go on. Our side's containers
have members of our own (`tests/difftest/Dinkum.inl`), the original's its own.

To add a function, write in `tests/<module>/`:

```
DIFFTEST(ArcCos, "UMArcCos")            // its name in config/; the mangled one for an overload
{
    double (*arcCos)(float);            // double: the FPU's register has more than a float
    t.Function(arcCos);                 // this side's
    while (t.Case(10000)) {
        float cosine = t.RandomFloat();
        t.Put(arcCos(cosine));
    }
}
```

- Objects with virtual functions or a pool behind them have to be made by
  their own side's constructor: `t.Find("??0...", construct)`.
- `#define private public` before the headers, after `Difftest.h`. Not
  `protected`, if a virtual function is: its mangled name changes.
- A server or another large object that nobody can construct: zeroed memory with
  a vtable of the test's own, and only the members the function gets to
  (`tests/ee/Messages.cpp`).
- Variables that a function keeps (static ones) last from case to case, on
  each side its own. Don't `Put` pointers.
- A container's members that our objects need and don't have: instantiate it in
  `tests/<module>/Containers.cpp`. What nobody has decompiled yet is listed in
  `build/difftest/<module>/missing.txt`, and a test that needs it stops there
  and says its name.
- A `multimap` needs its tree's `InsertMulti`, which `Containers.cpp` has a
  macro for.
- A renderer that only keeps vertices and triangles is in `tests/lle/Model.cpp`,
  for what asks `GERasterizer::GetActiveRasterizer()`.
- Our copy of something the original's side has to supply goes in
  `tests/<module>/Module.cpp`.

**Does a test notice anything?** `make difftest PROVE=1` changes our machine
code, one instruction at a time (a branch turned round or off by one, a
constant, an offset, a sum for a difference), and runs the function's test on
each. `V=1` lists the changes that got through: look at them after writing a
test, as each is a case it doesn't have, or a change that makes no difference.
Every equivalent's test has to notice at least 80 % of them. Those that got through and were
looked at are the equal case of a minimum, a loop that always has something to do, code that
never runs, or a value that nobody uses: where they are more than a fifth, `equiv.tsv` says
what they are. A test that compares too little is what this finds most: a copy of an object
whose fields all have the same number, or a list of which only the size is looked at.

For the map generator `tools/rmap_test.py --prove` does the same, with whole maps.
It refuses a test that fails without a change: that one would notice everything.

What the tests found in functions that had been judged right:

- `U2DSparseArrayPointContainer::Insert` (`lle:100602a8`): a point to the
  right of the array is inserted whatever its x; ours dropped it at x = 0. The
  corrected one matches byte for byte.
- `UGetOSType` (`lle:100805e7`): 4, not 1, for Windows 3.1 with Win32s. It
  matches now as well.
- `UString` and `UWideString` allocate 256 characters by default, not 64
  (`lle:101092b0`, `101092d0`). The functions matched: nothing compared
  variables then.
- A building's tick (`ee:00624df8`): for an airport whose first order isn't an
  attack, the original leaves out that there is a direction to come out
  towards. Ours said there is one, and what an airport makes could come out
  elsewhere.

### The executable

`make difftest MOD=ee` runs the functions of `Empire Earth.exe`, which can't be
loaded like a DLL: it has no relocations, so it works at 0x400000 only. The test
program is linked for that address itself, with an empty section in front
(`.game`) as large as the game's image, and ours behind it. `LoadProgram`
(`Difftest.cpp`) copies the sections of the player's file there and fills its
import table, with the real `lle` and `sxlrt233.dll` among others.

The game is never started. Its entry point doesn't run, only its static
initialisers (the table `__xc_a` to `__xc_z` in `config/ee/symbols.tsv`), so
its containers are there and empty. No window, and a warm run takes 0.1 s a
test. Each test has its own process, and one for each of the FPU's precisions.
`.cms_t` and `.cms_d` are copied like any section, and nothing in them is run.

The other ways, and why not:

- `LoadLibrary`, or mapping the file from a program that is elsewhere: the
  address is taken by then. `lle` and `sxlrt233.dll` prefer the same one, and
  Wine moved the second over 0x400000.
- Inside the real process, through the hook's loader: that starts the game,
  with its window and its state, for each test, and a crash ends it.

**Whose variables.** Each side has its own copy of what `src/ee` defines: the
tables are ours for our `Create`, the original's for its. `t.Find` gives this
side's. What `src/ee` only declares, because nobody has written it, is the
original's for both sides, function or variable, as in the hook. The
original's variables are set back to the start before its side runs. So for a
function that calls such code:

- it's fine if that code changes only what it's given;
- if it reads a table, it reads the original's: fill that one, too, or keep
  the case away from it.

The world (`EEWorld::DAT_00918300`) is ours by now, and so are `EmpireEarth.cpp`'s
variables, but they stay the original's for both sides (`ONE_FOR_BOTH` and `SHARED` in
`tools/difftest.py`): the tests fill them, and so much else reads them.

`lle` is the original DLL for both sides, shared.

The first run of a session takes half a minute, which is Wine starting.

### In an emulator

Most of the executable's equivalents need a world around them that takes hours to
make up. `make emutest MOD=ee` (`tools/emutest.py`, with Unicorn) needs no test to be
written: it runs the original's function and ours in an emulated CPU, on memory where
every address can be read. What is there depends only on the address and the input's
seed, so it's the same for both: pointers, small numbers, floats, vectors, and the
constants that the function compares with. A function that is called isn't run. The
call is noted with its arguments, and it answers at random, also through the pointers
into the stack it was given. Compared are:

- the calls, in their order: which function (a virtual one by its slot), `this`, the
  arguments as the callee's type has them (a `bool` is a byte);
- all that is written outside the stack, at each call and at the end;
- what is in an object of ours on the stack when a function gets a pointer to it, if the
  function's type says which class, and at the end in `this`. Of other locals that a function
  gets a pointer to, only as much is compared as is the same on both sides, since what is behind
  them may be another local. `--prove` says where that is little;
- the result, the FPU's stack, and whether it crashes.

A local that nobody has written is one: the function that was given its place fills it in,
also where the compiler made room for it with `push ecx`.

Where only one side has a function inline, the tool steps into it on the other. The engine's DLL
is in the emulator's memory, too, so this goes for its functions as well (`GE3DPoint`'s
assignment, `UString`'s destructor), up to 0x100 bytes. What the engine's
linker folded into one function is one here, whichever of its names our code imports. Our
code uses the original's variables and functions, by the names that the hook uses.

`make emutest MOD=ee SEARCH=30 NAME=005e191d V=1` looks for inputs for 30 seconds: it
starts from those that `tools/solve.py` works out and from random ones, and changes the
numbers that decide the branches not taken yet. `solve.py` takes the questions that lead to
each branch from the walk below ("The same questions") and looks for a memory that answers
them so: of eight computer players' functions that random inputs hardly got into, it takes
most of the branches in seconds.
Whatever differs is printed with its input, and either ours is wrong or the tool has
the world wrong: look at both functions there. `tools/emutest.py ADDRESS --search 30
--keep` changes our code as `PROVE=1` does for a test, looks for other numbers for each change that
no input notices, and keeps in
`tests/ee/emulated/` the inputs it takes to notice all that any input noticed. Those
are what `make emutest` runs, and the function is `emulated` in `equiv.tsv`.

What it can't say: whether both are right about what a called function changes in
memory (it changes nothing but what it's given on the stack), and anything behind a
branch that was never taken. It prints how many were. An `emulated` function has at
least half of the changes noticed; one with less stays `read`. Where a virtual
function's argument agrees only in its low byte, the search says so: that's fine for a
`bool` and for nothing else.

What it found in functions that had been judged right by reading, in December 2026:

- A click with citizens selected (`ee:00403cf1`): if it hits no unit, the original looks
  through all units on the tile for a tree; ours looked at the first one only. The first
  unit's and the next one's place have the same offset, so the loop's jump back looked
  like an `if`.
- Loading a unit (`ee:005e191d`): after an error in the file, the original stops
  before the list of destinations; ours still added one to it.
- Farmers for a granary (`ee:004be8b4`): the selection of one of the group is inside the
  test for an empty group in the original. Nothing can be seen of that.
- The games' list of WON's lobby (`ee:00405de2`): the selection is only set back if the
  list is longer than it was scrolled.
- A unit made like another (`ee:005e979b`): the original passes the call on to `EEUnit`'s
  function, which takes over the hit points; ours called `RTSUnit`'s. Both have the same
  name. (`make match` finds this kind now, too: "Helpers without a name".)
- The path finder's tables (`ee:00427d42`): the one of the sub-sectors is freed always,
  only the other depends on the map's size; ours kept both on a large one. It matches now.
- The control for ordering units (`ee:00641264`): 2 pixels wide and high, ours 1. Matches.

Most are an `if` or a loop that ends elsewhere, which in a listing is one jump's
target. Any difference further up moves those offsets as well, so it's easy to take
them for the same: follow each to where it lands.

A function whose code has nothing to change (no constant, no condition) is proved by taking
another argument or local each time. A getter of the engine's that both sides call as often, but
have inline in other places, is stepped into as well. What a Windows function takes off the stack
is known from our sources' declarations.

Whether two of ee's functions match depends on how many declarations stand in front of them
(`ee:005b1826`, `ee:0046e0b9`): of every 64 numbers, some 6 to 12 give the other code. All
sources with equivalents were compiled with 0 to 63 more, and only these two change. To make
inputs for such a row, put as many `extern int zz1;` in front as it takes, and take them out again.

### The same questions

A test and the emulator only see the branches that their inputs reach. A
condition the wrong way round in EECPASGLand's 0044b30d got past the
comparer (an equivalent differs anyway), the emulator and 14 recordings.
`tools/jumps.py` (`make jumps`) looks for such mistakes without inputs: it
walks the original and ours side by side with symbols for numbers ("the field
at +8 of the second argument", "what the third call of X gave"). At each
conditional jump that they don't know the answer to, both go on with the same
one, yes and no in turn. They have to call the same functions with the same
arguments, leave the same in memory, and return the same.

It says for each equivalent:

- `same`: every jump on both sides was seen both ways, and nothing differs.
- `part`: nothing differs as far as it looked. It gives up on a loop after
  some rounds and on a function after 4000 states, and says how many jumps it
  hasn't seen both ways. That's less than proof: a mistake there isn't noticed.
  It's also `part` if one side calls a function that the other has inline and
  that can't be stepped into: numbers aren't compared from there on.
- `differ`: a hint, not a verdict. Two ways to compute a number look like two
  numbers, and a function that's inline on one side only confuses it. `V=1`
  shows the questions that led there. If it's none, the function gets a row
  in `config/<module>/jumps.tsv` with the reason.

`make match` of a whole module ends with what differs and isn't in that file.
The results are kept in `build/jumps/`, so only equivalents in objects that
have changed are walked again. `make jumps-check` turns every conditional jump
of four functions round, one at a time, and fails if it notices fewer than it
used to (74 of 82; the others are mostly tests whose answer changes nothing).

It found three mistakes when it was written, all in functions that had been
tested or emulated: 00615e6a and 005a00ed in `ee`, and
GETerrainMesh::Save (1003f757) in `lle`.

Until late December 2026 `same` was said too easily. The bar for hit points was drawn under
the unit's picture (`ee:006526e7`), and the walk called it `same`: once an engine function was
called on only one side, it had stopped comparing numbers, and it never looked at what is in a
local that is passed by its place. Now it steps into the engine's small functions, compares
the contents of what is passed as `const`, and goes on behind loops with a fixed number of
rounds.

### The maths tables

`UMCos` and `UMArcCos` read tables of 16385 and 32769 floats (`lle:100d9130`,
`100e9134`). The port computes them, all the same bits (`src/lle/UMathTables.h`;
`make difftest` checks it with the system's compiler), so it can stay in step with
the original without a copy. The rule: the angle is `i * 3.1415927f / 16384`
rounded to a float, its cosine is rounded to a float, that is printed with six
decimals, and the text read as a float. Dividing `i` by the float `16384 / pi`
instead gave 198 other values. One value more differs in its sign:
the cosine of half of pi prints as `-0.000000`, which in a source file VC6 takes
for 0, not -0.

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
- **The library's trees have a base** with the comparison and the allocator, which
  gets the one by reference and the other by value (`tree_base` in
  `src/dinkum/tree.inl`, `lle:100446ce`). Seven copy constructors of maps matched with it.
- **A local that's declared and then assigned** isn't one that's initialized
  (`GE3DPoint start; start = line.GetStart();`, `lle:10041642`), and
  adding to a point's members isn't adding to two floats (`lle:10041246`).
- **A result in a local before a `sqrt`** decides what's popped first (`lle:10041acb`).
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
`GETransformation::Normalize` (`lle:10046d43`) match.

**Brackets** that mean nothing change what VC6 makes of floats: in which order the terms
of a sum are loaded and added, and where a `push` goes. The original has a macro for squares with
its argument in brackets, as one writes them (`UM_SQUARE` in `src/lle/UMath.h`; the name is ours):
`GEVector::GetMagnitude`, `GEQuaternion::Normalize` and `GE3DLine::Intersects` match with it and
not with `x * x`. So where only the order in a sum or one `fstp` differs, try brackets
around a factor, a getter's call or the whole value (`GETexture::Load`, `GE3DLine::IntersectsIn2D`).
Of a result, `const float &first = a * b;` does the same as a copy of it (`GETransformation`).

- **A call of `operator+` in `v[i]`** where ours is inline: the budget again. `SPEND(15, v.size());`
  before the loop (fifteen in `EECCHurricane::Slot38`; ten did nothing). `v.begin()[i]` calls `begin()` where `v[i]` calls `operator+`.
  Try it written plainly first, `v[i]`, `front()` and `empty()`: most that had these needed them because our `vector`
  was wrong. Only how many there are counts, not where in the function: put them at its top and try the numbers. 0 to
  60 were needed in `EERandomMap`. The more a function has inline, the more its shape depends on them, so first the number,
  then the text.
- **Loops whose index is in another place each**: a variable for each loop, with names of their own, not one for all
  (`FUN_0066b631`, `EERandomMap::FUN_0066f59d`). An `operator[]` whose result nobody uses was a reference that nobody used.
  The other way round, one `U32 y;` at the top for all of them, where they share a place (`GESurface::LoadTGA`).
- **`const U32 &n = count * 2;`** keeps a register that `U32 n` gives away (`dx7:10002fc5`), and a count converted to
  float in a local of its own orders the `fild` (`rmap:10014634`).
- **An object's place on the stack** depends on the block it is declared in: `GE2DPoint topRight;` at the function's top
  and assigned in the `if` (`UIListBox::SetLocation`), or a local only where it gets its value (`GESurface::LoadJPG2`).
- **`mRows[25].field` is inline where a getter for it is not**: with the same code twice in a
  function (`EEPlayer::FUN_0055bcea`), the getter's extra level is what goes out of line.
- **An import that isn't kept in a register** where it's called twice: it is inline in its class, and the budget
  refused it (`UIListBox::GetLineCount`). Declared only, it is loaded once (`UILISTBOX_COUNT_IMPORTED` where that's
  what the original has).
- **`size()` is a call while its neighbours are inline**: it's one level deeper, in a getter
  (`EEScenarioManager::GetAreaCount`, for `EESETSArea::FUN_0056da64`).
- **A result that is stored after a `Read`** (`theCalamity = NULL` after the row) was assigned there,
  not where it was declared.
- **A local without its constructor's call**: `GETransformation place(false);`.
- **`return a || (b && c);`** makes its result in all of `eax` (`push 1`, `pop eax`), `if (...) return true; return false;`
  in `al`. A `bool` that starts as false and is returned is `xor al, al` and `inc al` (`EEGameOptions::FUN_00524ebb`).
- **A row of a table for each branch**: the same whole statement in each (`share = table[a][b]`), which the compiler
  joins at the end; choosing the table by a pointer first is other code (`EEToHitTable::FUN_004d5f2c`).
- **A sum that is written out each time** (`half + left + right`) is found and kept by the compiler; one that has
  a name is kept elsewhere.
- **A getter's result as a `const UString &` first** fixes what is loaded before the arguments
  (`src/ee/ModelPoints.cpp`).
- **An unsettled 99 %** with one load moved across a `test`: an iterator declared first and
  assigned after (`EEContagionHelper::FUN_004aef93`).

- **What random changes find.** Most equivalents that differ in registers, stack slots or the order
  of two loads become matches by one of a few changes that mean nothing, tried by the thousand:
  a copy (`S32 id = what->mTech;` by way of another local, `const float &tick = GetTickTime();`);
  a getter for the member, or the member for the getter; a declaration a line up or down, or the
  loop's variable declared at the top; `v.begin()[i]` for one of several `v[i]`; the sides of `*` or
  `+` changed; `if (!(a && b))` with the branches changed round, or `continue;` in place of a block.
  Usually one or two of them are enough. So before calling a difference the compiler's whim, try them.
- **Variables used again**: four pixels read into the variables of two (`dx7:1000e6c0`) was the difference between
  43 % and 99 %, and between a sum that is rounded to a float over the next calls and one that isn't.
- **Unused calls** spend the inliner's budget (above) in functions without a container, too: `SPEND(4, kNoItems.size());`.
  A call of an empty inline function doesn't count like that; a container's `size()` does.

### The geometry classes

- **An assignment that is a call in one place and inline in another**: `GE3DPOINT_ASSIGN_IMPORTED`
  (and `GERECTANGLE_ASSIGN_IMPORTED`) before the includes makes `operator=` the DLL's; `Copy()` is
  the inline one.
- **`mov` for a float**: member to member in an inline function (`a.mX = b.mX`: `Copy`,
  `GE3DPoint::Get2DPoint(point)`). `a.SetX(b.GetX())` is `fld; fstp`.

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
  Every inline getter and `size()` counts, too, although it leaves no code
  either: where the original calls something small that ours has inline, more
  getters before it help, and where ours calls, reading the members directly
  does. It counts in the order of the source. VC6 may lay out a `switch`'s
  cases in another, so which of them has the calls tells how they were
  written (`EEMSetAirportCommand::Execute`, `ee:004bd8c9`).
  In `ee` the constructor of the library's `tree_base` is a call where a map
  is made in a function that makes a lot. An empty call inside it
  (`src/dinkum/tree.inl`) gives that in 15 functions; in `lle` and `rmap`
  the original is as without it.
- **A template's copy without optimisation**: it is made at the end of its source, as `#pragma optimize` is left there,
  not as it is where the template is used. `ee`'s `Empire Earth.cpp` leaves it off. The linker keeps one object's copy,
  so another object may have an optimised one that isn't in the original (`tools/match.py`, `ends_unoptimised`).
- **`#pragma optimize("g", off)`**: `GEVector::GetQuantizedVersion`
  (`lle:10047b6c`) reads each variable from the stack and writes it back.
  Without global optimisation, the stack slots follow a hash of the
  variables' names, 16 values of it, and within one the last declared comes
  first. So the slots say a little about the names, never what they were;
  ours are chosen to fall in the right places.

### The models

- **A point constructed, then assigned** (`GE3DPoint p; p = points[i];`)
  copies by `fld` and `mov`; one initialised with it by `movsd`.
- **An iterator for the result**: `at = map.find(i); if (at == map.end())` and
  the comparison in one expression evaluate `end()` in a different order.
- **`new[]` and `delete[]`** of `lle` are the ones `<vector>` declares: include
  it first.
- **`size() > 0` and `size() != 0`** differ in `sar` and `test`.
- **Where a loop's counter is increased**: `for (...; i++, ++it)` or `++it` in
  the body changes which of them gets a stack slot.
- **A bound from the same getter** (`end = Start() + Length(); for (j =
  Start(); ...)`) is computed in the order it's written, and that decides
  where `j` lives.
- **`static const float` at file scope** stays in memory (`fsub`), a local
  constant or a literal is folded into the integer's `fild`.
- **A class whose destructor isn't exported** has none of its own: don't write
  one, not even an empty one.
- **Locals of blocks that don't overlap share a slot.** When only slots
  differ, move declarations into or out of blocks first.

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

### Variables with a constructor

VC6 writes small functions (`_$E12`) for each variable of a file and each
static member that has a constructor or a destructor, and puts the address of
the first in a table that the CRT goes through before `WinMain`. In the
executable that's 1110 entries, `ee:0089e000` to `0089f15c`, and about four
thousand functions. Nobody writes them and no hook replaces them: they're the
original's if the variable is declared as it was. `make statics` compares
them with the original's (`tools/statics.py`), and `config/ee/statics.tsv` has
those that are the same.

- **The table is in the order of linking**, object after object, and in each as
  the source has them. It says which variables a file has, unused ones too, and
  in what order: `EmpireEarth.cpp`'s are its globals'.
- **The functions lie where the variable is defined**: between the file's
  others. A run of them in front of a file's first function is where a file begins
  (`config/ee/objects.tsv`).
- **A class's static member has a flag** that says that it's destroyed, a
  variable of the file has none. The flags are bits of a byte in the order of
  definition, a new byte after eight or after any function between them: a
  bit that's too high says that a member before it is missing.
- **A template's static member** (`UList<T>::sPool`) is made by every object that
  uses the template, with one function for those that follow each other.
- **A constant with a constructor is kept though nobody uses it**, so a file has
  those of its headers.

In the plug-ins nearly all are such constants, or `UList`'s pools: `config/<module>/regions.tsv` has them
as `init`. The variables that are the plug-ins' own (`statics.tsv`) are all the same as the original's: 8 in
`rmap`, 4 in `tcp`, 2 in `mss`, 3 in each of the renderers.

### Leftovers

What is in none of our sources and in no list of `config/` isn't always a
function to write. `config/<module>/unwritten.tsv` has the others, with the reason:
instances of the library's templates that only others of these call, functions that
the compiler makes (a thunk for a second base, the making of a variable that nothing reads), small
ones that a header has inline and only ours has so everywhere, and pieces of a
`switch` that Ghidra took for functions. In `ee` every function of the game's part is now in
one of these lists: 0 are left.

## Keeping it fast

Everything is checked often, so a step that waits for nothing costs hours a day.
`make speed` measures the small steps that all others are made of, each against a
limit in `tools/speed.py`; `TESTS=1` runs every test on its own as well and names
those over 3 seconds. Run it after a large batch of work and after any change to the
build. It takes about a minute, two with the tests, and doesn't mind a busy machine: a
step over its limit is measured again, and the best time counts.

What was slow before, so that it doesn't come back:

- Wine opened every serial port as it started its devices, up to 30 seconds each
  time: `winedevice.exe` stays off in everything that starts Wine (`tools/vc6.sh`,
  `difftest.py`, `run.py`, `rmap_test.py`).
- Each compiler started a Wine of its own: `vc6.sh` keeps one for two minutes.
- The hook's facts were worked out anew each time: they're kept in `build/facts/`.
- Recordings played the original again though it can't change: its hashes are kept.
- The hook was linked anew before each game though nothing had changed: `build/hook/made.json`
  says what it was made from (`hook.py build --again` links it all the same). And it looked
  through a list of all our functions for each symbol.
- Tests that made a file for every case: files go through Wine's server. Ask one file more.
  Their files are in memory (`TD_TEMP`, set by `difftest.py`): on a busy disk one waited 20 seconds.
- `make match` compiled every source and compared every object each time: 45 seconds, by six
  agents, dozens of times a day. Now a source is compiled only if it, a file it includes, the
  flags or VC6 have changed (`tools/compiled.py`), and once for all worktrees: the objects are
  kept in `~/.cache/terrandomain`. An object is compared only if it, the names, the original or
  the tools have changed. With nothing changed it takes 5 seconds, with a name changed 13, as the
  original's tables are loaded once and not for each object. `AGAIN=1` does everything anew.
- The test program compared names one by one, and a few tests made far more cases than
  they needed to notice a change (`--prove` tells).
