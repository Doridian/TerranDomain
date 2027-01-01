# The replay harness

Plays a recorded game twice, with our functions (the hook DLL, docs/HOOK.md)
and with the original's, and compares the simulation's state after every tick.

```
make replay                                  # every recording; says who's to blame if one differs
make replay REC=config/ee/replay/greeks.tsv JOBS=2
tools/replay.py play REC --ticks 500 --dump 498-500:build/replay/x.dump
tools/replay.py bisect REC                   # only the search
make replay-random N=1-20                    # games made up from their numbers, with orders at random
make netgame COPIES="ours original"          # a network game of several copies on this machine
tools/memory.py check                        # the original against itself, with memory that isn't set filled
tools/replay.py stop                         # every game of ours; clean: their prefixes and copies too
```

`tools/replay.py` says the rest above its code. A run is an instance of the game
of its own (`TD_RUN=replay-N`; in a git worktree `replay-NAME-N`, with the last six
letters of its directory; `replay.py clean` when done with it), without a display of yours or a network, so
several go side by side (`--jobs`, 3 if not given; about a core and 1 GB each).

What it proves: the simulation, on these games, does the same with our functions
as without. It doesn't look at what's drawn, heard or shown in the menus, and it
can't see a mistake that never reaches the state: `GE3DPoint::DistanceTo` made
wrong by 1 in 100,000 beyond 30 tiles was called 285,943 times in 40,000 ticks
and changed nothing, as only comparisons use it. Which functions ran at all is
in `build/replay/*.calls`, and `check` prints how many.

## How it works

`hook/ee/replay.cpp`, put in place by `config/ee/probes.tsv`. Without
`TD_REPLAY` in the environment it leaves the game alone.

| where | what |
| --- | --- |
| ee:00535ef2, `WinMain`'s look at the switches | starts the recording's game without the menus, as the lobby (005c9b91), a scenario (005d77db) and `loadgame` (00521f94) do |
| `EEMStartLoading::Execute` (vtable slot 008285d8) | the recording's seed |
| ee:00546c7e, where a tick takes a CT from the queue | drops the server's CTs, and gives one of ours: 8 ticks of 40 ms, or as many as there are until the next order, with the orders due |
| ee:00546c6d | no `EEMReportStatistics`, which goes by the wall clock |
| the tick (slot 0082cb7c) | ticks again at once, up to 100 ms on end, in place of waiting for the server; hashes after each |
| a frame (slot 0082c274) | nothing is drawn, except with `--draw` |
| ee:00660461 | `--comma`, below |

The real server goes on running and counting its own CTs, so its time-outs
don't fire. The engine's own messages (types under 0x41) pass; the game's are
dropped, whether they come from the interface or a computer player: the
recording has them.

A line of the hashes, one a tick:

| column | what |
| --- | --- |
| tick | from 1 |
| random generator | the seed, `gPhysicsThread` +0x18 |
| clock | game time, tick number and the like |
| units | the sum of a hash of each unit's fields |
| order | the units' ids in the order the tick goes through them |
| players | what each player is, has and wants, and all a computer player goes by |
| world | every 32 ticks: the game's own checksum (00545ebf) of the map, area effects, calamities, continents, air traffic and selections |
| number of units | |

The last line is `end`, the tick, `ticks` or `over`, and the ms since the first tick.
When two runs differ, `check` plays both again up to that tick with a dump, and
prints the fields that differ.

## What is in the hashes

`port/StateHash.cpp` makes them: one source for the hook (VC6, `hook/ee/statehash.cpp`) and for the port
(`make portcheck` reads it with clang). It takes the fields of `src/`'s classes by name, never an offset or an
address: a pointer counts as the number of what it leads to (a unit's id, a player's number, an attack group's
number), a list as its length and its elements, a float as its bits. So every build of the same state gives
the same numbers. The dump (`--dump`) is the same list with the names, and beside it the raw objects.

| of | what | when |
| --- | --- | --- |
| a unit | owner, tile, id, kind, hit points; of one that has a tick 100 values more: waypoints, the matrix of its model, speeds, script and order, times | every tick |
| a player | units to add and to delete, how many units by their ids, resources, population, relations, alliances, damage, wonders, epoch, selection | every tick |
| | its units in their order, civilization, statistics (the highest, the last), units off the map, patrols, queued improvements, saved groups, airports; towns, herds and groups under way with all their numbers | every 16th |
| | each technology's state; each unit class as the player has it: its improvements and 60 numbers | every 256th |
| a computer player | its 230 own fields: the numbers it plays by, its times and flags; the units it will kill | every tick |
| | which units it likes, resource areas, scouts, buildings and units to come, research, walls, who gathers what, requests for units, aid, what it knows of the others, attack groups down to the target of each unit | every 16th |
| `gArtificialIntelligence` | whose turn it is, and when | every tick |

What isn't every tick is on another tick for each player, so that no tick has all of it; after tick 1 and in a dump all of it is there (in one of more than a hundred ticks only what is due).

Left out, as nothing in the simulation asks for it, or another thread or the clock sets it: names, colours, pictures, sounds, the
events on the small map, the selection before the server has it, +0xae0 and +0xae4 (the wall clock, for a sound),
+0xb45 and +0xb46 (the civilization's form was opened, by the interface's thread), how often a class's media
are referenced, and +0xb48 (an earthquake has shaken the picture: only the machine's own player has it). A unit without a number
(0xffffffff) is hashed without its player, who may have been deleted (ee:0052da13 in [BUGS.md](BUGS.md)). And what is never set, below. The groups' own classes (`EECPASGLand`, `EECPASGTransport`) have a few fields that
aren't in it; what they decide shows in the group's state and its units.

**It is checked in four ways** (2026-12-27).

- When the units, clock and world were moved to names, no column of the 421,784 ticks changed. Only then two words of the units'
  waypoints went, which said how Dinkumware's `deque` keeps them; the waypoints themselves are in their place.
- New memory filled with `0xbaadf00d` (Wine's `warn+heap`, `run.py start --debug`) gives the same hashes in all
  recordings: nothing that was never set is in them. (A `bool` is hashed as its byte, so that one that was
  never set isn't taken for true.)
- 41 changes made on purpose to our functions, most of them a number that is one more, each played with the original beside it
  and with the hash of before beside the new one. 26 the old one noticed, the new one 25 of them after the same tick and
  one (a waypoint moved by a thousandth of a tile) seven ticks earlier: 13 in a computer player's own numbers, plans and
  times, ten in what every player has, three in units. 13 more only the new one saw, or hundreds of ticks before their
  consequences: when a computer player builds, does research, plans a wall, deals out its citizens or looks for
  a place for a house; how many units it is to train, how strong it takes another for, how far a group looks for
  targets, the order of its resource areas, that it has attacked; when a herd has young; the highest value of a
  statistic; and that a building was hurt (+0xef8), which the old one did read. But four `bool`s with
  the last one set look like an address, and counted as 1 whatever the others were. Two neither noticed, as nothing in the
  recordings tried runs them: a player's slot after a network game has changed its host, and a time (+0xa40) that only runs for a
  player with +0xb42 set.
- A network game of two copies, ours and the original's, 10,000 ticks: the same on both machines.

## Recordings

`config/ee/replay/*.tsv` hold only settings of ours and orders, so they can be in
the repository. Lines, split by tabs:

| line | what |
| --- | --- |
| `start` | `random`, `campaign`, `scenario` or `saved` |
| `campaign`, `file` | the campaign's archive and the scenario in it; or the scenario's or saved game's file |
| `option` | one of the registry's `Game Options`, for a random map; what isn't given has the game's default |
| `computers` | how many computer players on a random map |
| `seed`, `ticks` | |
| `random` | a seed, a number of ticks and types of message in hex: orders at random after so many ticks, but none of these types |
| `storm` | the tick and the kind (1 rain, 2 snow, 3 hurricane, 4 blizzard) of a storm to put into the weather, and the weather on: the game never makes one by itself (BUGS.md), and only a saved game or scenario of somebody's would have one |
| `triggers` | the tick before which triggers are loaded, in place of the game's own, as the scenario editor's "triggers only" does; what they are is in the lines after it: `area`, `object`, `trigger`, and below a trigger its own `condition` and `effect` lines (the seconds first), with `FIELD=VALUE` for each field that isn't 0. The fields are `tools/scn.py`'s; one that refers to an area, an object or a trigger may have its name. `tools/triggers.py` makes a scenario's bytes of them |
| `order` | the tick it comes before, +0xd (`mForce`, which isn't in the message's bytes), the name, for reading, and the message as it goes over the wire, in hex |

A new one: write the settings, then

```
tools/replay.py record new.tsv config/ee/replay/new.tsv --fast        # what computer players order is added
tools/replay.py record new.tsv config/ee/replay/new.tsv &             # or play it yourself, in real time:
TD_RUN=replay-1 tools/run.py click 390 490; ...; tools/replay.py stop
```

`orders.tsv` was made the second way. The game played live, drawn and in real time,
and its replay had the same hash after every one of its 4,736 ticks.

### By hand

`tools/orders.py show` prints a recording's orders with their fields, and `make` turns
such a text into a recording: `do 1000 AttackUnit 0x02000006 0`. The top byte of a unit's id
is its player (0 is nature: animals, trees, mines), the rest counts that player's units from 0. `HackANewUnit
KIND X Y PLAYER`, the developers' own order, makes any unit of `dbobjects` anywhere, finished
buildings too, and `CheatCode 11 1` gives 100,000 of everything, so a few seconds of
play have what would take an hour to build. To find a unit's id, `play --dump TICK-TICK:FILE`:
a unit's line has its id, +0x1c and +0x20 its tile, +0x2c its kind; trees and mines are in the dump too, though they have no tick.

`calamities` and `hurricanes` give computer players prophets, heroes and the last epochs' machines
near their towns, and those cast them by themselves within a few thousand ticks: 20,000 ticks have
earthquakes, fires, famine, plague, teleports and time warps, and burning buildings. What a computer
player does isn't an order, so there is nothing to record but what it was given.

`orders-land`, `orders-air`, `orders-magic` and `orders-sea` are made so: they give nearly every
order there is for a selection, and each saves the game and loads it again a few times while
those orders are under way. Mind:

- A unit's id depends on everything made before it, so a new unit goes last, or every id is looked up again.
- Orders that name a unit which isn't there, and a few for the wrong kind of unit, crash the original
  ([BUGS.md](BUGS.md)).
- `HackANewUnit` doesn't ask whether the place is on the map. A building on its outermost
  diagonal gets a random height, another in every process.
- One machine isn't enough to see that a recording always goes the same: that height was the same in every run
  here, and another on a second machine.

`orders-fire` is for the effects: a fight, and buildings that burn and fall. Mind when a recording is watched in real
time: a click selects or deselects, which is an order like any other. While the orders by hand still come,
it spoils their count, and they're refused.

### Saving and loading

`Load or Save` can be an order too: the harness saves between that tick and the
next 8, in the instance's `Data/Saved Games/`. Its serial (the byte after the first
four) has to be the last order's of the same player, or the order is dropped. With
`start` `saved` and a file there, a recording goes on from one. So a game saved on
the same tick with our functions and with the original's can be compared, section by
section once unpacked (docs/FORMATS.md): all the same but the date, the clock's
times and the server's figures (`multiplayer`, a slot's in `world`), and the
terrain's colours, which differ between two runs of the original too. The game's own
autosaves are off: another thread orders them, on any tick.

## Natively

```
make portplay                                # every recording by the native build, against the original's hashes
make portplay REC=config/ee/replay/greeks.tsv SAVES=1 SANITIZE=1
tools/nativeplay.py REC --ticks 500 --dump 498-500:build/replay/x.dump
```

`port/programs/play.cpp` is the whole game with a renderer, a sound system and a network that do nothing
(`port/render/`, `port/silent/`). With `--draw`, `nativeplay.py` has every eighth tick drawn, in a window that isn't
shown, with the camera going round the units. The hashes are the same, but for `british` and `future` in the clock, because
of their films, as when the original draws. `port/Replay.cpp` does there what the harness does to the original: it starts the
recorded game, gives the orders, calls the ticks one after another and writes the same line of hashes after each. The
original's hashes are those that `tools/replay.py check` keeps; a recording that was never checked has none.

December 2026: all 28 recordings are the same on every tick. All together take about a minute; a recording is
played several times as fast as by the original under Wine, and starts in a fraction of a second.

`tools/nativesaves.py` has each recording saved on one tick by both and compares the files field by field, as
`tools/scn.py` reads them. Then both files are loaded natively and the original's by the original, and all go the same
way for 1,000 ticks. 28 of 28 do. A loaded game meets things that the recording doesn't, so this is to be run after every change of the simulation, as `tools/nativeplay.py` is. What may differ is listed in the tool with its reason: the clock, what only
drawing or the interface sets, and three fields that the original doesn't set. One of them, whether an area of resources is the
computer player's own, isn't in a saved game either, so the original goes on with whatever was in memory (`greeks`; BUGS.md).
Another is the place a unit goes back to, where it has none: a new unit keeps that of the unit whose memory it got.

The same with clang's sanitizers (`SANITIZE=1`), 28 of 28. What they still say is harmless.

A difference is nearly always one of rounding ([PORT.md](PORT.md), "Floating point is where they will differ first"). Dump
the tick on both sides, find the field, and have the function that sets it print what goes in, natively and in the hook
(status `fix` in `hooks.tsv`).

## At random

`tools/replay.py random 1-20` makes games up, each from its number: the kind of map, its size, the epochs,
the other settings, one to seven computer players, and orders for the person, every 24 ticks if not said
otherwise (`--every`). It leaves the recordings in `build/replay/random/`, where `play`, `bisect` and `netgame.py` can take them.

`hook/ee/orders.cpp` makes the orders, out of the world as it is: a selection of the
player's units, then one to three things its first unit may do: go somewhere, attack, gather, build and
find out what its technologies allow, load and unload, cast, form up, be deleted. Now and then
there are 5,000 of a resource, or a unit out of nothing. So both runs give the same orders as long as their worlds are the same.

Such orders crash the original, too (BUGS.md). When both crash on the same tick with the same
state before, that counts as the same. The address is in the instance's `hook.log`; the orders until then
are in the file of `TD_REPLAY_OUT`. What nobody can order with the interface is left out: shots in flight,
units made in this very tick, technologies without a button.

## Several copies

`tools/netgame.py play REC` plays a recording's map and settings as a network game: two copies
or more (`--copies "ours original original"`), a human player for each, and the recording's computer
players. The first copy hosts. The recording's own orders are left out, but a `random` line has every copy
give orders for its player, through the server like the interface's. In a network game every copy
computes everything, so all must have the same state after each tick, and here the tool compares it live, by the same hashes.
At a difference it names the tick and the parts. It then plays the game again with a dump of that tick
to name the fields. With a `random` line that is no use, as orders arrive on other ticks each time, and the next game
goes another way; there the last 500 to 1,000 ticks are dumped as it goes. `build/netgame/N.orders` has the orders as each copy executed them.

Every copy has a network namespace of its own, joined by a bridge in one more, which leads nowhere: no root, nothing of the system's
network is touched, and no packet gets out. `stop` ends everything, also what a killed run has left; `play` does so
at its end, whatever that was, and before it begins.

`--end-host TICK` kills the first copy there. The others notice after 75 s of silence, find their new
host, and have to go on alike. `--orders` has the host's player give the recording's orders after all, one to
save the game for one. `--random SEED:EVERY` has every copy give orders at random, as a `random` line does, but in any game.

**Saved games and scenarios.** In place of a recording, `play` takes a file: an `.ees` or an `.scn`. The host picks it in the lobby, and the people get the
places that it has for them. `--save TICK:FILE` saves a game with orders and all, and copies the file out, so that the next `play` can
load it. The copies have the file beforehand, as WON's lobby had it; with `--send` only the host has it, and
the server sends it by lle's transfer, which only the older lobby's forms used ([NETWORK.md](NETWORK.md)). What
arrives has to be the same file, byte for byte.

In the hook (`TD_REPLAY_HOST`, `TD_REPLAY_JOIN`) the copies go into the game as the lobby's buttons do, with
the players set up beforehand, and the host starts once everybody is ready. Two things are ours, or a game would take
as long as a real one: each communications tick has 8 ticks of 40 ms, whatever the server made
of it, and the server sends the next one after 8 ms, not 350, unless somebody is behind or it waits for an answer from all. About 800
ticks a second come out, for two copies and three computer players. People and computer players are eight at most.

`--set N` keeps a game's files and instances apart from others', so that several can be played at once. `--fills A/B` fills the memory
that isn't set, differently in each copy (below).

What came of both, in December 2026: some 270 made-up games on one machine and 480 between copies, of up to 20,000
ticks, two to four copies in all mixtures, on every kind of map and from every epoch, and no mistake of ours found. About a third of the games with
orders at random end in one of the original's crashes ([BUGS.md](BUGS.md)). Without formations, saved groups and rally points (`--without 0x78,0x84,0x66`)
most last the 20,000 ticks. Copies that differed had one of two reasons, both the original's:

- **Only units, and the world's heights**: a building on the outermost diagonal of the map, whose ground depends on what is in the memory (ee:0061d80b).
  With the fills this shows at once.
- **The generator, the clock and nearly everything**: the host has thrown a copy out, whose answer was longer than the 512 bytes the
  server reads (lle:10054652), and it plays on alone. The tool says so. It takes some 45 orders between two ticks, which orders at random reach now and then.

**From files**, on 2026-12-27: 26 made-up games, saved by two to four copies in a mixture and loaded from the lobby by another. Left alone, all go the
same way for 10,000 ticks. With orders at random eleven do, too; the other fifteen are the same up to where one of the original's crashes ends them, in 14, or up
to a difference in a field that was hashed by mistake (+0xb48, above). Where the crash was logged, in the last four, it's a known one (ee:00651a55). Seven of
the saved games, up to 292 KB, and two scenarios were sent to one to three copies that lacked them, and arrived as they were. Four scenarios
(`red`, `peloponnesian`, `specialized`, and `supply` with its cinematics left out) run to their end or for 10,000 ticks alike. What came of it is the original's, shown with it at both ends:

- **A scenario with a cinematic** parts at its end, by each machine's clock (ee:005a1ed2).
- **`trojan` with four people** differs from the first tick in what the players see (ee:0052da13, a deleted player's units). With two it doesn't.
- **Saving changes the computer players** (ee:0055fdc0), so it has to be done on the same tick by all. In the harness, where ticks come every 8 ms, copies
  now and then saved one tick apart, the original's too when the harness stalled one on purpose; `replay_save` (a probe in place of the tick's call of ee:005478bb) looks for the order together with the tick.

Three differences from before, after ticks 377, 1457 and 3649, didn't come again, and their games weren't kept: 75 games with the same
recordings, 24 with a race put back that the harness had then (a tick could arrive while the lengths were set), and 30 with the orders as they were made then.
The one after 1457 was in units only, as with the first reason; the one after 3649 in the clock too, as the race would do it. That's
likely, not shown.

The original can differ from itself: ee:0061d80b, which levels the ground under a new building, reads behind the end of the map's
rows ([BUGS.md](BUGS.md)), and what is there depends on the process, down to the length of a file name in its environment. So before
`check` blames us, it starts the original just as ours was, with the same names. If that does what ours did, it says so and counts
the recording as the same. A bisect of such a difference finds nothing, or thousands of functions.

## Memory that isn't set

A function that reads a variable nobody has set, a block that's freed, or what is behind the end of an array
gets another value on another machine. Often the same comes out for months, and then two machines of a network game part ways.
`tools/memory.py check` finds such mistakes, the original's as well as ours: it plays each recording twice with the same
functions, and fills such memory with 0 in the one and with 0xcd in the other. The state has to be the same after every tick.
`--random 1-20` takes made-up games, `--ours` our functions, `--fills` other bytes. `netgame.py play --fills` gives
each copy of a network game its own.

`hook/fill.cpp` does it, with `TD_HOOK_FILL` in the environment: every module's imports of `malloc`, `free`, `new` and `delete`
lead to it. New blocks are filled, with 32 bytes more behind them; so are blocks before they are given back, and at each such call
the 1 KB of the stack below. It doesn't see: variables of the stack in functions that are called deeper or without an allocation
in between, reads far behind a block or in front of it, and static variables. And a value that changes nothing in the state of a game goes unnoticed;
what the hashes leave out on purpose (below) is only seen by what it leads to.

`tools/memory.py places REC --ticks N` finds whose memory it is: it fills only what half of the places
in the code allocate, then half of that. The one that's left is an address (`lle:1003891d`, the terrain's rows of points); who reads it
has to be looked for from there, with the fields that differ (`replay.py play --dump`, with `TD_HOOK_FILL` set).

In December 2026, the original against itself: all 21 recordings, 421,344 ticks, and 70 of 72 made-up games are the same. The other
two, r600 and r606, differ by ee:0061d80b alone ([BUGS.md](BUGS.md)), on the tick on which they had differed before: with its reads
bounded they are the same as well.

## What differed between two runs

What the port has to get right, too. Seen in the game, each now pinned or left out:

- **The ticks' length and the CTs' size**, which the server sets from the CPU's speed.
  Ours are always 40 ms.
- **The seed**, from the clock.
- **`EEMReportStatistics`**, sent by the wall clock (00547365).
- **Which CT an order falls in.**
- **Memory that's never set**: a player's two dwords at +0xaf0 and +0xaf4, a computer
  player's word at +0xc8c (`greeks` differed by the rest of a word around a `bool`, too, now and then). No
  effect on the game was seen, but whoever hashes or saves them gets rubbish. Whether it builds
  houses (`EECPCivilizationManager::mBuildsHouses`) is set only when it first chooses its tasks; nothing
  asks before.
- **The point a unit guards**, at +0x118, which its constructor doesn't set. A new unit now and
  then has the point of one that's gone (`orders-air`, tick 2979: 13 of 600 plays, with the
  original's functions as with ours), and units do read it (BUGS.md): set it to 0.

With these pinned, the original does the same as itself: 40,000 ticks of `skirmish`.
Drawing and real time make no difference either, in the 4,736 ticks of `orders` that
were played live. (`--draw` shows a frame every 8 ticks.)

## What never ran

A function that matches needs no game to be right; an equivalent, a table of ours, and how the parts
work together do. `tools/coverage.py` says what no game called, and makes games:

```
tools/coverage.py never                       # after `make replay`: the equivalents no recording called, by source file
tools/coverage.py never --all --matches       # the calls of all games played here count; the matches' names too
tools/coverage.py scenarios --bisect          # every scenario of the player's campaigns, ours and the original's
tools/coverage.py skirmishes 24 --first 1     # random maps with random settings, one for each seed
tools/coverage.py saves                       # saved by ours and the original's, loaded by both: four games, all the same
tools/coverage.py drawn                       # with frames, the camera going round the units that do something
```

`scenarios` and `skirmishes` write recordings into `build/replay/` and compare as `check` does. A skirmish that
reaches something new goes into `config/ee/replay/` as it is (`deathmatch`, `navies`); one that names the
player's scenarios only repeats what `scenarios` has.

December 2026, all without a difference:

| what | games |
| --- | --- |
| the campaigns' 37 scenarios, nobody at the controls, 10,000 ticks | 37 of 37 the same |
| the same with another seed, 40,000 ticks | 37 of 37 |
| random skirmishes, seeds 1 to 54, 20,000 ticks | 54 of 54 |
| saved games, one of each recording, 3,000 ticks on | 28 of 28, all four ways |
| the recordings drawn, 9,000 ticks | 28 of 28 as the original |

`animals`, `carry`, `cheats`, `powers` and `wonders` were written for what was missing: predators and prey, land
transports, every cheat and landings on a moving carrier, every bonus of a civilization and queued
improvements, all wonders. With `deathmatch` and `navies` they reach 18 equivalents
that the 21 recordings before them didn't.

**Drawing.** `drawn` (and `play --draw`) shows a frame every 8 ticks and moves the camera to another busy unit every two
seconds, so what's drawn runs too: 16 equivalents that nothing else calls, most of them effects. What's in
the pictures isn't compared. A scenario's film waits for frames, so `british` and `future` go another way
drawn than undrawn, with the original's functions as with ours.

**The interface.** `make interface` ([INTERFACE.md](INTERFACE.md)) plays the menus, the panels and the scenario editor, which no
recording can: 2,667 functions that no recording calls, 108 equivalents among them. `never` counts those lists as well and
names the 86 equivalents of `ee` that are left after both.

What the recordings alone leave, 168 equivalents of `ee`, sorted by what their source file is for. The
first four rows are out of a recording's reach. The last three may not be: nobody has shown that they can't be reached.

| where | how many | why nothing calls them |
| --- | --- | --- |
| the interface | 54 | menus, forms, keys, clicks, help texts and the ghosts of buildings to be placed: a replay has no player at the mouse. Most run in `make interface` |
| the scenario editor | 55 | needs the editor. Most run in `make interface` |
| lobby and network | 18 | WON's forms, finding and joining a game, the server's part when a host goes, empty places that computer players take |
| debugging | 9 | text for a file that nobody asks for, memory pools' statistics, and what tells of units left over after a game |
| effects | 11 | drawn only, and not seen by the camera yet: `EEE3DPulseCannonBall`, `EEE3DVirus`, `EEE3DSnow`, `EEE2DVortex` and others |
| computer players | 15 | rare choices: ships (0044eade, 0044f143, 0045082a), planes (004428dd, 004430b6), land (00446d69, 0044a450), parts of a group (0045b231, 0045c8ba, 0045ca47, 0045227d, 00456d09), paths (0041e48d), timers (0046e817, 0047562c) |
| units | 6 | repair without the means for it (0060ca22), a moving carrier (00543472), and four not looked into: 00616a49, 006220e8, 00638fb3, 006391b8 |

## The state of it

December 2026, Wine Staging 11.23: all 28 recordings, 494,000 ticks or five and a half hours of
play, are the same with our 18,798 functions and without. 10,073 of them were called
by at least one; the rest aren't tested by this ("What never ran"). The
`Execute`s of ours that none calls are for the lobby, the network and films: `Chat`,
`CivUpgradesRequested`, `EndCinematic`, `FullGameOptions`, `GameOptions`, `GameRestarting`, `GameSpeed`,
`LagStatus`, `MigrationSlotInfo`, `PlayerInformation`, `RecordFrames` and `ZoomInfo`.

`GEVector::Normalize` made wrong on purpose by one part in a million: caught after tick 1,
as the map itself comes out differently, and named out of 349 suspects in five rounds,
4 minutes. A function broken for such a test needs the status `fix` in
`hooks.tsv`: one that no longer matches is otherwise left the original's.

The search tries functions with everything else the original's. If a difference takes
two of ours together, it says so and lists what was left.

## Speed

| | |
| --- | --- |
| the real game | 25 ticks a second at these settings, 43 at the default ones |
| a replay | 1,400 (`germans`) to 6,800 (`learning`) a second, on one core |
| starting | 4 s, most of it the game's loading (Wine's devices, which it doesn't need, would take 30 s more) |
| `make replay` with `JOBS=3` | 2 min 9 s for all fourteen, both ways, and about half once the original's hashes are kept |

Waiting is what limits the original: the server grants a CT's ticks only as they fall due.
Without that, it's the simulation itself. So starts cost more than ticks, and long
recordings are cheap.

## Numbers with a comma

`replay.py play --comma` has the game read decimals in text with a comma, as Microsoft's
C library does when English is the user's locale and its decimal symbol was changed
(seen with VC6's `msvcrtd.dll` under Wine; Wine's own library always takes the point, so
the original can't show it there). All of a random map's units are missing then, and the
game is over at its first tick. Four of the campaigns' scenarios are unchanged over 6,000
ticks (`british` wasn't finished): the simulation reads no such numbers. So this doesn't explain
units that fire without a pause, which is still open (docs/BUGS.md).
