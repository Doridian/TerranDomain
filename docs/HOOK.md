# The hook DLL

Our decompiled functions run inside the original game: the hook DLL points
each one's original at ours, so the game keeps working while it's replaced
function by function. The method is Moon2510's (its docs/HOOK.md); what's
different is that the game is several modules, and that most of them move.

```
make hook                             # build/hook/tdhook.dll and tdload.exe (V=1 says more)
make hooks-check                      # the tables are well-formed (in selftest)
tools/run.py start --hook             # the game with ours in it (docs/RUNNING.md)
tools/run.py start --hook --hooks-off 'GEVector::Normalize lle:10002000-10003000'
tools/run.py start --hook --calls build/calls.txt --trace build/tick.trace
```

`hook.log` in the run directory says what was done with each function.

## Adding a function

Write it in `src/<module>/`, and `make hook`. There is nothing to list:
every function that matches goes in, and so does one that `equiv.tsv` has a
reason for. `make hook` writes `config/<module>/hooks.tsv` from that; commit
it. After a merge conflict in it, take either side and run `make hook` again. A `-` in place of a name
says that `symbols.tsv` or `instances/` have it, or that it has the address in it (`grep FUN_<address> src`).

| status | what |
| --- | --- |
| `match` | VC6 compiles ours to the original's bytes |
| `equiv` | it doesn't, but ours does the same; `equiv.tsv` says why. One that a test showed to differ (`differs` there) stays the original's. `make hooks-check` fails if the two disagree |
| `fix` | ours differs on purpose, to fix a bug the port has to fix too. Set by hand, with the reason in the note; `make hook` keeps it |

The code of a `fix` is in the function, beside the original's, under
`#if defined(PORT) || defined(TD_FIXES)`. A file that mentions `TD_FIXES` is compiled a
second time for the hook, with it defined, so `make match` still compares the original's.

A function that neither matches nor has a status is left the original's, and
`make hook` says so. The rest of its file still works: ours call the
original's.

## The pieces

- **`tools/hook.py`** compiles `src/` with the game's flags (`tools/match.py`
  has them) and `hook/` with ours, compares, binds and links.
- **`hook/hook.cpp`**: the DLL. It patches the modules.
- **`hook/load.cpp`**: `tdload.exe` starts `Empire Earth.exe` suspended, with
  its own arguments, loads `tdhook.dll` into it by a remote thread, and lets
  it run.
- **`config/<module>/hooks.tsv`**, above, and **`probes.tsv`** with
  **`hook/<module>/`**: calls of ours into the harness ("The probe").

## One DLL for every module

One hook DLL patches all of them. Ours call each other across modules (`ee`
calls `lle`), a run has one log, one list of what's off and one count, and
the loader loads one thing. The reasons for one DLL per module would be the
names, which can clash (two modules can each have a static or an inline
function by one name), and the bases, which differ. Both have to be dealt with
in the objects anyway: every name of ours gets its module in front (`lle!...`)
before linking, and the bases are the next section.

## Binding to the original

Ours use the original's functions, variables, vtables and imports by name.
`tools/hook.py` finds each name's address in its module:

1. a module's export, by its full mangled name;
2. a class's vtable (`??_7Class@@6B@`), in `classes.tsv`;
3. a name in `symbols.tsv`, with those the evidence says are folded into it;
4. the address in a `FUN_`, `DAT_` or `Class_` name;
5. an import slot (`__imp_...`, or a C function's name): the module's own, so
   ours call through the game's import tables, into the game's `MSVCRT.dll`
   and `sxlrt233.dll`. One heap, one `errno`. An export of the game's that the
   module doesn't import itself is reached directly;
6. what the original has at the same place in a function that matches. That is
   how the template members, operators `new[]` and `delete[]` and other things
   no table names are found. If one name of ours stands at two addresses this
   way, `make hook` says so, unless both have the same code and call the same
   functions: the linker kept two copies of some. Otherwise a name is wrong
   somewhere, or stands for two things, as the `insert` of `map<U32, U32>` and
   of `multimap<U32, U32>` would: so `multimap`'s is `InsertMulti` in
   `src/dinkum`;
7. the same for a function of ours that is found by 6 and matches there;
8. what an equivalent has in a run of instructions that is the same on both
   sides. It has to be confirmed.

6 to 8 are `tools/learn.py`; `make difftest MOD=ee` uses it, too. An
equivalent's runs pair the wrong things now and then (17 of 517), so 8 counts
only if:

- a function whose body we have matches the original's at that address;
- a container's member that is only declared is called in the same order in
  every equivalent that has it, and the address is that of another instance of
  the member, or has much the same code as one, or isn't known as anything else;
- a variable starts with the same bytes and is used as often.

The check on that: asked for the names that are known for certain, without
being told them, 8 confirmed 416 (`ee` 18, `lle` 315, `rmap` 83), all of them
right, and none of the 17. The hook repeats a part of it each time: a name
for which an equivalent says something else isn't used, and is reported.

What it can't confirm needs a line in `symbols.tsv`, with the mangled name. If
the linker folded several into one address, one is the name and the evidence
lists the others: "the same code as X, Y, which the linker folds".

What's left is linked against `msvcrt.lib`, which is the same DLL.

**Second copies.** VC6 puts a vtable, a `static` member or an inline function
in every object that needs one. In ours a name the original has always means
the original's, even if the object defines it too; the copy isn't linked.
A function that would use a vtable or a variable of its own, because nothing
says where the original's is, is left the original's, and `make hook` says which
name `symbols.tsv` is missing. The exceptions are constants: strings, floats,
RTTI. A constructor of a global in `src/` isn't run, as the
original's has.

**Ours calling ours goes through the original's address** too, and so do
pointers to functions. So a function that's off is off for everybody, all calls
are counted, and a pointer compares equal to the original's.

### Modules that move

`ee` has no relocations and is always at 0x400000. The DLLs all prefer
0x10000000, and only one could have it: here `lle` is at 0x00c70000. So
no address of a module is in the hook DLL.

Instead the DLL has a *shadow* for each module: an uninitialised section as
large as the module's image (`.td0`, ...). A name of the original's is linked to
its place in the shadow. The linker then writes a base relocation for every
use, as it would for a variable of the DLL's own, and at run time `hook.cpp`
goes through the relocations and points every one that leads into a shadow at
the module itself. The same can be done again if the module comes back
elsewhere. After that the shadows are made inaccessible: a use of a module
that isn't there faults where it happens. They cost 8 MB of
address space and no memory.

A relative call has no base relocation, so a call to the original goes to
`jmp [slot]`, and the slot is bound like any other pointer.

## When it patches

The loader's thread is the first to run in the suspended process. So the
system loads the executable's imports first, `lle` among them, and
runs their `DllMain`s; then comes ours, which patches `ee` and `lle`. The
game's main thread starts after that. So:

- nothing of `ee` has run before it's patched, its static initialisers
  included;
- of `lle`, its `DllMain` has: the static initialisers, with the original's
  functions. That does no harm. Ours use the original's variables and layouts,
  so it doesn't matter which made an object, and no other thread is running
  that could be inside a function while it's patched. It does mean that `lle`'s
  static initialisers aren't tested through the hook, and their calls aren't
  counted.

The plug-ins are loaded later, and more than once: the game loads
`Default.dll` and lets it go again whenever it looks for plug-ins, five times by
the time a skirmish runs, each time at another address. `hook.cpp`
asks `ntdll` for word of every module (`LdrRegisterDllNotification`: Windows
Vista on, and Wine), which comes when the module is in place and
relocated, before its `DllMain`. So there everything can be ours.

Each module's time stamp is checked first; another build is left alone.

**DEP.** GOG's `Empire Earth.exe` has no executable sections, and runs because
it doesn't ask for DEP. Neither the loader nor the DLL changes that, and the
DLL asks for it to be off (`SetProcessDEPPolicy(0)`; Wine refuses, and doesn't
need it). Windows set to DEP for every program would need an exception for the
game, as without us.

## Functions that need care

- **Under five bytes** there is no room for the jump, and the game's code is
  packed. But a function we replace leaves its own bytes free behind its
  jump. So a short one gets a two-byte jump into the nearest such room within
  its reach (127 bytes), and from there to ours: "on (short)" in the log. If
  there is none, it's left the original's and `make hook` says so; the more of
  its neighbours we have, the fewer those are. If the one that gives the room
  is turned off, the short one is off too. An empty function (`ret`, one byte)
  can't be replaced.
- **Folded** functions: the linker kept one copy of functions with the same
  bytes, so one address has several names, and replacing it replaces them all.
  For a match that's right by definition. An equivalent or a fix could be wrong
  for the others (a float copied through the FPU, where another class
  copies an integer), so those are refused where the export table shows more
  than one name. In `ee`, without exports, nothing shows it: look before
  giving a small function a `fix`. When ours has several of the names, the
  table has the first.

## Bisecting

`--hooks-off` takes words separated by commas or spaces. Each is a name, a
module, an address (`lle:10001a24`), a range (`lle:10001000-10002000`, its end
not in it), or `*`; `!` before one keeps it ours whatever the others say.
`'* !ee'` is only `ee`'s functions. Overloads share a name, so use the address
for one of them, and for a template's, whose name has commas.

## Faults

`hook.log` gets the first eight bad memory accesses: where, as module:address, and
what look like return addresses on the stack, the same way. The game may handle one
itself; the last before the end is the crash.

## Counting calls

`--calls FILE` sends each jump through a stub that counts it, and writes the
counts every two seconds and as the game ends: address, count, name. A function with 0 there hasn't
been tested by the run.

## The probe

`config/<module>/probes.tsv` lists calls in the original, or slots of its
vtables, that go to a function of ours in `hook/<module>/` instead, only when
`--trace FILE` is given or a recording is played (docs/REPLAY.md). Such a
function is bound to its module like `src/`'s, calls what the original
called, and writes with `trace_write` (`hook/hook.h`).

If the function around such a call is replaced by ours, the original's call never
runs. So `tools/hook.py` lets our function make its own call of the same callee
by a pointer, and `hook.cpp` puts the probe there as well: the harness works
whichever of the two runs, with `--hooks-off` too. `make hook` fails if ours
doesn't make the call, or if two probes in one function have the same callee.

The first is the base for the replay harness. `EEPhysics::probe_tick`
stands in for the last call of the simulation's tick (ee:00546c63, which
docs/OBJECTS.md describes), at ee:00546e12. That call is only made when the
tick simulated something: the network granted it, and the flag at +0xe6 is
clear. The world is done for that tick by then. Its line of the trace, all
numbers:

| column | what |
| --- | --- |
| 1 | the ticks simulated so far, from 1 |
| 2 | the tick function's calls so far (+0x5c), with those that weren't granted |
| 3 | when the tick started, `TMGetTime`'s ms (+0xa8) |
| 4 | how long it took, ms |

The first column goes on from one game to the next in a run. A skirmish left
alone stops ticking after 9,336 calls (8,820 ticks), when the game opens the
civilization screen; its check mark lets it go on. A tick comes every
22 ms on the default settings, and takes less than one.

Three watch the computer players (`hook/ee/computer.cpp`,
[COMPUTERPLAYER.md](COMPUTERPLAYER.md)): the call that updates one (ee:0042f3cd), what it
gathers (0042f79d) and what it pays (0043f535). Every 5 s of the game's time each
computer player writes a line that starts with the word `computer`, among the
ticks' lines: game time in ms, player, difficulty (0 to 2), epoch from 0,
population, its limit, payments so far, and for food, wood, stone, gold and
iron what it has, has gathered and has paid, as `200/0/0`.

Seven watch the path finding (`hook/ee/pathfinding.cpp`), with lines that start with
`paths`, `path`, `around` and `unit`: [PATHFINDING.md](PATHFINDING.md).

## Tried

Under Wine Staging 11.23, December 2026, on the default random map:

- With the 670 functions of `src/` that could be replaced (6 of `ee`, 664 of
  `lle`): the menus and a skirmish of 14,700 ticks, over five minutes, with two
  citizens sent about and a third trained. 258 of the 670 were called:
  `UMCos` 4.4 million times, `TSCriticalSection::Enter` 3.7 million, 5 of
  `ee`'s 6. The other 412 haven't been tested by playing.
- Two functions of `Default.dll` for the plug-ins: patched each of the five
  times it was loaded, and called.
- Keyboard, mouse, sound and music (`IS*`, `SE*`) and the sound plug-in, with the
  sound going nowhere: the menus and skirmishes of up to seven minutes, played with ours,
  1898 functions in all. Sounds were loaded 195 times, played 70 and unloaded 102,
  and pieces of music loaded and played. For that run the template members that
  `Scavenger`, `Stop` and `Unload` of `SESoundManager` need were named by hand; without,
  those three and the destructor stay the original's. CD audio wasn't tried.
- `--hooks-off` with names, ranges, modules and exceptions.

Not tried: Windows. The one thing used that Wine might treat differently is
the order in `notify` (a DLL is relocated before the word of it comes).

