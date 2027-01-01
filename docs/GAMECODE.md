# The game's own code

How `src/ee`, the executable's code, is written, and what's in it. The rule
tables came first; the rest should follow the same pattern.
[DECOMPILING.md](DECOMPILING.md) has the compiler and how to compare.

## Ground rules

- **Flags** are `lle`'s: `/O1 /G6 /MD /GR /D_MBCS`, no `/GX`.
- **`lle` is used through its own headers**, `#include "../lle/UString.h"`.
  `LLE_API` is `dllimport` outside `src/lle`, so inline members are compiled
  into `ee` and the rest goes through the import table, as in the original.
  A class that isn't decompiled yet gets a header with what's needed and
  says so (`SEConductor.h`). An import missing from a header is in
  `build/map/lle/classes/`.
- **One file for each original file**, where a path or the order of `.text`
  tells (`config/ee/objects.tsv`). Nearly all the tables are in `Database\`,
  `ee:004cf0e0` to `004d71f3`: classes by name, a file each, a file's static
  initialisers in front of its functions. The path is known for
  `EETerrainColorTable.cpp` and, from asserts, `EEDatabase.h`. The tech tree
  is `Tech Tree\EETechTree.cpp`, and events lie at `005b9d91`.
- **One precompiled header**, `StdAfx.cpp` here (its name is a guess: it is
  what VC6's wizards call it). The first object in `.text`, `ee:00401000` to
  `004013c6`, has nothing but the initialisers of what its headers define: a
  dozen `UString`s that nothing uses, and the pools of `UList`. An object that
  was made with a precompiled header doesn't have those again. For the rest it
  makes no difference: the files match with only the headers they need.
- **Names.** Classes have theirs from RTTI. One without RTTI is
  `Class_<its constructor>`, or named for its table where it's a table's
  (`DbFamily`). Functions are `FUN_<address>` and static members
  `Class::DAT_<address>`, which `make match` finds without a line in
  `symbols.tsv`; only real names need one. The loaders are called `Create` and
  `DeleteAll` because `lle` exports the same code under these names, in
  `UIBackgroundTable` (`lle:10063cf0`, `10063ecd`). That is an analogy, not
  a name found in `ee`; each one's line says so.
- **Globals** of `Empire Earth.cpp`, which makes them, are in `EmpireEarth.h`.

## The tables

`ee:00536364` (`Empire Earth.cpp`, from line 1000) loads them all: it finds each
file by a name from `DbFileNames.h`, gives it to the table's `Create`, and
checks the result. It shows which loader reads which file.

`DbRows.h` has a struct for each table's row and `DbRows.cpp` how the port
reads it, field by field. Both are written by `tools/dat.py rows` from
`config/dat/`, and `make selftest` fails if they're out of date. **To name a
field, change `config/dat/fields.tsv`**, with the evidence, and run it again.
Loaders read through `DbReadRow` (`DbRowReader.h`), or `DbReadRowBytes`
where the original calls the `Read` for `char *` (`FSFile`'s slot 0x60, not
0x64). Matching code reads the struct as it is.

A loader is nearly always this, and copies the row into the table's class:

```
S32 EESoundObject::Create(FSFileSpec &file)
{
    U32 count = 0;
    U32 read = 0;
    S32 result;

    file.Open(kfsaRead);
    result = file.Read(count);
    if (result == keseOK) {
        DAT_008d1f78.resize(count);
        for (U32 i = 0; i < count; i++) {
            DbSoundRow row;
            ...
            result = DbReadRow(file, row, read);
```

Things with media (graphics, sounds, effects, music) count references: the
first loads, others wait while a flag is set, all under a lock of the table's
(`Class_004cfb95`, `EEDatabase.h`).

A checksum is taken over the tech tree alone (`005bbb15`), as part of the
player's (`005568b6`). None is taken over the other tables.

### Testing a loader

Equivalents need a test (`make difftest MOD=ee`; DECOMPILING.md, "Testing
equivalents"), in `tests/ee/`. The table is made up in the test:

```
DIFFTEST(CPBehavior, "FUN_004d070e")
{
    S32 (*load)(FSFileSpec &);
    DbCPBehaviorRow *rows;
    t.Function(load);
    t.Find("DAT_008cfa80", rows);           // this side's
    while (t.Case(300)) {
        TableFile file(t, "behavior.dat");  // tests/ee/TableFile.h
        U32 count = t.Random(0, 20);
        file.Add(count);
        for (U32 i = 0; i < count; i++) {
            DbCPBehaviorRow row;
            RandomRow(t, row);              // then the fields that matter
            row.index = t.Random(-2, kCPBehaviorCount - 1);
            file.Add(&row, sizeof(row));
        }
        t.Put(load(file.Spec()));
        t.Put(rows, kCPBehaviorCount * sizeof(*rows));
    }
}
```

- Set each float field with `t.RandomFloat()`: random bits can be a signalling
  NaN, which changes when it's copied.
- `DeleteAll` at the end of a case, if `Create` doesn't empty the table first.
- No files that end within a row: the rest of the row is what was on the stack.
- Pointers aren't `Put`, but their place in a table is. `Tables.cpp` has graphics
  that count as loaded, for a class that takes references.
- Then `make difftest MOD=ee PROVE=1 V=1 NAME=FUN_004d070e`, and look at what
  lived.

### Not written yet

They need classes that nobody has decompiled:

| what | where |
| --- | --- |
| loading the media | graphics `004d29bc`, `004d1ad4`, `004d2ed8`, `004d2f81`, `004d33c5`; terrain `004d579a`, `004d586f`, `004d5a54`, `004d5acb`; terrain colours `004d50bb`; buttons `004cfe6b`, `004cff8b`, `004d016b`, `004d036e`; model points `004d3c73`, `004d4d8e` |
| rules on units and players | unit behaviour `004d6b5b`, family lookup `004d5f2c` |

## The messages

`EEMessage.cpp` has the game's 104 messages: constructors, wire format, factory, and what lets
an order through ([NETWORK.md](NETWORK.md) has the table). Of their `Execute`s it has those
about the game, the players, the selection and groups; ten are only declared in `EEMessages.h` and wait
for the user interface, the camera or the server (among them cheats, chat and the zoom).
`EEGameOptions.cpp` has the lobby's settings. `EEWorld.h`, `EEServer.h`, `EEClient.h`,
`EEUserInterface.h` and a few more say at the top that they have only what others need.

- An empty destructor has to be written out where the class has a deleting destructor of its
  own that sets the vtable, and left out where it hasn't.
- A constructor that's written with an initializer list sets the vtable after the members, one that
  assigns in its body before them.
- `tools/overrides.py` finds a class's virtual functions by its vtable, so they need no line
  in `symbols.tsv`.

**An order to the selection** makes its groups in `Execute`, one for each `EEActiveGroupKind`
that has units: `new EEActiveGroup`, 005dd18b takes the units of that kind, 005dee09 leaves out who
can't move, 005dd436 sets the goal, 005dd463 deals it out to the units. A unit that the order isn't for
goes into a second group that just walks there (005de545, 005de859, 005deb70, 005dee6a). One unit,
drawn at random, answers: that uses the simulation's random numbers.

**005dd463 deals the order out.** The group's `mUnknown6c` is the state that the units' scripts are to
enter, and says which goal it is. Each unit gets a copy of its own (0060a9cf). It replaces the goals
of queue 0, or goes to their end if the order is queued (`mUnknownb5`) and the unit has something to
do. Aircraft in an airport get it in queue 1 too, for after the start; an airport gets it in 1 to 3, one
for each kind of aircraft. A priest or doctor that can do nothing with the target gets another order,
such as to walk there.

**A walk goes to a place each** (005db641): the group's formation makes the places around the target.
From far away (further than the group is wide, and not from around it) units and places are both
sorted across the way there, with a tenth of the distance along it added, and the first unit gets the
first place, so that few cross. From near, the slowest unit first takes the free place that's nearest
to it, then the next. Aircraft in an airport are handled before, without a place. When unloading, only
those with passengers get the order to; the others just walk.

## Formations

Eight, by `EEFormationKind` (the factory is `004d7cfc`), chosen by the buttons 236 to 243 of the main form. All of it is
written: `EEFormation.cpp`, `EEF*.cpp`, `EEUIEFormationChange.cpp`; `tests/ee/Formations.cpp` compares the places.

| number | class | shape |
| --- | --- | --- |
| 0 | `EEFShortLine` | rows of 5 |
| 1 | `EEFLongLine` | rows of 10 |
| 2 | `EEFLooseLine` | rows of 5, twice as far apart |
| 3 | `EEFStaggeredLine` | rows of 5, 1.5 as far apart, each second one 0.75 to the side |
| 4 | `EEFDeepWedge` | a wedge of 45 degrees |
| 5 | `EEFShallowWedge` | a wedge of 80 degrees |
| 6, 7 | `EEFInwardCircle`, `EEFOutwardCircle` | one circle, everybody looks in or out |

**The places** (virtual, `004d7235`) come from the number of units and the **largest** collision sphere among them: that is
the unit of length, for all of them. So one ship or siege engine in a group moves everybody apart.

- **Lines**: from the middle of a row to its sides (the middle first, then left and right in turns); rows go back from
  the point that was clicked, and after each 5 rows one is left out. The stagger is in
  the map's units, not in those of the largest unit, so large units hardly stand staggered.
- **Wedges**: the point first, then one left and one right behind it, for 21 units; the next 21 make another wedge behind it.
- **Circles**: as long as a line of all of them with the short line's distances, and at least 0.5 in radius. One unit alone
  stands in the middle.

**Which unit gets which place** doesn't belong to the formation: `005db641` does that when the order comes ("A walk goes to a place
each", above), by the way there or by distance. Neither knows a unit's kind: archers stand in front as often as behind. `EEGroup` keeps the formation
(`EEGroup::FUN_005f707b`), short lines at first, and gives it to the `EEActiveGroup` of each order. It is saved with the group.

**A change** (`005c6146`) goes to the player's own copy of the selection at once, and to all by
`EEMChangeFormation`, for the group saved under a number, too. It is for the next order, nobody moves by it. The button that
opens the row takes the look of the chosen one.

**On the way** there is no formation: each unit has its place at each corner of the group's way, and goes there alone
(docs/PATHFINDING.md, "Groups"). Nobody waits, and a common speed is only set when the order has a facing.

**What a better one could do**, with the places and the order of the units as the only two things to change:

- places by each unit's own size, row by row
- strong and short-ranged units in front, those that shoot behind, the weak and the healers inside: by the class's numbers, in
  `005db641`'s sorting
- places that aren't on the same area, or in a building, moved before they are given out (they aren't tested now)
- waiting for the last at the corners of the way, and one speed for those who walk in formation

In a game with others all of that has to be the same on every machine: it is the simulation's.

## Units, players and the world

A class has a header, whether or not its code is written: all its fields with
their types, its virtual functions in the vtable's order, and its size checked
(`ASSERT_SIZE`). **Include it; don't declare a part of it again.** Headers that
say "it isn't decompiled yet: this is only what units need of it" are only
the part that was needed: who writes the class completes the header.

| header | what |
| --- | --- |
| `RTSUnit.h` | the engine's part of a unit: list, id, tile, player. Written |
| `EEUnit.h` | every unit; all there is of a tree or a rock. Written |
| `EEComplexUnit.h` | the rest of the units: 0x348 bytes, all fields. Written, in two objects as the original has them: `EEComplexUnitSave.cpp` (our name; loads and saves) and `EEComplexUnit.cpp` |
| `EEUnitClass.h`, `EEUC*.h` | what `dbobjects` says of a kind of unit, and a subclass with the behaviour of each class type. `EEUnit::mClass` |
| `EEUnitClassUpgrade.h`, `EEUnitClassImprovement.h` | the same numbers as one player has them, with upgrades. `EEUnit::mUpgrade`. Written |
| `RTSPlayer.h`, `EEPlayer.h`, `EEHumanPlayer.h` | a player: the engine's part, the game's, and one that a person plays. Written |
| `EEComputerPlayer.h`, `EECPResourceCenter.h`, `EECPCivilizationManager.h`, `EECPResourceManager.h`, `EECPBuildManager.h`, `EECPUnitManager.h`, `EECPUMGatherUnitsScreenBase.h` | a computer player, its resource areas and the managers of its towns, of what it gathers, builds and trains, and the ways to count its units ([COMPUTERPLAYER.md](COMPUTERPLAYER.md)). Written; the other `EECP*.h` and `EECPUnitManager.h`, the units, are parts |
| `UnitClassRows.h` | the rows of `dbobjects` that the code knows by number |
| `EEPlayerStatistics.h`, `EEPPlayerEventList.h` | what a player has done, for the charts, and what happened to him, for the small map. Written |
| `EEGroup.h`, `EESelectedGroup.h`, `EESavedGroup.h`, `EEActiveGroup.h` | groups of units: what a player has selected, what he saved under a number, and those with an order. Written |
| `EEGroupPathRequest.h`, `EEFormation.h`, `EEF*.h` | a group's way, and its formation. Written |
| `EEPathManager`, `EEPathManagerNode.h`, `EEAIAStar*`, `EEAIPathGoalModifiers` | how units find their way ([PATHFINDING.md](PATHFINDING.md)): the queues and what comes in and out of them, one search as a template over its storage and goal (tiles, a box of tiles, the graph), and what makes a step dearer. Written |
| `EEAIContinentManager`, `EEAIArea` and what derives from it, `EEAIPathSector`, `EEAIPathSubSector` | what the map is divided into, and the graph that ways are looked for in: how it's built from the terrain and the buildings, and changed with them ([PATHFINDING.md](PATHFINDING.md)). Written but for 00426abd |
| `EEHerd.h`, `EEAnimal.h` | the animals: herds, below, and the rows of `dbanimals`. `EEHerd` is written |
| `EEPPatrolGroup.h` | the flags of a patrol. Written |
| `EEPhysicsModel.h`, `EEPM*.h` | how units move: one model for each kind (land, hovercraft, ships, submarines, sea animals, aircraft, birds, helicopters, buildings, shots, missiles), picked by the class. Written. `EEWorld`'s tick calls it for each unit: a step (0054d7ae), an attacker's (0054da82), a dying one's (0054ddff) or a standing one's (0054de35), then the collisions ([PATHFINDING.md](PATHFINDING.md)). `tests/ee/Motion.cpp` runs them on random units |
| `EEUnitGoal.h`, `EEUG*.h`, `EEGoalQueueContainer.h` | what a unit is to do: below. Written |
| `EEAreaEffect.h`, `EEAE*.h`, `EEAEManager.h`, `EEUnitAreaEffectList.h` | what a unit gives to those around it (healing, morale, economy, cloaking, immunity): below. Written |
| `EECalamity.h`, `EECalamityClass.h`, `EECC*.h`, `EECalamityManager.h`, `EEContagion*.h`, `EEPCalamityHelper.h` | calamities: below. Written |
| `RTSWorld.h`, `EEWorld.h` | players, map, effects. One object, `EEWorld::DAT_00918300`. Written. 0052f853 sums up the game at its end: the score of each player, for economy, epoch, military and society. What a computer player has gathered is made up there, from 0.5 to 1.5 of the best person's, and so is how much it explored |
| `RTSPhysics.h`, `EEPhysics.h` | the thread that plays the ticks ([SIMULATION.md](SIMULATION.md)). Written |
| `EETeam.h`, `EEGameState.h` | players allied for good and what they win by; a game to start, new or loaded, before the world has it (below). Written |
| `EEUnitAction.h`, `EEUnitTrigger.h`, `UnitAIWords.h` | what a unit does by itself: its script's states, their triggers, and the reader of the `.tai` files ([UNITAI.md](UNITAI.md)). Written |
| `EEDoppelganger.h`, `EEComplexDoppelganger.h`, `EEDoppelgangerManager.h` | what players still see of units under the fog ([OBJECTS.md](OBJECTS.md), "Doppelgangers"). Written |
| `EEGhostUnit.h` | the picture of a building that a player is placing. Written |
| `EEEvent.h` | events: what a technology does, a list of effects each (`EEEffectType`). Most change a number of a class for one player (`EEEffectAttribute`), and with it his units'. Written |
| `EEMiniMap.h`, `RTSMiniMap.h` | the small map ([MAP.md](MAP.md)). Written, but not `EEUIMiniMap`, which draws it |
| `RTSGraphics.h`, `EEGraphics.h`, `RTSRenderObject.h`, `EERenderObject.h`, `EERO*.h`, `EECameraControl.h`, `RTSMouse.h`, `EEUnitPicker.h` | the thread that draws, what a frame is made of, the camera, the mouse and what is under it ([GRAPHICS.md](GRAPHICS.md)). Written in part |
| `RTSMap.h`, `EEMap.h`, `RTSTile.h`, `EETile.h`, `RTSRegionTable.h` | the map, its tiles with the units on them, and squares of tiles ([MAP.md](MAP.md)). Written |

### What a unit is to do

A goal, `EEUG<what>`, is an order with all it needs: target, place, who does it. A unit has
queues of them (`EEComplexUnit::mGoalQueues`), and `mCurrentGoal` is the first of the one in
use. The goal doesn't act by itself. The unit's script ([UNITAI.md](UNITAI.md)) does, and calls three of its functions:

- `FUN_0060ab08`, what a new state does (`kStateGatherResource` ...), a `switch` that
  passes what it doesn't know to the base;
- `FUN_0062871e`, whether a trigger is true (`kTriggerResourceInRange` ...), the same way;
- `FUN_0060d7a5`, a tick of the work itself: gathering, building.

Ids of states and triggers are in `UnitAIWords.h`. Others every goal has: `FUN_0060a9cf` a
copy, `FUN_006283f8` where to go for it, `FUN_0060b931` a unit was replaced by another (an
upgrade), `FUN_006285c3`, `FUN_0060b3ee` and `FUN_006286af` load, find the units by their ids afterwards, and save,
`FUN_0060aa2a` its part of the checksum, `FUN_0060aa52` and `FUN_0060aaa1` texts for the
debug view. A goal holds a reference to each unit it names.

`EEUGLoadGarrison` and `EEUGLoadTransport` derive from `EEUGLoadContainer`, the others from
`EEUnitGoal`. Not written: `EEUGExplore`'s search for its next tile (`0060eda9`), which needs
the path finder's classes. The messages that give goals mostly make an
`EEActiveGroup` of the selected units first.

`tests/ee/Goals.cpp` tests those that don't match. **To test a function whose callees aren't
written**, `Replace` puts a jump at the callee's address to one of ours that notes its
arguments and answers at random: both sides call it, so what's compared is the function
alone and the order of its calls.

`ee:00918300` to `00918eb0` is one object, the `EEWorld`. So an address in it,
`009183bc` or `00918e84`, isn't a variable but a member: `mMap`, `mOwnPlayer`.
The same goes for `EEAIContinentManager` at `00917bc8` and
`EEDoppelgangerManager` at `00913b60`.

**Virtual functions.** Without a real name, one is called `FUN_<address of one
implementation>`, the same in every class that overrides it, whatever their own
addresses are; `Slot<offset in the vtable>` if all of them are shared with other
functions. `tools/overrides.py` finds each class's own through
`config/ee/classes.tsv`, for `make match`, the hook and the tests, and so
destructors and a class's only constructor: they need no line in `symbols.tsv`.
A class derived without a destructor of its own still needs
`virtual ~X() {}` if the original stores its vtable there.

**A field's name** comes from what the original calls it, else it is
`mUnknown<offset>` (`mField_<offset>` in units is a field of the row, at the row's offset), with what we know in the comment beside it:

- a value from `dbobjects` has the row's name (`mHitPoints`, `mField_1d4`): name
  it in `config/dat/fields.tsv` first;
- `EEComplexUnit`'s dump for games out of sync, `005eb579`, prints most fields
  with a label (`Coll Resolut Cnt`), and those of the upgrade;
- a debug message or an assertion near the only place that sets it.

Then rename it in the header and everywhere, and say in the comment where
the name is from. What a save writes, and in which order (`005e6c29`,
[FORMATS.md](FORMATS.md)), gives types.

### Searches over units

`00628fd6` to `0063a412` is one file of free functions about units, about 140 of
them, which everything else calls (`src/ee/UnitFunctions.h` lists them; what one
of them is called in the original, only `EEUUGetIsUnitClassTargetable` tells).
The library's sorts and trees for them follow, to `0063de5a`. They
are the unit classes' tools: a class's script says what a unit is to do ("What a
unit is to do", above), and these say to whom, where and whether.

They look for units in four ways:

| How | Who does it so |
| --- | --- |
| From one unit both ways along the list of all units, which is sorted from west to east (`RTSUnit::mLink`), until the difference in x alone is too much | whether an enemy is in sight (`0062f730`), who attacks this one or gathers from it (`0062fe01`), who waits for a resource (`00630e9c`) |
| Through regions of 3 by 3 tiles, `EEMap::mUnitRegions` | all within a radius (`00635f39`, `00636262`), the search for a target |
| Through the lists of the tiles themselves | what stands on some tiles (`0063646b`, `0063665f`), what is in the way of a building (`00629759`, `006297c1`) |
| Through all of a player's units, or everybody's, with a functor (`EEUUUnitFunctor`, `00630944`, `00630913`) | the technologies that change the hit points of units that exist (`EEHitPointUpgrader`), and what `EEPlayer` does to all of its own |

The other functors are what the caller of a search may say no with:
`EEFOLocationScreenBase` to a tile (`00633277` tries so many at random),
`EEFOFindNewTargetScreenBase` to a unit. Of the first there is one for a continent
and an area for ways, of the second one for what is nearer than the old target
and one for what is near it.

What of it a player sees:

- **Whom a unit attacks by itself.** `EEUnitClass::FUN_0061ac11` asks `0062ebd2`
  for a target around the unit's tile, or `0062ebee` around the place that it
  guards. Those that can't attack never look, and neither does one in whose
  regions around it no other player has anything (`EEInfluenceTable`). The square
  they look in is as large as the greater of the unit's range and its line of sight.
  Which of those in it is taken is the next section.
- **What can be attacked at all**: `00631b64` says whether the player sees a
  unit, by the tiles under it, any one of them for a building; one that hides is seen only by
  who isn't its enemy. `EEUUGetIsUnitClassTargetable` rules out projectiles, and
  seven classes by their numbers; `006319bc` leaves two more to buildings and the
  computer player.
- **Where a shot goes.** `0062c963` aims at where the target will be: the way
  that it has left at its speed, against the projectile's. `0062cbb3` finds the
  angle for a projectile that falls; there are two, and the higher is taken by
  classes that shoot high (`mShootsHigh`), and by others only in one animation.
- **What a citizen brings**: `0062f4d3`. Up to its limit, each unit in a settlement or
  town centre adds a share to wood, stone, gold and iron that was
  gathered less than about four and a half tiles away (the square is 20), and
  those in a granary to the food of farms. What is over a settlement's limit counts
  by the town centre's, and the rest by the capitol's.
- **Whether a building may stand somewhere**: `0062e5d2` says of each unit there
  that it's in nobody's way (0), will move (1) or is in the way (2), and
  `0062e940` asks for every tile.
- **Who builds a wall**: `00629859` gives the first of the group one end and the
  last the other, and spreads the others between. Then the outer two go on inwards
  and the others to and fro around their places, until every part has somebody.
- **A unit that becomes another** (`0062f192`, for upgrades) keeps its share of the hit points, at least 1, its orders and its place
  in the saved groups.

### How a unit finds, keeps and changes its target

The same for the player's units and the computer's; what the computer's generals order comes on
top of it. All of it is in `src/ee/TargetSearch.cpp`, `WhereToStand.cpp` and `LineOfFire.cpp`.

**The search** (`0062e99d`, `0062ea64`). `0063969a` takes the 3 by 3 regions around the unit
first and only goes to the ones further out if nothing there was good enough. The order of the
regions is shuffled with the game's random numbers. For aircraft, `00639d7d` sorts all by
distance first. `006399ca` then looks at each unit: it leaves out

- its own, allies, the dead, nature's (but for `0062d611`) and walls;
- what is further away than both its range and its line of sight, isn't seen, or hides;
- those that it has lately found it can't reach (`005ec9bb`);
- those that it would do no damage, that are inside its shortest range, or that have a wall
  between (`00637f5a`), unless it shoots high;
- those that no way leads to (`0062d696`; they are then marked as unreachable by `005e8651`).

A unit that can't move and shoots as far as it sees only takes what is in reach.

**The points.** The others get some by a row of `dbaiunittargeting`: row 0 is for aircraft, 1
for what sees at least as far as it shoots, 2 for what shoots further than it sees.

| Field of the row | For |
| --- | --- |
| +6c | the other attacks this very unit |
| +74 | it's in range already |
| +78 | it's slower than this one |
| +7c | its attack is weaker |
| +84 | a factor for the damage that this one's ammunition does to its class (`004d5f2c`) |
| +88 | divided by the distance squared |
| +8c | it doesn't move |
| +80 | not points but a class: one of it is taken at once |
| +9c | so many points are enough: the search ends |

The first of several with the same points wins. What isn't asked: how many hit points the target
has left, how many others shoot at it already, or whether it could be killed with one more shot.
Nor does the search remember what the unit's neighbours chose.

**Where it goes to fire** (`0062cf6a`): the tile from which the target is in range, for aircraft
their own way (`00631935`, `00632cf4`). If there is none, `0062cd76` gives the target up: for a
wall or gate it takes another part, for others what stands within two tiles of the old target (a
square of 25 with `EEFOFindNewTargetNearOldTarget`; one tile for walls). `00630013` takes the
**first** that will do. It computes how far each is, and doesn't use it.

**Where a better choice would go in**, from the smallest change to the largest:

1. the numbers of `dbaiunittargeting`, without any code: they decide between near and weak;
2. the points in `006399ca`: hit points left and how many have it as their target already would
   stop units from all shooting at one that is as good as dead. It is called for one unit at a
   time, with all that it needs;
3. `00630013`: the best instead of the first;
4. `0062ebee`: how large the square is, and how often it is asked (docs/BUGS.md, `005f0fe9`:
   idle units look round every tick, which costs time that a better search could have).

Each changes the simulation, so every player of a network game needs the same, and the
recordings of the original no longer fit (docs/REPLAY.md). The random numbers that `0063969a`
takes for its order are the simulation's, too.

**Ways.** `0062d696` searches one from tile to tile, in a rectangle around both, with at most 35
steps; what it finds no way to in that is unreachable for a while. The computer's attacking
groups (`EECPAttackSubGroupUnit`) first ask `0062a522`, which goes through the graph of the path
finding, by at most 10 regions, or 25 to what is more than 64 away. For transports and gatherers
`00635924` looks for a way in a rectangle around both ends, by half its longer side larger, and
gives how far the ends are apart, not how long the way is. A ship's way is smoothed by
`006291a0`: points in empty water are left out, at most three in a row.

**Units that fire without a pause** (docs/BUGS.md): nothing in this file reads a time, a rate or
a range from text. They are fields of the unit's upgrade and of rows of binary tables, and the
comparisons have no unit that a setting of Windows could change.

### Walls

`00629ddb` builds one from one point to another: the tiles between (`006357bf`), with those that
join walls that are there (`00631d51`), then for each a piece (`00636cdc`) by the direction to
its neighbours and the slope: a post at corners, ends and steps. Parts that exist are turned to
fit. `0062e73b` then gives posts to long rows. A player who runs out of money gets the first
part of the wall. `0063379d` finds tiles between two for other uses, by the known drawing of
lines from both ends.

### Area effects

`EEAEManager` has the rows of `dbareaeffect` as `EEAreaEffectTemplate`s and makes an
`EEAreaEffect` of one for a unit. `mActive` has all that are going on. Every other second of
game time (00663dbd) each of them finds the units in its circle again and tells them; a unit
keeps what it stands in in its `EEUnitAreaEffectList` (`mUnknowne4`), which asks each effect of a
kind for the value it changes, and takes the strongest. 0055c00e has all of a player's units
look again, when a building of class 37 comes or goes.

What counts in the simulation is the value, the kind and the reach. The graphic effect at a unit
(006648cc) and the media that are referenced (00663cd4, 006649a0) are only drawn.

### Herds

An `EEHerd` is a set of animals of one kind (`mUnknowna4`, a row of `dbanimals`) that belong to
one player, mostly the world. It is an `EEAIArea`: its tiles are those its animals stand on, and
`mRange` is where they wander, the tiles' bounds and up to `field_ac` more on each side. An animal
joins (0049c882) if the herd is empty, or if it is of the kind, on the same continent, within
`field_cc` tiles of the hull, and the herd isn't full (0049efdb).

0049e158 is a tick, about every second of game time (every two while it stalks). `mUnknownc4` is
the state; the names are ours:

| state | what | goes on to |
| --- | --- | --- |
| 0 wanders (0049f5ef) | an idle animal whose time has come goes to a random tile, its young to tiles next to that (0049d5f7); one may be born (0049eb14) | 2, if the row's `field_b9` says that they hunt and there's prey (0049e022); 7 or 9 for the kinds 11 and 10, with a chance of 0.45 |
| 2 stalks (0049fc11) | the herd stands in a circle around its prey, and forms it again when the prey moves (0049f0c3) | 3 when `mNextHunt` has come, 0 without prey |
| 3 hunts (0049f4fb) | each animal that has nothing to do attacks | 0 when the prey is dead |
| 4 (0049f4f3) | nothing; nothing in the class sets it | |
| 7 sits around a ship (0049f333), 9 flies around one (0049f405) | birds; [BUGS.md](BUGS.md) for how both end | 0 |
| 10 leaves (0049f83d) | each animal goes to a place off the map, by a corner of a square around a tile outside | 11 when all are gone |

Who is attacked (0049ca4a) flees; a kind with `field_b9` hits back instead in a quarter of the
cases, if it can hurt the attacker. The leader (0049d43e) is the animal with the most hit points.
A birth has a parent: with a chance of 0.065 one that has one or two young, else a grown one that has
none, or failing that any that has at most two. So none has more than three.

All of it is simulation: every random number is `gPhysicsThread`'s, in the order of the code. Only
`mGraphics` is for drawing. `tests/ee/Herds.cpp` runs the functions that don't match byte for byte.

### Calamities

`EECalamityManager::Instance()` has the kinds, `EECalamityClass`, a row of `dbcalamity` each, and
those that are going on, `EECalamity`: plain data, whose placeholders each kind uses as it likes.
An order (`EEUGCastCalamity`) or a trigger starts one: without a target (004a8df4), on a tile
(004a8e46) or on a unit (004a8f05). The kind's virtual functions do the rest: Slot04 begins it,
Slot38 is a tick and gives 7 when it's over, Slot08 ends it.

| kind | `class_type` | what |
| --- | --- | --- |
| `EECCEarthquake` | 3 | buildings in a circle that grows |
| `EECCHurricane` | 4 | a unit that wanders and hurts those near it |
| `EECCPlague` | 7 | spreads from unit to unit |
| `EECCLeprosy` | 8 | hurts units, doesn't spread |
| `EECCVolcano` | 9 | a building that throws rocks; who stands there is moved away |
| `EECCFire` | 10 | on buildings and ships, spreads |
| `EECCMorale` | 13 | a unit takes more damage |
| `EECCTimeWarp` | 14 | a unit is gone for a while |
| `EECCTeleport` | 15 | who casts it goes elsewhere |
| `EECCAreaEffect`, `EECCAEExtraDamage` | 16, 17 | hurts the units at a place, or makes them easier to hurt |

What spreads or stays with units is an `EEContagionHelper` of the world's `EEContagionManager`
(`EEWorld::FUN_0052e5ed`): the units that have it, and an `EEContagionFunctor` with the kind's
rules (whom it takes, how far, how probable in a second, what it does in a tick). 004aef93 spreads
it, with a random number of the simulation's for each pair of units.

**Drawn, not counted**: the graphic effects (`mBeginEffect`, `mHitEffect`, ...; `mEffectHandle`
is what to stop), the sounds (`mSound`, `mSound2`), the earthquake's shaking of the camera
(004aa52e). Two things tie them to the simulation, and a new way to draw has to keep them:
several kinds wait for as long as their first graphic effect is (`mField_8c`), and a volcano's
height is that of its effect (`mField_7c`).

`tests/ee/AreaEffects.cpp` and `tests/ee/Calamities.cpp` run them.

### Sets of units

`dbunitset` names sets of classes, which the computer player, the technologies and the scenarios ask about by
number (`EEUnitSetManager`, `src/ee/EEUnitSetManager.cpp`; `FUN_0052bfa4` answers). A row lists families
or classes, and may name a second set that it takes in and a third that it leaves out:

- without families, the classes listed are in it;
- with families, all classes of those are, and the classes listed are the exceptions;
- with neither, every class is;
- what the second set has is in it, too, and what the third has isn't, whatever else is true.

A class that doesn't exist is only in a set that lists nothing, or by way of the second. `tests/ee/UnitSets.cpp` reads
made-up tables and asks for each class.

### Teams and wonders

An `EETeam` is the players who are allied for good, and has one way to win, `EEVCWonder`. The team needs so many
wonders together (`EEWorld::mUnknownb88`), and then holds them for a time, in seconds, that row 34 of `dbworld`
has. The clock is that of the youngest of the wonders that count: they are sorted by age, and only the first ones,
as many as are needed, count (`FUN_0052c3f9`). So one that is lost starts the time anew if there isn't another that is old
enough. The player who gets the credit owns the last of those. `EEUIFMainGame` shows the time, and the computer player
looks at it, too.

### Civilizations

A player's civilization (`Class_0052198c`, in `EEPlayer::mUnknown468`) is a name, a list of **bonuses** and points: those
left and those in all. `EECivilizationManager` (`DAT_00913bd8`) has what there is to buy, from two tables:

- `dbcivilization`: a row for each category (27 in the file, room for 35): its set of unit classes (`dbunitset`), what each
  bonus that one has of it already adds to the price of the next, and for 37 kinds of bonus the amount and the price.
- `dbpremadecivs`: the game's own civilizations: name, checksum, strings. What they consist of is in their `.civ` files.

A bonus is one number, `category * 64 + kind` (`00669a55`). It costs `price * 100 + increase * n` points, rounded, with n bonuses
of its category bought before it (`005219e8`): the order within a category doesn't matter for the sum. Giving one back in the form
brings what the last of its category cost (`0066529f`). How many points there are is an option of the scenario or a number of `dbworld`.

Giving one to a player (`00669ade`) changes his upgrade (`EEUnitClassUpgrade`) of each class of the category's set, by
`00669b64`. Shares are of the class's value in `dbobjects`, not of what the player has by then, so bonuses and upgrades add up.
x is the amount:

| kind | what |
| --- | --- |
| 1 | attack: + x of it, at least 1; nothing for who has none |
| 2 | hit points (`00638c1b`) |
| 3 | reload time: - x of it |
| 4 | each of the six armours: + x of it, rounded, at least 1, so also where there was none |
| 5 | range and line of sight: + x of each, at least 1. The class's units are taken off the map's sight before and put back after |
| 6, 8 | speed, area effect: + x of it |
| 7, 18 | flight time, rate of repair: + x of it, rounded, at least 1 |
| 9 | `mTimes[5]` and `[4]`: - x of each; not for fishing boats (`kClassNavalCitizen`) |
| 10, 11, 12, 13, 14 | `mTimes[0]`, `[2]`, `[6]`, `[1]`, `[3]`: - x |
| 17 | `mTimes[4]`, for fishing boats only |
| 15, 23 | `mUnknown94`, and the factor of the cost (`mUnknown90`): times 1 - x, so two of them multiply |
| 16, 20 | the player's `mUnknowna34` times x; his `mUnknowna3c` + x |
| 19 | `mUnknown84`: + x of the class's `mUnknown428`, at least 1; then what a wonder reaches is worked out anew |
| 21 | the player's limit of population: + x of what it is |
| 22, 24 to 37 | nothing |

Kinds 16, 20 and 21 are the player's, but are given once for each class of the set. After loading, the population's wait until the
player is whole (`00521d1a`, `00521da5`).

**The form** (`CivilizationBuilder.cpp`, `CivilizationForms.cpp`, `EEUIECivilizationBuilderEvents.cpp`) works on an
`EECBEditableCivilization`, which keeps what is new until the player accepts; in the menu on an `EECBCivilizationCreator`,
which writes files only. Its lists are `EECBUIListBox`es, whose lines are strings with the numbers in them.

**Who checks what.** Accepting sends `EEMCivUpgradesRequested` to the host, he looks at it (`00668783`) and sends
`EEMCivUpgradesPurchased` to all, and each machine buys the bonuses one by one (`00521c9c`). By reading, nothing of it tried in a game with others:

| what | custom civilizations allowed | not allowed |
| --- | --- | --- |
| that the player is the sender | no | no |
| name and checksum (`0066987e`) | no | yes, but the checksum is the sum of the name's letters, the number of bonuses and the bonuses: many other lists have the same |
| the price, by the host (`00521a57`) | each bonus for itself against all the points, not the sum | no |
| the price, by every machine (`00521c4b`) | yes: at the first that can't be paid it stops, and the player has those before it | no: the points left can wrap below 0 |
| a bonus twice | no: it is paid twice and counts twice | no |
| that category and kind exist | no: a category that doesn't exist gives nothing and has a price from whatever follows the table | no |

So with them allowed nobody gets more than his points buy, but he can have one bonus many times, which the form
doesn't offer. **Without them one can cheat**: a changed game sends the name of one of the game's civilizations with
any bonuses that have its sum. A port should compare the list itself, take the sender's number, and refuse what comes twice.

A `.civ` file is read by `006685be`. The form (`0066838a`) buys what is in it, without what can't be paid; `00668465`, for the
players of a scenario and the computer's, takes any and sets the points to what it costs.

## Scenarios

`EEScenarioManager` (`EEWorld::mScenarioManager`) has the lists of a scenario:
`EESMTrigger`, `EESMCondition`, `EESMEffect`, `EESMObject` (what the others
mean by an object) and `EESMArea`. They refer to each other by their place in
a list, so whatever moves in one is told to the others (the virtual functions
from 005a2964 to 005a2fd4). What the files hold is in [FORMATS.md](FORMATS.md),
"Triggers". Written: all that runs in a game.

At the start (005a2659) the effects that belong to no trigger are done, and
the clock is set so that the first tick tests the triggers. A tick (005a1ed2):

1. If a line of dialogue waits and nobody is speaking, the next one starts
   (005a45ca); in a cinematic, the next that belongs to it.
2. The step is added to the time played. During a cinematic it is divided by
   the game's speed, so a cinematic always takes as long.
3. Without a person who is still playing, nothing of the following happens.
4. Once 500 ms have gone by, all triggers are tested **in the list's order**
   (005b93b0). None of them does anything yet: a trigger that fires puts its
   effects in the list of those that wait, `mPending`, sorted by when they are
   due (0059fe52).
5. Then the effects that are due are done (005ad29b), the earliest first. In a
   cinematic only those that go on in one. What they change, another trigger's
   state too, is seen by the next test, half a second later.
6. The last chat line is forgotten: a condition has one test to see it.

A trigger is tested only while it's enabled, and in a cinematic only if it's
marked for that (`mUnknown5b`). Its conditions are gone through in order
(005b95aa): "or" after one that holds ends it with success, "and" after one
that doesn't goes on behind the next "or". So "and" binds more tightly. If it
has to hold for some seconds, the time since when it does is kept, and lost as
soon as it doesn't. When it fires it's disabled, unless it repeats. "Or"
between effects makes groups, and a random number of the simulation's picks
one of them; each effect waits for its own delay from now, not from the one
before.

"Any player" in a condition is met by one player, "all players" by each of
them; 005a23f6 makes a list of players of such a code, and says which it was.
"Random" is drawn anew each time, from the simulation's numbers.

A cinematic starts with 005a1cda (the camera and the game's speed are kept,
the selection and the other dialogue go) and is over after 005a18d0, which
also skips it: effects of it that still wait are dropped, **not done**, so
what a scenario needs mustn't be among them. The other effects, and the
times that triggers have to hold, are put off by as long as it took and three
seconds more, and the wonders' by as long as it took.

`tests/ee/Scenarios.cpp` saves and loads scenarios with all of it;
`ScenarioThings.cpp`, `ScenarioRuns.cpp` and `ScenarioEffects.cpp` compare
objects, the tick and the effects with the original, `ScenarioLists.cpp` the lists.

### The editor's lists

Objects, areas, conditions, effects and triggers are five vectors, and what
refers to one of them keeps its **place** in the vector, not its id. So each
change of a list tells the others where everything is now:

- **Sorting by name** (`0059feb8`, `005a00ed`, `005a046b` and the two between)
  makes a map of old places to new ones. Names that are alike keep their order.
- **Moving one up or down** (`005a3c25` to `005a3dc7`, `005a09e2` to `005a0c5d`)
  swaps two places.
- **Deleting** (`005a0cb2` to `005a0ed9`) tells them that the place is gone. The
  first two areas stay.
- **A copy** (`005a0ff9` to `005a1764`) has a new id and a name that says so.

An object, but for the first, has a condition of kind 1 of its own, and the two are
made, copied, moved and deleted together. The lists of names for the forms are
`005a30c7` to `005a37da`.

### What an object finds

005b5cae finds an `EESMObject`'s units. With `mUnknown80` it is a fixed list
of ids; else it is looked for, once, or anew each time with `mUnknown81`.
A unit has to pass all of these, where 0 always means that it isn't asked:

| field | asks |
| --- | --- |
| `mDbObject`, `mType` | the class (005b58a3). A type: 1 to 14 an epoch, 15 to 71 a row of `dbfamily` + 15, 72 to 112 `field_224` of `dbobjects` + 72, from 113 a row of `dbunitset` + 113. Class types 9, 11, 12, 20 and set 0x79 are never meant |
| `mAmongObject` | it's one that another object finds, unless the two mean each other in a circle |
| `mInArea`, `mIsNear` | 1 in the area, or near `mNearObject`; 2 not. Near (`mDistance`): 0 in sight, 1 in range, 2 adjacent |
| `mUnknown78`, `mUnknown5c` | 1 in that state of its script, 2 not; 6001 to 6004 find dead units, too |
| `mUnknown7c`, `mUnknown74`, `mUnknown60` | selected by, seen by these players: 1 yes, 2 no. The editor writes the players for the second into `mUnknown58`, which nothing asks ([BUGS.md](BUGS.md)) |
| `mInRange`, `mProperty` | the property's value is between `mRangeFrom` and `mRangeTo`, perhaps in percent |

More than `mCountTo` are cut down to that many at random; fewer than
`mCountFrom` are none. For a new unit the same fields say where it goes
(005b65a5): 25 random tiles are tried first, then all.

A property is a number, the same for objects and for the effects that change
one. "Set" is whether 005b8823 (a unit's) and 005b80ff (a class's, for one
player, through its upgrade) can.

| property | what (005b6fa0) | set |
| --- | --- | --- |
| 0 | hit points | yes |
| 1; 2 to 6 | amount of the resource; of stone, gold, wood, food, iron only | yes |
| 7 | flight time, seconds | yes |
| 8 | units in it | no |
| 9, 11 | `EEComplexUnit::mUnknown284`, `mUnknown337` (whether it's animated) | yes |
| 10 | ammunition | yes |
| 12 | reload time left | yes |
| 13 | the model's scale | yes |
| 14 | power | yes |
| 15 | time until it has rotted away | yes |
| 16 | `mUnknown340`, how far it's built | yes |
| 17 to 19 | `mUnknowncc[0]` to `[2]` | yes |
| 20 to 25 | armour, by its number | class |
| 26 to 32 | reload time, attack, work rate, flight time, leadership, how many it carries, repair | class |
| 33 to 39 | hit points, carried amount, healing, range, sight, speed * 20, power | class |
| 40, 41 | the upgrade's `mUnknown160`; `mUnknownf8` * 100 | class |
| 42 to 61 | the same as 20 to 39 as they are, not what upgrades added | no |
| 64 to 72 | the class's `field_1b0`, `1ac`, `194`, `1d4`, its least range, `1e9`, `1e8`, `1ea`, `2e3` | no |

62, 63, 73 and 74 have no value.

### What an effect does

005ad29b, by `mKind` and that kind's action. Players come from 005a23f6.

| kind | action | what |
| --- | --- | --- |
| 1 objects | 0 | new units (005acd49), with the object's property if it has one |
| | 1, 2 | stop; let go again (005af0bb) |
| | 3, 4 | kill; take away (005af26f) |
| | 5, 6 | an order on another object's units (005b1f5b); to an area (005b32cb) |
| | 7 | behaviour (005b1826), `mUnknown15c`: 0 explore, 1 stop, 2 and 3 a gate locked open or not, 4 patrol the town's route, 5 to 10 the unit's behaviour - 5 |
| | 8, 12 | change a property (005b1b4c): `mUnknown108` 0 add, 1 take away, 2 set |
| | 9 | give to another player (005acc11) |
| | 10, 11 | name (005ac64e); turn (005aee9a) |
| 2 players | 0, 2 | wins; loses |
| | 1 | the camera (005b007c) |
| | 3 | diplomacy with others |
| | 4 | a number (005ac7f5), below |
| | 5 | a technology or epoch, `mUnknown191`: can be researched, or is obsolete |
| | 6 | civilization points |
| | 7, 8 | the picture fades in; out, in 3 seconds |
| | 9, 10 | sees the whole map; no longer |
| | 11 | a signal on the map, at an area or an object's first unit |
| 3 a trigger | 0 to 3 | enable, disable, fired, not fired |
| 4 text | 0 | play a sound |
| | 1 | add to hints, instructions or history (`mObjectiveList`), or empty it |
| | 2 | a line of dialogue: waits its turn, with a speaker |
| | 3 | a message on the screen |
| 5 world | 0, 1 | the time of day; whether it goes on |
| | 2 | a calamity (0: a random one), on a tile, on units or on nothing |
| | 3 | a graphic effect, on a tile or units; some kinds need two units, from one to the next |
| | 4, 5 | a cinematic starts, with its speed; ends |
| | 6 | the environment |
| 6 computer players | 0 | attack or defend a unit (`mObject124`) or an area (`mArea120`) from now on, or no more (`mUnknown18c`), 005ac03f |
| | 1 | a group of the units and kinds of units of `mObjects` goes there, 005ab8be: units that are there already are taken, else as many as the object says are looked for |
| | 2 | a group of the kind of `mObject124` defends its first town, or the largest continent, 005ab55d |
| | 3 | nothing |
| | 4 | what it does at all, 005b16ef, `mUnknownec` 0 to 7 |
| | 5 | its settings, 005b0581: rows 1 to 123 of `dbcpbehavior` |
| | 6 | its favourites, 005b152a |

A player's numbers (005ac7f5) are set, added to or taken from (0, 1, 2): 0 a
random resource, 1 all of them, 2 stone, 3 gold, 4 wood, 5 food, 6 iron, 8 the
population limit, 10 the computer's difficulty, 11 to 20 the scenario's own
variables, 21 to 30 tribute paid (odd) and received (even) of food, wood,
stone, gold, iron, above that a statistic.

**Orders** (`mUnknown160`): 0 what is usual (attack an enemy, gather, heal,
repair, or go there), 1 patrol, 2 only go, 3 get into a transport, 4 unload
there, 5 garrison, from 7 on calamity number + 6, if it's researched. Units are
dealt out to the targets one after the other. An area "off the map" takes units
off it, and brings them back where they were, a building by the tiles of all
its parts; a unit that isn't on the map comes onto it.

**The camera** goes from one place to another in some seconds. If both are the
same object, and it finds only camera objects (class 359), these are the
points of a way.

**Texts for translators.** 005a21c8 writes a scenario's texts to a file, each
with a label of effect, condition or player and its number; 005a3899 reads it
back, 005a506b checks it and 005a4845 puts the texts in place. 005b4fd5 lists
the sounds and pictures that a scenario needs.

### Which of it the campaign recordings do

| recording | objects | players | text | trigger | world | computer |
| --- | --- | --- | --- | --- | --- | --- |
| british | 0, 1, 4, 6, 10, 12 | 1, 4 | 2 | 0, 1 | 0, 4, 5 | |
| germans | 0, 1, 4 to 8, 10, 12 | 1, 4, 5, 10 | 2, 3 | 0 | 0, 1 | 1, 4, 5, 6 |
| greeks | 1, 3, 5, 8, 10, 12 | 1, 5, 9 | 2 | | 4, 5 | |
| future | 0, 4, 6 to 8, 10 to 12 | 1, 4, 9, 10 | 2 | | 4, 5 | 0, 5 |
| learning | 1, 10 | 1 | 2 | | 4, 5 | |

They ask properties 0, 1, 7 to 9, 16, 17, 38, 49, 51 and 60, set 0, 2, 4, 5, 7
and 17 of units, and 27, 29, 33, 36, 37 and 40 of classes. The orders are
0 and 2, on objects and to areas. Winning, diplomacy, calamities,
graphic effects and all other orders were only in the tests, until `config/ee/replay/effects.tsv`: 308 effects
of all kinds but the sound, and 8 triggers with conditions, put into a random map ([REPLAY.md](REPLAY.md), `triggers`).

Made in the same way, by chance and in numbers, and loaded as saved games: 50 to 150 effects a game, of one kind or of all
mixed, one a second, with the original and with ours. In all of some 100 games ours did the same after every
tick, and where the original crashed, ours did in the same tick ([BUGS.md](BUGS.md): technologies, signals, a setting of 0,
an attack without a target). What they saved at the end is the same, but for the ages of some graphic effects,
which differ between two runs of the original, too. A trigger's condition or effect that isn't the last, with a connective of 0,
makes the game crash while it loads.

Effects of a trigger that isn't one of a cinematic (`EESMTrigger::mUnknown5b`) wait while there is one, and those of a
cinematic that are still to come when it ends never happen (`FUN_005a18d0`). It ends when the picture has
faded, and that takes frames that are drawn.

### The scenario editor

A form of its own (`EEUIFScenarioEditor`, `UIManager`'s form in the place of the main game's) over a
world that stands still. Its sources were three directories: `Scenario Editor` (0055ff5a-005955c3
and 0059a9c4-0059f722) and `Scenario Editor Actions` (005955c3-0059a9c4).

**Pages.** Six buttons (`EEUIFSEMainButton`) switch between groups of controls: the map
(`EEUIFSEMap`), the elevation (`EEUIFSEElevation`), the terrain (`EEUIFSETerrain`), the units
(`EESEUnit`), the players (`EESEPlayerScreen`), and the triggers (`EESETriggerScreen`), and there is one
for the instructions (`EESEInstructions`). Those of the terrain, the elevation and the units each have a
control that covers the view and takes the mouse. All of it is written.

**The map's page** shows the controls of one of three kinds of map: empty, random, or random with the number
that is typed in (`EESEACreateRandomMap`; without one it shows the number it took). The empty one can have an
elevation map, a `.dat` in `Data\Scenarios\Elevation Maps`; the game comes with none.

**The terrain's page** has two tools: one paints the ground that is chosen in the list and what grows on it,
the other clears units away. A ground has a set of colours to go with it, which the second list changes. Choosing
a ground loads it, in the thread below, and lets go of the last.

**The units' page.** A click on a class loads it, and its ghost follows the mouse:

| | |
|---|---|
| left button | puts the ghost down, and the next is there; without a ghost it selects |
| drag, left | a rectangle: selects what is in it |
| double click on a unit | picks it up; the next click puts it down |
| right button | drops the ghost; on a unit, deletes it |
| drag, right | turns what is selected towards the mouse |
| comma, full stop; the arrow | turns the ghost and what is selected, by the button of the mouse to one side or the other |
| Delete, Shift+Delete | deletes the first that is selected, or all |

A wall is two clicks, its ends; a gate goes onto a wall, and the ghost turns green where it can. A unit that is put down on
a building with room for it goes inside. What is aboard the selected one is in a list, with a button to take
one out.

**The players' page** (`EESEPlayerScreen`) has five tabs. Three show a row for each player (`Class_00569046`) and
one above them for all, which a button copies to everybody: what he starts with and his epochs; his name,
civilization, colour, and whether only the computer may play him; and what the computer does for him (`EEComputerPlayer`'s
switches, and its share of citizens). The fourth has two lists of technologies, those he may have and those he
may not (`EESEUITechListBox`), of one kind at a time and sorted by name or by epoch. The last is what the players
are to each other (`Class_005672ac`), a triangle of buttons, and the options of the game. A new number of players is an
action (`EESEAChangeWorldPlayerCount`). Technologies are only made anew when the page closes, for the players
whose epochs or civilization changed.

**The instructions' page** (`EESEInstructions`) has the scenario's texts, and the picture, film and sound that go
with them. "Export" writes all texts of the scenario to a file `NAME.lcl` next to it, for somebody to translate them, and "Import" reads them
back (`EESEIAExport`, `EESEIAImport`, `EEScenarioManager::FUN_005a21c8` and `FUN_005a3899`). It is plain
text: `{Version_1}`, then each text after a line with its name in braces: `{2_History}`, `{7_Effect:NAME}`,
`{3_Condition:NAME}`, `{1_Player Name:NAME}`. The number counts, the name is for the reader; when they don't fit
together, the import says so and asks. The scenario keeps the file's name.

**The triggers' page** (`EESETriggerScreen`) has a list, buttons for a new entry, a copy, deleting, moving up and
down and sorting, a name and a description, and five tabs (`EESETSBaseObject` with 18 virtual functions:
`EESETSTrigger`, `EESETSCondition`, `EESETSEffect`, `EESETSObject`, `EESETSArea`), one for each list of the scenario
manager. What each list always has at its start isn't shown: the areas begin at 2. An area is a rectangle that is drawn on the ground
from corner to corner, or the continent of a tile, or the towns on it (`EESETSArea`).

**The objects' tab** (`EESETSObject`) has two ways to say which units are meant, `EESMObject::mUnknown80`:

- they are selected on the map, by clicks and rectangles as on the units' page (`EESEUICTriggerSelectUnits`), and
  listed by name. The object keeps their ids, so it can't mean a unit that isn't there yet;
- or they are described ("What an object finds"): how many, from and to, five digits each; whose; a type; a class; and
  one of the other objects, among whose units they have to be. A box makes it look again each time it's asked.

For both ways there are six more questions below: in an area, near another object, how much of a property it has, seen by
players, in a state, selected by players. Each box has three states: not asked, yes, no. What a question is
about is only there while it's asked.

What it can't say, though the scenario could:

- of the types, the epochs, families and `field_224` are all there (0 to 112), of the sets of `dbunitset` only those with
  `mUnknown39`. An object with another set shows no type, and loses it when it's written back;
- of the classes, those with `EEUnitClass::mField_318` that aren't of class type 9 or 12, by name;
- 24 of the states (`EEUnitAction::DAT_00941858`);
- of a property the numbers 0 to 74, also those without a value (62, 63, 73, 74).

The tabs of the conditions and effects have all controls that any kind needs, once (`Class_0056e14f`, `Class_00571b93`), and
a class for each kind (`EESETSConditionType`, `EESETSEffectType`), which puts those that it needs in their places, shows
what a condition or an effect has, hides them and writes it back. A kind of effect has again a class for each action,
in the order of its number ("What an effect does"); three more only show the player or the object. A name that starts with
`<` is made by the editor, from the action and what is chosen, and is made anew with each change; a name that was
typed stays. A right click on a list of triggers, areas, objects, conditions or effects goes to that entry.

| action | what can be chosen beside the player or object |
| --- | --- |
| object: attribute, class's attribute | `mUnknown148`: 0 to 19 of a unit, 20 to 41 of the class; how, and the amount, perhaps in percent |
| object: on an object, on an area | an order, or a calamity |
| player: technology | those of `TechData_005bd8cf::mField_f4`, and the epochs. The condition leaves out those that make something, the effect has them |
| player: view | from and to an area or an object, how many seconds, how high; `mUnknown18a` and `mUnknown18b` are two boxes |
| world: graphic effect | those with `EEGraphicEffect::mField_de` |
| computer: settings | the rows of `DbCPBehaviorRow` with `inEditor`, each with up to three numbers and what they may be |
| computer: favourites | one class for the air, one for the land, one for the water, of those with `EEUnitClass::mField_318` |

**Triggers alone.** Two keys of the editor with Ctrl (`EEUIESaveScenarioTriggersOnly`, S, and
`EEUIELoadScenarioTriggersOnly`, L) write the scenario manager to `ScenarioTriggers.scn` in the game's
directory and read it, into any scenario. With it goes `ScenarioTriggers.txt`: every trigger as a sentence,
all conditions, effects, objects and areas that nothing uses, and a warning about triggers that repeat and
have costly effects.

**What limits the editor.** No list has an end that the code sets, only the memory and the scroll bar do. Names of what is
in the lists take 28 characters, a chat line and a sound's file 255, a file's name on the instructions' page 256,
a player's name 50. Numbers are typed without a sign and take 5 or 6 digits, so an effect can take
away only by its own choice of how ("add, take away, set"), and a condition compares with nothing below 0. The
rest is limited by what the lists show, in the tables above and here: what isn't offered can still
be in a scenario, and the game does it.

**What changes the world is an action** (`EESEA*`), posted to the interface's thread like the main
game's: deleting, moving, placing and turning units, walls and gates, painting, a new map, saving.
For each action there would be a way back, `FUN_0056278e`, and the queues of the last 100 actions,
"undo" and "redo" are all there (`EEUserInterface`, 0066226d and 00661984). But in every action
that function is empty: **the original's undo takes an action off the list and changes nothing.** Nor can
anybody use it: the buttons for both (`EEUIFSEUndo`, `EEUIFSERedo`) are made, but never added to the form.

**Painting.** The control (`EEUIFSEPaint`) makes one action when the button goes down. Moving adds a
box of tiles for each tile on the way, as large as the brush, and posts the action again; the action
does the boxes that it hasn't done yet. For the elevation the left button paints the chosen height, from -24 to 40
steps of 0.2041; the right one
takes hold of the ground and draws it up and down along an upright plane through the point.
"Mountains" are four such steps each. How steep the sides get is the brush's: `RTSMap` raises what is around
([MAP.md](MAP.md)).

**Loading.** What the editor needs loaded, a player's technologies of so many epochs, a kind of ground with the
units that grow on it, or a class whose ghost follows the mouse, is loaded by a thread
(`EESELoadThread`), which shows the name of what it's at (`EESEAChangeLoadText`). Whatever has to come
after that is posted through this thread, too, and passed on in turn: testing or leaving, and quick
saves. The thread ends with the message that closes the editor.

**A new map** (`EESEACreateBlankMap`) is flat, or gets its heights from an elevation map
([FORMATS.md](FORMATS.md)): it is turned by 45 degrees and stretched over the diamond, and the
page's four boxes say which number is how high and how deep.

**Quick saves** (`EEAQuickSaveLoad`) go into memory; a scenario's also to the disk, as `EEQuickSave`.
Testing a scenario makes one first, and coming back loads it.

`tests/ee/ScenarioEditor.cpp` compares the painting and the new map with the original's.

### A campaign

A campaign is an archive in `Campaigns\` (`Class_00672a14`): what the author wrote about it as tags, the scenarios, and
`ScenarioList.txt` with their names in the order they are played ([FORMATS.md](FORMATS.md)).

- **The editor** (`EECampaignEditorBehavior`, form 24, `EEUIECE*`) works on one `Class_00672a14`. Saving (`00673ec6`) copies the
  scenarios to files with a prefix (`DAT_00913ab8`), and with them each picture and sound they use that is a file of the
  player's; those from the game's archives aren't packed. It writes the list, packs all of it and deletes the copies.
  A campaign can only be changed where all its scenarios are on the disk, too: the list of the archive is compared
  with `Scenarios\`, and the editor warns once if a scenario isn't any more what was packed. With a password only the
  author and the description are shown until it's typed; that is the editor's doing, anything else reads the archive.
- **What a player has completed** (`Class_00675e7f`) is an archive for each campaign, in `Users\<player>\`. Its name has the
  campaign's and the checksum of the campaign's archive, so a campaign that has been saved again begins from the start. It has
  the number of completed scenarios, and for each its name, the points for the civilization that were left, and the player's
  civilization at its end as a `.civ` file. The player is always `default`: nothing asks for another.
- **From one to the next.** The options of the game have the campaign, the scenario and the checksum (`mField_380`, `mField_394`,
  `mField_3fc`). When the own player has won, `EEPhysics::FUN_00545d2a` reads the file, adds the scenario (or replaces it) and writes it
  again. After the statistics the list of scenarios opens (form 33): of a campaign the completed ones and the next, which is
  chosen; of the learning campaign all. As the next one begins, `EEWorld::FUN_0052e7c8` looks up the scenario before it
  (`00675f8a`) and gives the own player its civilization and points. Nothing else is carried over: no units, no
  resources. A scenario that is played again gets what was so before it, not the latest.
- **A campaign of the game's** has to have the checksum that `00675bfd` knows for its name; of others any will do.

### Saving and loading a game

`EESaveLoad.cpp` (005401a5 to 005416ac; the original's directory is `Persistent`). A scenario is
saved and loaded by the same code. [FORMATS.md](FORMATS.md) has the file, part by part.

**Saving**, `FUN_00540aca`:

1. The file is deleted and made anew, before anything is written. If the saving fails, the old one is gone.
2. The music and the sounds go silent, and the thread sleeps for 642 ms (`FUN_00540bed`).
3. `FUN_0054020b` makes an object for each part, `FUN_005404a1` fills the header.
4. The header is written, then each part: it writes itself into an `FSChunk`, which is compressed
   and written. All of it goes to an `FSMemoryFile` first, and to the disk in one piece.

| part, in the file's order | tag | what it takes from the running game |
| --- | --- | --- |
| `EEPChecksum` | 1 | one checksum of the world and the seed, not verbose |
| `EEPTGeneric<unsigned long>` | 2 | the seed, from the interface's thread |
| `EEPTPRestorable<EEMap>` | 4 | the map |
| `EEPTRestorable<GE3DPoint>` | 3 | where the camera is |
| `EEPTPRestorable<EEScenarioManager>` | 6 | the triggers |
| `EEPTPRestorable<EEEffectManager>` | 10 | the effects |
| `EEPTPRestorable<EEEnvironmentManager>` | 12 | the weather |
| `EEPPlayerHelper` | 5 | how many players there are, how many of them play, who plays here; then each: 0 for a human, 1 for a computer's, 3 for one who is both, which loading refuses, and what he has (`FUN_0055fdc0`) |
| `EEPWorldHelper` | 7 | the teams; wonders to win; time of day; water level (always 0); zoom; unit limit; speed; four switches; the last town and herd; the last lines of the chat; the main form's part |
| `EEPMultiplayerHelper` | 8 | the physics thread's ticks, then eight numbers of the network's |
| `EEPCalamityHelper` | 11 | the calamities |

**Loading**, `FUN_00540a15` and `FUN_00540997`: the file is looked at twice.

1. `FUN_0054139e` reads the header, then only the sizes of the parts. It wants a version that isn't
   newer than its own (0.231; the header refuses one before 0.197), no tag 0, and each of 1 to 7, 10 and
   11 exactly once. 8 and 12 may be missing.
2. `Class_0053db01` reads all of it again into `DAT_00917588`, an `EEGameState`. Nothing of the running
   game is touched so far. `FSPersistentList` makes the object for each part by its tag:
   `FUN_00534b1f` registers one of each class at the start. The parts may come in any order.
3. Only then the running game goes (`EEWorld::FUN_0052d64b`), and `EEWorld::FUN_0052e7c8` takes over what
   was loaded.

Pointers between objects are ids in the file. What has some is in `mUnknown4b0`, and gets
`RepairPointers` once all of it is there.

What a port has to keep to load the original's files:

- the header's order, the parts' tags, their versions and what each writes. `EEPWorldHelper::Load` doesn't
  look at a single result, so a part that is too short passes with whatever the members had;
- the old versions' branches: they are in each class's `Load`, by the file's minor version. The
  original's scenarios need some of them;
- the players' and settings' order in the options, as `EEGameOptions::FUN_0052501a` reads it;
- PKWARE's compression, for reading. A part may be uncompressed, too (`FSChunk`'s rule);
- text as single bytes in the player's code page: a `UWideString` is written as a multibyte string.

All numbers go through `FSFile`'s readers of a fixed width; no struct is copied. The one exception,
`EEPTGeneric`, reads its number as raw bytes, and reads it with a fixed-width reader under `PORT`.

**How it was checked.** The switch `update_saved_games` loads each saved game and saves it again. Three
saved games, each with the original and with the hook: the results are the same byte for byte, but
for the date and the time in the header. The original loads what ours saved and the other way round, and
what they save then is the same again.

### A new game's state

`EEGameState::FUN_0052599b` makes the `EEGameState` that `EEWorld::FUN_0052e7c8` takes over, from the options.

- **A new game** (`mGameType` 0, or 3 for the scenario editor's empty map): player 0 is the world, a human
  called so. Then one for each used slot, in their order. Computer players and observers get the colours that
  no human has, from the first on: the array of them has 16 places and nothing checks an index. An observer
  has no team. Everybody gets the start's resources, 5 numbers, and the same points for a civilization
  (row 76). Those of one team become allies, both ways.
- **The speed** is one of four numbers of the world table: row 81's first and second, then row 82's. Any
  other setting is the second.
- **The map**: made here, too, and for a random map filled by `FUN_0066d402` with the seed of the interface's
  thread. Of an "any" epoch (14) the same seed draws one, up to the last epoch.
- **A file** (2, 4, or a scenario): found, checked by `FUN_0054139e`, read by `Class_0053db01`. A campaign's
  scenario may be in the campaign's own archive, which joins the game's paths first; a saved game of a
  campaign brings that archive back. In a scenario the names from the options go to the places that people
  may have, and a computer player on such a place gets `mUnknownf03`.

### A random map

`EERandomMap` (0066ad51 to 00672884) asks the plug-in for a map and puts it into the game's. The plug-in's half,
with its scripts, is in [RANDOMMAP.md](RANDOMMAP.md); here is what the game does. Every player's machine makes the whole
map itself from the options and the seed, so all of it has to come out the same everywhere.

**Who asks**: `EEGameState::FUN_0052599b` for a new game, and the editor's `EESEACreateRandomMap` for the map's size and
script chosen there. Both make an empty `EEMap` first and hand it to `FUN_0066d402`, with the players that take part (the
world first, observers left out) and the seed of the interface's thread.

**What the options decide**: the size (six, below), the script by its file's name, the players and which of them
are allies, and the starting epoch. Everything else is the script's: land and water, heights, the number of trees and mines, the start
units and walls. The amount of resources in the options is what the players own at the start and has
nothing to do with the map. An "any" epoch (14) gets to the script as 14: which one it is, is drawn after the map.

| size | 0 | 1 | 2 | 3 | 4 | 5 |
| --- | --- | --- | --- | --- | --- | --- |
| playable width and height | 42 | 58 | 75 | 105 | 160 | 220 |
| the generator's width | 84 | 116 | 150 | 210 | 320 | 440 |
| its grids (the next power of 2) | 128 | 128 | 256 | 256 | 512 | 512 |

**The order** (0066f4a6, then 0066b434, with the loading bar moved after each step):

1. The names for the script (0066dc35): units, cliff terrains and textures, without their blanks. A unit's or terrain's number is its
   row, so a changed table changes maps. The three generators get the seed (below).
2. `SetRandomMapValues` reads the script. Then the grids are made (0066e07e) and the two rings that players and neutrals
   are put in: a script's radii times (the map's size less the farthest start unit) / (2 * sqrt 2).
3. Teams (0066c616): each player who isn't in one yet, with all later ones that he isn't an enemy of. Who is allied with whom among
   those isn't looked at.
4. The plug-in: positions, neutrals' positions, land, neutral land. The game lists the water's tiles for the fish
   (0066b369). The plug-in: flat parts, heights, shallows.
5. Heights: the script's filter, if it wants it (0066cc8c). Then 0066cca2: a corner that differs from its eight neighbours' mean by
   more than `HeightMapSmoothness` gets the mean, the map's edge is lifted to sea level, and so are the corners under water of a tile that has
   some above it. The result is written over what is read, so the order counts: by x, then y.
   0066f59d puts them into the mesh: from 0 to 1 into the script's elevations, those from -0.25 to 0 become 0, all times
   the map's greatest slope. A tile is as high as its lowest corner, and has water if that is under 0.
6. **Is it valid?** (0066b631, below). If not, nothing that follows is done.
7. The ground (`PaintTiles`): a fractal says which of the script's regions a tile is in, the region says the terrain, the terrain and
   the height in steps (-10 to 20) the texture. First all land, then all water. Some textures have plants, which
   stand on free tiles by a chance of the texture's.
8. What start units, walls and cliffs will take is marked (0066e482). The plug-in: resources and herds on what is free,
   then forests.
9. Start units and walls (0066b921), then the resources' and trees' units (0066f0d5), each with its ground.

**Randomness.** The seed goes into `URandom` (`random`, floats) and `URandomIntegers` (`randomIntegers`), and into the
fractals. The game's own draws, in this order:

- plants, tile by tile: a float for each free tile whose texture has any; if it's within the chance and the tile isn't at the edge, an
  integer for which;
- start units in a ring: per try a float for the angle and one for the distance, until a tile is free, up to `MaxLoopCount`
  times. If none is, the unit is left out;
- for each tree an integer for the kind, for each herd's animal an integer for the kind and a float for where it looks;
- the next seed, an integer from 0 to 2,000,000.

The edges between textures (`EEMap::FUN_00512fb0`) have a generator of their own, with the same seed. What a port has to keep
beside the order are the roundings ([RANDOMMAP.md](RANDOMMAP.md)), as each float decides about a tile.

**Valid** is a map where every player's start area is dry and all are at least 6 tiles apart. An invalid one is thrown
away and made anew with the next seed, 11 times at most; the last is taken as it is. That has three faults ([BUGS.md](BUGS.md)):
of the start area only the leftmost column is looked at; an invalid map has no textures, resources or units, so
after eleven failures the game begins on a bare one; and nobody is told.

**How fair is it?** All players get the same number of land tiles, flat tiles, forests and mines from the script, start
at about the same distance from the middle, and have the same start units in the same places from their position. Not
looked at: whether a place in the ring is nearer to an enemy than another, how far a mine or the water is, whether
land is cut off, and whether all that the script wants found room. A resource that finds no right place in `MaxLoopCount`
tries takes the best that came up, a start unit is left out. Allies get places side by side.

**Limits.** 0066dc35 stops the game (`ESVerify`) for a playable height over 220. The ground's mesh takes any size, its rows are
allocated, but a tile's texture is one byte. 0066e07e leaves the grids without a size from 1024 on. The number of players is what the slots
allow; nothing here has a limit, but on a small map the rings get full and maps invalid.

**Where new things would go in:**

- *Another map with what there is*: a script (`.rmv`) in the scripts' directory. `Initialize` finds it at the start; it needs the
  line that names its plug-in and one with its name's row in the string table (without that, the file's name is shown).
- *Another way to make maps* (symmetric ones, for fairness, or by a player's drawing): a plug-in of the type `rmap` beside `Default`, with
  the same eleven functions, or in the port just another set of the eleven pointers at `EERandomMap` +0x3d4.
- *Better checks*: 0066b631, the one place that says no: add here how far enemies and resources are, or whether players can
  reach each other. It changes which seed is taken, so all players need the same version.
- *A new kind of ground, such as space*: a tile's kind is its texture's `mField_78`, a row of `dbterraintype`, except that a
  tile under 0 becomes deep water (1) or shallows (10) whatever its texture (`EETile::FUN_0051a04e`). Who may enter which kind is
  `EEUnitClass::mCanEnter`, which has 17 places and rows for 12, so there is room for five more; each needs a column in
  `dbobjects`. The generator only knows land, water and cliffs: `OwnerGrid`'s 0 is water, and "water" is tested by the
  height nearly everywhere (`GETerrainMesh::SetIsWater`, the ships' areas of the path finder, the mini map). So space on dry
  heights is a new texture with a new kind, and a region of a script's terrain could paint it at once. Space *in place of* water, with
  ships in it, would need its own mark on the tile and all those tests to ask for it.

### Who may land and take off

`EEAirTrafficControl` (00542786 to 005459ea), two for each player, one for each kind of airport. A plane asks
its airport (`FUN_005428fb`), and waits in one of two queues there: `mLandings` or `mTakeoffs`.
A tick, `FUN_0054401a`, gives all that want to land their leave; of those that take off, only the first
has it, until he is in the air. Whoever is done or dead leaves the queue. Without room for one that lands,
he goes to the nearest airport that has some, with a new request; and when an airport is
lost, its planes ask the others, the nearest first (`FUN_005431ad`). Room is counted in weight:
`mUnknown18` is what all airports take, `mUnknown1c` what all planes weigh.
A saved game has the queues, with the units' ids, and the two sums; the airports find their units in
`FUN_00543b3a`. The checksum
adds both sums, the airports' ids, and each plane's id and request (`FUN_005432d3`).

## The actions (EEA*)

An `EEAction` is work for the thread of the user interface, that any thread may
order: messages that have run (`EEMChat`, `EEMPlayerEvent`), the lobby, the
network, and the interface itself, for what is to be done once it isn't busy.
It's a `UReferenceCounter` with three virtual functions: the destructor,
`FUN_0040164c`, which does it, and `FUN_0056278e`, which is empty in all of
these. The classes are named from RTTI; EEUndo, EERedo and EESEA* are the
scenario editor's.

- `EEUserInterface::FUN_0066192f` takes a reference and puts it into the queue.
- `006608d7` runs the queue, with the manager of the interface locked and the
  world locked for writing. What has been done goes to a second queue, which
  keeps the last 100; it empties the one of what can be done again if
  `mField_8` is set.
- `00661984` does the next of those again (EERedo, 00594b41).

| Class | What it does | Made by |
|---|---|---|
| EEAAddChatMessage | shows a line of chat | EEMChat 004b4cf7 |
| EEABootClientFromCanceledGame | leaves the form, with a message | EEClient 004afe78 004b0580 004b0b74, 0065fb7c 00660c45 |
| EEABuild | orders the building that is placed | 0064ca7a 00658c60 0064df0a 0064df20 |
| EEACalamity | orders the calamity that is placed | 0064ca97 0064f9c3 006594e7 |
| EEACenterCamera | moves the camera to a place | 00560115 00560179 005601c5 |
| EEAFindGames | fills the list with the games that were found | 004101d9 0041021a 00410c0f |
| EEAJoinOrHostAGame | connects to a game, or opens one | 005227e4 0052290d 004c6898 004c84a8 |
| EEALasso | selects what is in the rectangle | 0064ca55 005871b2 0058725b 00643583 0064366c |
| EEAMiniMap | a click on the small map | 0065ee2e 0065e853 0065eafa |
| EEAMouseClick | a click on the world; `FUN_00403cf1` is the right button's order | 0064c8b0 00583508 0058a70e |
| EEAPlayerEvent | moves the camera to where the player's event was | 005d8af8 |
| EEARemovePlayer | boots a player, on the host | 004c3839 00663432 005c9a0b |
| EEAResetAllPlayerInfo | shows civilizations and epochs anew | 00668089 |
| EEASaveGame | saves the game | 005d60cd |
| EEAScroll | moves the camera, polled every 25 ms | 0058d3e1 0064c8b0 0058e30d 0064e197 |
| EEAServerMigration | another player's machine becomes the host | EEClient 004b0b74 |
| EEAUpgradeImprovement | orders the technology of a button | 006402dc 006409bb |
| EEAUserPauseGame | pauses the game or lets it go on, on the host | 005d0890 00649f9a |
| EEAWonNet | shows what WON's lobby has told | 004c8fbb 004c8ccf 004ca522 004cab2a |

None of them times attacks or reads numbers from text.

## The start, and what runs beside it

`src/ee/EmpireEarth.cpp`, `EmpireEarthParts.cpp` (one file in the original, whose
name an assert gives), `CommandLine.cpp`, `Class_0052aa81.cpp` (the settings),
`EEMusicManager.cpp` and `EEVideoModes.cpp`. From `WinMain` on, the original's file is
compiled without global optimisation, the copies of templates included that it makes.

### From WinMain to the menu

All on the main thread, unless it says otherwise:

1. The object of the loading window, the mutex that keeps a second copy away, a hook
   on the thread's window messages that swallows `WM_SETCURSOR`, COM, and the FPU at 53 bits.
2. The command line is taken to pieces (`00522c91`), and nothing is done with them.
3. `lle`: errors, files, the recording. `Language.dll`. The settings (`00534a18`),
   the paths and archives (`00534f42`).
4. A thread of its own shows the loading window. The start waits for the window by asking
   every millisecond.
5. `005360ca` makes the parts in this order: plug-ins, scheduler, timer, window,
   graphics, input, sound, network and the checksum, the tables of the database, the
   interface, `EEUserInterface`. After each it sets the FPU's precision and rounding again,
   as drivers change them.
6. With the network, `00537fe5` makes the checksum that the players of a game compare: of
   the DLLs, of the loose `dat`, `tai` and `cem` files, and of the archives' time stamps.
   Its last 13 bits end the version's number.
7. The loading window's thread ends (waited for without a limit), and the films play,
   `00538867`. Escape, space or a mouse button ends one.
8. `005386dd` starts the threads (below), `00522a36` does what the command line says,
   or shows the menu, and the main loop runs (`006603c4`, "From the mouse to an order").

The command line's switches are in [RUNNING.md](RUNNING.md). `loadgame` (`00521f94`) hosts the
saved game as if it was a new one. The two for games with others make the client and press
the menu's button for them, then post an `EEAJoinOrHostAGame`.

All of it runs through the hook, `WinMain` too: the DLL is there before the executable's first
instruction. Only the constructors of globals don't (`HOOK.md`). Nothing here touches what
SecuROM left in the executable.

### The threads, and who waits for whom

| thread | made by | what it waits for |
| --- | --- | --- |
| main | Windows | messages; every wait below, unless it says otherwise |
| loading window | `WinMain` | its messages, until the start posts its end |
| music | `005386dd`, first | five events (end, pause, new mood, start, stop) or its next piece: 10 minutes at first, then 5 to 7 minutes at random |
| mouse pointer | `005386dd` | `GRAPHICS.md` |
| graphics | `005386dd` | `GRAPHICS.md` |
| preloading | `005386dd` | nothing: it asks for work every millisecond |
| physics | `005386dd`, last | `SIMULATION.md` |
| network's | `lle` | `NETWORK.md` |

- **Making one**: each constructor waits, without a limit, for an event that its thread
  sets as it begins.
- **After the main loop** (`00535fcc`): the main thread has the graphics pause and the physics
  stop, and asks for both in a loop with `Sleep`; then it takes the world's lock for
  writing and empties the world.
- **The end of the program** (`00539185`): stops the physics, deletes the
  communications, hides the pointer and pauses the graphics, each by asking in a loop. Then it tells each
  thread to end and waits for it: physics, preloading, graphics, pointer, then
  the music, then the interface goes. The music's thread may be fading out then, for up to 3 seconds,
  and the main thread waits for that.
- **Between them** there are the world's lock (one writes, many read) and the
  options' lock (`EEGameOptions::mLock`). The physics write and the graphics read.
- **Priorities**: all at normal, 0, as far as the start gives them.

**The music** (`EEMusicManager`) knows four things: which pieces there are (`dbmusic`), how
heated it is, the volume, and the time of the next piece. It fades on its own thread, in
steps of 100 ms. The mood rises at once and falls only after 5 seconds.

### What a port has to do about it

- **Windows' part** (hook, mutex, COM, the window's class, `Language.dll`) isn't needed with
  SDL3. The pointer is hidden with SDL's call, the texts come from the resource file's
  own reader.
- **The FPU's settings** have no counterpart in SSE. What the 53 and 24 bits mean for the same
  game on two machines is in [SIMULATION.md](SIMULATION.md).
- **The order at the start and end stays.** The tables need the archives, the interface needs
  graphics and tables, and the physics need all of it.
- **A thread that is asked every millisecond** becomes a condition variable: loading window,
  pause of the graphics, stop of the physics, preloading.
- **The loading window** needs no thread: SDL wants windows and events on the main thread. The
  start draws one frame of it between two parts.
- **In a browser** the threads can stay, as workers, and so they do (PORT.md, "For browsers"). Without
  them, the main thread may not block: no wait without a limit, no loop with
  `Sleep`, no film that plays to its end in one call. So the start becomes a list of steps,
  one for each part, of which every turn of the browser does some; the end of a
  game and of the program likewise, as "asked to stop", "has stopped", "gone". The films are a
  state of the main loop. Physics and graphics could be called from the same turn, physics
  first: they already hand over through one lock and know no other order.
- **The music's fades** become a volume that the mixer moves, not a loop on a thread. Then ending
  the program needn't wait for one.
- **The settings** are written by one place only, to a file. In our code, `Class_0052aa81`
  holds them as fields, but many files still use the same memory as globals
  (`DAT_009193xx` and `DAT_009194xx` in `EmpireEarth.h`). A port has to join them first.

**The user's locale mustn't matter.** On the way to the menu the original reads no decimals:
the settings are whole numbers and strings (volumes are percents), and
the archives' stamps and the numbers among the language's strings are whole. The locale is set by the interface
(`00660446`). [BUGS.md](BUGS.md) has every place that reads a decimal from text, and what that did
to random maps. A port therefore:

- never calls `setlocale`, nor any function that looks at the locale for data. SDL and other
  libraries may call it, so what reads or writes a decimal must be our own code, or
  `std::from_chars` and `std::to_chars`;
- formats numbers and dates for the player in one place that nothing reads back from;
- runs the tests of the readers once with a locale that has a comma, and compares the state of
  a recorded game (`make replay`) under it.

## From the mouse to an order

The user interface is the game's first thread, `EEUserInterface`
(`src/ee/EEUserInterface.h`, `0065f047` to `00662e72`). It owns the window, the
keys, the mouse and the forms. The other threads tell it things by messages
(`TSThread::Post`; the functions from `00661aef` to `00662165` each post one),
and actions, by its queue.

One turn of its loop (`006603c4`), which then sleeps for a millisecond:

1. It takes all messages that wait, Windows' among them, then does them one by
   one (`00660c45`). A millisecond passes after each that it takes.
2. `00661889` reads the keyboard and the mouse from DirectInput, and has
   `RTSMouse` (`00510e5d`) move the pointer by what the mouse says.
3. With the world locked for reading, `UIManager::UpdateUI` tells the form on
   top: its controls, then its hot keys, or the form of the game itself
   (`EEUIFMainGame`), which finds what is under the pointer. While the window
   of the lobby shows, this is left out.
4. Out of these come actions, `EEAMouseClick`, `EEALasso`, `EEABuild` ...
   `006608d7` runs them, with the interface locked and the world locked for
   writing. An action changes only what is the player's own, as the selection. An
   order it makes into an `EEM*` message for the network's session, and all
   machines carry it out in the same tick ("The messages", above).
5. In camera mode (`0091986c`) it moves the camera on by the time that passed.

So a click waits for the turn of the loop, for the world's lock, and then for
the tick it is given. What is drawn is another thread's
([GRAPHICS.md](GRAPHICS.md)), and the pointer a third's (`RTSMousePointer`) while
the graphics thread doesn't draw. To change forms, resolution or world, this
thread stops the graphics thread and waits for it (`00660819`), and lets it go
on after that (`006622b2`).

**Windows' own messages** (`006622dd`) bring only what DirectInput can't: text
(`WM_CHAR`, not Tab, Escape, Backspace, Return, nor anything typed with Ctrl
unless Alt is down too, which is AltGr), input methods, and what becomes of the
window. When the game loses the focus, its window is minimised and the
devices are let go; minimised, it is silent.

The threads that meet here:

| Thread | Does |
| --- | --- |
| user interface | input, forms, actions; loads and leaves games |
| physics | the ticks, with the world locked for writing |
| graphics | draws, and builds each frame's lists with the world locked for reading |
| mouse pointer | draws the pointer while there are no frames |
| loading | reads a game; tells how far it is (`006620a1`), and every 20 percent the other players |

**Undo.** The queue also keeps the last 100 actions that the scenario editor can
undo (`0066226d`) and do again (`00661984`).

### What the mouse does over the world

The form of the game (`EEUIFMainGame`) is always in one mode (`mUnknown5c0`,
changed by `0064fc01`). A table has a function for each mode that gets the mouse,
and one that gets the keys (`src/ee/EEUIFMainGameModes.cpp`). None runs while a
control has the mouse.

| Mode | A click | Function |
| --- | --- | --- |
| 0 | selects, or gives an order | `00659656` |
| 1 | places a building | `00658c60` |
| 2 | sets a rally point | `006597ff` |
| 3 | unloads a transport there | `006591fc` |
| 4 | moves the camera | `006599af` |
| 5 | casts a calamity | `006594e7` |
| 6, 11 | places a wall; a gate | `00658ead`, `00658e77` |
| 7 | garrisons the unit there | `00658fc2` |
| 8 to 10, 12 to 15 | an order for the planes of an airport or carrier | `006587bc` |
| 16 | heals | `00659391` |
| 17 | nothing: a cinematic | |
| 18 | sends a flare | `00658ee3` |
| 19 | attacks the ground | `00658a41` |

With shift held, placing, rally points and the planes' orders stay in their mode,
and the order is queued. For rally points and planes, the mode then ends when shift is let go.

**Selecting** (`EEUICSelectUnits`). The left button takes the mouse. After 10 pixels
it draws a rectangle, and `EEALasso` selects what is in it. A double click on one's own living unit selects
all of its class in sight.

**Ordering** (`EEUICCommandUnits`). The right button's order goes out when the
button is let go. Dragged further than 2 percent of the window's width, it also says
where the units are to look, and an arrow shows it. Only if one of the selected can be
told so: ships, land units, citizens, priests, transports, helicopters, but not planes.
Without a drag they look the way they go, from the middle of the selection to
the place.

**The pointer** over a unit (`0065029e`) says what a right click would do. It asks for each
thing that the selected units can do (the bits of `EEGroup::mUnknown38`), in the order 0x10, 4, 0x40,
1, 2, and the last that has an answer wins. For an enemy (`0064ee0f`): attack if one of
the units can damage it and isn't nearer than its least range, "too close" if all that can
are, else none. A priest (`0064f232`) heals its own and converts an enemy's, if one of the selected
can.

**Placing a building.** Pictures of it (`EEGhostUnit`) follow the mouse, and each knows
whether it can be there (`mCanBeThere`). A click counts only if all can. Farms are the exception: with several,
those that can't be there are left out. The order carries only the first picture's tile. Walls take a click for the start and one for each end, and the right button ends them.
A gate goes only on a wall. A calamity that needs no place is cast at once (`0064f9c3`).

**Hot keys** come from two places. The interface's database has the forms' own, and the main form's
constructor (`0064c8b0`) adds those of the game in code, in three groups that `0064fbb3` turns on and off. They name
places on the keyboard (DirectInput's codes); the letters here are an American keyboard's:

| key | what it does |
| --- | --- |
| 1 to 0 | selects a saved group; twice goes there |
| the same with shift, ctrl, alt | adds the group to the selection; saves the selection as the group; selects it and goes there |
| Alt+S, D, G, A | the units' behaviour 0, 1, 2 and 5 |
| B, A, F, D (with shift as well) | selects the closest aircraft of kind 0, 1, 2 or 3 |
| ctrl and A, B, C, D, F, G, I, N, Q, R, S, V, X or Y | the next unit of a class; H without ctrl is the town centers |
| `,` (with shift as well) | the next unit that can fight and has nothing to do |
| Tab (with shift as well) | the next citizen that has nothing to do |
| `.` | the camera follows the unit |
| space | goes to the last event |
| arrows; `[`, `]`; `` ` `` held | scroll; zoom; the camera turns with the mouse |
| shift, held | orders are queued |
| Delete, shift+Delete | kills the selected units |
| Alt+F | the flare |
| Escape | ends the mode |
| Return, the keypad's Enter | the chat |
| Page Up | the messages before |
| the keypad's + and - | the game's speed |
| F1 | back to the scenario editor |
| F2 | the perspective |
| F3 | pause |
| F4, shift+F4, ctrl+F4 | saves quickly, loads that, loads the last automatic one |
| F5 | buildings transparent, or not |
| F10 | the options, when it's let go |
| F11 | the clock or the frames per second |
| Ctrl+Alt+Z, Ctrl+Shift+Z | sends `EEMAttackPlayers`: a test's |

A port that lets the player bind keys has to cover both places.

### The panels of the main form

Number 11 of the forms is the game's own. Its controls, by their numbers in the form (`UIForm::GetControl`):

| controls | what | class |
| --- | --- | --- |
| 30, 31 | the bars for hit points and power | `EEUIFMGStatusBar` |
| 32 to 40 | the attributes' numbers | |
| 42, 43, 100 | the portrait, the name, the owner | `EEUICPortrait`, labels |
| 41 | a label that's only ever hidden (`mUnknown98`) | |
| 69 to 77 | the attributes | `EEUIFMGAttribute` |
| 78 to 86 | the unit's orders | `EEUIFMGStatusButton` |
| 110 to 205 | what can be built, trained or researched | `EEUIFMGStatusButton` |
| 208 to 210 | the times left, for the one class of building that has timers (`006522c6`) | |
| 222 | the pictures of all that are selected | `EEUICUnitIconBar` |
| 228, 229, 232, 233 | the behaviours, whose look the button for them takes over | |
| 236 to 243 | the formations, likewise | |
| 244 | ends a mode | |

- `EEUIFMGMainGroup` shows the selected units. Several share a panel, that of the first that lives
  (`006518bb`). `00651a19` gives the buttons their orders and technologies. The place in the panel is
  `field_d8` of `dbbuttons`; a technology's from 96 on goes to the last button.
- `EEUIFMGStatusBox` (`006541e2`) has the numbers. The pictures are 48 parts of three textures
  (`00655830`).
- An attribute and the bar for hit points are buttons, too (`EEUIBUpgrade`): a click improves the unit, with a price that
  goes up with its level (`006405bd` has the text).
- Shift with a build button asks for five.

**What a click on the others does.** All of it goes out as messages, so a click shows its effect at the tick it is
given, as an order does.

| control | left | right |
| --- | --- | --- |
| a saved group (`EEUIBSavedGroup`) | saves the selection if the number is free, else selects the group; twice, and the camera goes there; with shift, adds the selection to it | forgets the group |
| the small pictures of the selected (`EEUICUnitIconBar`) | selects that unit; with ctrl all of its class; with shift each click adds one, and letting go of shift selects them | takes the unit out of the selection |
| the same, for what a single selected unit carries | from a transport: unloads that one; from an airport or carrier: starts the plane, unless one of its family is on its way out already | from a transport: the same as left |
| the portrait (`EEUICPortrait`) | ends what the building makes, or the improvement it works on | the same |

The portrait shows a building's progress and what is waited for, and has the help text for it. It and the small pictures
ask for the unit's state each time they are told to look, not when something changes.

The rest of the main form's events are in `EEUIEMainGameEvents.cpp`, one class for a hot key or button. Those that change the
game (speed, pause, killing, saving) send a message; those that change the view (clock, perspective, transparent buildings) don't.

**The small map** (`EEUIMiniMap`). The left button moves the camera, for as long as it's held, or sends a flare in
that mode; the right one gives the selected units an order there. A click in the border counts for the
nearest place on the map. The flare blinks red and white; near the control's edge
everything is drawn anew for it.

### Layout, and a window of any size

What the user wants is a window that is resized freely, menus included, and a mouse that comes and goes. The
original is nearer to the first than it looks.

**How a place is given.** Forms, backgrounds and controls each have four numbers and four kinds in the
database, one for each side (`UILayoutUtility`): from the left, from the right, from the middle to either
side, a part of the whole, or from its own other side. `CalculateRectangle` makes pixels
of them. The whole is always the *window*, not the form, so a dialog that moves has to move its controls as
well.

Of the 1368 controls of the database, 1354 have all four sides as parts of the window. The others are
14 on five screens, with a side or more in pixels from the middle or an edge. 25 of the 38 forms are the whole window, the rest parts of it.
So little depends on a size, but everything stretches: at 16:9 all is a third wider than at 4:3. `designed_width` and `designed_height`
of a form (800x600, 1024x768, and 1600x1200 for the game's) are only for the
scale of tiled backgrounds (`UIFullBackground`) and fonts.

**What a change does today.** `0065f314` hides the pointer, has the graphics start again with the new size,
and calls `UIManager::RelayoutAllForms`: for each open form its rectangle, its backgrounds, and for each control
from the database `SetRectangle`, `SetupFont` and `ChangeFont`. Its callers all go from
one screen to another; none was found that changes the size in a running game. For a window that changes at any time:

| what | where | what it needs |
| --- | --- | --- |
| the size itself | `009193fc`, `009193f8` (the option), `DAT_009197a4` (the window) | One size, the window's. The code asks sometimes one, sometimes the other |
| fixed sizes | `0065f314`'s callers: 1024x768 in the menus, 800x600 in the editor and while it loads | the window's |
| forms that aren't open | `RelayoutAllForms` goes through the open ones | nothing: a form is laid out when it opens |
| controls made in code | the scenario editor's, e.g. its small map at 662,454 to 795,587 (`0058d3e1`) | They have no row in the database. Give them one of 800x600 parts |
| `EEUIFMGStatusBar` | its constructor (`006526e7`) works out the picture, the bar, the number and its font from the rectangle, once | the same again in a `SetRectangle` of its own: it inherits `UIControl`'s, which knows nothing of its parts |
| `EEUIFMGStatusButton` | `SetLocation` moves its picture and the number in the queue, but nothing scales them | the scale of the picture and its font |
| `EEUIFMGStatusBox` | `006549c1` fits the attributes' pictures to the buttons when the selection changes; `00655830` drops half of the textures' size for a screen up to 800 wide | to be filled anew (`EEUIFMainGame::mUnknown5df`); no dropping |
| `EEUIMiniMap` | nothing: it asks for the window's size each time (`0065df8a`), as parts of 800 and 600 | a square map: one scale for both ways, and its background with it |
| the view of the world | 0 to 1600 and 35 to 1085 of 1600x1200 units (`0065f4c6`), the bars over and under it (`EERenderObject`) | the window's sides |
| depth under the panels | `005067d4` clears parts of the screen, as fractions of the width and height | the panels' own rectangles |
| scrolling at the edges | `EEAScroll::mRectangle`, set when the main form is activated | set at each change |
| the pointer's limits | `RTSMouse::mBounds`, by `0053a0ce` | the same |
| a rectangle being drawn, an arrow | `EEUICSelectUnits`, `EEUICCommandUnits` keep pixels | to be ended |
| all of the game's own controls | `EEUIManager::CreateUserDefinedControl` works out a rectangle from the database and the window's size once, when the form is made | those with parts of their own need them placed again: the next four rows, and `EEUIFMGStatusBar` above |
| `EEUICPortrait`, `EEUIBSavedGroup` | the picture is fitted to the control's rectangle when the unit changes | to be fitted again, by the same call (`006428d7`, `0063fa2b`) |
| `EEUICUnitIconBar` | the place of one picture and the step to the next come from the control's rectangle | to be worked out again |
| `EEUICChatLine` | the name's width in the font decides where the text begins | again after the font has changed |
| `EEUICPing` | five pieces of 10 by 10 pixels, 12 apart, from the control's corner, in the constructor | a scale. The database's right and bottom aren't looked at |
| the lobby's lists (`EEUICWonNet*`) | columns at fixed pixels | nothing if our lobby is another; else a scale |
| a miss with the mouse | 17 % of the width (`EEUnitPicker`) | of the height, so that a wide window doesn't make it coarser |

**A way for the port** (a proposal, not tried). Keep the database's parts, but of a 4:3 rectangle in place of the window, as high as the window,
so nothing is stretched. Where it lies is one more thing for each control:

- menus and dialogs: in the middle, with the background's picture filling the window behind them
- the game's form: its panels kept at their own edges of the window. The database doesn't say which control
  belongs to which edge, so the port needs a table of that for the 218 controls
- a window narrower than 4:3 gets the rectangle by its width

`GetHorizontalPoint` and `GetVerticalPoint` in `src/lle/UILayoutUtility.cpp` are the one place for all of this, as
everything from the database goes through them.
The art is made for up to 1024x768 (menus) and 1600x1200 (the panels), so above that it's
scaled up with a filter; `UIFontTable::CreateClosestFont` makes a font for a height in pixels already.

**Where the pointer is caught or moved.** Nothing calls Windows' `ClipCursor` or `SetCursorPos`: DirectInput has the mouse
to itself, and the pointer is only a number of the game's. These places set it or its limits:

| where | what | in a window |
| --- | --- | --- |
| the start (`EmpireEarthParts.cpp`) | at 512, 384, whatever the size | goes |
| `EEUIFMainGame::Open` | to the middle | goes |
| `EEScenarioManager.cpp`, and `EEUserInterface.cpp` at three places (a change of the screen, the window's activation) | to the middle | goes |
| `EmpireEarthParts.cpp`, `EmpireEarth.cpp`, `EEUIFMainGame.cpp`, `EEUIFScenarioEditor.cpp` | limits: the window | goes |
| `EEUICSelectUnits::MouseLButtonDown` | limits: the view of the world, until the button is let go | the rectangle is cut instead, the pointer goes where it likes |
| the editor's painting and choosing of areas (`EEUIFSEPaint.cpp`, `EEUIFSEPaintElevation.cpp`, `EESETSArea.cpp`) | the same | the same: what is outside isn't painted |

**The mouse.** `RTSMouse::00510e5d` adds up DirectInput's steps in exclusive mode, and nothing but
`mPosition` says where the pointer is. `WM_ACTIVATE` puts it in the middle. For a port:

- `mPosition` is the system's position in the window, and the system's pointer shows the game's pictures
  (`RTSMouse::mPointers`), so `RTSMousePointer`'s thread goes
- when it leaves the window, nothing is under it: no help texts, no scrolling at the edge, no pointer of ours
- a button that is held keeps its control (`UIForm::mMouseCaptured`), so ask the system for the moves outside until it's
  let go. Positions outside the window then come in: the small map cuts them off already (`0065eafa`), and the lasso
  is cut to the view (`EEUICSelectUnits`)
- scrolling at the edges needs the pointer kept inside, an option for full screen; else
  the small map and the keys remain

### The menus

Everything outside the main game's form is a form of the database, too. A control's events are rows there, and
`EEUIManager` makes an object for each (`EEUIE*`, one class for one event). The events of one form lie together in
the executable, in `UI Events\`; `src/ee/` has a file for each form or group of forms:

| forms (their number in the database) | events | file |
| --- | --- | --- |
| main menu (12), tools (9), single player (6) | `EEUIEMSE*`, `EEUIEEEE*`, `EEUIESPE*` | `EEUIEMenuEvents.cpp` |
| save and load in a game or the editor (3, 4), load a game (13), scenarios (20) | `EEUIESL*`, `EEUIESPL*`, `EEUIESCL*` | `EEUIESaveLoadEvents.cpp` |
| introduction of a scenario (19) | `EEUIESIE*`, `EEUISCIFormManager` | `EEUIEScenarioIntroEvents.cpp` |
| options in a game (28) | `EEUIEMGOE*` | `EEUIEGameOptionsEvents.cpp` |
| choice of a campaign (8) | `EEUIEPCE*` | `EEUIEPlayCampaignEvents.cpp` |
| multiplayer (30) | `EEUIEMS*` but for the main menu's `EEUIEMSE*` | `EEUIEMultiplayerEvents.cpp` |
| settings (5) | `EEUIEGSE*`, and the camera's `EEUIEGrabScroll`, `EEUIEKeyboardScroll`, `EEUIEHotKeyZoom` | `EEUIEGameSettingsEvents.cpp` |
| set-up of a skirmish or a game on the network (26) | `EEUIELE*` | `EEUIEGameSetupEvents.cpp` |
| a campaign's scenarios (33) | `EEUIECSSE*` | `EEUIECampaignScenariosEvents.cpp` |
| custom campaign (34) | `EEUIECCCE*` | `EEUIECustomCampaignEvents.cpp` |
| campaign editor (24) | `EEUIECE*` without the chat's | `EEUIECampaignEditorEvents.cpp` |
| after the game (25) | `EEUIEPGSE*` | `EEUIEPostGameSummaryEvents.cpp` |
| diplomacy and tribute (27) | `EEUIEDS*` | `EEUIEDiplomacyEvents.cpp` |
| chat (18), its log (29) | `EEUIECE*`, `EEUIECLE*` | `EEUIEChatEvents.cpp`, `EEUIEChatLogEvents.cpp` |
| civilization builder (7), its name and files (15, 16, 17) | names in `symbols.tsv` | `EEUIECivilizationBuilderEvents.cpp`: see "Civilizations" |
| predefined civilization (35) | `EEUIEPDCS*` | `EEUIEPredefinedCivEvents.cpp` |
| the formations' buttons in the main form (11) | `EEUIEFormationChange` | `EEUIEFormationChange.cpp`, see "Formations" |

How the screens hang together:

- Events run in the interface's thread. What opens or closes a form usually does it through a message to the same
  thread (`FUN_00661e5d` swaps, `FUN_00661dcd` pushes, `FUN_00661db4` pops), so it happens in another turn of the loop.
- **A skirmish** starts as a game on the network does: `EEUIESPERandomMap` fills `EEGameOptions`, makes an `EEServer` that
  isn't a session for others, and has the player join it by a message.
- **Loading** a game does the same with `EEMStartLoading` straight away. In a game with others, saving is a message to all
  (`EEMLoadOrSaveGame`), and each saves for himself.
- **A scenario** goes through its introduction: `EEUISCIFormManager` keeps the texts, picture, film and sounds from the
  file's header, and `EEUIESIEStart` begins the game when they are done, or at once if there are none.
- **The set-up** keeps nothing of its own: a list's event sends a message with the option (`EEMGameOptions`,
  `EEMPlayerInformation`), also to a server on the same machine, and when it comes back `005cd0f3` and `005cc14a` show the options
  and the players again. The form has rows for 8 players; the options have 16.
- **The settings** are one object (`Class_005c6a79`, in `DAT_00918ea8`), a value of the registry for each field. `005c7eed` shows
  one, `005c76a2` takes the form's into it and writes the registry. The defaults are a second (`DAT_009133e8`). The music, the
  volume and the mouse change at once and are taken back by `EEUIEGSECancel`. In the menus OK only stores
  the screen's mode and renderer, for the next change of screen. In a game their lists are hidden, and OK has the graphics
  start again if they aren't what is running (`005c658c`).
- **Diplomacy** (27). A row for each other player: 5 buttons for the resources that he is to get. A click adds 100, with
  Shift 500, the right button takes as much away; at most 99999, and never more than there is. A part of it is lost on the way
  (`EEPlayer::mUnknowna38`). The resources leave the player at once, by `EEMAddRemoveResources` with each click, and
  come back with Cancel or Clear; OK sends `EEMPayTribute` for each row, `EEMSetDiplomaticStance` for each ally that
  changed (not with locked teams), and `EEMSelectCustomPlayerForChat` for the check boxes of the chat.
  In the port the clicks only change what is shown, and `EEMPayTribute` takes the resources ([NETWORK.md](NETWORK.md#what-a-port-has-to-check)).
- **Chat** (18). To all, allies, enemies, or the players that diplomacy's check boxes choose; Tab goes to the next, Shift+Tab back.
  A line that is a cheat code is executed (`EEMCheatCode`), and sent as chat, too. The log (29) keeps the last
  40 lines, is saved with the game, and stops the game while it's open.
- **A predefined civilization** (35) is chosen in the running game: the crown at the top opens the form, and it opens by
  itself when the time for it is over. Each is a file: the list shows its improvements, OK sends them with `EEMCivUpgradesRequested`
  to the server, or executes that at once in a game alone.
- **After the game** (25). `EEWorld::mUnknownd8` has the players' results in the order of their score, from 1 on. `005d3d70`
  makes a graph of each statistic (`EEUIPGSLineGraph`, by the numbers of `EEPlayerStatistics`), and graphs of one
  point for each player in `EEPGSFormManager`: what was collected and spent, and the parts of the score. Then a function for each tab
  fills a player's row (`005d459c` military, `005d46d2` economy, `005d47bb` epochs, `005d22ac` society, `005d4b02`
  miscellaneous, `005d4c76` summary) by `005d23e7`, which makes the bars that aren't there (the database has only the first
  player's), and gives the best a gold star: who has most, or for losses least.
- **WON's part** of it is cut. When the players could win (`mUnknown35`) and there were two persons or more, the host's machine
  (`mUnknown360` is the slot) read a server's address from a file whose name is encrypted, and sent it a report of the game and
  one of each player. The report is there (`GameReport`),
  `GameReport::Send` does nothing: a server of ours would be told there.
- What a form remembers between its events is in a `UIFormManager` of its own, or in variables of the file.

**What depends on a size**, beside what the section above says:

| screen | what |
| --- | --- |
| all 38 forms | 20 are the whole window by distances of 0 from its edges, 18 by parts of it (5 of them the whole, too); none has a size in pixels |
| choose campaign (10), campaign (14), civilization builder (7), loading (23) | the 13 controls with sides in pixels from the middle or an edge; forms 10 and 14 are of an older design. They stay as large while the rest grows |
| messages and questions (`EEUIFError`) | it has no controls in the database. When it opens (`0064b678`) it takes the window's size, as parts of 1024 and 768, for the frame's scale, and places its text and buttons by it (`0064b796` and others). To be done again when the size changes |
| frames (`EEUIBGenericBackground`) | everything is in pixels times two scales, the window by the size the form was designed for, taken when it opens (`Open`): lines and small corners 7, large corners 28 by 38, the knobs at the sides 18 by 20. Only the 18 pixels that the area is narrower by at a side with a knob (`DrawBackground`) aren't scaled, so on a large window it reaches out behind the line. The scales again at each change, and one for both ways |
| the introduction's picture (`EEUIBMapBackground`) | cut into textures of at most 256 when it is loaded and drawn as `UIBFull` does, over all of its rectangle, whatever the picture's shape |
| settings (5) | the only menu where a size is chosen: `005c7296` makes the list of the card's modes, `005c76a2` stores the one chosen and sets the world's view to 0 to 1600 and 35 to 1085 of 1600x1200 units. In a window that is resized freely the list goes |
| set-up of a game (26) | nothing in its events: they place nothing and ask for no size |
| after the game (25) | the tabs (`005d2a97`): in some games the economy's is hidden, and the three others of its row get the left and right of those in the second row, as they are then |
| main menu, single player, tools, save and load, options in a game, choice of a campaign | nothing in their events: they place nothing and ask for no size |

### What a port has to change

- **Resolution and wide screens**: "Layout, and a window of any size", above.
- **Scrolling.** `EEAScroll` looks every 25 ms and moves one step, however much
  time has passed (`FUN_004051a0` asks for the number of periods and uses only
  whether there is one). Slower than 40 turns a second, it scrolls slower. The
  way should be the time's.
- **The mouse** moves by DirectInput's steps, by a factor that goes with the
  resolution. A port takes the system's position, so its speed is the desktop's.
- **Keys.** Hot keys are in the tables of the interface's database, by
  DirectInput's codes. They name places on the keyboard, not letters, so SDL's scan
  codes fit. What the player binds goes over these tables.
- **The focus.** In a window, or on one of two screens, losing the focus
  mustn't minimise the game.
- **The loop** asks a thousand times a second. A port waits for events, but the
  polls (hot keys that repeat, scrolling, blinking) need a turn with each frame.

`tests/ee/UserInterface.cpp` runs the loop, the messages, the window's and the
queue against the original's, `tests/ee/MainForm.cpp` the modes and pointers
that don't match, `tests/ee/MainFormRounds.cpp` what the form does in each round. `tests/ee/SmallMap.cpp` and `tests/ee/UnitPanel.cpp` have the small map and the panel for the units. Not
written yet: the forms that "The menus" says so of.

`EEUIManager` turns the numbers of the interface's database into events: one
function for each group of forms takes a control's number and makes the event
(`src/ee/EEUIManager.cpp`, the classes in `src/ee/EEUIEvents.h`).

## Sound

Who decides what is heard, from the game down to the loudspeaker:

1. **The game** asks `SESoundManager` to play a sample, once or as a loop, with a volume, a side (pan) and a pitch. The
   rows of `dbsounds` are `EESoundObject`s: a file, how loud it is and whether it's a loop. Whoever wants one has it by
   number, and references it, so that it's loaded.
2. **`SESoundManager`** of the engine hands out the channels, and
3. **the plug-in** plays them with Miles.

What the last two do, and what a port has to put in Miles' place, is in [ENGINE.md](ENGINE.md), "Sounds" under "What a port
replaces". All of the plug-in's own code is written (`src/mss`); what is left of it are members of its two `vector`s and the
constants of the engine's headers.

### From a place to a volume

There is no 3D sound. `FUN_0062ecd1` works out what is heard from a place, each time a sound starts, and in each frame for
one that goes on:

- **Nothing** if no unit of the player sees the tile now.
- **The side** comes from where the place is across the picture, from -1 to 1 at its edges. Up to a quarter of the way
  it stays in the middle; from there it goes evenly to one side.
- **The volume** is full in the picture, and falls to nothing within a quarter of half the picture's width outside of it, to
  the sides as well as above and below. Within 5 tiles of the camera it isn't lowered for that.
- **The distance**: full up to 27 from the camera, then less, and nothing from 35. Behind the camera it fades within 4.
- The least of these counts, times the sound's own volume. The pitch is always 1.

The picture's own measures are in it, so a wider picture or a camera that goes farther out hears other things than the
original's: a port with either has to give it fixed numbers, or the sounds end at 35 while the units are still seen.

### Who plays what

| what | who | how |
| --- | --- | --- |
| a unit's animations | `FUN_0053bfa4`, for the units and the effects | A graphic has up to two sounds for each animation, and the frame each starts at. When that frame comes, the sound starts in place of the one before. A loop that plays already only gets its new volume and side, as all do in the frames between |
| effects | `EEEffect`'s classes, by the same function, or `EESoundObject::FUN_004d4a51` | |
| what only the player hears | `FUN_0053bb1d` | in the middle, at the sound's own volume, if he is the one it's about: a building that's ready, a technology |
| the interface | the forms' events | as that |
| speech, a trigger's or a scenario's sounds | `FUN_00534d85` | loads a file by its name, with `.wav` or `.mp3` put behind it if it has neither, and has it unloaded when it has ended |
| the landscape | `EEAmbientSoundManager` | below |

While a game is saved or loaded, both master volumes are 0 (`EESaveLoad.cpp`), with a wait of 642 ms first.

### The landscape

`dbambientsounds` has 23 sounds of the landscape. As the frame is drawn, `EEAmbientWorldAnalyzer` counts what is in the
picture: citizens, those who attack, farms, goats, eagles, trees and of which kind their forest is, water, and enemy planes over
the player's own towns. In every tenth frame `EEAmbientSoundManager` makes targets of the counts (`FUN_0051adc1`): how loud each loop
should become. The volumes go there by a factor in each frame, so nothing starts or ends at once. A few aren't loops: the
rooster, owl, crow, wolf, hawk, dog and goat sound now and then, at a random volume, side and pitch, each with an interval
and a chance of its own. Day and night count, too: the night's sounds begin at 0.5 of the day, the rooster at 0.955.

`tests/ee/AmbientSounds.cpp` runs the choices with a sound engine that only takes notes. That none of this is in the simulation
means that a port may change all of it.

## Cheat codes

`EECheatCodes` (`src/ee/EECheatCodes.cpp`) keeps two maps: from the code, in small letters, to a number, and from that to
whether it's only for a game without other people. The codes are texts of `Language.dll` (0x779e to 0x77ce), not in the code, and
so not here. What a player writes to the others goes through `FUN_00520a17` first, if the game's options allow cheats. It
takes a number off the end of the text and looks for the rest. What is found is sent as `EEMCheatCode`, a message as an
order is, so that every machine does the same in the same tick. `FUN_00520339` does it:

| number | what it does |
| --- | --- |
| 1 | all units of the player with the number behind the code die. With 10 added to it, all but those that are selected. Not with several people |
| 2, 26 | the game is won, lost. Winning isn't for several people; losing is |
| 3 | the whole map is explored |
| 4 | the whole map is seen; again, and it isn't any more |
| 5 to 9 | 1000 gold, food, wood, stone, iron |
| 11 | 100000 of each |
| 12 | goes to the epoch with the number behind the code. Never back |
| 13 | building, repairing, making and improving units take a second at most; again, and it's off |
| 14 to 18 | all gold, wood, food, stone, iron is gone |
| 20 | all of all |
| 21 | 11, 3, 4, 13 and 22 together |
| 22 | every class of unit is improved as far as it goes |
| 23 | shows the codes |
| 24 | full power for the units that have it |
| 25 | all units are whole |
| 27 | full tanks for the aircraft |

10 and 19 are missing. `FUN_00520a17` knows two commands besides, which aren't cheats and are in no list: `goto x y` moves the
camera to a tile, `find` to a unit, by its id or by its player and the lower 24 bits of it.

## What has made it match

Besides what DECOMPILING.md lists:

- **Where a loader's zeroes are stored** shows whether `count` and `read` are
  declared before `Open` or after it.
- **A copy on the stack before `push_back`** is a conversion between signed and
  unsigned: the container's element type isn't the value's.
- **A constructor that stores its vtable late**: the members before it are in
  the initialiser list, the others in the body.
- **`while (mIsLoading == true) Sleep(1);`** reads memory every time only if the
  flag is `volatile`.
- **No zero of its own in an `else`**: the pointer shares a register that is
  zero already, `if (...) {...} else table = NULL; DAT[i] = table;`.
- **`x != -1 ? keseOK : kErrorFailed`** is `sete; dec; and; add`.
- **`/ 100.0f`** is compiled to `* 0.01f`. A float copied with `fld` and `fstp`,
  not `mov`, came through an inline getter.
- **The inliner has a budget for each function.** With many `vector[i]` in one,
  the first are expanded down to `begin()` and the last stay calls of
  `operator[]`; which, depends on everything before. `EEAnimal::Create` still
  differs by one.
- **`push &y; push &x; call` of a point's constructor** and then its members read
  from the stack: a named local, `U2DPoint<S32> tile(x, y); from = tile;`. An
  unnamed one is copied through the pointer that comes back.
- **A local that doesn't move into a dead parameter's place** is an array.
- **`for (U32 i = 0, count = v.size(); i < count && !isDone; i++)`** compares the
  vector's first with 0 and leaves at once, `je out ... sar; je out`. With `count` in
  a statement of its own there's a jump over a zero, and then a test.
- **`push 1; pop eax` for true** is `return a && b;`, `mov al, 1` is
  `if (a && b) return true; return false;`.
- **`fld a; fimul b`** is a float from an inline getter times an integer: `GetA() * b`.
  With the field itself, it's `fild b; fmul a`.
- **A push from a register** where ours pushes from memory is an inline getter, too.
- **`fld a; fcompp` instead of `fcomp a`**, or a value that is loaded before
  other arguments are pushed: an inline getter.
- **`and al, 20h; cmp al, 20h`**: a bit-field compared with `== true`.
- **Several calls out of line that ours has inline** at the end of a small
  function: a few `v.size();` without a use before them, probably an
  assertion's remains (`EEUnit::FUN_006163f3`). At a function's start they count
  differently: `005a1144` needs nine there, `005a0213` five at its end.
- **Name a template's instances in `symbols.tsv`** once their caller matches. A call
  to an original function without a name is taken for right, whatever ours calls:
  `0059fe52` matched with `std::sort` where the original has `std::stable_sort`.
- **A template's other instances need their own address.** `FUN_00488b73<IsHouse>` and
  `<IsUnfinishedHouse>` have one name but two addresses. A call to the wrong one still
  counts as a match (`V=1` only says `name: FUN_x is ...FUN_y`), and the hook binds it to
  the address in the name. Give the second one its mangled name in `symbols.tsv`, or a
  template of its own.
- **`setb al; test al, al`** where a comparison alone would do: an inline function with a
  `bool result = false; if (unit != NULL) result = ...; return result;`.
- **`rep stosd`** is a loop of zeroes; `memset` stays a call.
- **Element types don't show** where a container's functions are only called:
  take them from the size that is allocated or copied.
- **A `switch` that gives a bool**, with shared ends `mov al, 1` and `xor al, al` and a plain
  `sete al` in other cases: `bool result;` without a value, `if (c) result = true; else result
  = false; break;` in each case, and one `return result;`.
- **A dead `lea eax, [eax+ecx*4]`** before the element is read: `operator[]` of a `const` vector,
  so the parameter or the member function is `const`.
- **`mov eax, [x]; push eax`** where ours pushes from memory: the argument came through an
  inline getter.
- **An index computed anew each time (`[esi+ecx*4]`)** where ours counts by address: the
  variable's address is taken elsewhere, as by `file.Read(i)`. The same variable is used for both.
- **`size() > 0` is `sar; je`, `size() != 0` is `test ..., 0fffffffch`.**
- **A jump that goes the other way with its operands swapped isn't the same**: `cmp [ecx], eax; jle`
  and `cmp eax, [ecx]; jl` to one target are opposites (`EEPlayer::FUN_0055be2c`, 98 % the same
  bytes, and wrong).
- **A call where ours is inline**, and all registers after it differ: declare the callee without its
  body for a moment. If it matches then, only the inliner's budget differs; say so in `equiv.tsv`.
- **`size() != 0`** is `test ecx, 0fffffffch`, `size() > 0` is `sar ecx, 2`.
- **`const` shows**: through a `const` method or reference a vector's
  `operator[]` is `[base + i * 4]`, else a call or `begin() + i`.
- **Stack slots**: a local declared at the function's start has one of its own,
  one declared in a block shares it with other blocks' (and with dead parameters).
  Loops with separate counters in one slot had one variable.
- **`vector.size();` without a use costs budget, `deque.size();` doesn't**, and what
  is nested in an inline function goes out of line one level earlier than what is
  written in place. So a loop that calls out of line may have been a small setter.
- **`x = c ? a : b;`** into a variable whose address is taken stores in each
  branch; through a local of its own, once after them.
- **The vtable stored before the fields are copied**: a copy constructor written out
  (`EEOrbital`).
- **Less is inline in the original than in ours, all through a function**: `SPEND(3, v.size());`
  *at its end* (docs/DECOMPILING.md). The budget counts the whole function before anything is expanded
  (`EEWorld.cpp`; four functions match with it).
- **`cmp; je; cmp; je; add; jmp`**, a loop that isn't turned round, was one inside an inline
  function (`FindPlace` in `EEWorld.cpp`).
- **`lea edi, [member]` after the member was loaded**: a reference, `T *&p = mMember; delete p; p = NULL;`.
- **A zero in a register before a `test`**: an inline function with a result, not a condition in place.
- **`dynamic_cast` names the type it casts from.** `EEWorld::GetUnit` gives an `EEUnit *`; from
  `FUN_0053b889`'s `RTSUnit *` the type descriptor is another.
- **`&Class::Getter`** without its parentheses compiles to an address that's always true
  (docs/BUGS.md, `ee:005e979b`).
- **A small function that is always called**, however trivial (`return mAreas.size()`), was in
  another `.cpp`. One that is inline with a call left inside it (`size()`, `operator=`) was
  an inline member that calls that: `FUN_00487268() { return mData->mObjects.size(); }`.
- **`map[key] = x->GetValue()`** reads the value first, into a temporary; from a plain field the
  key is looked up first.
- **`for (i = 0, count = v.size(); i < count; i++)`** gives the `je` for an empty vector.
- **`v.front()`** where element 0 is read without the call of `operator+` that `v[0]` has.
- **`isFound = condition; if (isFound) x = y;`** when the original's `isFound = false` stands apart.
- **`B *x = f(i)->mField;`** and **`A *a = f(i); B *x = a->mField;`** use different registers.
- **`v.begin()[i]`** is `imul; add; mov [eax+28h]`, `v[i]` one level more of inline functions:
  `[ecx+eax+28h]` (`EEAirTrafficControl::FUN_005fe9ae`). `At(v, i)` (`UnitFunctions.h`) is one more
  than that, and moves which of them stay calls.
- **`mov eax, [x]; fld [y]`** where a point is set: `SetX(x); SetY(y);`, not `SetXY` or a constructor.
- **A call of a point's copy constructor from lle** where ours has it inline: the header's
  inline one isn't used (`GE2DPOINT_COPY_IMPORTED` in `EEUICSelectUnits.cpp`).
- **`mov eax, [x+41ch]` stored twice, then `fld; fld; fmulp`**: a getter's result squared, through an
  inline function that returns it by value.
- **Which of two pointers gets `ebx`** can hang on the order of their declarations alone
  (`EEUIFMainGame::FUN_0064f128`): try all orders before anything else.
- **`x + 0.5f` of two fields by their getters** loads 0.5 once, `SetXY(a->GetTileX() + 0.5f, a->GetTileY()
  + 0.5f)`; of the fields themselves twice.
- **`fld x; fmul [constant]`** is a literal or a `#define`, `fld [constant]; fmul x` a `const float`.
- **A getter as an argument puts its load off** past the pushes of those after it: `GetField_1d4() * 0.5f`.
- **`x->mModel.GetLocation().GetX()`** copies a float with `mov`, `x->GetX()`, one level more, with `fld`.
- **A matrix whose last row is stored after the others were set** is four `SetElement(3, i, ...)`.
  A test with uninitialised memory wouldn't have shown it: it was 95 % the same bytes.
- **Getters instead of fields** in all of a function are worth a try each: `scratch` programs that did
  that by themselves, one field at a time, and kept what made the diff shorter found
  `EEUCGate::FUN_00601fc5` and took `EEUCTransport::FUN_00609869` from 85 lines to 3.
- **Behaviours are tested by what they call** (`tests/ee/Watch.h`): each callee is replaced by one that
  writes down its name and arguments and answers at random. It found a condition the wrong way round in
  a function (`EEUCBasicCitizen::FUN_0061ad41`) whose different order of blocks had hidden it.
- **The budget counts what is still to come.** Inline calls behind a place
  lower what is left there: `unit->GetClass();` a few times at the end shows
  how many getters are missing (then look for fields that were read through
  one), in the middle it only counts for what is before it.
- **`fld x; fild; fadd st(1)`**: the integers were in locals first.
- **`mov [ebp-4], 0` at a function's start**: the flag of a conditional
  temporary with a destructor, such as a `GE2DPoint` within a `new`.
- **A message's vtable before its fields**: its constructor assigns them in the
  body, in the order that shows.
- **A `const` accessor** can be inlined where the same one without it isn't.
- **A call through an import that ours has inline**: a template that lle
  exports; the bodies mustn't be in its header (`UIListBox.h`).
- **`push 1` each time, or a register with 1**: which one, depends on how many
  uses `this` has. Not controlled yet (`EEAJoinOrHostAGame::FUN_0040164c`).
- **Less inline, more finely**: how many `size();` stand at a function's end sets how much is
  expanded before them. `EESMEffect` has functions that match with 4, 5, 8, 12, 20 and 100, and with no
  other number: count up and compare.
- **`operator[]` stays a call** for a vector that comes through a getter, where the member itself is expanded.
- **`return x >= 0 ? keseOK : 9;` and `x < 0 ? 9 : keseOK`** aren't the same code; nor are
  `if (x != a) f(1); else f(2);` and `f(x == a ? 2 : 1)`.
- **An equivalent's `switch` with fewer cases** looks like other registers: `EESMEffect::FUN_005b1f5b` had an
  `if`/`else` where unknown orders do nothing. A test by what it calls (`Watch.h`) found that, a building's
  parts in 005b32cb, and calls in another order; campaigns had run without a difference.
- **`lea eax, [eax + DAT - x]`** for `array[index - kFirst]`: the array is a member and is reached through an
  inline function of the object it's in. Straight, it's a `sub`.
- **`if (list->Get(i) == keseOK) {...}` around everything** where a decompiler shows an early `return`: the
  end is shared.
- **Scratch and saved registers of a form's controls** go by the order of their declarations: the loads come in
  that order, and `esi`, `edi`, `ebx` go to the ones used most, among equals to the first.
- **`push [x]; jmp; push [y]` before one call** is an `if` with two calls. A `?:` has the values in a register.
- **`mov ecx, obj` one instruction off** among floats: the terms' order. `a.SetTop(top + (bottom - y))` and
  `a.SetTop(bottom - y + top)` compute the same with the same instructions, in another order (`0063edda`).
- **A point that is copied by a call in one place and straight in another**: `rectangle.GetTopLeft()` and
  `GE2DPoint(rectangle.GetLeft(), rectangle.GetTop())` (`0063e90f`).
- **"Only registers differ" has to be shown.** `005c69b0` differed in two registers and one jump's target: the
  assignment behind the `if` was inside it in ours. `tools/emutest.py ADDRESS --search 30` says so in half a minute.
  `005cb9af` was one more: an error that is worked out and then forgotten. The emulator can't get behind a
  list that only `push_back` fills, since it doesn't run calls: look at its count of branches, and write a test.
- **How much is inline, by hand**: `v[i]` and `v.begin()[i]` cost differently. A deque's `erase(at, at + 1)`
  for `erase(at)`, `!(at == end)` for `at != end` and a `bool &` for a setter leave more inline before them;
  `v.size();` at the end leaves less, and the number counts exactly (`EEAirTrafficControl`: 1, 4 and 10;
  `0052599b`: about 70).
- **Which import or argument gets `ebx`** goes by how often it's written in the source, not in the code: in
  `0052599b` four lines stand in both branches of an `if`, and the compiler joins them. Written once, 40
  registers differ. A setter in place of an assignment moved an `fstp`.
- **An instruction before the end of a small callee**: `00526bae` looked like a getter of a row's address,
  as its caller seemed to load a float from it. It has the `fld` itself, of another field, and the caller's
  jump goes behind its own. Compare where jumps go, and read the callee.
- **A result in a variable that is returned after the block it's from** (`result = F(); } return result;`) gives `call; ret`; straight, the
  compiler jumps to the last call. A function that is only jumped to is counted by Ghidra as a part of the one that jumps; `fcompare` ends it at the jump.
- **`UIControl *control = form->GetControlById(id)`** in a local of its own, before the `dynamic_cast` of it.
- **`list->GetDataArray()[i]`** and `list->GetLine(i)` aren't the same code, nor are `begin()[i]` and `[i]`.
- **A `const_iterator`** gives a loop that isn't turned round, with its test at the top, and other registers.
- **Locals at the function's start** have places of their own on the stack; those of a block share the parameters'.
