# Classes: the hierarchy from the RTTI

Every module was compiled with RTTI, so the names, the bases and the vtables
of all polymorphic classes are in the files. `tools/rtti.py` reads them with
no help from Ghidra; `tools/classes.py` adds what the code shows.

    make classes MOD=x         # config/x/classes.tsv, virtuals.tsv, and build/classes/x/
    make classes-check MOD=x   # the files agree with the game
    tools/classes.py --explain EEUnit   # one class: bases, constructors, size, every slot
    tools/classes.py --verify           # constructors found with the exports hidden, against them

They need `orig/` and the map's list of functions (`make analyze`), so CI
can't run them. Generating is deterministic and takes seconds.

| file | what |
| --- | --- |
| `config/x/classes.tsv` | a line per vtable; its header explains the columns |
| `config/x/virtuals.tsv` | proposed names of virtual functions, each with the export it follows from |
| `build/classes/x/tree.txt` | the whole hierarchy, indented, with slots and sizes |
| `build/classes/x/slots.tsv` | every slot of every vtable: the class that introduces it, the class whose function is in it, its name |

`make analyze` labels each vtable `Class::vftable` (`vftable_0x30` for one
at an offset) and puts the functions that are one class's in its namespace,
still under their address names: in the map's class column.

## Method

**Facts, from the RTTI.** The word before a vtable points to its complete
object locator, which has the vtable's offset in the object, the type
descriptor (the mangled name) and the class hierarchy descriptor (all bases,
their nesting and their offsets). No class has a virtual base. A vtable runs
while its words point into `.text`; the next one's locator ends it.

**Slots.** A class's vtable is compared with the one of the base it
extends, of the same module or of `lle` (calls through the import table
count as the function they go to). More slots than the base: introduced
(`new`). Another function in the slot: overridden.

**Constructors and destructors** are the functions that store a class's
vtable into `this`. The most derived class stored is the function's; which
of the two it is, in this order: its export; it's in a vtable (a deleting
destructor); a deleting destructor calls it first; it's called on what
operator new returned; bases are constructed before the own vtable is
stored, or destroyed after; at last, whether it returns `this`. That last
one is weaker: the evidence column lists those (`returns`).

**Sizes** are operator new's argument where the result is constructed as the
class. A size bigger than a derived class's is dropped.

**Names.** A slot has one name in every class that has it. So where an
exported virtual function of `lle` is in a slot, whatever a class of `ee`
puts there is called the same. `virtuals.tsv` has these as proposals, since
folding (below) can put one function in several lines.

## How it's checked

- `--verify` hides `lle`'s exports, finds the constructors and destructors by
  code alone and compares: 386 of 387 are right, and the other one is marked
  `unsure` and left out. `dx7`: 22 of 22.
- Of the exported virtual functions in slots, 784 belong to the class that
  the slots say defines them; 2 don't.
- Two exports never disagree about a slot's name.
- The names agree with `llvm-undname`'s, but for its spelling of anonymous
  namespaces.
- No class is bigger than one derived from it (1166 pairs in `ee`).
- 104 `EEM` classes return a constant label from `GetMessageLabel`, and read
  side by side it fits the class's name in each.

## Counts

| | ee | lle | dx7 | dx7tnl | rmap | tcp | mss |
| --- | --- | --- | --- | --- | --- | --- | --- |
| vtables | 1846 | 142 | 16 | 17 | 13 | 7 | 6 |
| classes with one | 1832 | 142 | 16 | 17 | 13 | 7 | 6 |
| only named as a base | 40 | 0 | 7 | 7 | 1 | 0 | 1 |
| slots | 23838 | 2076 | 199 | 281 | 68 | 13 | 12 |
| with constructors | 929 | 136 | 12 | 13 | 7 | 2 | 2 |
| with destructors | 646 | 94 | 7 | 8 | 6 | 0 | 0 |
| with a size | 1504 | 83 | 7 | 7 | 4 | 1 | 1 |

Where a class has no constructor here it's inlined wherever it's used. 7879
functions of `ee` are one class's. `ee`'s `virtuals.tsv` names 975 functions
(1319 lines). A few templates and `std` classes are in several modules.

## The main hierarchies

Which layer a class is from follows from its prefix (LAYOUT.md): `UI`,
`NE`, `FS`, `GE`, `U`, `ES`, `TS` are the low-level engine's, `RTS` the RTS
engine's, `EE` the game's, `WONAPI` is WON's library.

**The RTS engine is a thin layer of base classes.** `ee` has 19 `RTS`
classes with vtables, nearly all with the game's class on top:

| RTS engine | game |
| --- | --- |
| `RTSUnit` (on `UReferenceCounter`) | `EEUnit`, `EEComplexUnit` (0x348 bytes) |
| `RTSPlayer` | `EEPlayer`, then `EEHumanPlayer` and `EEComputerPlayer` |
| `RTSWorld`, `RTSMap`, `RTSMiniMap` | `EEWorld`, `EEMap` (also an `FSPersistent`), `EEMiniMap` |
| `RTSGraphics`, `RTSPhysics` | `EEGraphics`, `EEPhysics` |
| `RTSRenderObject` | `EERenderObject` and its `EERO` classes |

**Units.** `EEUnit` is what stands on the map, and `EEUnitClass` its kind: 30
`EEUC` classes below it (`EEUCBuilding`, `EEUCNaval`, ...), of 55 slots.
How each moves is an `EEPhysicsModel` (`EEPM`), what it's doing an
`EEUnitGoal` (`EEUG`). `EEAction` (50 below it) is what the mouse does.

**The computer player.** `EECPAttackSubGroup` with land, sea and air groups
(`EECPASG`) and their units (`EECPASGU`); the pathfinder's A* is templates
over a storage and a goal (`EEAIAStar`), and has most of the classes with
several bases. The others are `EEMap`, `EEPChecksum` and the transport groups.

**Calamities.** `EECalamityClass` has two kinds, `EELocationCalamityClass` (7:
earthquake, volcano, ...) and `EEUnitCalamityClass` (4: plague, ...), whose
own vtables were optimised away. What they do to units goes through
`EEContagionFunctor`, and what's seen is an `EEEffect` (57: 2D and 3D).

**Messages.** `lle`'s `NEMessage` is the base of the network messages:
`NEM` (connection, pause, ticks) and the game's `EEMessage` with 105 `EEM`
classes, one per player command. They all have 12 slots with known names
(`Execute`, `ExportMessage`, `ImportMessage`, `ExportSize`, `IsResponse`,
`GetMessageLabel`, ...). `EEClient` and `EEServer` extend
`NESynchronousClient` and `NESynchronousServer`.

**User interface.** `UIForm` is a screen, `UIControl` (78 below it in `ee`) what's
on it, and each thing a control can do is a class of its own, a `UIEvent`:
372 of them, nearly all just a `ProcessEvent`. `EEUIF` are forms and parts
of forms, `EEUIE` events, `EEUIC` controls, `EESE` the scenario editor.
The editor's triggers are `EESETSConditionType` and `EESETSEffectType` (47).

**Saved state.** `FSRestorable` and `FSPersistent` are what goes in a saved game.

**The lobby is WON's.** Of `ee`'s classes with vtables, 572 are in `WONAPI`, nearly
all under `WONAPI::RefCount`: a UI toolkit of its own (`Component`, its
`ComponentConfig` from files, `HTMLTag`), network requests (`AsyncOp`:
`RoutingOp`, `ServerRequestOp`), and `LobbyEvent`. It's third-party, and not
decompiled (CLAUDE.md). `WONAPI::EELobby...` is the game's part of it.

## What's uncertain

- **Folded functions.** The linker kept one copy of equal functions. So a
  function in unrelated vtables is no one's, and even a function seen in one
  class only may be equal to a non-virtual one elsewhere. `shared` in
  `virtuals.tsv` says how many classes define it.
- **Bases without a vtable** (`new` with a `?`, 21 lines): the slot may be
  the base's. `slots.tsv` and `--explain` give the class seen.
- **`std::exception`'s destructors**, and those of a few others: several
  functions, because derived classes' own were optimised to the same.
- **Parts** are what a constructor or destructor builds or destroys at an
  offset, only where that has a vtable or an exported constructor. One may
  be a member of a base whose constructor is inlined.
- The map's `vtables.tsv` (its candidates) misses vtables of one slot
  and cuts six of `ee`'s short (`EEComputerPlayer` at 38 of 56): use
  `classes.tsv`.
