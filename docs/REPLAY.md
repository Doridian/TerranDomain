# The replay harness

Plays a recorded game twice, with our functions (the hook DLL, docs/HOOK.md)
and with the original's, and compares the simulation's state after every tick.

```
make replay                                  # every recording; says who's to blame if one differs
make replay REC=config/ee/replay/greeks.tsv JOBS=2
tools/replay.py play REC --ticks 500 --dump 498-500:build/replay/x.dump
tools/replay.py bisect REC                   # only the search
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
| players | resources, population, technologies, and a computer player's own state |
| world | every 32 ticks: the game's own checksum (00545ebf) of the map, area effects, calamities, continents, air traffic and selections |
| number of units | |

The last line is `end`, the tick, `ticks` or `over`, and the ms since the first tick.
When two runs differ, `check` plays both again up to that tick with a dump, and
prints the fields that differ.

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

## What differed between two runs

What the port has to get right, too. Seen in the game, each now pinned or left out:

- **The ticks' length and the CTs' size**, which the server sets from the CPU's speed.
  Ours are always 40 ms.
- **The seed**, from the clock.
- **`EEMReportStatistics`**, sent by the wall clock (00547365).
- **Which CT an order falls in.**
- **Memory that's never set**: a player's two dwords at +0xaf0 and +0xaf4, a computer
  player's word at +0xc8c, the first bytes of its lists at +0xb6c and +0xb7c, and the
  three after its bool at +0xf04 (`greeks` differed by them after tick 1, now and then). No
  effect on the game was seen, but whoever hashes or saves them gets rubbish.
- **The point a unit guards**, at +0x118, which its constructor doesn't set. A new unit now and
  then has the point of one that's gone (`orders-air`, tick 2979: 13 of 600 plays, with the
  original's functions as with ours), and units do read it (BUGS.md): set it to 0.
- **Addresses** in the players, which count as "something is there".

With these pinned, the original does the same as itself: 40,000 ticks of `skirmish`.
Drawing and real time make no difference either, in the 4,736 ticks of `orders` that
were played live. (`--draw` shows little: at full speed only a few frames are drawn.)

## The state of it

December 2026, Wine Staging 11.23: all 14 recordings, 324,000 ticks or three and a half hours of
play, are the same with our 5,573 functions and without. 2,879 of them were called
by at least one, 486 only by the four written by hand; the rest aren't tested by this. The
`Execute`s of ours that none calls are for the lobby and the network: `Chat`, `CivUpgradesPurchased`,
`CivUpgradesRequested`, `FullGameOptions`, `GameOptions`, `GameRestarting`, `GameSpeed`, `LagStatus`
and `PlayerInformation`.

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
