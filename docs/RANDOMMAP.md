# The random map generator

`Default.dll` (module `rmap`), the plug-in `pamrDefault`: 86 KB of code
behind eleven functions, `EERMPIM...`. How `ee` finds and loads a plug-in is
in [ENGINE.md](ENGINE.md), what calls this one in `EERandomMap`
([OBJECTS.md](OBJECTS.md)).

Everybody in a game makes the map themselves, from the same script, settings
and seed. So a port has to draw the same random numbers in the same order and
round the same way, or players see different maps.

## The interface

One struct, `RandomMap` (`src/common/RandomMap.h`, 0x3d0 bytes), is both the
input and the result. It's inside `ee`'s `EERandomMap`, from its offset 4 on.
It has C++ objects in it (vectors, strings, the two generators), so both sides
need the same library. Every function takes it and returns 0 when all is well.

The object's order, from ee:0066f4a6 and ee:0066b434:

| | function | what it does | decompiled |
| --- | --- | --- | --- |
| 1 | `SetRandomMapValues` 1000c268 | defaults, then the `.rmv` script | no |
| 2 | `GeneratePlayerPositions` 10002438 | the players' positions | yes |
| 3 | `GenerateNeutralPositions` 10002173 | the outer neutrals', then the inner ones' | yes |
| 4 | `CreatePlayerLandWaterMap` 1000149a | who owns which tile, the rest is water | yes |
| 5 | `CreateNeutralLandWaterMap` 10006fbc | nothing: step 4 does the neutrals too | |
| 6 | `CreateFlatMap` 1000115e | the flat parts of the land | yes |
| 7 | `CreateHeightMap` 1000a301 | the heights | yes |
| 8 | `GenerateShallows` 10002c87 | shallow water between lands | yes |
| 9 | `FilterHeightMap` 1000a38a | smooths the heights, if the script says so | yes |
| 10 | `GenerateResources` 10002bc6 | mines, trees, berries, animals, fish, herds | yes |
| 11 | `CreateTrees` 10001b86 | the forests | yes |

Between 9 and 10, `ee` smooths the heights itself, checks the map
(ee:0066b631), paints the terrain and puts the start units down. It tries up
to 11 seeds until a map is valid (ee:0066d402); the next seed is a draw from
the second generator, 2,000,000 at most.

## Random numbers

There are three generators, all `lle`'s `URandom` (`src/lle/URandom.h`):

- the map's **floats**, `RandomMap::random`,
- the map's **integers**, `RandomMap::randomIntegers`,
- the **fractal's** own, made for each fractal.

All three start from the map's seed (ee:0066dc35), so they give the same
series; what differs is how far each has got. The draws of the steps we have:

**Clumps** (`EEClumps`) are what land, flat parts and forests are made of. A
clump starts at a center and gets a tile at a time:

1. *integer*: which tile of the border to grow from.
2. *integer*, 0 to 3: the side to try first (y + 1, x + 1, y - 1, x - 1). The
   others follow in that order until one is available. If none is, the tile
   leaves the border.

When the clump has its size, the next one's center is looked for from its
edge. *Float*, once per try: the angle, off the last direction by up to half a
turn times the chaos. From there it goes straight on along the greater axis to
the first free tile. If that finds nothing: *float*, once per try, a wholly
random direction. One such direction is drawn for the first clump as well.

Asking whether a tile is available draws numbers too, so the number of
questions and their order count:

- land, when `WaterBorder` is over 0 and the tile is free: *float*, how much of
  the border to keep to the map's edge (0.75 to 1),
- then, on maps with rivers (`EEIslandClumps`): *integer*, the river's width
  here, from 3/4 of it to all.

**Steps 2 and 3** put points in a ring: for each point a *float*, the distance
from the center, and a *float*, the angle. Then the points push each other
apart, one step at a time, until the least distance comes near what random
points reach on average; that search draws whole sets of points again
(`FUN_1000ae2c`, `FUN_1000aeb3`), a number of times that depends on the
floats' values. Neutrals keep away from the players too. Which point goes to
which team, the angle within a team and the push away from the center draw
nothing.

**Step 4** starts each area's first clump in the areas' order, then lets all
areas grow a step each in turns until none does. A step is a clump's start or
a tile. **Step 6** does one area after the other. **Step 7** draws from the
fractal's generator, once per tile that isn't flat or on the coast; for water,
when `CoastalToDeeperWaterPercentage` is over 0, first a *float* from the
map's. **Step 8**, for each area with land, if there are to be shallows:
*integer*, one of its tiles. The lines between these draw nothing. **Step 9**
draws nothing.

**Step 10** goes through the seven resource types in order, for each through
the players, then the neutrals; then the ring resources, then the herds.

- A resource: *integer*, a tile of the area (for fish, of the deep water), per
  try, until one is right or `maxLoopCount` tries are over; then the best that
  came up is taken. A tree's kind is one more *integer* once it's placed.
- The order of the neutrals is made at its first use: *integer*, the first
  one, an inner one if there is one; then inner and outer in turn, *float* for
  every neutral that's farther from the last than the best so far. It's a
  global in the plug-in that only step 1 clears, and the place in it goes on
  from one resource to the next.
- A ring resource: per try a *float*, the angle, and a *float*, the distance.
- A herd: for a random one *integer*, which; near a player per try *float*, the
  angle, and *float*, the distance; on a neutral *integer*, the tile. Then for
  each animal *integer*, its tile of those around, and three *floats*: the way
  it looks, x and y within the tile.

**Step 11**, for each area with land and each
of its forests: *integer*, the kind of forest; *float*, the angle to start
from; then per try a *float*, the distance from the land's clump (the angle
goes on by 0.0175, a degree); then the clumps' draws.

In the ring functions (`src/rmap/Points.h`) the distance is drawn before the
angle.

## Rounding

Nearly every float becomes a tile by `fistp`: to the nearest, halves to even,
not C's cut. "Floor" is that, less one if it came out greater. The compiler
keeps values in the FPU's registers where it can, with more bits than a
`float`, so results depend on the processor's precision setting. A port on
SSE gets other bits here and there. We haven't looked at which of them change
a tile.

One place where it shows: `URandom::Generate` returns the seed over 2^31
rounded to a `float`, but where the compiler put it inline, the unrounded
quotient goes on into the next product. The original has both kinds:
unrounded are the distance in `FUN_1000b0fc` (step 2), the ring resources, an
animal's angle and x, and the order of the neutrals. With the processor at 24
bits they are the same. `GenerateUnrounded` in `Rounding.h` is for the first;
at the others our build is inline too, so a port has to use it there.

## Seeds

A game's seed is 32 bits, but only 32768 values are ever used for hosted
games ([BUGS.md](BUGS.md)). Nothing in the generator needs that: `URandom`
works modulo 2^31, so a port can offer 2^31 seeds. The same number gives the
same map as in the original.

## The code

| from | what | ours |
| --- | --- | --- |
| 10001000 | the steps for all areas, positions, shallows | `Areas`, `Positions`, `Shallows` |
| 10006e01 | the exports | |
| 100070fe | `EEClumps` | `Clumps` |
| 1000862b | `EEFlatClumps` | `FlatClumps` |
| 10008996 | `EEIslandClumps` | `IslandClumps` |
| 10008de6 | `EELandClumps` | `LandClumps` |
| 10009836 | `EETreeClumps` | `TreeClumps` |
| 10009fad | `HMUFractal`, the filter | `HeightMap` |
| 1000abde | points spread in a ring | `Points` |
| 1000b672 | the script's parser | |
| 10013340 | questions about tiles | `Tiles` |
| 10013a67 | resources | `Resources` |

Each object starts with copies of seven strings from a header of `lle`'s
(`U2DPoint-X` and so on), which the module doesn't use.

## Checking

`make match MOD=rmap`, and `tools/rmap_test.py [SEEDS]`: it calls the original
DLL's steps 2 to 11 and ours on the same made-up maps, with and without
rivers, neutrals, teams and shallows, and compares after each: every tile and
height, the areas, the resources, the animals, and both generators.
