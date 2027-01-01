# Finding a way and moving

How units find their way and move in the original (`ee`, unless said
otherwise), why it goes wrong, and what a replacement has to keep. The tick is
in [SIMULATION.md](SIMULATION.md), the states and goals in
[UNITAI.md](UNITAI.md).

How sure: read in the code unless it says **seen**, which is measured in the
running game with the probes below. **Guess** is said where it is one. The
functions have no names in the executable, so they keep their addresses;
classes are named by RTTI. The path manager and both searches are written
(`src/ee/EEPathManager`, `EEAIAStar*`, `EEAIPathGoalModifiers`), and
`make difftest` runs whole searches of ours and of the original's on random maps and graphs.
What builds the graph and keeps it up to date is written too (`src/ee/EEAIContinentManager`), and so are
the changes that others make to its costs (`EEAIGraphPathGoalModifiers`). `make difftest` builds the graphs of
random maps with both, and again after units came and went (`tests/ee/Graph.cpp`).

## In short

- Two A* searches, one above the other: over a graph of *subsectors* (squares
  of 7 to 21 tiles, split where they aren't connected), then over the map's
  tiles, from one subsector's centre to the next.
- One queue for each in the whole game, and about 32 nodes per queue and tick
  for all players together. To hide the wait, a small search answers at once
  and the unit walks its path until the real one arrives.
- Moving units aren't obstacles to the search, only a cost when they stand.
  Units push each other as soft circles, and may overlap. Only terrain and
  buildings stop them.
- A unit that makes no progress for about 4 s searches 50 nodes around what's
  in its way; when that fails twice it gives the order up.
- Large units (a diameter of 1 tile or more) hold each other up. One
  that touches a standing one searches at once, and if there's no way round
  gives up at the next touch. **This is what jams tanks and ships.**
- A group shares one search of the graph. Its units search the tiles alone, and
  walk at their own speeds unless the order had a facing.

## Where it is

| what | class | where |
| --- | --- | --- |
| queues, pools, delivery | `EEPathManager` (global 00917d00) | 004a09e8–004a4000 |
| graph: sectors, continents, areas | `EEAIContinentManager` (00917bc8), `EEAIPathSubSector` | 00422b4d–0042ea00 |
| the tile search and its costs | `EEAIPathGoal*`, `EEAIPathGoalModifier*`, `EEAIGPModifierEnemyAvoidance` | 004123dd–00414800, 0041cc00–0041ea00 |
| the graph's search | `EEAIAStarPathGraphGoal` | 0041e584 |
| what a unit may enter | `EEUnitClass` +0x5d6, `EEUnit` 006167c7, `EEComplexUnit` 005ec317 | |
| following a path, giving up | `EEUnitClass`'s states | 0061ad41–00623200 |
| moving, colliding | `EEPhysicsModel`, `EEPMLand`, `EEPMAirplane`, ... | 00548000–00552efe |
| groups, formations | `EEActiveGroup`, `EEFormation`, `EEGroupPathRequest` | 004d7cfc, 005db4b8–005de000, 005f60e9–005f7100 |

All of it runs in the physics thread. The searches are step 7 of the tick
(004a396b, called at 00546d56), before the units' own step 10, so a path that
was asked for in one tick arrives in the next at the earliest, unless it was
small enough to be found at once.

A unit holds: its waypoints (a deque at +0x7c, first +0x88, number +0x8c), its
goals (+0x90, the present one +0x1f0), its tile (+0x1c, +0x20), position
(+0x13c, +0x14c, +0x15c), speed (+0x238), diameter (+0x244), the ms it has been
blocked (+0x248, a float), the push it gets (+0x230, +0x234), its result
(+0x330) and its group (+0x1c8).

**Saved** (`EEComplexUnit`'s 005e191d and 005e6c29): the waypoints, the goals,
and for a unit whose search is running a flag and the tile it goes to. The
search itself isn't: 004a3136 asks again for all of them after loading. So a
loaded game doesn't go on exactly as the one that was saved.

## Asking for a path

| function | what for |
| --- | --- |
| 004a1aff (unit, from, to, urgent, cap, graph?, modifier) | a unit's path. Callers: `FindPath` 006222a8, the graph's delivery, loading |
| 004a15e7, 004a1681 (164f) | a search of the graph alone: groups, computer player |
| 004a189c | a bounded search at once, with its own box and modifier: attack and wall tests, the computer player |
| 004a1e11 | the search around an obstacle, at once |
| 004a35aa | cancels a unit's searches |
| 004a1015, 004a0f98 | finishes a unit's or a group's search now (005eb119: when fewer than 3 waypoints are left) |
| 004a151c, 004a14ce, 004a156e | has it one queued? |

### Budget

Each tick runs the graph's queue (004a399b), then the tiles' (004a3f1a), round
robin: a search expands up to 15 nodes in its first turn, one more in each
later turn up to 32, then goes to the end of its queue. The queue stops for
this tick once **32 nodes** are done, so a tick does 32 to 63 per queue. That
is for all players, whatever the machine. There is no limit on time.

At most 35 tile searches and 25 graph searches have machines at a time.

**Seen**: at most 61 tile nodes and 48 graph nodes in a tick, in every run. In a
skirmish against one hard computer player the queues are almost always empty.
All path finding took at most 1.0 ms in a tick, and 57 us per second of game time
on average (12 minutes, 587 requests).

The queue counts nodes, not time, so its results don't depend on the machine.
That is what keeps multiplayer in step.

A unit that is sent to the same place again and again is noticed. Requests
go into a log (+0x48, the newest first; 004a1aff leaves some players' and units' out, by
flags that aren't understood). Every 10 s the last 5.5 s of it are counted by unit and
place (004a3a54), and every 30 s units with a count of 8 or more are stopped
(004a3e19): the search is cancelled
and the player's virtual +0xac is called: nothing for a human player; the computer's
keeps a list of such units (0043f4ed) and counts, by place, its citizens' goals
that fail (0046fd28). What it does with them wasn't followed.

### The answer at once

Every request first does a small search (004a24e1) in the same call. Its cap and
the box it stays in are min(searches queued + 4, 11) plus the distance (a
twentieth of it above 20 tiles). If it reaches the goal, that is the path. Otherwise the
unit starts along what was found, and the full search goes on from its end.

**Seen**: over open ground all of 23 requests were answered in full at once; 283
of 440 with 120 units at a wall with a gap; 113 of 144 in a skirmish's first five
minutes.

With exactly 10 searches queued the 11 becomes 14, a slip without effect.

The price: the first steps are chosen by a search that sees a few tiles, and
the real path starts where they end. In a dead end the unit goes in first.

## The graph

004238dd ff. divide the map into square sectors (`EEAIPathSector`), and each into subsectors: tiles
that are connected inside it. A subsector knows its neighbours, its centre
(+0x3c, +0x40), and whether it's open ground, a wall, a gate or a building
(+0x54), with the owner (+0x58).

| map up to | sector | next waypoint within |
| --- | --- | --- |
| 42 | 7 | 8 |
| 58 | 10 | 10 |
| 75 | 12 | 12 |
| 105 | 15 | 14 |
| 160 | 19 | 16 |
| 220 | 21 | 18 |
| larger | 7 | 14 |

The last line looks like a slip (0042434f; BUGS.md): the size keeps its initial
value, so the biggest maps have the most sectors, by far.

Beside it, every tile has a *continent* and a *path area*. Two tiles in different
path areas have no way between them.

`EEAIContinentManager` (00917bc8) holds all of it, in lists by number, 0 unused:

| what | where | |
| --- | --- | --- |
| continents (`EEAIContinent`) | +0x3c | connected tiles of one kind (+0xd8), decided by the terrain alone (00419b8a): 1 land, shallow water included, 2 deep water, 3 cliffs, 4 the edge of the map |
| sectors | +0x4c | with their subsectors, continents and path areas |
| subsectors | +0x5c | the graph's nodes. Ids are given back and used again (00425e8d) |
| forests, hills, choke points | +0x6c, +0x8c, +0x9c | each lies on a continent, which knows their numbers |
| path areas (`EEAIPathArea`) | +0x7c | what is connected once buildings are counted (00423e3f). Ids are used again too (00425ece). Each has the number of the area that ships (+0x84) and that land units (+0x86) can reach from it |
| rectangles | +0xac | rectangles of tiles, with how many are land and water |

A tile's continent and subsector are in two tables, `x * width + y` (+0xf4, +0xf8).
While those aren't there the tile's sector is searched instead (00425c50,
0042602d). +0xfc says for each two continents whether they touch.

The questions the rest of the game asks:

| | |
| --- | --- |
| 00412f4c, 0041c537 | a tile's continent |
| 0042c52f, 00425f16 | its subsector, its path area. If the subsector has +0x5c set, the sector is searched for the area |
| 004256be | can this unit get there: the same continent, or a unit that flies, or a ship and the same water (00425f9f). For a land unit this doesn't ask about path areas, so a walled place counts as reachable |
| 004258f9 | the nearest land beside this water |
| 004262ff, 004264bc | is a tile in or beside a continent |
| 00421946 | the shore that ships of some areas can reach |
| 0042e9de | does a gate let a player through |

### How it is built

Everything is found by flooding: the same A* machine (`EEAIAStarMachine`), with a
goal that says which tiles belong together and never reaches an end, so it
stops when nothing connected is left. It starts at the last tile of the map, goes
through all, and searches from each that nothing has claimed yet. Each kind has a goal and a storage of its own
(`EEAIAStarContinentGoal`, `...HillGoal`, `...PathAreaGoal`, `...PathSectorGoal`, `...ChokePointGoal`).

When the map is made (00426a47), from the terrain alone:

1. Continents (00423452): one kind each. Tiles that only touch at a corner belong together
   for cliffs and the map's edge alone. 004235f0 then writes the table of the tiles' continents,
   which ones touch, and their shores.
2. Hills (00423c9d): tiles on land that are high enough.

When a game starts (00427d42), with its units and trees:

1. How near each water tile is to the shore (00426577): 10 for each of the eight neighbours that is
   one, 10 more for each cliff's, negated if the tile is a shore itself, cut to ±120. In the tile (+0x14) and in
   a table that lasts until the end of this list.
2. Path areas (004240d3, the rule in 0041b627 and 0041b9c9): land without
   anything, a forest, deep water and shallow water (each in three: at a shore, near one, far
   from it), cliffs, the edge. **Each building is an area of its own**, a wall or a gate too.
3. Sectors (0042434f): squares by the table above, in columns, numbered from 1. Then a search from
   each tile inside its square and its path area: that is a subsector, with its centre
   and its neighbours (004246e8). Two that only touch at a corner are
   neighbours with the two in between noted (00423255), which the
   search asks when it goes that way.
4. Choke points (0042340f): the computer player's, not the search's. One that
   touches the map's edge is dropped again if all but one of the areas it's of touch it, too (00427dff).
5. How many trees are around each land tile (00426577 again), in the same field as the shores.
6. What ships reach (00423e3f with 1), then what land units reach (with 2): floods over path areas, which give
   each the number that 00425f9f compares. Ships go through docks and naval yards.
7. The rectangles of the scenario (00424a53).

Small maps (below 75, fewer than five players, fewer than 1000 of `EEWorld`'s +0xd0) then free the
tables of continents and subsectors, to save 4 bytes per tile, and from then on look
through a square's subsectors, tile by tile, for every question about a tile (0042602d).

### What it costs

- Building: five floods over all tiles (continents, path areas, subsectors, ships, land)
  and a smaller one for the hills. A node, and a lookup in a hashed list, for each tile. Once per game.
- A change: the whole square again, whatever changed in it: up to 21 × 21 tiles, and the borders with all its
  neighbours (00424ddd, one tile further on each side). Then each tile whose
  kind changed goes through 00426abd alone, which may split or join path areas and goes
  through **all** subsectors of the map for each area it drops.
- Memory: a subsector holds a list of its tiles, a path area another one.

The search costs 10 for a straight step, 14 for a diagonal one and 1 between
subsectors of one sector, whatever the
ground (0041e584), and estimates the rest as 10 × the Manhattan distance (which is too much
for diagonals, so the path found needn't be the shortest). A diagonal step needs
something passable between the two (0041e5fa), and a gate asks who it is (0042e9de).
It ends at the goal's subsector, or at a neighbour of it if the goal's kind can't be
entered (0041e3c0). What a unit class may
enter is a table by kind (0061e60c). Its limit is a number of nodes for each tile
of distance (004a0ce8): 250 below 16 tiles, 75 up to 80, 90 up to 160, 110
above; 40 at most if the goal's kind can't be entered, and 3 for a computer
player's citizen that asked the same within 4 s. So such a citizen gets a stump
of a way, or none, whether or not one exists.

The search itself (004a505e, `EEAIAStarGraphMachine`) goes as the tiles' does, with less around it:

- A subsector's neighbours are looked at from the last to the first (004a5807), and the cheapest node is taken
  from one list that is kept in order. One with the id -1 is never left.
- A step to a node that is open or closed already counts only if it's cheaper (004a5fd0); a closed node is then
  thrown away and a new one opened.
- **No way, or the limit** (0041e318): the goal counts as reached in part (`mIsPartial`), and the way ends elsewhere
  (004a5f68). Of the open nodes the one nearest to the goal is found, and of the closed ones, both by Manhattan
  distance between squares. Of these two the one with the smaller *total* (cost so far and estimate) is taken, not the
  nearer one (004a6380; the tiles' 004a6339 does the same). Without any node it's the start alone.
- A search that isn't done when its turn is over keeps its lists and goes on in a later tick; 004a505e starts one
  only if none is running.

### Who changes the costs

A search of the graph can be given an object that decides its two questions in place of the goal: what a step costs
(`FUN_00414b89`, in place of 0041e584) and whether a subsector can be entered (`FUN_00414b8f`, in place of 0041e5b6).
004a65bc and 004a65e4 are the switch: with an object they ask it, without one the goal itself.
All of the objects but the storms' are the computer player's. Only positive costs come out (1 at least), and the estimate stays 10 a square,
so whatever makes a step dearer makes the search look at more nodes for the same way.

"Strength" is `EEInfluenceTable`'s: for each region of 9 × 9 tiles and each player the sum of its units' worth (+0x370 of the class),
kept up to date as units enter and leave a region (004a04fd, 004a056b), so asking is a lookup.

| object | for | what a step costs | what can be entered |
| --- | --- | --- | --- |
| none | everyone | 10 straight, 14 diagonal, 1 inside a square | the class's table by kind; a gate asks whose it is |
| `EEAIGPModifierEnemyAvoidance` (004140bf) | a computer player's citizens, and transports with nothing else on board (0043fee3) | the same, **+350** if an enemy has any strength in the 3 × 3 regions around the subsector's centre. Not by how much: a scout counts as an army | the same |
| `EEAIGPGModifierLandAttackSubGroupRoutePlanner` | an attack group's way over land (0044bc57) | 10 or 14; **a wall +750**, its own or a friend's +3750, **a gate +800**, each times its factor, also for the two that a diagonal step passes between; + 1.85 × the target's strength in the region, times a factor; then × the factor of forests, cliffs or water; × 10 for a wall entered from water, but not at the start; × 50 on a continent that is neither where it starts nor where it goes, unless any will do | the table, and gates it may pass; of the walls that the table lets it into never its own or a friend's; unless the factor for water is 0, a diagonal from water to water needs water beside |
| `...LandWallAvoider` | the short ways of an attack group's members near their target (00449c96, 0044a450) | 10 or 14; × 2 for a wall, × 2 for a diagonal past one | what the land attack may |
| `...ComputerPlayerWallPlanner` (00414780) | the way that the walls are planned across (004982ac) | 10, 14, 1, as without one | the same, and gates of its own and of friends that are not locked |
| `...SeaRoutePlanner`, `...HelicopterAttack...`, `...AirplaneAttack...` | ships and aircraft of an attack group | 10 or 14, + the target's strength in the region × a factor | the class's table |

What it means for a way: 350 is 25 to 35 squares, so a computer player's citizen makes a detour of most of a map to stay out of
a region next to one with a single enemy soldier. A wall is worth 54 to 75 squares, so an attack comes through the gap or
the other side of a town if there is one at all, and through the wall only if the town is closed: a gate and a wall are nearly the same to it.
The factors are 15 floats (`EERouteFactors`). The group gives them itself (its slot +0x54); for the wall avoider,
which uses none of them for its costs, all are 1 (the gate's 0 for some groups).

What it costs: 9 regions times the players for each node of the enemy avoidance, a copy of a small list for each node of the land attack,
nothing worth counting for the others. The two for the ways of storms (`EEAIGPGModifierStormRoutePlannerRain`, `...Snow`) lead rain along coasts, and snow over hills and cliffs.

Where a better one plugs in: at 004a65bc and 004a65e4 for the costs, and in the groups for the choice of factors.
A new search keeps the computer player's habits if it asks the same two questions of the same objects for each
border it crosses. If its nodes are finer than a subsector, the additions (350, 750, 800, the strength) are for *entering* a
subsector, once each, and have to stay so, or walls become dearer with the number of steps across them. An honest and
smarter enemy avoidance would weigh the strength (it is in the table already) and use a smaller number.

### How it follows the buildings

A new or lost building that blocks, or a gate, marks its sectors
(004288a7, 00422db6), and 004a3641 rebuilds them: **after 10 s** of game time for a new
one, at once for a gate or a loss, unless a change is waiting already: then both wait
for the first one's time (004a36f3). One sector per 100 ms (004278c3), and only in a tick
where the graph's queue is empty. Until then the graph leads through the new
wall. The tile search then finds the wall, and has to go round it, or ends at it.

For a sector, 004278c3 deletes its subsectors (0042809d; their ids are used again), floods it
anew with the units that stand there now, joins the new ones to their neighbours (00424ddd), corrects the path
areas of tiles that are another kind now (00426abd), and tells each new subsector its area.

A tree that is gone (004285c6) leaves its forest, and lowers the count of trees of the nine tiles around at once.
Whether the forest's path area opens isn't asked there.

Never made anew during a game: continents, hills, choke points, the
nearness to shores.

### Where it is weak

For a better one, which is a later goal:

- **It is late.** 10 s, then ten sectors a second at best, and none while graph searches
  wait, which is when there are many units. A town that burns
  or a long wall touches many sectors.
- **The size of a square decides the detour.** Ways go from centre to centre, and
  the centre is of the subsector's tiles, wherever the unit enters it. The largest maps have the smallest squares by mistake.
- **Many small areas.** Each building is a path area and a subsector, so a dense town has
  more nodes than open country, though none can be entered.
- **It knows no width.** A gap of a tile joins two subsectors for a tank as for a man.
- **Reachability is by continent** for land units (004256be): it has the numbers that would tell
  (+0x86), but doesn't ask them, so a walled goal costs a whole search.
- **One field for two things**: the tile's +0x14 is the nearness of the shore on water and the trees on land.

What a replacement has to keep: the results must be the same on every machine, so its
order and its budget may depend on the game's state only, never on time.


### Its result

The centres of the subsectors on the way become goals of their own
(`EEUGLocation` with +0x32), in front of the real one, and each is a search of
the tiles when the unit gets there. 005f0844 moves on to the next one when the
rest of the path is short enough ("next waypoint within"), or the unit is in
the next sector already.

**Seen** (single units on a flat empty map of 40 × 40, six directions): a unit
from (40, 43) to (60, 40) went for (51, 37), then (59, 37), then its goal, and
walked 23.4 tiles in place of 21.2. The six walked 6 to 16 % further than the
straight line; grid paths alone would account for 0 to 8 %.

## The tiles

The grid is the map's tiles (`EEMap` 009183bc), eight neighbours, 10 and 14 as
costs. The estimate is again 10 × Manhattan, so paths may have needless corners:
the search is quick rather than right. A diagonal step needs *one* of the two
tiles beside it free.

Tiles are looked at in the order north, west, east, south, then the corners from
the north-west clockwise. Open nodes are in lists by a hash of their tile (53; 27 for the
graph's), and the 15 cheapest in one list in order (`EEAIAStarStorage`). When that list
is empty all others are looked through for the next 15. Which of several equally cheap ways
is taken follows from these orders alone.

### What can be entered

By the tile's terrain type (tile +4) and the unit class's table (+0x5d6, from
`dbobjects`):

| type | what | land | ships | aircraft |
| --- | --- | --- | --- | --- |
| 0, 2, 4, 5, 6, 8, 11 | grass, rock, mud, snow, paving, sand | yes | no | yes |
| 1 | deep water | no | yes | yes |
| 9 | cliff textures | no | no | yes |
| 10 | shore: under water, but shallow | yes, not buildings | no | yes |

Some classes (hover tanks, amphibious mechs) may enter land and water. **Slopes
never block**: a cliff does only by its texture, and height only makes a unit
slower. No terrain or class of the data is a bridge or space by name.

The Art of Conquest has type 12, space, which a class enters by a field of its own (+0x2eb of its `dbobjects`).
In the port it is a kind of continent (5; 4 in the expansion, where the map's edge is 5) and of path area (15, as
there), so nothing else joins it to the land beside it.

Then by who is on it (virtual +0x48 of each occupant):

- a unit that can move: never blocks (but see "Large units" below);
- a building, also an ally's or one's own, and a wall: blocks while it stands;
- a gate: open, or its owner's or an ally's and not locked: free.

### What costs more

004125dd, 0041cfff: +50 for each unit in the tile that stands (is idle or attacks),
+150 if that one is big and the unit small. Those of the unit's own group are left out,
unless they are big. For a big unit all of it is doubled if one of four
tiles around is raised, can't be entered, or the *tile itself* is in another area
(meant was probably the neighbour). **A unit that moves costs nothing**. Size counts nowhere else, so a
large unit is sent through a gap of one tile as a small one is.

- Ships (`EEAIPathGoalModifierSea`, 00412fe7; 004136b9 in a box): × 5 where a ship lies
  still, then × 2 for each tile beside with one, two tiles around from epoch 10 on (× 3 at
  the corners); × 2 near the shore. The factors multiply, so a few ships side by side make a
  place dearer than any detour. A computer player's ships look at the tile only, unless they are transports.
  The tiles that a standing ship covers are blocked from the start (0041d73a),
  if it's as large as the unit or stands for longer; its own group's aren't.
- Others: walls that don't count, an enemy that may be attacked on the way. The computer
  player's are for the graph ("Who changes the costs" above).

Aircraft use the same search with everything allowed; between waypoints they
don't look at tiles.

### Its end

- **Limit** (004a0e2f): 375 nodes per tile of distance below 16, 140 up to 80,
  145 above; 40 at most if the goal is in another area and the unit can't cross
  both.
- **Blocked goal**: reached when beside it. For a diagonal neighbour the test
  looks at the wrong tiles (BUGS.md), so only the four straight ones count.
- **In a box** (004a189c, 004a1e11, 004a24e1): the same search, in one turn, with at most 200 nodes.
- **None found, or the limit**: the visited node nearest to the goal, by
  Manhattan distance, and the path to it (004a5d16, 004a60ca): the nearest open or the nearest
  closed one, whichever has the smaller total (004a6339), so not always the nearest of all. The unit isn't
  told that its path is a partial one; it walks there, and asks again.

**Seen**: a unit sent into a closed ring of houses walked to the ring, asked
again twice, and stopped beside it.

The path is a list of tile centres. Nothing smooths it (004a327e, 004a2b29,
005ee4e6); only the last point is exact (005ee3d2).

**Joining it to the unit** (004a2b29). The unit has walked on meanwhile. Two things are
to bring it onto the new path:

1. 004a2214 should cut off what lies behind it: it looks for the unit's tile in the path. **It
   never finds it**, because the comparison is inside the rounding: `floor(y == tile)`, and a
   path's places are in the middle of tiles. A test puts a unit on its path 20000 times, and nothing is cut
   (`make difftest`, 004a2214); the turning back itself hasn't been recorded in the game.
2. If the unit still has waypoints and the path is longer than 4, a search of 50 nodes
   goes from where it is to the 10th place of the path, in a box of 26 tiles. If it gets
   there, it takes the place of the path's first steps. If not, the unit gets the path as it is.

So what is short, or can't be joined, is walked from where the search began: the unit turns back.

## Following it

`PrepareToMove` (0061ad41) counts attempts; more than the goal allows (goal
virtual +0x2c) and the unit goes to `Idle`, without a word to the player.
`GetNextMoveWaypoint` (00620c31) looks at the next tile only: is it blocked,
that is an obstacle. The scripts look for enemies at every waypoint. In
`Advance` the physics moves the unit.

**Steering** (`EEPMLand` 0054d7ae): towards the first waypoint, with the class's
acceleration and turning. If the step's tile is blocked it tries y alone, then x
alone, then stays, and the blocked time grows (0054e275).

**Collision** (00549e61, 005498c4, 00549179): circles of diameter +0x244 (0.625
tiles for a man, 1.5 for a tank). Who overlaps gets a push, larger the deeper.
Pushes add up over all neighbours and are applied after the step, on passable
tiles only (00549a08). An idle unit is pushed aside. Small units (either one
below 1 tile, 005498c4) are never held apart, so they pass through each other. A
citizen (+0x347) at work, with a goal of kind 4 or 6, pushes only those with the
same target, and an open gate pushes nobody.

A unit whose *last* waypoint lies inside another unit's circle stops where
it is and counts as arrived (+0x330 = 8). So a second unit sent to a place stops
beside the first.

**Seen**: 20 against 20 on open ground went through each other: up to 107 pairs
nearer than 0.6 tiles, the nearest 0.04, 0 to 13 % longer ways, no search
for a way round. 10 against 10 through a gap of one tile: the same, at most 11 %
longer. 24 through that gap: 5 to 19 %. The blocked time went up to 2.7 s, never
far enough for a unit to act. Twenty sent to one point
came to rest within 0.8 tiles of it, most of them overlapping.

**Large units** (00548a3c when both have a diameter of 1 or more and the other's
class can move; ships 0054f84c) hold each other up, though they still overlap in a
crowd. If the one it touches **stands**, it's an obstacle at once (+0x20c), so
the search around it comes without the 4 s. If that search failed (+0x330 = 2), the next touch **ends the order**: the goals are cleared
and the unit is `Idle`, within a few ticks. So one tank that stops in a gap makes
each one behind it stop too, for good.

**Seen**, 12 tanks (diameter 1.5) against 12:

- on open ground all got through, but slowly: the first arrived after 37 s, the
  last after more than 57 s; 42 searches around, 6 to 35 % longer ways;
- through a gap of one tile, 30 searches around, 25 of them without a way,
  and **19 of the 24 gave up** in or before the gap, from 18 to 39 s after the
  start. Most of them were gone within half a second of their first failed search.

With the port's fix (`LargeUnitsWaitInAJam`) all 24 of 1.5 tiles are through after 2000 ticks, and stand; without it 9 stay in and before the
gap (`make fixtest NAME=LargeUnitsWaitInAJam`).

The same test with 120 clubmen: all arrived, no search around, at most 26 %
longer.

### An obstacle

`ObstacleDetected` (0061b677) fires once the unit has been blocked for 4000 ms ×
a **random** 0.75 to 1.25 (drawn at each test from the simulation's generator;
half that for attackers, one and a half for citizens who gather).
`RepathAroundObstacle` (006225e7) then searches 50 nodes, at once, to a waypoint
up to 7 ahead, and splices the result in (004a2034). The first failure sets the
result to 2, the second ends the order: `Idle`. In the skirmish this came up
twice in 12 minutes, both times for animals.

### Targets that move

An attacker remembers its target's tile (`EEUGAttackUnit` +0x34, +0x38).
`EnemyUnitMoved` is true whenever it changed, and asks for a new path, each with
its quick search. The place is ahead of a moving target (0062c963), or beside a
standing one (0062cf6a). Whether it can be reached at all is a search with its own
bounds (0062d696), at most 25 attempts.

### Citizens

Places at a resource (00610e56): 2 for each free tile at its sides, 1 for each at
its corners, up to a limit from `dbworld`. When all are taken, the citizen waits
on a tile near it and is told when one is free (`WaitForOpenPosition`,
`NotifyWaitingCitizen`), or looks for another resource (0060fcb8). They walk to
the building and back by ordinary paths, each search anew.

### Transports

`EEUGLoadContainer` (00612fcf) holds two tiles, one for the transport and one for
its passengers, and a distance to load over. Each side goes to its own by the
ordinary search. It's how land units cross water: the searches never plan a
crossing.

## Groups

A move order (`EEMPathTo` 004b9d7b) makes up to four `EEActiveGroup`s, by how
their units move. A group has a formation (`EEFormation`; 004d7cfc: short line, long line,
loose line, staggered, two wedges, two circles), whose slots are given to the
units nearest to them, or in order along the way. Slots aren't tested: one in a
cliff or a building gives a partial path.

The units are divided by area, by what they may enter, and by distance (within
10 tiles, 005f70a3), and each part does **one search of the graph**
(005f670a), from its first unit. Each subsector's centre on the way becomes a
place in formation for each unit; the centre itself for a slot that is off the
map or in another area (005f6809). From there on each unit is on its own: its
own tile searches, its own obstacles. Nothing waits for one that falls behind.

**Speed.** The group sets a common speed only if the order has a facing, that is if
the player dragged with the right button (`EEMPathTo` +0x1f, 005dd436; also when
a transport unloads). Then it's the average, at most twice the slowest's
(005dce49).

**Seen**, with three clubmen (0.6 tiles a second) and a citizen (0.5): after a
click each walked at its own speed; after a drag all four at 0.575, the average.
So the slow ones get *faster* than they can alone.

## What goes wrong, and why

| what players see | cause | sure |
| --- | --- | --- |
| Detours over open ground | the way leads by sectors' centres, not straight; no smoothing | seen |
| Zigzag, corners cut oddly | Manhattan estimate on a grid with diagonals | code |
| A unit sets out the wrong way, or into a dead end first | the quick search's few tiles, walked before the real path is there | code |
| A unit turns back for a few steps when it has just set out | its path begins where it was when it asked, and what's behind it isn't cut off (004a2214) | code |
| Ships go far around others, or not at all | the costs near ships that lie still multiply; each covers all tiles of its size | code |
| A computer player's citizens stand about | 3 nodes per tile of distance for the second request within 4 s | code |
| A unit walks to the wrong side of a wall or river and stops | the nearest node by Manhattan distance is taken when there is no way, and nobody is told | seen |
| Units run at a wall that was just built, or go round one that is gone | the graph is up to 10 s old, more when its queue is busy; one sector per 100 ms | code |
| The group arrives one by one, in a long file | own speeds without a facing; no waiting | seen |
| Everyone bunches in a gap | all take the same cheapest tiles: moving units cost nothing, and there's no room for a second path | seen |
| Units stand inside each other | pushes are soft and nothing separates units on arrival | seen |
| Dancing | large units that meet search around each other, to a place where the next one is | seen: up to 4 searches for one tank in 20 tiles |
| Idle units are shoved around | pushes (00549a08) | code |
| A unit stops for good, without a message | two failed searches of 50 nodes around an obstacle; or too many attempts; or the 7 repeats | code |
| It stands for seconds before it does something | the 4 s of `ObstacleDetected` | code |
| Tanks and ships jam, and stop for good at a gap, a bridge of land, a harbour | large units block each other, but the search doesn't know: a standing one isn't an obstacle to it, and a unit's size counts for nothing. The search around has 50 nodes, and one failure and one more touch end the order | seen for tanks; the ships from the code |
| Late answers in big battles | 32 nodes a tick for all; long failing searches use up to 145 per tile of distance | code; not seen with one computer player |
| Attackers re-plan all the time | a new path whenever the target changes its tile | code |

The tests were made with one size of unit at a time, on flat ground. Slopes, mixed
sizes and big battles weren't tested. One of the test maps was run twice and gave the
same ways and times.

## Watching it

`hook/ee/pathfinding.cpp` writes to the trace (`tools/run.py start --hook
--trace FILE`, [HOOK.md](HOOK.md)). Fields are separated by tabs; times are the
game's, in ms.

| line | fields |
| --- | --- |
| `paths`, each second | now, ticks, queued tile and graph searches, requests, answered at once, tile and graph searches done, tile and graph nodes, the most of each in a tick, most turns of a search, searches around an obstacle, those that found nothing, us, most us in a tick |
| `path`, each request | now, player, unit, class, x, y, goal x, y, attempts, waypoints, answered at once |
| `around`, each search around an obstacle | now, player, unit, x, y, goal x, y, points (below 2: none), result |
| `unit`, each half second for one with a goal | now, player, unit, class, x and y × 100, state, order, waypoints, blocked ms, result, kind of goal |

The node counts are of the queues; the searches done at once aren't in them.

Test maps: `tools/scn.py build` makes a scenario from JSON. Take one that exists, flatten
its terrain, copy units, give them an `EEUGLocation` as goal and the state 8021
(`GetNextAutoWaypoint`), and load it as a saved game (`loadgame`,
[RUNNING.md](RUNNING.md)); they set out in the first tick.

## A replacement

### What the rest of the game uses

1. **Give this unit a way to there**: 004a1aff through the class's `FindPath`.
   Results are waypoints in the unit and a result code; the scripts' triggers
   read them (`ArrivedAtMoveWaypoint`, `OneWaypointRemaining`,
   `ObstacleDetected`), so the `.tai` files hold as long as these do.
2. **Is one pending, finish it, cancel it.**
3. **A group's way** (005f670a, 004a15e7), as points for each unit.
4. **Can it be reached, and how far** (004a189c, 0062d696, the areas): attack and
   gathering goals, the computer player, which also has its own costs for tiles.
5. **The areas and continents themselves**: the computer player and the map tests
   read them.
6. **The map changed here** (004288a7).

A replacement behind these six can come in without touching the states. Movement
and collision (`EEPM*`) are separate and can be replaced later.

### What must be deterministic

Every machine computes everything (SIMULATION.md), so:

- **Budget in nodes, never in time**, and one fixed order: of requests in the
  queue, of units in a list, of ties in the open list. No order by address
  or by hash.
- Work on several threads is possible if results are handed over at a fixed
  tick, whether or not they were ready before.
- The searches use integers. Movement and pushes are `float`s through the x87,
  in the order of the lists. A port that plays against the original has to
  repeat them bit for bit; one that plays only against itself could go to fixed
  point.
- **Random draws**: `ObstacleDetected` draws at each test. To drop or add
  one changes every later draw of the game.
- With other paths no recorded or network game of the original stays in step. So
  it must be an option of a game, the same for all players, with the original's
  kept for replays, comparisons and playing with the original.
- Saves: waypoints and goals keep their format; anything else must be rebuilt
  after loading, or go in a block of its own.

### What it may cost

The original's 64 nodes a tick were for a computer of 2001; it took below 1 ms
in the worst tick seen, with 43 ticks a second at the default settings. Ten to a hundred times as many
would be nothing today. This alone removes the late answers, the
quick search's wrong starts and most of the partial paths, and is the
smallest step.

### The port's ways

The first steps of it are in the port, each with a switch ([PORT.md](PORT.md#fixes-that-can-be-switched)), so a recording
of the original still finds the original's ways:

- `WaysAreFoundAtOnce`: a tick has 8192 nodes for searches that are done within the request, 4096 at most for one.
  A unit looks first for a way over the tiles to its real goal, past the centres that the graph has put before it, and
  sets out on the whole way. Only when there is none within that does it go as the original does: the graph, the small
  search for the first steps, the queue, which has 1024 nodes a tick. Units in formation keep the places of their
  formation, and a computer player's citizens the graph's way around enemies.
- `WaysAreStraight`: where a way goes over tiles that cost nothing extra, its places are moved onto the straight line, up to
  24 tiles at a time. They stay about a tile apart, as the scripts and 005f0844 count them.
- `WaysAreEstimatedWithDiagonals`: the estimate counts a diagonal step as 14, for the graph and the tiles. It's made
  a 64th larger, so that of equal ways the one that's nearer to its end goes on. The bounded searches keep the original's,
  as their few nodes were chosen for it.
- `WaysKnowNewBuildings`: the graph follows a change in the same tick, up to 16 sectors of it.

- `OrdersAreTakenUpAgain`: a unit that stands still more than 3.5 tiles from where it was sent goes on after one to two seconds,
  and after up to four more tries that bring it no nearer it stays. In the original its order is over then: somebody who stood in
  the way when its way was looked for makes that end early, and the unit takes the end of its way for its goal. An order to stop, or any other, ends it.
  It isn't saved: in a loaded game who waits just then has to be sent again.
- `LargeUnitsPassTheirOwn`: a large unit that didn't get on for three seconds goes through those of its own side for four.
  Enemies hold it up as before. Small units never held each other up.

**Seen** (`tools/ways.py`, which puts units into the largest clearing of random maps; of how many that were sent how many come to within
3.5 tiles of their own places, and the ticks that takes). "Before" has the four fixes above, but not the last two:

| | tanks, before | after | frigates, before | after | battleships, before | after |
| --- | --- | --- | --- | --- | --- | --- |
| each alone among others | 390 of 390, 414 | 390 of 390, 409 | 378 of 403, 379 | 391 of 399, 352 | 239 of 398, 470 | 355 of 395, 503 |
| 12 against 12, through a gap on land | 125 of 144, 763 | 144, 612 | 124 of 144, 548 | 142, 495 | 77 of 144, 754 | 142, 774 |
| 24 with one order, through a gap on land | 142 of 144, 754 | 144, 620 | 130 of 144, 458 | 141, 458 | 75 of 144, 670 | 144, 780 |
| 12 across the way of 12 | 144 of 144, 627 | 144, 592 | 102 of 144, 579 | 132, 515 | 46 of 144, 703 | 139, 850 |
| 12 past 30 that stand | 72 of 72, 524 | 71, 517 | 54 of 72, 815 | 72, 876 | 24 of 72, 747 | 72, 734 |

Men get through all of it with and without them. Games of five computer players take as long as before.
(An earlier count of tanks here had most of them stand in forests, where the test had put them.)

Looked at and left out:

- **One search for a group**: a hundred units with one order all have their whole way two ticks later, so there is no wait to save.
- **Room for large units in the search**: only the middle of a unit has to fit through a gap, and narrow places cost a large one twice as much already.
  What held them up was each other.
- **Less cost beside ships that lie still** (00412fe7 multiplies it): with a limit of 60 for a tile some came sooner and others not at all.

### What would fit

In the order in which it pays:

1. **A larger budget, an estimate that fits (octile), the right test for a
   blocked goal, sectors updated at once.** Same structure, few lines.
2. **Straightening**: move on to the farthest waypoint in a straight free line.
   Drop the centres: use the borders between subsectors (as HPA* does), or only
   the corridor of subsectors, and search the tiles inside it.
3. **Clearance**: for each tile the distance to the next obstacle, for each
   kind of movement. Gives large units their size, at one number per tile.
4. **A flow field for a group** that goes to one place: one search for all, no
   queue for the rest, and it holds when units are pushed off their way. The
   subsector corridor bounds it. Formation slots only at the end.
5. **Not giving up**: a large unit behind a standing one should wait, or ask it to
   move, and try again. This is a small change by itself, and with 3 it removes the worst jam.
6. **Local avoidance** (steering by neighbours' velocities, e.g. ORCA, in fixed
   point) in place of pushes only: units go round each other, and those that stand
   let others by. This changes the most, so last.
7. **Groups**: common speed (the slowest's) as a choice for a plain order as well.

### What the balance may rely on

Guesses, to be tested with players:

- Small units **pass through each other**: a gap hardly holds them up.
  Hard collision would make walls, gates and choke points far stronger, and
  melee units in a crowd weaker.
- Overlapping units mean more of them reach a target, and area damage hits more
  of them.
- Slow units arrive late: mixed armies are weaker than they look. The
  facing order's averaged speed makes slow siege faster than its number says.
- The number of places at a resource, and the ways of the citizens, set the
  income. A change there changes the whole economy.
- A new wall takes effect on the graph after 10 s: enemies run at it first.
- The computer player's timing and wall planner were tuned with these paths.

## Open

- Whether the graph's rebuild is held back for long in a busy game (from the
  code it can be).
- What isn't marked as seen above, with ships, many players, and at buildings and
  resources.
- Whether The Art of Conquest changed any of it.
