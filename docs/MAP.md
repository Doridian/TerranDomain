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
| `RTSMiniMap`, `EEMiniMap` | the small map, below | 00513d1d–00516b6d, 005197dd–00519c8d |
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

## The small map

`EEMiniMap` (00513d1d-00516b6d, `DAT_009428a8`) makes the pictures, its base
`RTSMiniMap` (005197dd-00519c8d) has the transformations and the battles.
`EEUIMiniMap` (0065dd92-0065ee58; 0065df8a, 0065e5a6) puts them on the screen and takes the clicks.

There are two pictures:

| | the ground | units and fog |
| --- | --- | --- |
| size | 128 by 128 | 64 by 64 |
| format | 5-6-5 | A4R4G4B4, drawn over the ground |
| filter | linear | none |
| made | the whole at once (00515a8e), later only where the ground changes (00515ac4, in tiles) | a pixel at a time, when a tile is seen or a unit moves |

**Scale** (00514536). The map lies on its corner, so it's turned by 45 degrees
and stands upright, with y mirrored. Its longer playable side times sqrt(2) is
as long as 127 pixels of the ground, or as the units' picture less one. What the
shorter side leaves free is halved into margins, from 4 pixels on. Both ways are
kept as transformations, for clicks. `mPointsWide` and `mPointsHigh` are how many
tiles a pixel of the ground covers, rounded up.

**A pixel of the ground** (00514c21) is the mean of all points of the mesh within
half a pixel of it, or the nearest point if there's none. A point's colour is

    the terrain's colour * the point's own colour * light + (0.103, 0.133, 0.188)

cut at 1. The terrain's colour is `EETerrainTable`'s, from `dbterrain`, by the
tile's texture set; at the far edges the neighbour's. The point's own is the one
the mesh is drawn with. The light is the point's normal times the direction
(0, 1.5, 1), made one long. A point that faces away
counts as black in the mean; a nearest point that does is black without the
addition, too.

**A pixel of units** (005154d9) is the first of these that there is:

1. a unit there that the player sees, in its player's colour. Deposits of
   resources, all of player 0, have their class's (`EEColorTable`, by `mField_334`;
   68 isn't shown).
   Deposits come first in a pixel's list, so a unit doesn't cover them
2. a unit he remembers there, in the player's `mDarkColor`, 0.6 of the colour
3. the fog: black for unexplored, half black for explored, clear where he sees

Airports mark three more pixels, by the way they face. The outline of what the
camera shows (00515611) is the screen's four corners on height 0, with the camera
lowered to -30 degrees at least 5 high, and its sides no longer than the front.

The interface counts in 800 by 600 and stretches to the screen: the ground's
picture is drawn at its size there, the units' at twice its size.

### For the port

- **Other sizes.** The sizes are constants (`kMiniMapWorldSize`, 127 in 00514536), and
  everything else follows from the two transformations. A greater picture has
  pixels with no point of the mesh in them, which then take the nearest point's
  colour: blocks. Interpolate there.
  The units' picture is 64 pixels for any map, so on a map of 200 tiles a pixel is
  over 4 tiles, and small groups hide each other. The port has up to 128 for its greater maps.
- **New terrain.** Nothing here knows water, land or coast: a new kind of
  ground needs only its colour in `dbterrain`. That goes for space, too. But the
  light is added to everything, so black comes out as (0.103, 0.133, 0.188), a dark
  blue. Real black, or stars, needs a rule of its own in 00514c21.

## For the lockstep

00511de6 gives the checksum a square of 64 by 64 tiles each time it's
asked: the tiles' own sum (what is seen, and the IDs of remembered units), and the
corners' heights in thousandths. Then it goes on to the next. At the end of a
row it goes wrong ([BUGS.md](BUGS.md)), so parts of the map are
never compared. In a network game none of it is: the machines compare only the units, the seed and the clock
([SIMULATION.md](SIMULATION.md)). The heights are floats and part of the state.
