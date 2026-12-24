# The simulation: ticks, orders, randomness

How `ee` and `lle` run a game, for the replay harness (hash every tick, with
our functions and without) and for modern multiplayer. All of it is **read from
the code** in Ghidra: nothing here was measured in the running game unless it
says so. Functions without a name keep their address; field offsets are of the
object named beside them.

In short:

- The simulation is one thread, `RTSPhysics::Main` (ee:005532fb). It ticks only
  when a **server** grants it ticks. Single player runs its own `EEServer` and
  goes the same way.
- Orders are messages. They take effect at the start of a **communications
  tick** (CT), never between: a CT is one packet of the server's, with a number
  of **physics ticks** (PT) to run and the orders to apply before the first.
- The **length of a tick isn't constant**. The server retunes it from measured
  CPU time, in single player too. Two registry values pin it.
- One random generator, `gPhysicsThread+0x18`, seeded from the wall clock by one
  message, `EEMStartLoading`.
- The game's own sync check sums a few integers per unit. It never sees most of
  the state, so the harness needs a better hash.
- `NERecordPlayback` is complete in `lle`, but nothing in `ee` turns it on.

## The tick

`EEPhysics` (vtable 0082cb5c, constructed in 00545ab4, base `RTSPhysics`
00552f30) is `gPhysicsThread`.

| slot | function | what |
| --- | --- | --- |
| +0x00, +0x08 | 0054664b, 0054744b | load, save |
| +0x04 | 00546b16 | queue a network message |
| +0x0c | 005476c1 | recompute the game time per tick |
| +0x14, +0x28 | 00546b0a, 00547736 | take and leave the world's write lock |
| +0x18 | 00546b26 | a thread message (below) |
| +0x1c | 00546c3b | while stopped |
| +0x20 | 00546c63 | **the tick** |

| field | what |
| --- | --- |
| +0x04 | the queue of network messages (+0x10 first, +0x14 count), under the critical section +0x7c |
| +0x18 | the `URandom` (seed; +0x1c, +0x20, +0x24 its constants) |
| +0x2c | running |
| +0x50, +0x54, +0x58 | tick interval in seconds (float), in ms, ticks per second |
| +0x5c, +0x60 | calls of the tick so far, and still to make now |
| +0x80 | PTs granted since the start ("Current PT" in the dump) |
| +0x8c, +0x98 | game seconds and game ms per tick (floats) |
| +0x94, +0xd0 | **game time** in ms, as a float that's added to, and as an integer |
| +0xb0 | a random number drawn each tick |
| +0xb4 | **the tick's number** ("Dumped on PT") |
| +0xb8 | PTs left of the last CT |
| +0xd8 | average ms a tick takes, for the server |
| +0xe3 | the phase of choosing a civilization |
| +0xe6 | the game is over: ticks return early |

The labels in quotes are the out-of-sync dump's (00545ebf), which also calls
+0x18 `mRandomNumberGenerator`.

**The loop.** Each round `RTSPhysics::Main` handles a thread message, waits for
its timer's event (every +0x54 ms), takes the write lock, calls the tick **at
most twice**, and unlocks. How many it wants comes from the time passed, limited
to +0xb8. With more than one CT waiting it sets that to 100000, to catch up; two
per timer event is still the most. Stopped, it drains the queue instead
(00546c3b, only if the byte 0091986c is 1, the scenario editor's) and sleeps.

Thread messages: 0x401 quit, 0x402 stop, 0x403 stop and reset, 0x404 start;
`EEPhysics` adds 0x502 and 0x503 (day and night), 0x509 (reset, 0054650e) and
0x50a (autosave, 00545b79).

**A tick, in order** (00546c63):

1. 00547365: statistics, on the wall clock (see Randomness).
2. Without PTs left (+0xb8 = 0): 005470b0, **take the next CT and execute its
   orders**. None there, or none granted: return.
3. Game time += +0x98; draw +0xb0; return if the game is over.
4. 0053066a: units queued to be added to or removed from the world.
5. 0054778a: in the civilization phase, its timer (`EEMCivTimerExpired`).
6. 00547b6b: time of day, a random angle, the weather (005241c8).
7. 004a396b: `EEPathManager` (00917d00).
8. 00547742: area effects (00663dbd), every 2000 ms of game time.
9. 00547a03: shift-key orders, every 4000 ms.
10. 00547aad: **every player** (virtual +0x94), then **every unit**, last to first
    (00547e0e: 005f0f7e, its AI script ([UNITAI.md](UNITAI.md)), then the unit
    class's virtual +0xb4).
11. 004fc94e: `EEEffectManager` (00918e1c): projectiles and effects; one that
    returns 7 is finished.
12. 004a920d: `EECalamityManager`, given the ms.
13. 0042f395: `gArtificialIntelligence`: **one computer player** at a time, in
    turn, when its time has come (0043f91a).
14. 005a1ed2: `EEScenarioManager` (00918e24): triggers, every 500 ms.
15. 00531913: victory; if so 00545d2a ends the game and pauses the server.
16. 00545c8f: the players' ends of tick, units to replace (00547025).
17. Counters: +0xb4 goes up here. The server autosaves when the intervals add up
    to `AutoSave In Milliseconds`.

Only the players and units, the AI and the clocks above are inside a tick.
Nothing in the AI's code (0042f000–004a0000) touches the network connection:
every machine computes every computer player itself, on the shared generator
([COMPUTERPLAYER.md](COMPUTERPLAYER.md)).

**The time step.** A CT carries PTs per second, `n`. 00553663 and 005476c1 make
of it, in floats:

    interval = 1/n             ms between ticks = floor(1000 * interval)
    ticks/s  = floor(1/interval)
    game ms per tick = 1000 * game speed / ticks/s        (004b6bd4 sets 009183c0)

Because of the rounding `ticks/s` can be n - 1: 15, 30, 60, 120 and 125 become
14, 29, 59, 119 and 124. 20, 25, 40, 50 and 100 stay, and give 50, 40, 25, 20
and 10 ms exactly.

The server chooses `n` before every CT (lle:10055099, `TuneForSlowCPU`):
`1000 / (max(1, slowest machine's average ms per tick) * 100/30)`, between `Min`
and `Max PTs per Second` (15 and 125). The result is cut to a byte **before** the
limits are applied: an average of 0 or 1 ms gives 300, so 44; 2 ms gives 150, so
125. A modern machine should therefore run at 44 ticks a second, and jump to 124
when ticks take 2 ms or more. This is a prediction from the code: worth a look in
the running game.

Consequences: game time per tick depends on how fast the machine is, so two runs
of the same orders differ unless `n` is pinned or replayed.

**Game speed** is the float 009183c0. It scales the game time per tick, not the
tick rate. `EEMGameSpeed`, a scenario trigger (005ad29b) and the game's start set it.

**Pause.** `NESynchronousServer::PauseGame` (lle:1005449f) sends a message and
waits for all to answer; from then on CTs grant 0 PTs. Orders still execute, no
tick runs. In multiplayer only messages whose `GetCanSendWhilePaused` says so may be
sent then. The menus of a single-player game pause through 0052f7f6 and 005318c3,
which do nothing in multiplayer.

**Single player** creates an `EEServer` (004c2536) with one player (e.g.
005d817a, a random map) and `+0x2e`, multiplayer, 0. Its local messages take the
same queue, the same `Send` thread and the same CTs of 350 ms. What it lacks:
checksums, and the limit on orders per second.

## Threads

| thread | main | in the simulation |
| --- | --- | --- |
| physics | `RTSPhysics::Main` | all of it |
| server | lle:1005581d, `Send` lle:10055d2e | makes CTs; queues messages for physics |
| client | lle:100526f0, `Receive` lle:10052d3f | queues messages for physics |
| UI | ee:006603c4 | sends orders; starts and ends games |
| graphics | `RTSGraphics::Main` | reads the world |
| mouse, music | `RTSMousePointer::Main`, `MusicManagerMain` | nothing found |
| loading | `EEDataPreLoading::Main` | builds the world before the first tick |

Two `TSReadWriteLock`s guard the shared state: **[009183b8] the world**, and
[00918bec] the game's settings. A tick holds the first for writing. The UI holds it
for reading while it handles input (00661889), and for writing to start, load or
leave a game (0065f4c6, 0065f6cd, 0065fd21). The graphics thread goes through the
world's part of a frame (004fed2d) with the read lock; its `+0x70` can choose
the write lock instead (2), but is 0 by default.
The settings are read and written by the lobby's screens and messages.

**Can the graphics thread change what a tick computes?** It's kept apart by
design: it holds the world for reading, its control word (single precision,
below) is per thread, and nothing in `Graphics Thread\` draws from the physics
generator directly. Effects use their own (008d2638), as do the sky's drawing
(0051a7ea, 0051a9fe) and the music (005272be).

**One way through was found.** An effect whose class has no texture of its own
(class +8 is 0) picks one of a list with 004f8ca7 → 004d1516, and that draws from
`gPhysicsThread+0x18`. Some 60 functions of the effect classes do so, nearly all when an
effect starts (virtual +0x30, +0x3c) or loads (+0x38). For `EEE3DIcon` and
`EEE3DGoal` it's also the **drawing** (virtual +0x18, 004e8c55). If such a class
had no texture, every frame would move the simulation's generator. The original
would fall out of sync at once, so presumably the data never has it; that wasn't
checked. The same goes for an effect that the UI starts on one machine only.

The rest isn't a proof either: virtual calls weren't followed, and the camera
(00918cd0) is updated both by the tick and by the drawing code (0051ee75). The
harness settles it: the same replay with and without drawing.

UI code reaches the physics generator in one place that matters: a player's
set-up (0065f4c6 → 005560c3 → 00554bfd), after loading and before the thread is
started.

## Randomness

**`URandom`** (lle:100020cc) is `s = (s * 0x343fd + 0x269ec3) mod 2^31`.
`Generate` returns `s / 2^31` as a float, `NextInSeries` returns `s`. Seed 0
means 1. `ee` has two helpers: 005531a8 (a float in a range), 005531c2 (an
integer in a range, rounded to nearest, so the ends come half as often except
that the upper one also takes what rounds past it).

| generator | who | seed |
| --- | --- | --- |
| **`gPhysicsThread+0x18`** | everything in the tick: units, AI, calamities, weather, triggers, orders, effects' textures. 49 direct calls and all 256 of its helpers (005531a8, 005531c2, 004446a5) use it | 1 when constructed; `EEMStartLoading`; a loaded game's |
| random map | `EERandomMap+4` and `+0x14` (0066b035); terrain (00512fb0, 0052599b, 00593a23, 00598b7a) on generators of their own | `gUserInterfaceThread+0x54`, the same number |
| 008d2638, 008d1d80, others | effects, music, sky | 1, or the clock; not the simulation |
| C `rand` | the lobby (005c9b91, 0067e1d6: see below), two other UI events (005c7c40, 005c6f4b), 00547365 | `TMGetTime` |

**The seed** is the dword +0x14 of `EEMStartLoading` (type 0x5d). Its `Execute`
(004bee57) stores it in `gPhysicsThread+0x18` and in `gUserInterfaceThread+0x54`,
which the random map uses and which is saved with the map. All its senders take it
from the clock: 00521f94, 005d77db, 005d862d and 0065c75d pass `TMGetTime()`
(ms) to the constructor 00522dfc; the lobby's 005c9b91 and 0067e1d6 pass `rand()`
after `srand(TMGetTime())`. So single player has 2^32 possible seeds, a hosted
game 32768.

Between the seed and the first tick the generator is used by loading, by
the players' set-up (above) and once by `NEMStartGame` (004b0cbe on a
client, 004c3f1a on the server): the same everywhere.

`EEPhysics`'s reset (0054650e) doesn't touch the seed. Saving and loading keep
it (00553593, 005531fc), with the tick number and the game time.

**The wall clock** otherwise gets into the simulation only here:

- PTs per second and PTs per CT, chosen by the server (above).
- 00547365: every 2.5 to 5 s, a period from `rand`, `EEMReportStatistics` is sent
  if two statistics changed. It shifts the count of messages processed
  (00919b68), which the checksum includes.
- Which CT an order falls in, naturally.

`TMGetTime` is also called in path finding (00416838, result unused), groups
(005f9329 and near, `+0x40`) and players (00558f45, sounds), with no
effect found on a tick.

**To repeat a run**: the same seed or the same saved game, the same PTs and PTs per
second in each CT, the same messages in the same CTs, the same data files.

## Orders

`NEMessage` (lle) is the base, `EEMessage` (vtable 00824b0c) the game's:

| offset | what |
| --- | --- |
| +4 | reference count |
| +8 | type |
| +9 | slot it's for: 0xff all, 0xfe the server |
| +0xa | slot it comes from |
| +0xb | a byte the constructor sets to 0 |
| +0xc | selection serial (`EEMessage`) |
| +0xd | if 1, execute whatever the serial is (`EEMessage`) |

Virtuals, from the names `lle` exports: +0x04 `GetIsAvailableToSend`, +0x08
`GetCanSendWhilePaused`, +0x0c `GetCountsTowardsPlayerInputThrottle`, +0x18
`ExportMessage`, +0x1c `ExportSize`, +0x20 `ImportMessage`, +0x24 `IsResponse`,
+0x28 **`Execute`**, +0x2c `GetMessageLabel`.

**Serialised**, little-endian: a header of 4 bytes (+0xb, type, +9, +0xa;
lle:1004d025), the serial, then the fields in a row, without padding. A string
is a u32 of its bytes + 2, the bytes, and two zeros (lle:10080eff). Types 0x20 to
0x3c are the engine's (`BuildNEMessage`, lle:1004d0cf); the game's, 0x41 to 0xaa,
come from the factory 004b1b31, registered in 004b18a8. **config/ee/messages.tsv**
lists all 103 with their class, `Execute`, sizes and fields. What most fields mean
isn't in it yet.

`EEMChangeFormation` sends a byte (+0x14) that its import doesn't read.

**From the click to the unit:**

1. The UI makes an `EEM*` object and gives it to the connection (0091984c), virtual
   +0x18 `ProcessLocalUserInput(message, slot)`.
2. An order names no units: it acts on the **player's selection**. Selecting is a
   message too (types 0x48–0x4b, 0x4e–0x50, 0x76, 0x82, 0x84, 0x96). The sender
   applies it to a predicted selection at once (0055636c; player +0x9c0 beside the
   real one +0x9bc) and raises its serial. An order executes only if its serial is
   that of the last selection executed for the player; otherwise it's dropped.
   So an order can't hit a selection the player didn't see. +0xd set, and
   a few types, skip this.
3. The server puts it in its queue (+0x84), clients send it to the server. Of a
   client's in a second, the first and ten more pass, the rest are **dropped**
   (`ProcessUserInputMessage`, lle:10052903).
4. The next CT takes what fits (0x240 bytes; the rest waits for the one after).
5. Each machine turns the CT into a `NEMPhysicsTick` (type 0x28) and the messages
   for it, in the CT's order, and queues them on `gPhysicsThread`.
6. 005470b0 takes the `NEMPhysicsTick` and executes as many messages as its
   `+0xc` says, before the CT's first tick. Before a game runs, a CT grants 0xff PTs
   and messages are executed at once.

`Execute` finds the player by the slot (0052e6ef) and units by id (unit +0x24).

## The protocol

`NESynchronousServer` and `NESynchronousClient` (lle), with `EEServer` (00829718)
and `EEClient` (008283c4) on top; the host is a server and plays through it.
It's lockstep with a server that orders the inputs. No machine simulates ahead.
[NETWORK.md](NETWORK.md) has the messages' layouts, the threads, resending, waiting and
the transfer of files.

- **CT** (type 0x26, `NEMCommunicationsTick`): number +0x1c, PTs per second +0x20,
  PTs +0x21, "send a checksum" +0x22, "out of sync, write a dump" +0x23, and the
  inputs. (On the wire the PTs come before the PTs per second.)
  `Send` makes one every interval, 350 ms to begin with: PTs = PTs per second *
  interval / 1000, 254 at most.
- **Response** (0x27): each client's, with its average times and its guaranteed
  inputs.
- **Latency.** `TuneForSlowNetwork` (lle:100551b1) raises the interval to the
  slowest response + 125 ms, up to 2250, and lowers it in steps of 10 to 100
  while it stays above 350. A CT that isn't answered is sent again, and none
  goes out until all have answered; who keeps failing is thrown out. An order waits for the next CT, half an interval on
  average, then for the ticks before it.
- **Settings**, `HKCU\Software\SSSI\Empire Earth`, read in 00527b5a: `Max PTs per
  Second` (125), `Min PTs per Second` (15), `Max CT Send Interval` (2250), `CT Send
  Interval Step Up` (125), `Step Down` (10), `PT Rate Tuning Threshold (percent)`
  (30), `Debug OOS Handling` (1).
- `SendToAllAndWait` holds CTs back until every machine has answered: pausing,
  saving.
- `NELagLossSimulator` (lle) can delay and drop packets; `ee` imports nothing of it.

## The sync check

Multiplayer only, from CT 40 on, every CT: the CT asks, 005470b0 computes a value
**before** the CT's orders and ticks (00545ebf with flags 1), and each machine sends
it as `NEMWorldDatabaseChecksumResponse` (0x32).

    value = Σ over all units (hit points + tile x + tile y)
          + PTs granted + random seed + messages processed, modulo 2^32

The seed is what makes it work: once the simulations differ, one draws a random
number more, sooner or later. 00545ebf has more sums that no call asks for:

| flag | adds |
| --- | --- |
| 1 | each unit: +0x3c + +0x1c + +0x20 (005ec507) |
| 2 | each unit: position, target, state, updates (the fields below) |
| 4 | the map (00511de6) |
| 8 | each unit's area effects |
| 0x10 | calamities |
| 0x40 | the players' air traffic |
| 0x100 | the continent manager's checksum (00917cd8) |
| 0x200 | the players' selections |

**A difference** is found by the server (`LogChecksumResponse`, lle:10054154) once
all have answered. Of two players the one that isn't the host is out; of more, the
minority, and the host's side wins a tie. The next CT carries the out-of-sync flag,
then the players are removed. With `Debug OOS Handling` 1, the default, every
machine writes `OOS <date and time>.log` in the current directory: the selections, air traffic, path
finding, every unit (virtual +0x44, 005eb579) with its goals, and the
counters above.

**`ESChecksum`** (lle) is something else: named sums over `GetChecksum` of the
players, map and helpers, for saved games and the lobby's comparison of the
databases. `EEWorld`'s (0052e5ac) covers each player's resources, population and
technologies, not the units.

## Recording

**`NERecordPlayback`** (lle) is a member of server (+0x16c) and client (+0xb4). It
has a mode for passing messages on, one for recording and one for playing back.
The constructors choose the first, and `ee` imports neither of the calls that
change it: **the shipped game can't record, and no switch, registry value or debug
flag makes it.** A hook DLL could: the functions work and are exported.

The file is a u32 start time (`TMGetTime`), then for each message u32 time, u32
size and its serialised bytes. Playback (lle:10051ad8) hands them over by the
**wall clock**, not by tick. So it isn't good enough for a deterministic replay, and
the harness should have its own format.

Not related: `ESBeginRecording` (WinMain) is the error log, and `EEMRecordFrames`
(0x6d) has the graphics thread save its frames. The lobby's `Record Games`
option is stored at 00918819; it affects things such as the choice of a
civilization (00524ebb) and the end of a tick, and what it was for isn't clear.

## Floating point

- **53 bits, round to nearest** on the physics, UI, network and loading
  threads: `UMSetFloatingPointPrecision(0x10000)` (`_PC_53`) at the start, checked
  each round. The **graphics thread uses 24 bits** (0x20000).
- **x87 only.** Most values are stored as `float`, with intermediate results
  at 53 bits. In a 64-bit build: SSE2, intermediates in `double`, rounded to
  `float` exactly where the original stores one. That gives the same bits except
  for overflow and denormals of intermediates (x87 keeps a wider exponent). A plain
  `float` expression doesn't. Where the original stores is in the matched code: a
  spilled `fst dword` counts.
- **No `fsin`, `fcos`, `fpatan` or `fptan`** in `ee` or `lle`'s own code. `UMCos`
  (lle:1007df28) reads a table of 16385 floats for 0 to pi (lle:100d9130), index
  rounded to nearest; `UMArcCos` one of 32768 (lle:100e9134), a series above
  0.9995; `UMArcTan2` is `sqrt` and `UMArcCos`; `UMTan` is two `UMCos`;
  `UMArcTan` a series. The tables are data in the DLL, printed with six
  decimals: not to be computed with full precision. `src/lle/UMathTables.h`
  computes them as the original's developers did, all bits the same
  (docs/DECOMPILING.md, "The maths tables").
- `sqrt` is `msvcrt`'s, correctly rounded, so any IEEE `sqrt` will do. `pow` has
  one user in `ee`, 0051da2d (the camera's code); `log` one in `lle`, sound.
- **Two conversions to integers.** `ee`'s `_ftol` (0053ba92) truncates. Inline
  `fistp` rounds to nearest, ties to even; `floor` is written as that and a
  correction.
- Sums over units and the order of the lists matter as much: the tick goes
  through the units from last to first, and lists, not hashes of pointers, must
  give the order. Whether any container in the simulation is ordered by address
  wasn't checked.

## The harness: a proposal

For the hook DLL, with the original driven by `tools/run.py`
(docs/RUNNING.md). Moon2510's `docs/HOOK.md` is the model.

**1. Hash after each tick.** Replace slot +0x20 of the vtable 0082cb5c (the only
way the tick is called: twice in `RTSPhysics::Main`). The wrapper calls 00546c63 and,
if +0xb4 of `gPhysicsThread` has gone up, hashes and writes a line: tick number,
game time, seed, hash per group. Physics holds the write lock there, so nobody
changes the world. A tick that returns early (no grant, paused, game over) leaves
+0xb4 alone.

**2. What to hash**, each group by itself, so that a difference says where:

| group | from |
| --- | --- |
| clock | `gPhysicsThread` +0x18 (seed), +0x80, +0xb4, +0xd0, the bits of +0x94 and +0x98 |
| orders | 00919b68, messages processed |
| units | the list from 00918318, next +8: the fields below, with the id |
| players | 00918374[i], i < 009183cc: +0x45c number, +0xaf0 seven resources, +0xb10 population, +0xb14 |
| selections | player +0x9bc: count (virtual +0x18), each unit's +0x24 (virtual +0x14) |
| the game's own | 00545ebf(0, 0x35f) for map, area effects, calamities, continents |

Hash the units in list order and also as a sum of per-unit hashes: if only the
first differs, the order did. 00545ebf with dump 0 has no effect but storing its
result in 00919b6c; calling it with all flags every tick may be slow, so perhaps
every 32nd.

A unit (`EEUnit`, `EEComplexUnit` 0x348 bytes). +0x30 points to the unit itself if
it's complex, and is 0 otherwise. The labels are the dump's:

| offset | label | | offset | label |
| --- | --- | --- | --- | --- |
| +0x18 | owner (player) | | +0x1c8 | active group |
| +0x1c, +0x20 | tile x, y | | +0x1e8 | target unit (from its use) |
| +0x24 | id | | +0x1f0 | current goal |
| +0x28 | queued for deletion | | +0x210 | cruise altitude |
| +0x2c | `EEUnitClass`; +0x4b8 its type | | +0x238 | velocity |
| +0x3c | hit points | | +0x248 | collision resolution |
| +0x68 | citizens' build queue | | +0x260 | animation |
| +0x7c | waypoints (+0x88 first, +0x8c count) | | +0x268 | current physics order |
| +0x10c..0x114 | projectile's start | | +0x278 | crew hit points |
| +0x130..0x16c | transformation, 4x4; position in +0x13c, +0x14c, +0x15c | | +0x28c | flight time |
| +0x17c..0x184 | yaw, pitch, roll velocity | | +0x2e4 | ammunition |
| +0x1a4, +0x1a8 | collision tile | | +0x304 | times updated |

Take floats as their bits. Leave out pointers: hash the id (+0x24) of what
they point to. The animation may be the drawing's: if a run with drawing
off differs only there, leave it out. When two runs differ, dump the units of the
first differing tick with the game's own dump, 00545ebf(1, ...).

**3. Record.** Wrap 005470b0. It takes one CT and its messages from the queue: write
down the CT's number, PTs (+0x10), PTs per second (+0x11) and each message's
`ExportMessage` bytes, with +0xd, which isn't serialised. Orders belong to a CT, so
"tick N" for an injected order means the first CT that starts at or after N.

**4. Replay.** Keep the real server running, for its threads and its time-outs, but
let slot +0x04 (00546b16, queueing) drop every `NEMPhysicsTick` and game message once
the game runs, and queue the recorded ones instead: the CT, then its messages,
built by the factory 004b1b31 and `ImportMessage`. Without a real CT of its own
the backlog test in the loop never fires, so for speed call the tick in a loop in
the wrapper rather than wait for the timer. For hand-written tests, the same
with one order in a CT and a fixed 40 ms tick.

Mind: the originating slot (+0xa) and the serial must fit the player's state (or set
+0xd), and the UI must not send orders of its own. Dropping them in the
connection's virtual +0x18 for types over 0x40 does it.

**5. The seed.** Hook `EEMStartLoading::Execute` (004bee57) and write the wanted seed
to the message's +0x14 before it runs. That covers every way to start a game, the
random map as well. Or start from a saved game (`loadgame`, docs/RUNNING.md), which
brings its own; this skips the menus and the map's generation, and is the easiest
first test.

**6. The rest of the wall clock.** Set `Max PTs per Second` and `Min PTs per Second` to
the same number, 25 or 50, even for recording: the tick is then exactly 40 or 20 ms, and
no hook is needed. Skip 00547365 on replay (the recorded `EEMReportStatistics`
takes its place). Set `AutoSave In Milliseconds` to 0, which turns it off.

**The order to build it in**: (a) load a save, no input, both PTs settings at 25, two
runs: hashes equal per tick number? This tests the claims above before any replay
exists. The CTs' boundaries don't matter without orders. (b) The same with
drawing off. (c) Record and replay orders. (d) Our functions hooked in.

## For modern multiplayer

- The interface to keep is small: a queue of CTs (number, PTs, PTs per second,
  messages) into physics, and `ProcessLocalUserInput` out of the UI. Everything
  under it can be replaced.
- 350 ms per CT at the least is the original's lag. Nothing in the
  simulation needs it: a CT of one or two ticks works for physics.
- Fix the tick rate, and give each CT a real hash.
- 32- and 64-bit builds can play together only if the floating point rules above
  are kept to the bit.

## Open

- Nothing has been run: the first things to confirm are single player's CTs, the
  44 ticks a second and step (a) above.
- What the random draws and orders on the UI and network threads before the first
  tick do relative to each other: they're in sequence by the protocol, but
  no lock was found that guarantees it.
- What the fields of the messages mean, and the names of the functions here.
- Whether an effect class without a texture is ever drawn as an icon (Threads).
- The player's state beyond the fields above (technologies, diplomacy, the AI's).
