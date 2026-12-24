# Roadmap

The goal is **TerranDomain**: a modern native port of Empire Earth, built
from a decompilation. Linux and Windows, x86-64 first, the whole game from
the player's own install, with modern multiplayer in place of WON's.

The method is the one PC decompilations use (isledecomp, re3, OpenRCT2, and
our own Moon2510): each function compiled by VC6 and compared with the
original's; the game playable at every step, our functions hooked into the
original; then the same C++ built 64-bit on a platform layer.

## Phase 0: scaffolding (done)

- [x] `make import`: GOG's installer unpacked into `orig/`, checked.
- [x] The guard: nothing of the game can be committed.
- [x] The tools per module (`config/modules.tsv`), one Ghidra project.

## Phase 1: the toolchain and the map

- [ ] **The compiler and its flags**, proven on the libraries the game built
      itself (zlib, libpng, libjpeg) and on small functions.
- [ ] **The libraries set aside**: every module's `.text` cut into regions.
- [ ] **Classes from RTTI**: names, bases, vtables, for every module.
- [ ] **Names across modules**: `lle`'s exports, what `ee` imports of them.
- [ ] **Source files**: which functions each of the known `.cpp` holds.
- [ ] **The original, running** under Wine, headless, driven by a script.

## Phase 2: the engine's spine

- [ ] The archives (`.ssa`) and compression: a tool that lists, extracts
      and rebuilds them.
- [ ] The formats: models (`.cem`), textures, terrain, the database tables
      (`.dat`), scenarios, saves.
- [ ] The hook DLL, for the executable and for the DLLs (by export too).
- [ ] The replay harness: the simulation hashed each tick, with our
      functions and without. The game's lockstep and its own checksums
      (`ESChecksum`, `NERecordPlayback`) are the place to look first.

## Phase 3: decompilation

`lle` first: its exports give its classes' interfaces. Then the plug-ins,
the RTS engine, the game.

## Phase 4 and 5: the platform layer and the native port

SDL3, one modern renderer in place of the two DirectDraw ones, sound, and
video, then the 64-bit build. Fixes for the original's bugs and limits.

## Phase 6: modern multiplayer

WON's lobby is cut at an interface of ours, and the lockstep runs over a
modern transport.

## Phase 7: The Art of Conquest

The expansion is a later version of the same source: `#if`s where it
differs.
