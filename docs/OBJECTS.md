# Objects: which source file a function is from

`tools/objects.py` finds where each source file's code starts and ends;
`config/<module>/objects.tsv` holds the result, a line per range with its
evidence. Done for `ee` and `lle`.

    make objects MOD=ee      measure again, write build/map/ee/{calls,names,objects-runs}.tsv,
                             fail if objects.tsv says something else
    make objects-check       every objects.tsv is well-formed (no game needed; in selftest)
    tools/objects.py --propose    the file rows the evidence gives
    tools/objects.py --witness    the same in the expansion's executable

## Calls that give away a file

The game checks results with a macro of `Error System`, which passes the
source path, the line and the text of the condition:

    void ESVerify(const char *file, unsigned long line, const char *condition)   lle:1001c43e, exported; ee calls it through 008233ac

`ESQuietVerify` (lle:1001c0e3) has the same signature. `ESDebugOut`
(lle:1001bfee) and `ESCallerLog` (1001c4e9) take no path. In the WON lobby
the paths go to `InitComponent`'s error reporter (ee:00775fa0: text, path,
line) and to one template instance per component class (0067780b and 34
more). `calls.tsv` has every site (at 0067af6c it takes the string
concatenation before 00775fa0's call for the callee): 768 in ee with 108 paths, 544 of them to
`ESVerify`; 227 in lle with 23 paths, all to `ESVerify`.

Lines rise with addresses inside a file: of the pairs of neighbouring
functions with a line, 232 of 234 in ee and all 95 in lle. The two
exceptions are both in `Empire Earth.cpp`, so functions there aren't all in
source order. A function without a line lies between its neighbours' lines.

## Boundaries

The linker lays objects out one after another, and each object's strings,
vtables and static initialisers in the same order. Measured on ee: 3939 of
3967 strings, 1830 of 1843 vtables and all but 5 steps of the 1110 static
initialisers follow the order of the code that uses them first; none of the
106 `.cpp` files' ranges overlap. So these are the signs of a boundary:

- **Paths**: a function that uses a file's path is in it.
- **Static initialisers** come first in an object, so a run of them starts one.
- **Classes** (RTTI, exported names): the file's own class, and next to it
  the first function of another. Files hold one class, mostly, and lie in
  the order of their names inside a directory.
- **Use**: a function without evidence of its own belongs to the file
  before it if that file uses it. Only 2.9 % of functions are used from the
  piece before their own.

`objects.tsv` has four kinds of row:

| kind | what |
| --- | --- |
| `file` | both ends have evidence |
| `part` | the file's, but one end or both may lie further out; the evidence says which and why |
| `dir` | its files' paths start so; read from the order of files and classes |
| `group` | belongs together, but no `.cpp` path gives it a name |

`file` and `part` rows are the tool's own output, and `make objects` holds
them to it. `dir` and `group` rows were set by hand; the tool checks that
each file lies inside its directory's row, and nothing more. ee: 106 files,
48 with both ends. lle: 21 files, 11 with both ends.

The expansion's executable, built later from the same tree, gives the same
106 files in the same order when measured the same way, and one more
(`EECCAEMindControl.cpp`, which falls exactly on one of our boundaries).
Both ends come out as certain in both for 28 files, and 52 have the same
size to the byte. That supports the method; it doesn't prove each end.

What it can't see: a file without paths, classes or static initialisers is
part of its neighbour's gap. A helper class used by one file alone may be
that file's own or its neighbour, and those rows are `part`.

## Empire Earth.exe

Sizes in KB. "Files" are those with a path, and how much of the range they
cover. Rows of kind `dir` and `group` are sure as to what they hold; an end
that isn't at a file's end or at static initialisers (the evidence column of
`objects.tsv` says so) may be off by a few small functions.

| range | what | KB | kind | files, KB |
| --- | --- | ---: | --- | --- |
| 00401000–00406564 | actions (EEA*) | 21.3 | group | 0 files, 0.0 |
| 00406564–0040f587 | AI unit goals and doppelgangers (EECPASGU*, EE*Doppelganger) | 36.0 | group | 0 files, 0.0 |
| 0040f587–00411220 | EEGameVariant and the start screens' events (EEUIEMS*) | 7.1 | group | 0 files, 0.0 |
| 00411220–004a7357 | computer player: EEAI*, EECP*, EEHerd, EEHumanPlayer, EEPathManager, EETown | 600.3 | group | 0 files, 0.0 |
| 004a763b–004afd8f | `Empire Earth\Calamities\` | 33.8 | dir | 6 files, 8.3 |
| 004afd8f–004ce7c5 | `Empire Earth\Communications\` | 122.6 | dir | 4 files, 99.6 |
| 004ce7c5–004cf0e0 | `Empire Earth\Data Pre-Loading Thread\` | 2.3 | dir | 1 files, 1.9 |
| 004cf0e0–004d71f3 | `Empire Earth\Database\` | 32.3 | dir | 1 files, 0.7 |
| 004d71f3–004d8391 | formations (EEFCircle to EEFWedge) | 4.4 | group | 0 files, 0.0 |
| 004d8391–0050fc0d | `Empire Earth\Graphics Thread\` | 222.1 | dir | 5 files, 49.9 |
| 0050fc0d–005112d5 | `RTS Engine\Graphics\` | 5.7 | dir | 3 files, 5.3 |
| 005112d5–0051759b | the map (EEMap, EEMiniMap, EETile, EETUnitList) | 24.7 | group | 0 files, 0.0 |
| 0051759b–0051a058 | `RTS Engine\Map\` | 10.7 | dir | 2 files, 9.7 |
| 0051a058–0053b5df | `Empire Earth\Empire Earth\` | 133.4 | dir | 4 files, 34.7 |
| 0053b5df–0053bae5 | `RTS Engine\RTS Engine\` | 1.3 | dir | 1 files, 1.1 |
| 0053bae5–00542743 | `Empire Earth\Persistent\` | 27.1 | dir | 3 files, 8.1 |
| 00542743–00552efe | `Empire Earth\Physics Thread\` | 65.9 | dir | 1 files, 8.8 |
| 00552efe–00553701 | `RTS Engine\Physics\` | 2.0 | dir | 1 files, 2.0 |
| 00553701–0055f5cb | `Empire Earth\Player\` | 47.7 | dir | 1 files, 39.7 |
| 0055f5cb–0055ff5a | RTSPlayer | 2.4 | group | 0 files, 0.0 |
| 0055ff5a–005955c3 | `Empire Earth\Scenario Editor\` | 213.6 | dir | 3 files, 15.3 |
| 005955c3–0059a9c4 | `Empire Earth\Scenario Editor Actions\` | 21.0 | dir | 2 files, 4.7 |
| 0059a9c4–0059f722 | `Empire Earth\Scenario Editor\` | 19.3 | dir | 1 files, 14.4 |
| 0059f887–005bb05a | `Empire Earth\Scenario Manager\` | 110.0 | dir | 1 files, 1.3 |
| 005bb05a–005bf795 | `Empire Earth\Tech Tree\` | 17.8 | dir | 1 files, 9.2 |
| 005bf795–005db37c | `Empire Earth\UI Events\` | 111.0 | dir | 2 files, 1.4 |
| 005db37c–00628a0f | `Empire Earth\Units\` | 309.6 | dir | 3 files, 49.1 |
| 00628a0f–00628fd6 | `RTS Engine\Units\` | 1.4 | dir | 1 files, 1.4 |
| 00628fd6–0064a394 | functions about units (`UnitFunctions.h`), EEHitPointUpgrader, UI controls and events (EEUIB*, EEUIC*, EEUIEMG*) | 132.9 | group | 0 files, 0.0 |
| 0064a394–0064a6e3 | `Empire Earth\UI Events\` | 0.8 | dir | 1 files, 0.5 |
| 0064a6e3–006634ff | `Empire Earth\User Interface Thread\` | 99.5 | dir | 7 files, 64.3 |
| 006634ff–00665067 | area effects (EEAE*, EEAreaEffect) | 6.9 | group | 0 files, 0.0 |
| 00665067–0066ad51 | `Empire Earth\Civilization Builder\` | 23.2 | dir | 1 files, 5.5 |
| 0066ad51–00672884 | `Empire Earth\Random Map\` | 30.8 | dir | 1 files, 30.8 |
| 00672884–00676f1e | campaign editor (EECampaign*) | 17.7 | group | 0 files, 0.0 |
| 00676f1e–006836a0 | `Empire Earth\WONAPI\WONLobby\GameCode\EmpireEarth\` | 49.9 | dir | 5 files, 10.7 |
| 006836a0–00684450 | the C runtime's start-up and import thunks | 3.4 | group | 0 files, 0.0 |
| 00684450–007a1e50 | WON API library | 1142.5 | group | 0 files, 0.0 |
| 007a1e50–007b6a50 | `Empire Earth\WONAPI\WONLobby\` | 83.0 | dir | 24 files, 64.4 |
| 007b6a50–007c6390 | more WON API, used by the lobby (MSFont, BigInteger) | 62.3 | group | 0 files, 0.0 |
| 007c6390–007e57d0 | `Empire Earth\WONAPI\WONLobby\` | 125.1 | dir | 20 files, 107.6 |
| 007e57d0–007e93b0 | more WON API (BrowserComponent, GUICompletion) | 15.0 | group | 0 files, 0.0 |
| 007e93b0–00801d70 | libpng, zlib, libjpeg | 98.4 | group | 0 files, 0.0 |
| 00801d70–00823000 | thunks, then the exception handlers' stubs (.text$x) | 132.6 | group | 0 files, 0.0 |

(004a7357 and 0059f722, 1.1 KB together, are between ranges and unassigned.)

| whose | KB | of .text |
| --- | ---: | ---: |
| the game's own | 2495 | 59.0 % |
| RTS Engine | 24 | 0.6 % |
| the lobby's screens for the game (`GameCode\EmpireEarth`) | 50 | 1.2 % |
| WON's lobby | 208 | 4.9 % |
| WON API | 1220 | 28.8 % |
| libpng, zlib, libjpeg | 98 | 2.3 % |
| thunks, start-up, exception handler stubs | 136 | 3.2 % |

The game's code is packed and WON's is 16-aligned: they were compiled with
different options (/O1 and /O2, it seems). With WON left out, there are
about 2.5 MB to decompile, of which 0.6 MB are the computer player.

## Low-Level Engine.dll

The files lie in the order of their names, whatever their directory, which
is the order of the prefixes too: Error System, FS, GE, IS, NE, PIM, SE, TM,
TS, U. That's why `User Interface` (UI) sits in the middle of `Utilities`
(U2D to UUGraph before it, UReferenceCounter to UWideString after). In front
are 106 KB of exported inline members of every header (10001000 to
1001b899); they belong to no single file.

## From WinMain to the simulation

`WinMain` is ee:00535ca7 (`Empire Earth.cpp`), called from the entry point
00683798. In order:

| address | what |
| --- | --- |
| 0053883f | only one instance |
| 00534a18, 00534f42 | resources; archives and paths |
| 005343f8 | starts the thread 005344fb, which shows the loading window; 00534433 ends it |
| 005360ca | the engine's parts: `PIMInitialize`, `TSInitialize`, `TMInitialize`, the window (005392e9), rasterizer and fonts (00537467), input, sound (00538360), network (00537fe5), the databases (00536364), the UI manager (005371bf), and last the user interface object (`gUserInterfaceThread`) |
| 00538867 | plays the three opening movies, with its own small message loop |
| 00536308 | 005386dd creates the threads below, 00534b1f registers the persistent classes |
| 00522a36 | command line: host, join by IP, load a game |
| **006603c4** | **the main loop**, until the game ends |
| 00535fcc | stops the threads; then `UShutdown` |

The main loop belongs to `EEUserInterface` and runs on the main thread,
though its global is called `gUserInterfaceThread`: it takes every waiting
message with `TSThread::Receive`, handles each in 00660c45, updates in
00661889, sleeps 1 ms and starts over.

The threads are made by `TSScheduler::CreateThread`; the check after each
call names the function:

| thread | main | created in |
| --- | --- | --- |
| physics | `RTSPhysics::Main` 005532fb | 00552f30 (from 00545ab4, `EEPhysics`) |
| graphics | `RTSGraphics::Main` 0050fe16 | 0050fc0d (from 004fec6b, `EEGraphics`) |
| mouse pointer | `RTSMousePointer::Main` 005110fe | 00510fdf |
| music | `EEMusicManager::MusicManagerMain` 005270bf | 00526e9c |
| data pre-loading | `EEDataPreLoading::Main` 004ce947 | 004ce7c5 |
| scenario editor's loading | `EESELoadThread::Main` 00562e76 | 005627ed, when needed |

lle adds its own: the network client's and server's, and the sound
engine's `SEConductor::EventHandler` and `SESoundManager::Scavenger`
(created in 10053257, 10054ef4, 100582e6 and 10059f88).

**The tick.** `RTSPhysics::Main` handles its messages (virtual +0x18,
00546b26), waits up to 3 s for the timer's event, and takes the world's
write lock (+0x14, 00546b0a). It then runs at most two ticks and unlocks
(+0x28, 00547736). A tick is virtual +0x20 of the `EEPhysics` vtable
0082cb5c: **00546c63**. `this+0x54` is the interval in ms (1000 until set),
`+0x5c` counts ticks, and `+0x60` those still to run. That comes from the
time passed, but is no more than `+0xb8`, the ticks granted by the network:
005470b0 takes a message of type 0x28 from the queue, whose byte `+0x10` is
the number granted and `+0x11` the speed. If more than one such message is
waiting (counted in the object at 0091984c), it runs as fast as it can to
catch up. Without a grant a tick does nothing but look for the next message,
so the simulation is in lockstep with whoever sends them; single player goes
the same way, through a server of its own (docs/SIMULATION.md has the whole
story, from the code). While stopped, +0x1c (00546c3b) runs instead,
with `Sleep(1)`.

A tick calls, in this order: 0053066a (world), 0054778a (if a flag is set),
00547b6b, 004a396b, 00547742, 00547a03, 00547aad, 004fc94e (effects),
004a920d (`EECalamityManager`), 0042f395 (`gArtificialIntelligence`),
005a1ed2 (scenario manager). What each does is read from its callees and
globals only, so none of these has a name in `symbols.tsv` yet.

## Doppelgangers

What a player still sees under the fog. A tile that a player's last unit
leaves is remembered (0040e41e): each unit on it that stays where it is, a
building, a tree or a deposit, gets an `EEDoppelganger` for him, in the list
of every tile that it stands on (`RTSTile`). It holds a reference to the unit,
so one that is destroyed meanwhile lasts as long as somebody remembers it.
When the player sees the tile again, all that he remembers there is deleted
(0040e85e), and the real units show, or nothing.

- `EEDoppelganger` is all there is for a simple unit, one tile in size. What it
  doesn't keep it asks the unit for.
- `EEComplexDoppelganger` keeps what can change: the graphic, animation and
  frame, the place and the scale, the hit points, and whether it was finished.
- `EEDoppelgangerManager` (`00913b60`) makes them from two pools, finds and
  deletes them. An airport's are in the lists of its runway's tiles too.
- Both are saved with a game, by the ids of unit and player; after loading they
  find these again, or are dropped.

`EEGhostUnit` is another thing, in spite of the name: the picture of a building
that a player is *placing*, under the mouse, with a colour for each tile below
it. All those of one placement are in `EEWorld` (+0x9c0): an airport and its
runway, the farms at a granary, the parts of a gate, the pieces of a wall.

## What to decompile first

Files with both ends known, few functions, and few calls out of the file
into code that isn't an exported engine function:

| file | start | bytes | functions | calls out | why |
| --- | --- | ---: | ---: | ---: | --- |
| `RTSUnit.cpp` | 00628a0f | 1433 | 20 | 1 | all small; base of every unit |
| `EETerrainColorTable.cpp` | 004d505a | 737 | 4 | 2 | shows how the database tables read |
| `RTSPhysics.cpp` | 00552efe | 2051 | 10 | 4 | the thread and tick loop above |
| `EEMusicManager.cpp` | 00526e3a | 2214 | 16 | 4 | on its own, talks to the sound engine |
| `RTSMousePointer.cpp` | 00510fdf | 758 | 5 | 7 | a small thread, tested by eye |
| `EEPPlayerHelper.cpp` | 0053ed11 | 1400 | 11 | 9 | how things are saved |
| `EECCFire.cpp`, `EECCPlague.cpp` | 004aa996, 004abe25 | 785, 742 | 12, 13 | 18, 21 | two of one pattern; the other calamities follow |
| `RTSMap.cpp` | 0051759b | 8770 | 34 | 17 | base of the map, the first big one |

In lle, `TSThread.cpp` (1005f20b), `NESynchronousCommunications.cpp`
(10053361, 255 bytes) and `GEModelManager.cpp` (10032359): the exported
names give every signature there. `RTSPhysics.cpp` and `TSThread.cpp`
together are the best start: every other thread looks the same.

## Names

`names.tsv` lists strings that begin with a `Class::Member`, and who uses
them. Those went into `config/ee/symbols.tsv` where the function's own
message names it, along with the threads' mains and the globals of
`Empire Earth.cpp` that are checked by name right after being set. Left out:

- `EEWonNet::SendChatMessage` (004cab0f) and `EEWonNet::ModifyWONAccount`
  (004ca263): these are the callbacks that report the call's failure.
- `ESReport::RegisterCompletion` (004caa3f): called from `EEWonNet`'s code;
  no such class is known.
- `gFontArial8` to `gFontArial16` a second time (009197dc to 009197f0): the
  checks repeat the first six names for other variables.

## Technologies

`EETechTree` (`ee:005bb05a`-`005bf795`, `src/ee/EETechTree*.cpp`) is one
player's: 14 `EETechTreeEpoch`, each a technology itself, with the
`EETechTreeNode` of its epoch. The nodes' data (`dbtechtree`'s rows) belong to
the tree at `ee:00917de8`, which is nobody's, and every player's nodes point
to them.

- A technology can be researched once `mMet` has all five of its bits: its epoch
  and up to four other technologies (`005bf283`). An epoch, once enough
  technologies with `field_b5` are researched in the one before (`005bd9b8`).
  Both then send an event (2001, 2002) that has no row in `dbevents`.
- What it does is its event's effects (`005ba072`), and so is becoming obsolete.
  Going to an epoch at once, as at a game's start, researches all of the epochs
  before (`005bc54d`), with the effects kept from replacing units
  (`008af394`).
- Costs (`005be8b4`, `005bd5d2`) are the row's, times the class's factor for this
  player, times the game variant's: for epochs by how far they are from the
  start, for units and buildings of its set. Wonders get dearer with each epoch
  after their own.
- A static table made at the start (`005bb475`) says which technologies change
  each unit's picture and sounds, and which makes it obsolete, so that what's
  replaced before the first epoch of a game isn't loaded (`005bbd39`).
- A saved game has only what's researched since the start epoch, or obsolete, each
  epoch's count and which epochs the game has (`005bc632`); loading notes the ids
  and `005bc173` applies them.
