# The unit AI scripts: `.tai`

What a unit does by itself is a state machine, and the machines are text
files: `unit ai scripts\*.tai` in the data archives, 58 in Empire Earth and
72 in The Art of Conquest. A script says which trigger leads from which state
to which. What a state does and when a trigger is true is code.

`tools/tai.py` reads them. `make tai-check` parses every one of both games
strictly, checks each word, compares with what the original's reader would
make of it, and writes it back byte for byte. `show` prints a script's whole
machine, `lint` finds what can't work, `words` counts the words. The words
are in `config/ee/unitai.tsv`, each with the functions that carry it out.

Addresses are `ee`'s unless marked. The Art of Conquest's reader is the same
code, instruction for instruction, and its evaluation differs in offsets and
one more call when the state changes.

## Grammar

```
script  = (include | state)*
include = '#include("' NAME '.tai")'
state   = NAME '{' trigger* '}'
trigger = condition outcome+
condition = NAME | ('anyof' | 'allof') '(' NAME (',' NAME)* ')'
outcome = 'true(' STATE ')' | 'false(' STATE ')' | 'remove()'
```

White space and `//` comments may stand between tokens. There are no numbers
or other arguments: ranges, times and chances are in the code and the
database. This is what the shipped scripts keep to, and `tai.py` refuses
anything else, except a `;` after an include, which one script has.

**From the code** (00619b9d and its helpers): every keyword above, the
comments, and what follows.

- An include is read in place (recursively). A state that appears again is
  extended, not replaced.
- A trigger with one condition, plain or in `anyof`, **replaces** an earlier
  one of the same state with that condition, in its place. That is how a
  script changes what it includes. With `remove()` for an outcome it deletes
  it. Other triggers are always added at the end (00618ed9).
- `true` and `false` each name the next state. Without the one that applies,
  the next trigger is tried.
- Names are case-sensitive. A state that's led to but not defined exists,
  without triggers (00618be0), and so does `Idle` always.
- The order of triggers matters: the first that decides wins.

**Only from the scripts**: that each trigger is on a line of its own with its
outcomes. Includes come anywhere between states, and in 25 of the 58 one
comes after a state. Then it's the included script that replaces.

**What the reader does with errors: nothing.** There is no message anywhere
in it.

- A missing file is skipped (`FSPath::FindFile`; so a loose file wins over
  the archive, docs/FORMATS.md, "Which copy wins").
- An unknown trigger or state gets the id 0, `Invalid`. As a trigger it's
  never true.
- One `/` already begins a comment (00617b42), and the comment takes the
  line's end with it: words on both sides join if no other space is there.
- An include's name is cut out by length, as if the line ended in `.tai")`.
  With a `;` after it the name is wrong by a character.
- A state with nothing between its braces is misread: `}` is taken for a
  condition. No shipped script has one.

## Words

241 triggers (registered in 00617cfc) and 162 states (00619030); The Art of
Conquest has 250 (aoc:0062a8e5) and 167 (aoc:0062bd05). Both counts include
`Invalid`. No id changed between the games. `GarrisonUpgrade` and
`LoadableUnitLoaded` are two names for one trigger, 12007.

The Art of Conquest adds

- triggers `AmmoExhausted`, `AttackerInWeaponRange`, `CargoIsEmpty`,
  `EnemyUnitUndetectable`, `FlyOffMapAfterAttack`, `GoalIsNotCalamity`,
  `LocationInSpace`, `ReachedBottomOfSpace`, `UnitHitSpace`;
- states `FadingOutInSpace`, `HitTarget`, `KillSilently`,
  `SendParatrooperPlaneOffMap`, `SpecialLocation`, `SwitchToAttackGround`,

and drops the state `Stop`.

The port has them all. Those that are in spaceships' scripts are `LocationInSpace` (5031), `UnitHitSpace` (5033),
`ReachedBottomOfSpace` (5034), `SwitchToAttackGround` (2033), `KillSilently` (6008) and `FadingOutInSpace` (6009). `HitTarget`
(6007) does what `Dying` did for a projectile, its damage too, and `Dying` is then as any unit's. Paratroopers' planes have
`FlyOffMapAfterAttack` (1009), `SendParatrooperPlaneOffMap` (1023) and `CargoIsEmpty` (5032), the radio man
`SpecialLocation` (2032), and attackers the rest (2058 to 2060, and 5030).

62 triggers are only names: no class or goal tests them, so they're never
true. The scripts use two of them, `BoardedTransport` and
`UnitNotInWeaponRange` (docs/BUGS.md). States without an action, such as
`UnderAttack`, `LookForEnemies` and most `Check...`, only choose the next one
on the following tick.

`unitai.tsv`'s columns of functions come from interpreting each function's
machine code for every id. Some were read by hand to check it, not all.

## What it becomes

`dbobjects`' field `script` (+0xec) names an object's script. The class's
constructor (`EEUnitClass`, 0061c35b) gets the machine from 00619ac0, which
keeps every script it has read by name, and stores it at +0x370: a map from
state id to `EEUnitAction`. Units of all kinds with the same script share it,
and a unit's present state is the pointer at its +0x1e8.

The reader and the machine are `src/ee/EEUnitAction.h` and `EEUnitTrigger.h`,
the class's part, entering states and testing triggers, is in
`EEUnitClassAI.cpp`.

| `EEUnitAction` (0x28 bytes) | |
| --- | --- |
| +0x04 | its triggers, a vector |
| +0x14 | its name |
| +0x24 | the state's id |

| `EEUnitTrigger` (0x40 bytes) | |
| --- | --- |
| +0x04, +0x14 | its conditions, two vectors |
| +0x24, +0x28 | the actions for true and false |
| +0x2c, +0x30 | their state ids |
| +0x34, +0x38 | two floats, 100.0 with a state for true or for false, 0 without; nothing found reads them |
| +0x3c, +0x3d | `anyof` (the default), `allof` |

## How it runs

On the physics thread, in each tick, for every unit in turn (step 10 of the
tick, docs/SIMULATION.md), unless the unit is suspended (+0x33b):

1. 005f0f7e evaluates the state's triggers in order (00619ff5). `anyof` and
   `allof` stop at the first condition that settles them (00618ccb).
2. If one decides, the unit gets the new state and **enters** it: the class's
   virtual +0x74 (base 0061ad41), which often passes it to the goal's +0x40.
   That's at most one evaluated change per tick, though entering a state may
   set another at once.
3. The class's virtual +0xb4 does the work of every tick: moving, turning,
   reloading.

**A condition** is asked of the unit's goal first (`EEUnitGoal` +0x64, base
0062871e), then of its class (`EEUnitClass` +0x9c, base 0061b677). Testing
can change things: `NewTargetSelected`, for one, gives the unit its new goal.
So the order of conditions is part of the behaviour, and a port must keep the
short circuits.

The answer is 0 for no, 1 for yes and 2 for yes from a goal that isn't the
unit's current one: the goal that's asked is the one at the unit's +0x1ec. If the
goal that answered isn't the unit's current one any more, the unit
changes goals (005ee965) and the state is evaluated again, or it goes to
`Idle` if it has none left.

**Of the class's triggers** these do more than look: `EnemyUnitSpotted` and
`CanISeeEnemy` give the unit an order to attack what they find (0061ac11, at
most once per `dbobjects` field_1dc), `NextWaypointRetrieved` and
`NoMoreWaypoints` drop its searches for a way, `ArrivedAtMoveWaypoint` and
`NoMoreWaypoints` clear its collision state, `ObstacleDetected` starts its
count anew. An order to go that isn't forced (0061c251, an attack move)
makes a unit look for enemies, pursue them and not flee, whatever its
behaviour says.

**Timers** (`OneSecondElapsed` and the like: 1000, 1500, 2000, 3000 ms) count
game time from the goal's start.

**`Idle`** has a throttle of 350 ms that is the wrong way round
(docs/BUGS.md): it's evaluated every tick. No unit was seen to go blind by it.

**The code sets states too**, by id (005efcf0): orders and goals begin with
`PrepareToMove` or `InitialAttackState`, damage sets `UnderAttack` (006172bc,
only from `Idle` and if the script has the state), death `Dying`. It is
ignored if the unit is already dying. Some states need no trigger, as
entering them removes the unit or sets the next one: `Dead`, `Kill`,
`FleeDanger` (00620687), `PostCalamityFlee` (005edf00), `EmergencyTakeoff`
(in 005fbba0).

## Random draws

The scripts have no chance in them. The code draws from
`gPhysicsThread+0x18`, the simulation's generator, so these must happen in
the same order as in the original:

| when | what for |
| --- | --- |
| testing `ObstacleDetected` (in 0061b677) | scales a waiting time, 0.75 to 1.25 |
| entering `Idle` (0061ad41) | which of two animations, then a number up to the animation's count |
| entering `Stop` (0061ad41) | which of two animations |
| entering `FleeDanger` (00620687) | the distance, for some players only (+0x45c is 0) |
| entering `AnimalRetaliation` (0049ca4a) | flee or fight back |
| entering `FindUnexploredArea` (0060eda9) | where to look |
| entering `WaitForOpenPosition` (00611946) | which of two animations |
| entering `Circle` (005fa9f2, 005fbba0) | a choice at even odds |
| each tick of `ConvertEnemyUnit` (005fff1b) | whether the conversion succeeds |

The table covers the functions of the classes and goals and those they call
directly. Deeper calls (damage, path finding) weren't surveyed.

## What the scripts get wrong

`tai.py lint` prints it: triggers that can't be reached, triggers never true
for any class that uses the script (Empire Earth only), states not defined.
What matters is in docs/BUGS.md. Three scripts lead to an undefined state that
no code ends either: `prophet` (`CheckRange`, `ReacquireEnemyUnit`), `fishing
boat` (`ReacquireEnemyUnit`) and `land garrison` (`Advance`). It would take a
goal these units may never have, so that isn't counted as a bug.

In Empire Earth no object uses `aatank`, `active group`, `avoid`, `hero`,
`hurricane`, `hybrid building`, `land animal no attack`, `mobile weapons
platform`, `naval priest` and `sea no pursuit`.

## Open

- What is at a player's +0x45c, and the names of the functions here.
- The random draws below the first call.
- Which class tests what in The Art of Conquest, for the words both games
  have: the table gives `ee`'s.
- Nothing here was watched in the running game.
