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
of its own (`TD_RUN=replay-N`), without a display of yours or a network, so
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
| `order` | the tick it comes before, +0xd (`mForce`, which isn't in the message's bytes), the name, for reading, and the message as it goes over the wire, in hex |

A new one: write the settings, then

```
tools/replay.py record new.tsv config/ee/replay/new.tsv --fast        # what computer players order is added
tools/replay.py record new.tsv config/ee/replay/new.tsv &             # or play it yourself, in real time:
TD_RUN=replay-1 tools/run.py click 390 490; ...; tools/replay.py stop
```

`orders.tsv` was made the second way. The game played live, drawn and in real time,
and its replay had the same hash after every one of its 4,736 ticks.

