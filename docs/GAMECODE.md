# The game's own code

How `src/ee`, the executable's code, is written, and what's in it. The rule
tables came first; the rest should follow the same pattern.
[DECOMPILING.md](DECOMPILING.md) has the compiler and how to compare.

## Ground rules

- **Flags** are `lle`'s: `/O1 /G6 /MD /GR /D_MBCS`, no `/GX`.
- **`lle` is used through its own headers**, `#include "../lle/UString.h"`.
  `LLE_API` is `dllimport` outside `src/lle`, so inline members are compiled
  into `ee` and the rest goes through the import table, as in the original.
  A class that isn't decompiled yet gets a header with what's needed and
  says so (`SEConductor.h`). An import missing from a header is in
  `build/map/lle/classes/`.
- **One file for each original file**, where a path or the order of `.text`
  tells (`config/ee/objects.tsv`). Nearly all the tables are in `Database\`,
  `ee:004cf0e0` to `004d71f3`: classes by name, a file each, a file's static
  initialisers in front of its functions. The path is known for
  `EETerrainColorTable.cpp` and, from asserts, `EEDatabase.h`. The tech tree
  is `Tech Tree\EETechTree.cpp`, and events lie at `005b9d91`.
- **No sign of a precompiled header** in what is generated: the files match
  with only the headers they need. Static objects of a header (`<iostream>`)
  would show as initialisers in every file.
- **Names.** Classes have theirs from RTTI. One without RTTI is
  `Class_<its constructor>`, or named for its table where it's a table's
  (`DbFamily`). Functions are `FUN_<address>` and static members
  `Class::DAT_<address>`, which `make match` finds without a line in
  `symbols.tsv`; only real names need one. The loaders are called `Create` and
  `DeleteAll` because `lle` exports the same code under these names, in
  `UIBackgroundTable` (`lle:10063cf0`, `10063ecd`). That is an analogy, not
  a name found in `ee`; each one's line says so.
- **Globals** of `Empire Earth.cpp`, which makes them, are in `EmpireEarth.h`.

## The tables

`ee:00536364` (`Empire Earth.cpp`, from line 1000) loads them all: it finds each
file by a name from `DbFileNames.h`, gives it to the table's `Create`, and
checks the result. It shows which loader reads which file.

`DbRows.h` has a struct for each table's row and `DbRows.cpp` how the port
reads it, field by field. Both are written by `tools/dat.py rows` from
`config/dat/`, and `make selftest` fails if they're out of date. **To name a
field, change `config/dat/fields.tsv`**, with the evidence, and run it again.
Loaders read through `DbReadRow` (`DbRowReader.h`), or `DbReadRowBytes`
where the original calls the `Read` for `char *` (`FSFile`'s slot 0x60, not
0x64). Matching code reads the struct as it is.

A loader is nearly always this, and copies the row into the table's class:

```
S32 EESoundObject::Create(FSFileSpec &file)
{
    U32 count = 0;
    U32 read = 0;
    S32 result;

    file.Open(kfsaRead);
    result = file.Read(count);
    if (result == keseOK) {
        DAT_008d1f78.resize(count);
        for (U32 i = 0; i < count; i++) {
            DbSoundRow row;
            ...
            result = DbReadRow(file, row, read);
```

Things with media (graphics, sounds, effects, music) count references: the
first loads, others wait while a flag is set, all under a lock of the table's
(`Class_004cfb95`, `EEDatabase.h`).

A checksum is taken over the tech tree alone (`005bbb15`), as part of the
player's (`005568b6`). None is taken over the other tables.

### Testing a loader

Equivalents need a test (`make difftest MOD=ee`; DECOMPILING.md, "Testing
equivalents"), in `tests/ee/`. The table is made up in the test:

```
DIFFTEST(CPBehavior, "FUN_004d070e")
{
    S32 (*load)(FSFileSpec &);
    DbCPBehaviorRow *rows;
    t.Function(load);
    t.Find("DAT_008cfa80", rows);           // this side's
    while (t.Case(300)) {
        TableFile file(t, "behavior.dat");  // tests/ee/TableFile.h
        U32 count = t.Random(0, 20);
        file.Add(count);
        for (U32 i = 0; i < count; i++) {
            DbCPBehaviorRow row;
            RandomRow(t, row);              // then the fields that matter
            row.index = t.Random(-2, kCPBehaviorCount - 1);
            file.Add(&row, sizeof(row));
        }
        t.Put(load(file.Spec()));
        t.Put(rows, kCPBehaviorCount * sizeof(*rows));
    }
}
```

- Set each float field with `t.RandomFloat()`: random bits can be a signalling
  NaN, which changes when it's copied.
- `DeleteAll` at the end of a case, if `Create` doesn't empty the table first.
- No files that end within a row: the rest of the row is what was on the stack.
- Pointers aren't `Put`, but their place in a table is. `Tables.cpp` has graphics
  that count as loaded, for a class that takes references.
- Then `make difftest MOD=ee PROVE=1 V=1 NAME=FUN_004d070e`, and look at what
  lived.

### Not written yet

They need classes that nobody has decompiled:

| what | where |
| --- | --- |
| loading the media | graphics `004d29bc`, `004d1ad4`, `004d2ed8`, `004d2f81`, `004d33c5`; terrain `004d579a`, `004d586f`, `004d5a54`, `004d5acb`; terrain colours `004d50bb`; buttons `004cfe6b`, `004cff8b`, `004d016b`, `004d036e`; model points `004d3c73`, `004d4d8e` |
| unit classes | the factory `0062188d`: a switch on `dbobjects`' `field_120`, 0 to 0x1d, makes an `EEUC*`, each of 0x628 bytes |
| tables of managers | civilizations `00669292`, calamities `004a8b09`, unit sets `0052c0a3`, area effects `0066396a`, ambient sounds `0051a74e` |
| rules on units and players | unit behaviour `004d6b5b`, family lookup `004d5f2c`, effects `005ba072` ff., tech tree `005bb475`, `005bb8c5`, `005bb959`, `005bbc04`, `005bbd39` |

## The messages

`EEMessage.cpp` has the game's 104 messages: constructors, wire format, factory, and what lets
an order through ([NETWORK.md](NETWORK.md) has the table). Of their `Execute`s it has those that
need no units; the rest are declared in `EEMessages.h` and wait for the unit and player classes.
`EEGameOptions.cpp` has the lobby's settings. `EEWorld.h`, `EEServer.h`, `EEClient.h`,
`EEUserInterface.h` and a few more say at the top that they have only what others need.

- An empty destructor has to be written out where the class has a deleting destructor of its
  own that sets the vtable, and left out where it hasn't.
- A constructor that's written with an initializer list sets the vtable after the members, one that
  assigns in its body before them.
- `tools/overrides.py` finds a class's virtual functions by its vtable, so they need no line
  in `symbols.tsv`.

## What has made it match

Besides what DECOMPILING.md lists:

- **Where a loader's zeroes are stored** shows whether `count` and `read` are
  declared before `Open` or after it.
- **A copy on the stack before `push_back`** is a conversion between signed and
  unsigned: the container's element type isn't the value's.
- **A constructor that stores its vtable late**: the members before it are in
  the initialiser list, the others in the body.
- **`while (mIsLoading == true) Sleep(1);`** reads memory every time only if the
  flag is `volatile`.
- **No zero of its own in an `else`**: the pointer shares a register that is
  zero already, `if (...) {...} else table = NULL; DAT[i] = table;`.
- **`x != -1 ? keseOK : kErrorFailed`** is `sete; dec; and; add`.
- **`/ 100.0f`** is compiled to `* 0.01f`. A float copied with `fld` and `fstp`,
  not `mov`, came through an inline getter.
- **The inliner has a budget for each function.** With many `vector[i]` in one,
  the first are expanded down to `begin()` and the last stay calls of
  `operator[]`; which, depends on everything before. `EEAnimal::Create` still
  differs by one.
- **Element types don't show** where a container's functions are only called:
  take them from the size that is allocated or copied.
