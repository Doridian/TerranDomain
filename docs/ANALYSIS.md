# Analysis: the Ghidra project, the map, names

Everyone with the game builds the same Ghidra project from the same inputs:
the modules in `orig/` (checked by sha1) and `config/`. Only `config/` is
shared through git.

Requirements: Ghidra 11.4 or later (`GHIDRA_INSTALL_DIR`, or on PATH), a
JDK 21 or later, Python 3.12 or later (`make setup` makes the venv).

## make analyze MOD=x

`tools/analyze.py` imports the module into `ghidra/ee` and analyses it
(once, or with `FRESH=1`), makes a function at every pointer into `.text`
that has none, drops Function ID's names in the `game` region (false
positives there), applies `config/x/symbols.tsv` and `classes.tsv`, and
writes the map to `build/map/x/`: `functions.tsv`, `vtables.tsv`,
`summary.txt`. On an existing project only the steps after the import run,
which takes seconds to a minute.

## config/<module>/

| file | what |
| --- | --- |
| `regions.tsv` | `.text` cut by what made it, each range with its evidence; `init` is what VC6 makes for static objects (in the plug-ins; in `ee` and `lle` it's still counted with the game's) |
| `symbols.tsv` | our names: address, kind (`func`, `data`, `vtable`), name, evidence |
| `instances/*.tsv` | the same for template instances and helpers, whose evidence is only who calls them (`make instances`) |
| `classes.tsv`, `virtuals.tsv` | generated: the classes, and the virtual functions' names that follow from exports ([CLASSES.md](CLASSES.md)) |
| `statics.tsv` | generated: what the compiler makes for variables with a constructor, where it's as in the original (`make statics`) |
| `unwritten.tsv` | functions of the game's part of `.text` that nobody has to write: address, whose (`library`, `compiler`, `piece`), what |
| `objects.tsv` | which source file each range of `.text` is from (docs/OBJECTS.md) |

## Naming things

A name goes in only with its evidence, in its line's last column: an export
or RTTI name, a string that names it, a source path, the API or library it
belongs to, or the call graph. Ghidra's default names (`FUN_`, `DAT_`) and
exported names aren't listed. Members are `Class::member`; a name that comes
from an export or import is written as mangled, which also gives its type.

`make export-names MOD=x` brings names given in the Ghidra GUI into
`symbols.tsv` with the evidence `TODO`, which `make symbols-check` refuses
until it's written.

## The comparer

`tools/fcompare.py` (`make compare OBJ=... MOD=x V=1`) compares an i386
COFF object's functions with the original's: both disassembled, every
address replaced by what it names. `match` is the same bytes and names;
`reloc` the same bytes with a different name; otherwise the similarity.

C++ names are compared as mangled where the original's is known (exports,
imports, and a mangled name in `symbols.tsv`), so a call to the wrong overload
is a `reloc`. Without a symbol and an address, every function of the object that
the module exports is found by its mangled name. `tools/test_names.py` (in
`make selftest`) checks the naming without the game.
