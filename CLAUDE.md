# Empire Earth decompilation

A decompilation of Empire Earth (Windows, 2001, Stainless Steel Studios;
MSVC 6 C++, i386), aimed at a native port, **TerranDomain**, for Linux and
Windows, x86-64 first. The port's own names (executable, window, packages)
say TerranDomain, introduced as a port of Empire Earth. The game, its files
and the decompilation keep Empire Earth's name (`ee`).

The method is Moon2510's (../Moon2510, Earth 2150): per-function matching
with VC6, a hook DLL that keeps the game playable at every step, then the
port. This repository is self-contained: everything it needs is in it,
fetched by its tools, or supplied by the player (the game, VC6).
Third-party code that comes in gets an entry in NOTICES.md.

docs/ROADMAP.md has the phases and where we are.

## The game is several modules

`config/modules.tsv` lists them: the executable (`ee`), the low-level
engine (`lle`, whose export table gives thousands of C++ names), two
renderers (`dx7`, `dx7tnl`), the map generator (`rmap`), the network and
sound plug-ins (`tcp`, `mss`). Every tool works on one at a time: `make
TARGET MOD=lle`, or `$TD_MODULE` for a tool run by hand (default `ee`).
Each has its own `config/<module>/` and `build/map/<module>/`, and all are
programs in one Ghidra project, `ghidra/ee`. The DLLs share the image base
0x10000000: an address means something only with its module (`lle:10001000`).

The baseline is Empire Earth 2.0 from GOG's installer 2.0.0.3466 (`orig/ee`).
The Art of Conquest (`orig/aoc`) is a later version of the same source and
comes later (docs/ROADMAP.md); it's a useful witness meanwhile.

## Nothing of the game

Only our own work goes in the repository.

- The player's files live in `orig/` (`make import`), checked against
  `game.sha1`, and the installers in `empire_earth_gold_edition/`. Never
  copy them, or anything extracted or converted from them, anywhere else in
  the tree. That includes the CD keys GOG's installer script sets.
- Derived output goes in ignored directories: `dump/` (extracted
  archives), `ghidra/`, `build/`, `scratch/`.
- No disassembly, decompiler output pasted wholesale, extracted assets,
  text from the game or its readme, or anyone's binaries (VC6, Miles, Bink,
  Dinkumware's `sxlrt233.dll`) in the repository. VC6 lives in `$VC6_DIR`,
  outside the tree. Our written C++, our names and types, and our docs are
  what go in.
- `tools/guard.py` (the pre-commit hook from `make setup`, and CI) refuses
  the game's files by sha1, its kinds of file, the derived directories and
  anything over 512 KB. It's a backstop, not permission: never use
  `--no-verify` or `git add -f` on ignored paths.

## Build

`make` targets are documented in the Makefile, above each. The main ones:

```
make setup          # once: the pre-commit hook, the venv (.env/), finds Ghidra and its JDK
make import         # orig/ from the GOG installer, sha1-checked; make check: still matches
make analyze MOD=x  # module x in ghidra/ee from orig/ + config/x/, then build/map/x/ (analyze-all: every one)
make exports MOD=x  # its exports and imports as declarations, a header per class (docs/ENGINE.md)
make compare OBJ=x.obj MOD=x V=1   # our compiled functions against the original's
make conquesttest                  # The Art of Conquest in the native build: its scenarios play, save and load
make difftest MOD=lle              # our functions run against the original's, same inputs (docs/DECOMPILING.md)
make selftest typecheck            # the checks CI runs
make speed                         # the tools are as fast as they were (docs/DECOMPILING.md)
make play                          # the game in a window, with our code in it (docs/RUNNING.md)
tools/get_vc6.sh DISC.iso          # once: VC6 from your Visual C++ 6 disc into $VC6_DIR
tools/vc6.sh /c /O2 x.cpp          # cl under Wine
```

Scripts that read the project use `tools/genv.py`: `with genv.Program() as
prog:` (or `Program(write=True)`), and import `ghidra.*` only inside the
`with`, because the JVM starts there. The project can't be open twice.
Run Python as `.env/bin/python -I`. Heavy commands (Wine, Ghidra, builds)
under `nice -n 10`, headless.

Drafts worth keeping go in `scratch/<topic>/` of the main checkout.

## Rules

- **Per function, the original is the arbiter.** A decompiled function
  matches the original's code when compiled by VC6, or is marked as an
  equivalent non-match with its reason.
- **Don't guess names.** Real names only from evidence: export tables,
  RTTI, the source paths and debug strings, the libraries' known code, the
  APIs. The evidence goes beside the name in `config/`. Everything else
  keeps its address name.
- **Everything typed, every field a field.** Classes with real fields and
  virtual functions, no byte offsets or `void *` placeholders. Each type
  defined once.
- **Port-safe from the start.** No addresses in the C++. On-disk layouts
  are read through explicit fixed-width readers, never by copying bytes
  into structs that hold pointers. Port-only code is `#ifdef PORT`.
- **TypeScript, never JavaScript**, for the page (`port/web/`) and tools that
  Node runs (`tools/*.mts`): strict, checked by `make typecheck`. No scripts
  in C++ (`EM_ASM`, `EM_JS`) or in HTML; what C++ asks of the page is in
  `port/web/library.ts`. `tools/guard.py` refuses the rest.
- **Libraries aren't decompiled**: libjpeg, libpng, zlib, PKWARE's DCL,
  the CRT and Dinkumware's library, Miles, Bink, the WON API. The port
  uses their sources or modern replacements.
- **Multiplayer: the game's side only.** WON's servers are gone; its lobby
  is cut at an interface of ours.
- **Copy protection isn't part of the game.** `.cms_t`/`.cms_d` in the
  executable are left over from SecuROM, already inert in GOG's build. We
  leave them alone.
- **Quote identifiers, not the game's text**, in evidence and docs.
- **`config/` is the source of truth.** `ghidra/` and `build/` are rebuilt
  from it. A name that only exists in someone's Ghidra project doesn't
  exist.
- **In a git worktree**, Ghidra refuses project paths under `.claude/`:
  copy the project outside it and point `TD_GHIDRA_DIR` at the copy.
- **Keep the tools fast.** `make speed TESTS=1` after a large batch of work and
  after any change to the build, the tests or how Wine is started. What has
  become slow is found and fixed before the next batch, not given a higher
  limit.
- Agents work in worktree branches, merged into `main` once their checks
  pass.
