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

## Phase 1: the toolchain and the map (done)

- [x] **The compiler and its flags** (docs/DECOMPILING.md): VC6 12.00.8168,
      `/O1 /G6 /MD /GR` for the game's code. All 616 functions of zlib,
      libpng and libjpeg in `ee` and `lle` match byte for byte (`make
      libs-check`), and so do the first 58 of the game's own (`make match`).
- [x] **The libraries set aside**: `ee` and `lle` cut into regions, WON's
      code among them. The small plug-ins aren't cut yet.
- [x] **Classes from RTTI** (docs/CLASSES.md): names, bases, vtables, sizes,
      for every module.
- [x] **Names across modules** (docs/ENGINE.md): `lle`'s exports demangled,
      with their signatures, slots and sizes, and what each module imports of
      them (`make exports`), typed in Ghidra.
- [x] **Source files** (docs/OBJECTS.md): 106 of the game's `.cpp` and 21 of
      the engine's placed in `.text`, 59 of them with both ends known.
- [x] **The original, running** under Wine on a hidden display, driven by a
      script (`tools/run.py`, docs/RUNNING.md): menus, a skirmish, saves.

## Phase 2: the engine's spine (done)

- [x] The archives (`.ssa`) and compression: `tools/ssa.py` lists, extracts
      and rebuilds all 11 byte for byte.
- [x] The formats (docs/FORMATS.md):
      - [x] the database tables (`.dat`): `tools/dat.py`; most fields of the
            biggest records are still unnamed;
      - [x] textures (`.sst`) and models (`.cem`): `tools/sst.py`,
            `tools/cem.py`;
      - [x] scenarios (`.scn`, which hold the terrain), civilizations (`.civ`)
            and the campaigns' lists: `tools/scn.py`. Many fields are unnamed;
      - [x] saves: a scenario's format, also `tools/scn.py`, byte for byte on
            the three tried. One with a calamity in progress is refused so far;
      - [x] the unit AI scripts (`.tai`): `tools/tai.py`, docs/UNITAI.md.
- [x] The hook DLL, for the executable and for the DLLs: `make hook`,
      `tools/run.py start --hook` (docs/HOOK.md).
- [x] The replay harness (docs/REPLAY.md): `make replay` plays ten recorded
      games with our functions and with the original's, and compares the
      state after each tick.
- [x] Functions run against the original's with the same inputs, for `lle`
      and `ee`: `make difftest`.

## Phase 3: decompilation

`lle` first: its exports give its classes' interfaces. Then the plug-ins,
the RTS engine, the game.

- [x] The random map generator, `Default.dll` (docs/RANDOMMAP.md): makes the
      original's maps, tile by tile.
- [x] The plug-ins' own code: sound (`src/mss`), network (`src/tcp`) and the
      two Direct3D 7 renderers (`src/dx7`, and `src/dx7tnl` for the one class
      that `dx7tnl` adds to it).
- [x] `lle` (docs/ENGINE.md), its containers' members included.
- [x] `ee`, the game itself (docs/GAMECODE.md), on 2026-12-27: every function is
      written, or `config/ee/unwritten.tsv` says why nobody has to (what the
      compiler or its library makes, what nothing reads).
      - The rule tables, units with their goals, states,
        actions, orders and movement, players, the world, formations, ghosts,
        technologies, scenarios with their conditions and effects, the main
        form with the units' panel and the small map, the drawing of terrain
        and units, effects, sound, the computer player
        (docs/COMPUTERPLAYER.md), path finding (docs/PATHFINDING.md), random
        maps (docs/RANDOMMAP.md), the menus' forms and controls, saving and
        loading, the builders of civilizations and campaigns, what goes
        between the players (`EEClient`, `EEServer`, `EEMessage`;
        docs/NETWORK.md).
      - Left out on purpose: WON's lobby (`EEWonNet`, `WONAPI`;
        `config/ee/leftout.tsv`). Its servers are gone, so nobody can run it,
        and a lobby of ours takes its place (phase 6). What it did, and what the
        game needs of it, is in docs/NETWORK.md. How players join a game and
        play it is written.

The state is tagged `original`: the original's code, as it was, bugs included.
Everything after it may change the game.

## Phase 4 and 5: the platform layer and the native port

What is in the way, in which order it's built and what each step is tested
with is in docs/PORT.md. Done, and the same as the original's: the engine without a window (archives, models, textures and the
tests of its functions), the random maps, and the simulation (all recorded games on every tick, and saved games field by
field). The window, the renderer, the keyboard and the mouse are there, and the game can be played (docs/RUNNING.md, "The
port"), with sound, music and films. It runs on Windows, too, as far as Wine
shows, and on a page in Chromium. That state is tagged `port-original`. Now the bugs are
fixed, each with a switch (docs/PORT.md, "Fixes that can be switched").

SDL3, one modern renderer in place of the two DirectDraw ones, sound, and
video, then the 64-bit build. Fixes for the original's bugs and limits
(docs/BUGS.md).

- **The window** can be resized freely, menus included, without a setting or a
  restart (docs/GAMECODE.md, "What a port has to change").
- **The mouse** goes in and out of the window as in any other program. The
  original takes it for itself alone (`src/lle/ISMouse.cpp`, DirectInput's
  exclusive mode). Keeping it inside, for scrolling at the edges, is at most
  an option for full screen.
- **The browser** is a platform too, after Linux and Windows: the same C++ as
  WebAssembly, with the player's own files, on a page that GitHub Pages can
  give out (docs/PORT.md, "For browsers").

**The order**, decided on 2026-12-28: Linux first, then Windows, then the browser, which
nothing that is built before may rule out. First a port that plays exactly as the
original, then the fixes ([BUGS.md](BUGS.md), its first twenty first), each with a
switch for the tests only: a player has them all, and no list of them in the options.

## Phase 6: modern multiplayer

WON's lobby is cut at an interface of ours, and the lockstep runs over a
modern transport. A master server of our own takes the place of WON's, for
finding and joining games. Before that goes online, everything the original
trusts from the network without a check is checked.

- **No compatibility with the original's network play.** Fixing its bugs changes
  the simulation, so the two couldn't play together anyway. Its protocol
  (docs/NETWORK.md) is a description of what the game needs, not a format to
  keep.
- **A transport that browsers have**: WebTransport over HTTP/3, or WebRTC where
  players should talk directly. A browser can't listen for others, so games go
  over a hub. Moon2510's (its docs/NETPLAY.md: a hub in Go that every
  program, the browser's too, talks to by WebTransport) is the model.
- **The server only brings players together** (decided on 2026-12-28): a list of open games,
  joining by a link, no accounts to begin with. The games themselves go directly between the players
  where that works, and over a relay where it doesn't. It's to be one service with that of the
  author's other ports, as long as it stays that simple.
- **The same results everywhere.** In lockstep, Windows, Linux and the browser have to
  compute every tick alike. The original counts on the x87's precision and
  Microsoft's C library; the port needs its own fixed arithmetic for the
  simulation, with the recordings (docs/REPLAY.md) as its test.

- [x] The local network: hosting, a list of games, joining by address ([NETWORK.md](NETWORK.md), "The port's transport")
- [x] A test of several copies, compared after every tick (`make nettest`)
- [x] What the original trusts from the network is checked ([NETWORK.md](NETWORK.md#what-a-port-has-to-check))
- [x] The network's bugs of [BUGS.md](BUGS.md), but for one crash that came once and whose cause isn't known
- [x] The server that brings players together, with the way through it where the direct one is closed (`server/`)
- [x] The menus have its games and their codes; links for the browser
- [x] The browser, through the server
- [x] The server runs at `netplay.doridian.net`

## A better computer player

One that plays by the player's rules (no resources, sight or speed that a
player wouldn't have) and is smarter instead. It is the default; the original's, which
cheats, stays as a choice in a game's settings (decided on 2026-12-28). What the original
does, where it cheats and what ours needs is in docs/COMPUTERPLAYER.md.

- [x] The rules of people: prices, sight, population, epochs ([COMPUTERPLAYER.md](COMPUTERPLAYER.md#fair))
- [x] An economy that works with them
- [x] The choice in the setup; scenarios and campaigns keep the original's
- [ ] Stronger: epochs sooner, the late game, attacks with several kinds of units
- [ ] Limits of a hand: orders through messages, so many a second

## Polish: pathfinding and how it plays

Better pathfinding (why it goes wrong, and what would fit, is in
docs/PATHFINDING.md), and the comforts of a modern strategy game. As with
every change to the simulation, all players of a game need the same.

- [x] Whole ways at once, straight ones, and a graph that knows new buildings ([PATHFINDING.md](PATHFINDING.md), "The port's ways")
- [x] Units that were held up go on, and large ones of a side pass each other (`tools/ways.py` measures it)
- [x] Comforts: health bars, who works and who is idle, keys for all of them ([PORT.md](PORT.md#comforts))

## A remaster

Better graphics: first what the renderer can do with the original's models
and textures (resolution, wide screens, lighting, shadows, water, view
distance), then new ones that replace them, as a pack that loads beside the
player's own files. The original's look stays available.

- [x] The window's own resolution, wide screens, menus included ([PORT.md](PORT.md), "The look")
- [x] As many pictures as the screen shows, with units and the camera moving between ticks
- [x] Smooth edges and sharp ground (multisampling, anisotropic filtering)
- [x] View distance
- [x] Shadows
- [x] Lighting
- [x] Water

**Playing without the original's files** is where this leads, for skirmish and
multiplayer; the campaigns always need them. Decided on 2026-12-27: the
project gets texts of its own for the basics (buttons, menus, settings,
messages, the names of units, buildings, technologies and epochs), as many as
these games show. The original has 3,398 texts in `Language.dll`, and 2,800 of
them have at most 30 characters.

- They are written by us, not copied from the file: many labels come out the
  same, as there is only one word for "Cancel". They are in a file that can
  be translated, by names instead of the original's numbers.
- With the player's files there, theirs are used, in their language; ours
  are for what is missing.
- The base stays the original's: no rebalancing on the way. The numbers (units,
  costs, times, the tech tree) and the forms' layout are taken as they are, in a format of
  ours; they may be changed later, on purpose. When that begins, the rule that nothing converted from the
  game goes in the repository gets this exception, in CLAUDE.md and `tools/guard.py`.
- The random maps' scripts are written again by us, to do the same: the same seed
  has to give the same map as with the original's, which `tools/rmap_test.py`
  can compare tile by tile.
- To be made new: pictures, models, sounds and music.

## Phase 7: The Art of Conquest

The expansion is a later version of the same source: `#if`s where it
differs.

Measured by comparing the two games' programs (static only, nothing was run): about 1,000 to
1,500 functions of `ee` need real work, about 20 of `lle`, 14 of `rmap` and 3 of the
renderer. 49 classes are new. In an order where each step is something to see:

- [x] Its data loads: the second folder, the tables' longer records, the fifteenth epoch, scenarios of versions 248 to 250 (`terrandomain --conquest`; [PORT.md](PORT.md), "The Art of Conquest")
- [x] Space: the ground, and the random maps Earth, Mars, Large Planets, Small Planets and Tournament Planets
- [x] Who may go where, and the ways: space is a continent and a path area of its own. By the class as its
  player has it: technologies can change that (aoc:00634ad8)
- [x] Our own maps with water and space together, and planets as large as a Large or Gigantic map ([RANDOMMAP.md](RANDOMMAP.md#planets-with-seas))
- [x] Spaceships, carriers, aircraft that land, and the tower that converts ([PORT.md](PORT.md), "The Art of Conquest")
- [x] The civilizations' powers, by their rules ([PORT.md](PORT.md), "The Art of Conquest")
- [x] Calamities: special shots, mind control, logic bombs, explosives, conscription, cloaking, meteors, farther sight, and
  the radio man's paratroopers ([PORT.md](PORT.md), "The Art of Conquest")
- [x] Their looks, and the other effects that only the expansion has: the cloaking capitol, mining beams, air that leaks
  from ships, flashes, and what fighting leaves on the ground ([PORT.md](PORT.md), "The Art of Conquest")
- [x] Triggers, campaigns, and the interface: the buttons of Fanaticism, the market, Just In Time Manufacturing and the
  crusaders' conversion, its keys, the editor and the summary ([PORT.md](PORT.md), "The Art of Conquest")
- [ ] The computer player, the largest piece: until then it doesn't know what to do with space,
  and has its powers without using those that take an order
- [ ] The small differences, function by function, those of the units' scripts among them

Space has a kind of its own, in the data and in the engine: 12 in `dbterrain`'s `field_78`
(the ground under water has 0, Mars's water 2), which sets bit 7 of the tile's byte
(aoc:005214bf). So a tile can be space beside one that is water. But a map counts as a space
map as soon as it has one such tile, and about 26 functions ask for one or the other. For
maps with both, those have to ask for the tile, and the look of water has to become a kind's
instead of the map's (docs/ENGINE.md, "Water, and space").
