# The map

What the ground is in the original (`ee`): its heights, its water, its cliffs,
and what is where. The mesh that is drawn is `lle`'s ([ENGINE.md](ENGINE.md)),
how units move on it is in [PATHFINDING.md](PATHFINDING.md), how it's saved in
[FORMATS.md](FORMATS.md) ("Terrain"), and how a random one is made in
[RANDOMMAP.md](RANDOMMAP.md).

Read in the code, and tested where it says so in `config/ee/equiv.tsv`.

## The classes

| class | what | where |
| --- | --- | --- |
| `RTSTile`, `EETile` | a tile: its height, its kind of terrain, a list of the units on it, how many units of each player see it, and what players remember of units (`EEDoppelganger`) | 0051979c–0051a072, 00513c22, 00516b92–00517579 |
| `RTSMap` | the tiles and the mesh (`GETerrainMesh`), changing heights, finding a tile by a line, areas that are shown | 0051759b–005197dd |
| `EEMap` | textures and colours, cliffs, the water, unit and effect regions | 005112d5–00513c7d |
| `RTSRegionTable` | squares of tiles with lists of units (3 tiles wide) or effects (10) | 005139e8, 00513c7d |

The world has one, `EEWorld::GetMap()`. The map is a rhombus: a rectangle on
its corner in a square of `mSize` tiles. `GetTile` is NULL outside of it. Tiles
and their players' counts are in two arrays in the order of rows
(`mTileArray`, `mSeenBy`), and `mTiles` has a pointer for every place in the
square.

`mMaximumSlope` is 0.408 for every `EEMap` (0082c550), about 1 / sqrt(6); the rules
for water and cliffs count in it, "a step" below. 0051371f gives the mesh one
texture set per row of `dbterrain` and one colour set per row of
`dbterraintype`, when the map is made. So a texture set's number is the row of
`dbterrain`, and the saved `terrain` byte of a tile is both.

## Water, land and coast

There is no flag that says "sea". **Water is where the ground is below 0**, and
three things are derived from the corners' heights, each for its own readers:

| what | where it is | who decides | rule |
| --- | --- | --- | --- |
| the mesh's water byte | `GETMTile::mWaterInfo` | `RTSMap` 00517f1d after a change of height; shores by `GETerrainMesh::ComputeShorelines` | 1 if the lowest corner is below 0, else 0; then bits for the shore's corners |
| the tile's height | `RTSTile::mHeight` | 00517f1d | its lowest corner |
| the kind of terrain | `RTSTile::mTerrainType` | `EETile` 00516e8c | below |

`EETile` 00516e8c is **the one place that makes a tile sea, shore or land** for
the rules. It's given the kind that the texture stands for (`dbterrain`'s
`mField_78`), and:

1. a height of 0 or more: that kind;
2. below -0.75 steps: 1, deep water;
3. else, if fewer than three of its corners are at 0 or above: 10, shallow
   water, the coast;
4. else that kind: a corner alone in the water leaves it land.

It runs for each tile after loading (0051241d), when a tile gets another texture
(00512d13), becomes a cliff (00512fb0) or stops being one (0051357b), and for the
four tiles around a corner whose height changed, if it's under water or was
(0051183b). 00517f1d changes the height and the water byte, not the kind.

The rest that knows about water:

- **Its look.** One row of `dbterrain` is the map's water (`mField_84`): its
  textures, its frame time (`mField_a8`) and how deep the colours go
  (`mField_ac` steps) are set once for the mesh (0051371f). The ground's
  colours: 0051183b gives a corner that comes to lie below 0 one of the
  water's colours by its depth, and one that comes out of it the colours of
  the tile beside it. 00512dfb paints no land colours below one step deep.
- **The mouse.** 00518817 and 005189ac meet the plane z = 0 before the ground
  if they're asked to (`waterToo`), and give the tile under the surface.
- **Seeing across water.** For units whose class has 3 in `mField_34c`, a player
  also sees the tiles in a second radius *that are water*, by the mesh's byte, not
  the kind (005129ce, and 00511b5b when they go; callers 005ea210, 005ef0e4).
- **The kind of map.** Two flags in `mUnknown181730`, saved behind the default
  terrain: 1, islands, and 2, no sea (`GetIsIslands`, `GetIsWithoutSea`).

### Who asks

| asks | what |
| --- | --- |
| the unit class's table +0x5d6, with `mTerrainType` ([PATHFINDING.md](PATHFINDING.md), "What can be entered") | where a unit can go: the path searches, the graph of continents, placing |
| `EEGhostUnit` (005f4a1c and those behind it) | where the picture of a building stands: at height 0 on kinds 1 and 10; it counts the tiles beside it that are none of 1, 9, 10 |
| `EEUGGather` | kind 1 under a resource: for a ship that gathers, any other for a citizen |
| `EEUnit`, `EEComplexUnit` | whether a unit is in the water: kind 1, or 1 and 10 |
| `GETerrainMesh` and the renderer | the mesh's byte: the water's surface and its shores |

### For a terrain of its own beside water

Space, or any other kind that isn't "below 0", needs in this order: a kind of
its own (the classes' array at +0x5d6 has 17 places, and the data uses kinds 0 to 11), a source for it other than the height, as
rule 2 above would overrule a texture that lies low, so 00516e8c is the
place for it; then the water byte, or a
second one, for what is drawn and for seeing across it; and the comparisons with 1
and 10 in the table above, each of which means either "sea" or "not land". The
file's terrain byte can carry it as a row of `dbterrain` with no change of the
format.

## Cliffs

00512fb0 looks at all tiles of a part of the map. A tile whose highest corner is
at least a step high and whose corners differ by 1.5 steps or more is a cliff:
kind 9, which nobody can enter. It and the tiles before it get textures from
the row of `dbcliffterrain` (`mCliffTerrain`): the first if the ground faces
-y, the last for +x, else one by chance, always the same for a place (seed 0, a
pattern of 32 by 32). Then any tile becomes one if three of the four around
its corner look like a cliff or are outside the map. 0051357b does the reverse:
tiles of kind 9 that aren't steep any more get the default terrain.

So a cliff is known by its kind, and the kind comes from the texture when the
map is loaded. The slope itself never blocks anything.

## Changing heights

00518cb8 sets a corner to a height, or none, levels the rectangle by it, and lets the
slope go on outside in rings (005177a0, 005178cb, 005179f9,
00517b09, one for each side) until nothing is too steep. 00518090 sets one corner
by another and a slope, and rounds what comes within 0.01 of 0 to 0. Afterwards
the caller's rectangle is as large as what changed. Then come the normals and the
shores.

## Who sees a tile

Two bytes a player in `RTSTile::mSeenBy`: 0 for a tile he never saw, else one more
than the number of his units that see it, so 1 is under the fog (00519f4f,
00519e26). What he remembers there are doppelgangers ([OBJECTS.md](OBJECTS.md)). 00519022 gives the mesh the counts of the player who's
shown. 00511694 makes room for another number of players and keeps what
there was.

## For the lockstep

00511de6 gives the checksum a square of 64 by 64 tiles each time it's
asked: the tiles' own sum (what is seen, and the IDs of remembered units), and the
corners' heights in thousandths. Then it goes on to the next. At the end of a
row it goes wrong ([BUGS.md](BUGS.md)), so parts of the map are
never compared. The heights are floats and part of the state.
