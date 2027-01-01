# The computer player

The opponent that builds, researches and attacks: how the original's works, how it
cheats, where it's weak, and what one of ours needs. What a single unit does by itself
is [UNITAI.md](UNITAI.md).

Written so far: `EEComputerPlayer`, its resource areas (`EECPResourceCenter`),
`EECPCivilizationManager`, `EECPResourceManager`, `EECPBuildManager`, `EECPUnitManager`,
`EECPResearchManager` and what chooses its soldiers (`EECPUnitSelector` with
`EECPUnitSelectionGroup`, `EECPCombatStrategy` and `EECPUnitRequirement`), in `src/ee/`. Of
`EECPCombatManager` there is all that begins an attack, answers a flare or makes a group for
an epoch or a scenario; its groups too (`EECPAttackCommander`, `EECPAttackGroup`,
`EECPAGOrder`), the subgroups that fight (`EECPAttackSubGroup`) with all their kinds
(`EECPASG*`: land, air, helicopters, sea, submarines, transports), and the units in them
(`EECPASGU*`), a prophet's choice of a calamity and a hero's among it. What it knows of the
others (`EECPIntelligence`), its defence (`EECPDefenseCommander`, `EECPMilitaryAidPackage`)
and its scouts (`EECPExplorationManager`) are there, too, and so are its walls (`EECPWallManager`),
its free units (`EECPPersonnel`) and what it says (`EECPPlayerInteractionManager`).

**(cheat)** in the text marks what a human couldn't know or do; the list is under Cheats.
Addresses are `ee`'s. **code**: read in the code. **seen**: watched in the running game
too, with the probe below. Names of functions that nothing proves keep their addresses.

**In short: it cheats, and most of it doesn't depend on the difficulty.** It pays 1 % of
every price, nothing for an epoch, gets the unit upgrades of an epoch free with it,
knows every resource on the map and every unit of every player, and on Hard its units
shoot at what they can't see. It doesn't gather faster.

## What drives it

`gArtificialIntelligence`, step 13 of the simulation's tick
([SIMULATION.md](SIMULATION.md)), 0042f395: when the game's time has reached its
`+0x18`, it updates **one** computer player, the next in the round (`+0x1c`), and sets
the next time to now + `+0x14`. So it runs in the physics thread, on every machine of a
multiplayer game, on the shared generator.

0043f91a updates one, if it's active (`+0xef9`):

1. The first time: priorities, the first attack's time, the resource areas, a name and a
   civilization from a list (0043d3ab), the extra resources.
2. Every 30 s, the priorities (0042f912). Every 10 s, its population limit (0042f7a5).
3. Every 10, 6⅔ or 3⅓ minutes by difficulty, one more resource area becomes its own
   (00430b98).
4. The managers, below.

| class | at | update | what |
| --- | --- | --- | --- |
| `EECPCivilizationManager` | `+0xb90` | 0046e2c7 | epochs, numbers of buildings, repairs, town centres; owns the next five |
| `EECPResourceManager` | civ `+0x38` | 0048d263 | who gathers what: idle citizens every 10 s, balance every 5 s |
| `EECPBuildManager` | civ `+0x3c` | 00468540 | one building every 3 s, from a list per epoch |
| `EECPResearchManager` | civ `+0x40` | 00486a74 | technologies |
| `EECPUnitManager` | civ `+0x44` | 00490ad6 | training, from a list per epoch, citizens first |
| `EECPWallManager` | civ `+0x48` | 00499e20 | walls and gates |
| `EECPCombatManager` | `+0xb8c` | 004720d8 | attack groups (`+0x48`), defence (`+0x4c`), intelligence (`+0x50`), who belongs where (`+0x54`) |
| `EECPDiplomacyManager` | `+0xb94` | 006048ab | **empty**: 8 bytes and no code |
| `EECPExplorationManager` | `+0xb98` | 0047b395 | scouts, every 30 s |
| `EECPPlayerInteractionManager` | `+0xb9c` | 00484eb3 | what it says to a human: taunts, answers to an ally |

`EEComputerPlayer` (0xf08 bytes, vtable 008264c0) is an `EEPlayer` like the human's
`EEHumanPlayer`. The two differ in virtual functions, and that is where half of the
cheating is.

## Settings

**dbcpbehavior** has 128 rows of up to three values (`a`, `b`, `c`; often easy, medium
and hard, or a range). 00431697 copies them into the player, where the scenario effect
for AI variables (`EESETSETSetAIAttribute`, 005b0581) can change them: row *i* is
variable *i*, and its name in the editor is string 28000 + *i* of `Language.dll`, its
help 28500 + *i*. That is the evidence for the names `tools/scn.py` gives a scenario's
computer players (`COMPUTER`).

**Difficulty** is `+0xba4`: 0, 1, 2. What it changes:

| | easy | medium | hard |
| --- | --- | --- | --- |
| first attack after 20 to 40 min, times | 2.9 | 1 | 0.3 |
| then every 14 to 17 min, times | 1.4 | 1 | 0.9 |
| size of attacks | 80 % | 110 % | 200 % |
| population limit, below | 70 % | 90 % | 140 % |
| 50 to 70 min an epoch, times | 1.5 | 1 | 0.75 |
| after another's epoch, 1 to 12 min, times | 1.5 | 1 | 0.7 |
| another technology after 100 s, times | 2 | 1 | 1 |
| warships kept (deathmatch) | 0 (6) | 2 (8) | 3 (10) |
| military buildings at least (deathmatch) | 2 (2) | 1 (3) | 2 (4) |
| next resource area after | 600 s | 400 s | 200 s |
| price it pays | 1 % | 1 % | 1 % |
| improves its units' attributes | no | yes | yes |
| holds its soldiers back before its first attack | yes | yes | no |
| its units see their targets through the fog | no | no | **yes** |

Deathmatch has its own factors for attacks: 25, 17 and 8 % of the times above.
Difficulty comes from the game's settings (00918c14), one for all computer players. A
scenario can set it for each.

**Toggles**, effect 005b16ef and check boxes in the editor: active `+0xef9`, attack
`+0xef4`, defend `+0xf00`, build and repair `+0xefc`, explore `+0xefd`, gather `+0xeff`,
ignore the human's level `+0xf02` and, called just that in the editor, **cheat
`+0xefb`**. All but `+0xf02` start on. Nothing but a scenario switches cheating off. Of
the 945 computer players in the shipped ones 237 pay in full, and most of the rest have
a price of their own, up to 200 %.

## How it decides

**Priorities** (0042f912). Its stance (`+0xa28`: 0, 1, 2) gives an order of ten tasks; a
task is left out if a resource it needs is below a threshold (rows 55 to 63), some at
the end are shuffled, and the first five run for the next 30 s: advancing, gathering,
research, training, building, defending, exploring, improving units, granaries. Defence
is always in when it's under attack. A task that isn't chosen just stops for that time. The one called granaries builds houses
(0046d06b), and the tenth, number 5, does nothing.

**Flares**: when an ally sends one, 0043d724 has the combat manager answer (0047111d): it
sends soldiers there and says so in the chat, or says why not. To a place on a
continent goes the nearest group that can get there, and if that one is fighting the next too,
until one that isn't. A new group is always made as well: how many are on their way already
is counted, against a limit by difficulty, but then nothing is done with it
([BUGS.md](BUGS.md)). On open water only one that is already answering a flare goes, if it's
within about 17 tiles or has nothing to do.

**Economy.** Citizens are 45 % of the population limit, trained ten at a time (five on
islands). Resources are grouped into areas (`+0xb4c`), sorted by distance from its
capitol; an area is its own when it's near or its turn has come. A citizen goes to the
first area with a free place at the resource that is short, and a settlement is built
where the way is over 6 tiles.

**Who gathers what** (`EECPResourceManager`): what its tasks cost is added to a need for
each resource (0048b9e9) and taken off when paid (0048d050). Every 5 s (0048d0a2) its
gatherers are divided by the shares of the needs, at least one for each resource needed,
and for stone, gold and iron no more than there are places at the deposits of its areas.
Every 10 s (0048a554) idle citizens, and those waiting at a full deposit, fill what is
short. For food in this order: forage bushes with a drop-off next to them, farms nobody
works, animals within two drop-off distances of a settlement or town centre, bushes
without a drop-off, bushes farther away, animals up to six distances away, a new farm,
or on islands a fishing boat, eight at most. For wood the nearest forest of its
continent, a single tree only for fewer than 8 citizens. For stone, gold and iron the
farthest of its areas first. On islands citizens go to a deposit of another continent by
transport (0048a382), of which it keeps up to four. Who is left over goes to gold, iron,
stone, then wood (0048a1ae). A bush or deposit near armed units of others (004660b9), or
less than 10 tiles from the nearest town of a player that isn't its enemy, is left alone; a
bush or a deposit has to be on a tile it has explored, a tree or an animal hasn't.

**Buildings** (0046cd18, every 30 s): of each kind, one for so many units it has, up to a
maximum (rows 30 to 42, 95, 108, 109). What counts (0046c777): for a military building the
units that can be made there; for farms, universities, temples, hospitals and towers
everything that isn't a building; for antiaircraft guns its buildings. Of a military kind
that it has none of it builds the number above at once. Docks and naval yards are left out on maps with
flag 2 of `+0x181730` set, airports until its first attack. With no farm being built it
builds a granary instead, whose farms come by themselves. 0046d77d repairs what is under
80 % every 31 s, each with the nearest idle citizen of the continent. A site nobody
reaches is given up after two minutes, refunded and queued again. **It never builds a
wonder**: 004860d6 leaves out the technologies of that kind. Its first update does queue
one (0046e2c7), the Time Machine, technology 14020, whose building is of an epoch that
the game doesn't have.

**The builder** (`EECPBuildManager`, 00468540). It has a queue for each epoch. Every 3 s
it goes from the oldest epoch to the present one, takes the first of a queue, and starts
the first building that may be built now; what may not goes to the end of its queue, and
so does what finds no place or no citizen (0046580a). It asks for a place first and then
for the nearest citizen who can get there, and puts the site down itself. If a temple,
university, hospital, farm or granary finds none, or a dock or naval yard and it has one
already, it's forgotten instead. Every 2 minutes it sends
a citizen to each unfinished building that nobody works on (00465a8e). When a builder
dies another one goes, or the site is queued again with its place (0046569c). A site its
builder can't reach is taken away, paid back and queued again at the same place
(00465c9f).

**Whether a building fits** (004686e0), on top of what holds for a human:

- its tile is in the path area it builds for; a dock's or naval yard's shore is;
- no armed unit of others is around, a region of the influence table each way, or one
  tile on small island maps (004660b9; one that won't look for enemies for another minute
  doesn't count);
- it's more than 3 tiles from its settlements, town centres and capitols, 4 from its
  gates (not on islands), 2 from the ends of its runways, and a farm isn't on a forage bush;
- it closes no way: of the ring of tiles around it, those a citizen can walk on have to
  be in one piece. A dock needs 3 tiles in the ring where a boat can go.

**Which place it takes** (00467b1e), the first that fits:

| building | where |
| --- | --- |
| barracks, archery range, stable, the factories and laboratories (00466c20) | in its own areas, one after the other, so that they spread evenly |
| settlement (004668cf) | the first area that has no drop-off |
| temple, university, hospital (004668cf) | of the areas with a drop-off, first where the fewest resources have that effect already |
| granary (00466abe) | the first area with room for the farms around it, from just outside the drop-off's distance to 29 tiles farther |
| farm | where one was laid out with the granary and nobody has begun it |
| house (0046d06b) | isn't chosen here: the civilization's manager gives the place |
| dock, naval yard (00466c95) | the coast's tile nearest to its start that is over 8.6 tiles from its other docks and yards |
| airport (00466235) | 5 to 99 tiles from its start, with room for a runway of 4 pieces, else of 3 |
| tower (00466ed4) | on islands on the shore nearest to each of its towns; else at the mines of its areas (004874f6); else within 5 tiles of a gate; else in a choke point next to a town. Never where another tower is within 1.5 times its range, or twice for the last |
| antiaircraft gun (004665a0) | beside a capitol that none reaches, else a wonder, else the place with the most buildings within half its range |
| wonder (004679b2) | around its start with 10 free tiles, then 8, down to 2; it needs its walls' plan |

It never looks at what a place is worth against an enemy: height, chokepoints and the
direction he comes from play no part, and nothing is ever moved or given up.

**Where in an area** (004874f6): one site at a time for each area. Guard towers near its gold
and iron, toward the town centre and apart from each other; settlements in the middle of
the area; houses around the town centre, for its morale, two tiles away from resources;
military buildings from the outside inwards; temples, universities and hospitals next to
resources that the effect of the others of their kind doesn't reach yet.

**Town centres and capitols** (0046e51e, 0046e817; rows 99 and 100, minutes): from time to
time it takes one of its settlements, and one of its town centres, at random, if it has
2.5 times the citizens and fishing boats that are missing in it or can pay for them. Idle
citizens go in, each new one too, until it becomes the next kind (0046ca7e, 0046e0b9). A
town centre on islands gets citizens trained for it.

**Epochs** (0046c966). The time is random (table above) and goes by the best human's epoch
(0046d436). 0046de8c multiplies it by a factor if it's ahead of him and divides it if it's
behind, but **nothing ever sets that factor**, 008d0f40, so it's 0 ([BUGS.md](BUGS.md)):

- ahead, the time has come at once. Then 0046c966 looks every minute whether the human
  has caught up, and only then goes on: it never gets ahead by more than one epoch.
- behind, the time is 2³¹ ms later, 25 days. It only advances once somebody else does:
  00431533 then sets a new time, 1 to 12 minutes from now (1 to 2 if that is epoch 9).

With `+0xf02` set none of this applies. Before it advances it does the research that the
epoch requires, and what it has queued of older epochs is forgotten.

**Research** (`EECPResearchManager`, 00486a74), one technology at a time, about every
100 s (`mResearchSeconds`, times 0043118f by difficulty):

1. It takes what it can research now, without the epochs and wonders. First comes
   anything whose effect helps citizens or gathering, wherever that is researched; if
   there's none, one drawn at random whose building it has.
2. It wants more in stock than the price, but by its own prices, so 1 % of them
   **(cheat)**. To ask whether a technology is possible it gives itself the price for a
   moment and takes it back (00485c8f).
3. The order goes to the building with the shortest queue. Without that building, it has
   one built first.

The last five it chose are kept, and what it chooses says nothing about its enemy: no
technology is picked for the units it has or fights. For the next epoch (004860d6) it
takes the cheapest of those that meet each requirement, as many as are missing. If there
are none at all to research for one, it's **given** the requirement (005bd9b8) **(cheat)**.

**What it trains** (`EECPUnitSelector`, 00494f0d). A group for attack or defence comes with
a strategy (`EECPCombatStrategy`): how many, and requirements (`EECPUnitRequirement`) that
say what of. In this order:

1. *What there is* (00495adb): classes it can make now, and its free soldiers. For an
   attack also idle ones of groups that defend. Of each kind of unit only the classes of
   the newest epoch stay, besides transports and a few sets of older ones.
2. *A count of the enemy* (00495c89), made anew at that moment from the enemy's own list
   of units, seen or not **(cheat)**. Everything below goes by it.
3. *The size* (00495569): a share of the enemy's number of soldiers, drawn between two
   settings, for an attack times a factor by difficulty; at least 1. No more than there is room for:
   the free population, plus what it may kill of its own (00430d40, 0042d0de: the old
   ones and citizens too many). If the target is a wonder of a team that has enough of
   them to win, all citizens beyond five may go. What still has no room is taken from
   soldiers it has, the most numerous classes first.
4. *Air, sea and land* (00495033). Aircraft from epoch 10 on. Their share is a sum of
   chances: 10 to 30 % if the enemy's newest town is on another continent; 20 to 40 % if
   that town is worth over 1.5 times its own newest and the enemy has no more towns than it; 5 to 20 % if the enemy
   has no more antiaircraft units than it has itself, else 20 to 35 %; all times 0.9 to
   1.35. Ships: the share of water on the map times 0.85 to 1.15, corrected by which of
   the two is stronger at sea; none with under 100 tiles of water. Both are then moved
   towards the shares of the enemy's own army by a setting, rows 111 and 112. These are the
   weights for ships and for aircraft, as the scenario editor names them, but **each is used
   for the other** ([BUGS.md](BUGS.md)): 0.6 for aircraft and 0.7 for ships. The rest
   goes on land. What can't be made at all in one goes to another at random (00494b46).
5. *Fit for it* (00496134): classes that aren't marked for attack, or defence, are dropped.
6. *The requirements*, one after the other:
   - **counters** (0049352a): each class the enemy has gives points to the kinds of units
     that counter it, 3, 2 and 1, however many there are of it. Of the classes it can make, shuffled, it takes
     the first 3 to 5 with points (2 to 6 on land), each as often as it has points. Then
     80 % of the group (row 53; 40 % on islands, row 110) is drawn from these, or is a
     siege unit by a chance (row 54). A free unit of the first candidate goes before any draw.
     Two kinds of land unit are limited by row 119.
   - **the most numerous** (00492bae) of the soldiers it has, up to nine classes.
   - **special** (0049400d): priests, prophets, heroes and aircraft carriers, each by a
     chance, 1 to a maximum, and no more in all than a share of its population. The first
     three only for a group that has units on land.
   - **specified** (004929ab): a class, a kind or a type that the caller names. A building
     among them is ordered from the builder.
7. *Favourites* for what is left (00492faa): one class for air, one for sea and one for
   land, drawn again each epoch (00430492, 004305bd, 00430367), or a random one if the
   favourite can't be made.

So against a mixed army the counters are nearly random: ten archers weigh as much as one
elephant. What a unit costs, or how the last fight ended, isn't looked at.

**How it trains them** (00490ad6): what it is to train stands in one list per epoch, each
order a class, a number and the town or continent where they're to be. There's room for the
population's limit, less who is there and who is in training.

1. If this is one of its tasks at the moment (`mIsActive`) and no citizen is queued or
   being made, it orders citizens up to their share of the limit (`mCitizenShare`), ten at a
   time, five on islands.
2. One transport, if one is ordered and can be paid, whether there's room or not.
3. Then the lists, from the first epoch to the present one. An order that fits and can be
   paid is trained whole, else one unit of it. If it can't pay for a whole order of others
   than citizens, that one waits too while they outnumber the citizens and citizens are
   ordered.

A new order (0048fb70) is added to one that's there for the same class. If it has no
building for it, it has **every** kind built that could make the unit, the cheapest first,
not only one. An order goes to the buildings of its town, else of its continent, else of
the continent that has most of them (0049014f): sorted by the length of their queues, and
dealt out one unit each in turn. A building that is lost gives its queue back as new orders
(00490866), and a new one takes a share of the others' (0048ee84).

**Who builds** (0048f463): the nearest idle citizen from whose path area one gets there,
for docks, naval yards and guard towers also one who is on a continent whose shore the
site touches. For a farm, not one who works on a farm. At the map's edge anyone will do,
whether he can get there or not.

**Attacks** (0046f4ff). `EECPCombatManager`'s update (004720d8) runs the groups under way,
defence and personnel first. A new attack begins only when the time for it has come
(0043121e; `mUnknown60` skips that). The first time and the time between attacks are
drawn when the last began (0043dd2f). **It doesn't ask whether it is strong enough**, whether
the enemy is weak or away, or whether the last attack is over.

1. Of its enemies still in the game it looks at the humans only, or at the computers only:
   with both there, at computers with 10 % (row 91).
2. It counts the units of each of them, and its own, on the spot **(cheat)**, and finds
   three candidates:
   - of those whose units spread over an area that overlaps its own, with units of both in
     there, the one with the largest area of his own, not the largest overlap; else the
     nearest, by the middles of the areas. Both come from all units, seen or not **(cheat)**;
   - one who gathers a resource that it wants and has nobody at, the one with the fewest
     gatherers there **(cheat)**: a human sees only who is in sight;
   - the one who did it the most damage (`+0xa70`).
3. Rows 25 and 26 (71 and 20) are meant to be the chances of the first and the second,
   with the rest for the third. But the draw is from 0 to 1 and is compared with 71 and 91, so
   **it's always the first if there is one** ([BUGS.md](BUGS.md)); the others only count when
   it has no enemy with units in the first place.
4. The group (00450f36) is gathered from its soldiers, or trained for. A place comes
   from the target's list of buildings, weighed by value and defence (0047d258) **(cheat)**. Land,
   sea, air, helicopters, submarines and transports have subgroups of their own
   (`EECPASG*`), a unit in one a state machine (`EECPASGU*`). See Groups, below.
5. If it's losing its last buildings (under 9) after its first attack, it sends
   everything (00475120).

What makes it attack out of turn:

- **A wonder** (00472bc1, when an enemy gets one) **(cheat)**: it learns of it, and where it
  is, at once. 00472427 attacks it by everything it has if the allied wonders are enough
  to win or it's a capitol, else with 5 to 10, 10 to 25 or 25 to 40 % of its soldiers by
  difficulty, if it has at least four free. `mUnknown60` is set too, so the next update also attacks whoever is
  nearest to a victory by wonders. While that victory is close (`mUnknown61`), 95 %
  of its population may be soldiers instead of all but the citizens' share, and it attacks
  a wonder again every 150 s. The place comes from the enemy's list of units **(cheat)**.
- **An ally asks** (0046ffb7): it attacks what 00470ff5 finds of that enemy as it would a wonder.
- **An ally's flare** (0047111d), see above.

When it reaches epoch 10, in a game that began earlier, it makes a group to defend at once,
of special units and counters, and one of 1 to 4 units of class 163 if it can make them (00470e16).

**Groups** (`EECPAttackGroup`). The commander (`EECPAttackCommander`) keeps them, each with
a subgroup for each kind of unit in each path area. What a soldier and a subgroup do:

- *A new soldier* (00453cf1) goes to a subgroup of its kind within 18 tiles, the **farthest**
  of them, as the list is sorted the wrong way round ([BUGS.md](BUGS.md)); else it makes a new one.
- *The place on land* (00455ecf): the first in the list of the enemy's places that it can
  get to. *Aircraft* (00455d09): the first they can fly to. The list (0047d258) has his
  buildings and units, seen or not **(cheat)**, by the town they are in and by how much
  influence defends them. The functors that should sort it again for the group always say 0, so
  its order decides. *Ships* aren't given one of these places.
- *Ships* (0045462a) with 25 % attack a random building of the enemy's towns by their own or
  a neighbouring water **(cheat)**; else guard the place a scenario names, with a chance of 90 % or more; else a
  tile of their water; else the gathering place.
- *With nothing to do* a group goes to one of the places of defence (004769f7: chokepoints,
  heights, forests, towns, by chances), or to the gathering place.
- *A unit left over* (00453e10) guards its continent, in subgroups of up to ten of a kind.
  A new one gets a place for good: with 65 % its own town there that is worth most,
  else one of the four chokepoints nearest to the unit, at random; the whole continent if there
  is neither, or for ships and aircraft.
- *Transports* (0045656e): when a group on land has to cross water, by helicopter from
  epoch 11 on, if it has an airport or can make a transport that flies; else by ship, if there's water
  between where it goes aboard and where ashore. As many as it needs for the room its units take,
  chosen like soldiers, and trained for this group.
- *Better units* (0045720d): on medium and hard it orders upgrades of the classes that a
  group has, and pays them.

**How a subgroup stands** (`EECPAttackFormation`, 00451d3c to 00453c0d). Its units are sorted (00451db0), in
this order: *protected* ones (priests, prophets, heroes, and the hurt among the quarter that is nearest to
breaking), *fast* ones, *shooters* (range over 1), those of family 6 among them for themselves, and the rest.
They always stand in circles that face outwards, all around the same place (00452361): the protected, the
shooters, then all others; with half a chance they are half circles. The circles were meant to lie in one
another, but don't ([BUGS.md](BUGS.md)). Three arrangements in lines and wedges (004520b2, 0045218f,
0045227d) are written and never used. At sea each unit gets a number from 0 to 3 by its place (`+0x2dc`).

**When a group fights, and when it stops.** All kinds of subgroups are written, and which state
follows which is compared with the original's in an emulator (`make emutest`).

- A subgroup is one state machine, with a number for its state (table below). In most states
  it looks for targets again (0045be53) when a time is up, 1.5 s for each player in the game
  (0.5 s in a fight); 5 s more from 30 targets on, 8 s from 40, 19 s from 80. It looks up to
  20 tiles around the rectangle that its units are in. In between it only drops targets
  (0045ef78): those that are dead, inside something, no longer an enemy's, or out of sight. On
  Hard the last is not asked, unless the unit is a hidden one **(cheat)**.
- **It fights as soon as it has a target** (condition 1008, state 3000), on the way as well.
  When there is none left it goes on with its task, or takes the next.
- **No condition compares its strength with the enemy's**, and none asks for losses. Units
  aren't pulled back by health either.
- *It gives up a fight* only in one case (0045e325): the player hasn't begun an attack of its
  own yet (`mHasAttacked`), it's easy or medium and not a deathmatch, the task isn't an answer
  to a flare or a wonder, nor of kinds 10 to 12, and it's more than 6 tiles from its nearest
  town and from its allies'. Then it leaves for its nearest town (00459de3). An ally's is never
  chosen, though it was meant to be ([BUGS.md](BUGS.md)).
- *A task ends* (0045f1a3) by its kind. An attack on a place (0045f234) goes on while the table
  of influence says that the enemy has any strength in the region of that place, seen or not
  **(cheat)**, or, once he has no buildings, within two regions of it; and until the group is
  within 8 tiles, or in the same subsector, and has no targets. A guard's time is over after 10 s to
  2 minutes (0045f4f5), and then with half a chance.
- *It splits* (0045ccc3) at most once, if it has 3 units or more and doesn't guard a continent.
  This is asked while it gathers: with 35 % on easy and 65 % otherwise if its units stand in several places,
  into those; else with 10 % or 35 %: by continents if they are on several, with 25 % those whose
  `mUnknown64` is 0.7 or more, with 15 % the fastest or slowest half, else simply half.
- How careful its ways are (0045af8c) is drawn for each task: 0.8 to 1.1 (then 1) with 42 %, 0.1 to
  0.3 with 25 %, any of 0.1 to 1 otherwise.
- Between, a group on land waits for its stragglers, goes around walls (00449c96),
  and asks for transports when its way leaves the continent.

What it does when it gets into a state (0045e6d1), and what leads on from there on land
(`EECPASGLand` 004491dd; the first condition that is met counts, "its task's state" is 0045edf6).
Conditions and states have separate numbers. It decides every 2.5 s, in state 2000 every 0.5 s.
**code**, compared in the emulator:

| state | does | next |
| --- | --- | --- |
| 0 | asks its group for a task if it has units and none (004564fb) | no units: 1000; 1008: 3000; 1018: 1004; 3009: 6007; task over: 0; else its task's state |
| 1000 asks for units | nothing | 1021: 1002; has got them: 1001 |
| 1001 gathers | takes its units, waits up to 30 s | no units: 6007; 1020 or 1001: 0 |
| 1002 is given up | tells its group so | |
| 1004 begins its way | (00448f51) | its task goes on and it has units: 2000; else 0 |
| 1006 splits | tells its group so | 0 |
| 1007 has no room aboard | | task over and none aboard, no transport, or that takes none of it: 0; else 2005 |
| 1022 | goes to its task's place unless that's within ten tiles | 0 |
| 2000 looks for a way | (00448f51) | 4005: 8000; task over: 0; a way (1004): 2003; 1008: 3000 |
| 2001 goes | to the next point of its way (0045d347) | its task's state; 1008: 3000; task over: 0; has come, and a wall is in the way: 2002; all have stopped (1006): 2002 at a wall, else 2003; 3009: 6007 |
| 2002 breaks through a wall | attacks it | no wall any more: 0; its task's state; the wall is down, or it's another: 0 |
| 2003 next point | (00448f51) | its task's state; 1008: 3000; task over: 0; there is one (1005): 2001; 3009: 6007; else 2004 |
| 2004 end of its way | | 4005: 8000; its task's state; 1008: 3000; else 0 |
| 2005 goes aboard | | no transport: 0; task over and none aboard: 0; no room: 1007; all aboard: 2006; 1008: 3003 |
| 2006 is carried | | none aboard: 0; the transport stands, or goes elsewhere: 2007; not all aboard: 9002 |
| 2007 | | all aboard: 2006; none: 0; else 9002 |
| 3000 fights | nothing: its units do | no targets: 0; 1023: 3004 |
| 3003 fights while it waits for a transport | | no transport or task over: 0; no targets, or the transport is beside it: 2005 |
| 3004 retreats | leaves for a town, forgets its targets | all have stopped: 0 |
| 6000 | (00448f51) | 1008: 3000; not 3005 any more: 0 |
| 6002 guards | looks for a place, again after 10 to 120 s (0045e672) | 1008: 3000; task over: 0; 3010: 6008 |
| 6006 follows | goes to where its target is, again after 15 to 70 s (0045ec4e) | 1008: 3000; 3004: 6006; task over: 0; 1018: 1004 |
| 6007 returns | goes to where it gathered (0045df96) | there: 1002; 1008: 3000 |
| 6008 patrols | goes to another tile of the area it guards | task goes on: 6002; else 0 |
| 8000 waits for a transport | | none: 0; has come: 2005; 1008: 3003; task over: 0 |
| 9002 leaves the transport | | none aboard: 0; else 2006 |
| 10000 attacks | goes to the place unless that's within ten tiles | 1008: 3000; 3011: 0 |

The state of its task (0045edf6): kinds 1, 10 and 11 of a task guard (6002), 2 attacks a place
(10000), 7 and 12 follow a unit (6006), 8 returns (6007), 3 to 5 are for special kinds (6000, 6003, 6005).
Guards and attacks begin when it's within 8 tiles and has no more way to go; an attack
only while the enemy has strength there **(cheat)**.

The conditions (0045e888; 0044c6db adds those of a group on land):

| number | true if |
| --- | --- |
| 1000, 1013, 1015 | it has units; 1000 also if it won't get any |
| 1001 | all of them are in the sector where they gather, or as good as there, or the 30 s are over |
| 1002 | its task goes on |
| 1003 | it has no units, or is where it gathered |
| 1008 | it has targets |
| 1018 | it isn't where its task is |
| 1020 | it has its group split it, just now |
| 1021 | it has asked for units and none has come |
| 1023 | it retreats |
| 3007, 3009 | its task is to guard; to return, or it has no units |
| 3010 | its target is more than ten tiles from the middle of its units, or its guard is over (0045c9ce) |
| 3011 | its attack on a place is over |
| 10000 | the day's second half |
| 10001 | its enemy sees none of it: it looks with the enemy's eyes **(cheat)** |
| 10004 | it's where its task is |

**The other kinds** have fewer states, with the same numbers:

- *Aircraft* (`EECPASGAir` 00442dba, every 3 s; helicopters too) have no way to look for: from 0 they
  gather (1000), go home (1002) or take off (4001), which is where their task's state comes from. They
  guard, follow and attack like the others. Where the enemy is they have from the table of
  influence (00443899, 0045f4f5), seen or not **(cheat)**.
- *Ships* (`EECPASGSea` 0044ed11) decide at every update. A task leads straight to its state: 7 and 12
  follow (6006), 1, 10 and 11 guard (6002), 2 attacks (10000), 8 returns (6007). Between, they
  fight what comes near. They fire at walls and buildings on the coast unless it's easy.
- *Transports* by air (004455ef, every 2 s) take off (4001), wait for who goes along (8000: until all are
  aboard), fly (8001), and are done when none is aboard any more (8002). By sea (0044fb92) it's the same with
  2001 for 4001, and 9003 for 5 s when they are stuck. Which of the two is asked for is drawn.
  A landing place (0044b30d) is a random tile, 16 times, not too near to known enemies; with
  20 % it's at one of the enemy's farms.
- A group that waits for its transport ignores an enemy within ten tiles that has more than 15 % of its health
  left ([BUGS.md](BUGS.md)).

**The units** (`EECPASGU*`, base `EECPAttackSubGroupUnit`) are what a fight is made of, since a group in state 3000 does
nothing itself. Each has its own machine (004637de, every second): it attacks its best target (300), casts, or
goes for a calamity's victim (301), gets away when it has less than a quarter of its health and
is attacked (105), or from an enemy's calamity within 8 tiles (901), or is off the map (700).
It looks for a better target every 4 to 8 s (planes 2 to 4 s), and later the more players there are
and the more have looked in the same update.

*Which target* (00461854) is one number for each target of its group, and the highest wins; it
leaves the present one only for one that's 28 better:

| part | worth |
| --- | --- |
| chance to hit | up to 9 |
| `dbaiunittargeting`: its kind against the target's, by whether it's a plane, sees as far as it shoots, or not | up to 20 |
| nearness, up to 16 (planes), 20 or 24 tiles | up to 20 |
| what it's worth; how hurt it is | up to 8 each |
| its attack against ours, 0.01 to 1.5 | up to 13.5 |
| whether ours is made against its kind: no, half, yes | 0, 10.5, 21 |
| its level, up to 12 | up to 1 |
| an effect on an area: its, ours | 5, 10 |
| units inside it | 5 each |
| a player other than the one that is attacked | 10 |
| then: the wall in the group's way | × 1.75 |
| a building that can't shoot | × 0.4 |
| within its range | × 1.4 (× 1.1 for planes, × 6.75 for the kind 10) |
| a wonder, if the group is after one | × 3, and × 5 or × 0.25 by whose it is |
| for each unit that attacks it already | 6.8 % less, half of that for some, down to 2 % |

Then the way to it is looked for (004620df); a target that can't be reached or shot at is left out for a
while, with all others in the same subsector. What's in it is what a player sees of the
target, except its health as a number, its upgrades, and who attacks it **(cheat, a small one)**. No unit
asks what the others together could do: the crowd's part only spreads them.

So a better one can be put in at three places. The units' choice is one function (00461854), and one that
looks for the whole group (all at the weakest first, the dangerous ones before the near ones) needs nothing else
changed. Above it are: who is attacked, with
what and when (0046f4ff, 00450f36), and what a subgroup is to do next (`EECPAttackGroup`
00455ecf, 00455d09, 0045462a, and the condition 0045e325 for a retreat).

**How many soldiers** (0047049e): the population limit times 1 less the citizens' share
(55 %), less those it has. The limit is its own, above **(cheat)**.

**What it knows of the others** (`EECPIntelligence`, a file for each player, 0047cbcc). Every
30 s, and at once when an attack or a new group is planned, a file is made anew from the
player's own list of units; sight isn't asked for **(cheat)**. It has

- his *armies*: soldiers near each other, with their power, middle and range (0047c94a joins
  those that touch);
- how many units he has of each type and family, and which he has fewest of (0047f3f5), for
  the choice of what beats them;
- his strength: soldiers and citizens, weighed by row 12;
- how many deposits he gathers from, and how far his team is with its wonders;
- on demand, the *places to attack* (0047d258): his buildings, or his units if he has none, one
  for each region of the influence table, with how much he has around it (two regions far), and
  the worth of his main town on top if that's on another continent. The best defended comes first.

**Defence** (`EECPDefenseCommander`, 00476428). It looks every 8 s if a computer player isn't
to defend (row 94), else every 30 s, and first (5 + the player's number) s into the game.
45 % of its soldiers at most (row 20) are for it.

*How safe a town is* (004759ce). The enemies' armies are taken from the files **(cheat)**. Those
inside the town's outline count twice, and those outside once or more, within 55, 30 or 55 tiles
(easy, medium, hard; on easy 15 for a town that isn't a human's). The armies of the town's
owner count against them, within 15 tiles. What it needs is what's left of the danger by all the power
that its owner has, at most 1. The corner of the outline nearest to an army is a place that needs help.

*Each town has a state* (`EECPMilitaryAidPackage`): at ease (looks again in 35 s), or defended
(20 s) once it needs more than row 69 allows. Its groups are dealt out over the places in turn
(00480eff), unless they fight or are more than 35 tiles away. It asks for a new group while it has fewer than
places that need one, three at most, or, for a town of its own, twice as many while the attackers are
stronger (0048098a), with minutes between by row 114 (115 in a deathmatch), or row 4 for an
ally who is human. For a group it takes the idle one of land soldiers that is closest in strength, or the
nearest (00474835).

*A decision now and then* (00474cc8), first after a random time (row 89), then by difficulty
(rows 88 and 116). If it has fewer soldiers for defence than it wants, a new group is made: with
the chance of row 90 for the town that needs it most, or, with none in need, for the most valuable (in one
of four cases any of the best three); otherwise it attacks an enemy at random (0047462a).

*Groups without work* (004769f7), one after the other: a scenario's orders to defend come
first; then, for the kinds that can go there, forests (80 %), another continent (45 %), hills (35 %), a choke point
or a town by the chances that the kind of group has, and else the middle of the continent.
All within 35 tiles of where it is.

*Also*:
- *An ally* who needs it more is helped, one at a time (00474e85).
- *A deathmatch's beginning* (00474a6f): up to 20 soldiers of one random class at once, as many as are lacking.
- *The last stand* (00475120): once it has attacked and has fewer buildings than row 120 says, all
  its citizens attack an enemy at random.
- *Ships* (004779fa): on a map with more than 50 tiles of water it keeps a number of them (rows 5
  and 44), looked at every so many minutes (row 118). If its population has no room for them it
  **kills citizens** of its own.

**Scouts** (`EECPExplorationManager`, 0047b395, every 30 s). It wants a number on land, at sea
and in the air (rows 8, 9 and 10); at sea only with water on the map and technology 2023, in the air with technology
10008 and after its first attack. It makes the fastest class that can be made, isn't for a fight,
takes one place in the population and isn't older than the epoch before its own (0042db66). Older scouts don't
count, so new ones are made with the epochs. Where a scout goes is the unit's own work
([UNITAI.md](UNITAI.md)).

More of the defence, in `EECPCombatManager`:

- *A wonder* of its own or an ally's (0047283e): 30 to 40, 20 to 30 or 10 to 15 % of its
  groups by difficulty, fewer the harder it is, if it has at least four; all of them if the
  team has enough wonders to win. A new group comes too. 004700e9 does the same for an ally
  who asks, and halves the times until its defence looks again.
- *A place where it isn't safe* (0046fd28): it counts, by the regions of the influence
  table, where its units are in danger. A warning with a place counts five. Past 20 it calls
  its own defence there, by the same way as an ally's flare, and forgets the count.

**Free units** (`EECPPersonnel`). Whoever needs units (a subgroup, the scouts, transports for
citizens) asks here with a request (`EECPPersonnelRequest`): one of each of some classes, or certain
units, for a town or a continent. It's given what is free at once (0048260c), and the rest is trained. Every new
unit, and every one that a group lets go, is offered to the open requests first, in their order, then to the
army (00450e07), and waits otherwise. After 10 minutes a request gets no more: what is still in training for it is
cancelled (0048199a), and it goes on with what it has. Every 30 s (0048294d):

- *Room for soldiers* (00482e8a). With its population at the limit, no more than 5 transports and more
  of them queued than it has citizens to spare: it **kills units of its own**, 5 citizens and the
  surplus if there are more than 6 to choose from, or else as many soldiers as it's over the limit and 5 more.
- *A transport that nobody asked for* with units in it (00483d97) puts them out at random: from the air on a
  tile of any continent of land, from the water on the shore of a neighbouring one, up to 21 tiles tried.

**Walls** (`EECPWallManager`, 00499e20), from the third epoch on, for its town centers and capitols against
every enemy, the farthest enemy first in the list and so the nearest walled first; every 30 s one, if no other is being built.

1. The way from the enemy's capitol to its own town is asked of the path finder (004982ac). If he has no
   capitol, from his first unit. **(cheat)**
2. Along part of this way, lines across it are tried (004985c9): 20, 30, then 40 tiles long, in the middle (45 to 55 % of
   the way), then at 30 to 40 %, then at 15 to 25 %, nine attempts in all, one after the other. On a map without
   sea, or with more than two computer players, the parts come in the other order. A line has to close the way from
   side to side, keep a distance from its resource areas (0.75 of a drop-off's), and mustn't meet
   another wall. If all nine fail, the best line found so far that isn't built yet is taken (00499577).
3. The wall is ordered as an `EEMBuildWall`, executed on the spot, and the citizens who are to build it lose their other
   orders (00497c3f). Without a citizen it tries again 5 s later.
4. When the last part stands, a gate goes into its middle, as near as one fits (00498017, 00498431). Until then
   its own units are shut out, too, and if a part is lost before, there's no gate until
   the next wall. If the place of the gate still has a wall after all, the next wall waits 10 s at a time.

**What it says** (`EECPPlayerInteractionManager`, 00484eb3): that it
attacks or defends a wonder, comes to help by land, air or sea, can't come, attacks for an ally. Each message has ten
variants in the string table. Which one follows from the time and its number (`+0xca0`), never the same twice in a row; the same
message comes again after 5 s at the soonest.

**Calamities.** Every prophet weighs each calamity it can cast with an analyzer for it
(`EECPASGUProphetCalamityAnalyzer*`), casts the best, and changes its mind only for one
2.59 times as good (0040c03c). [Below](#prophets-and-heroes) is how.

**Random draws** all come from the shared generator (`gPhysicsThread` `+0x18`): times,
the shuffles, the kind of target, group sizes, favourite types.

## Prophets and heroes

Each is a unit of a group (`EECPASGUProphet`, `EECPASGUMechProphet` for the late epochs' and
`EECPASGUHero`, which cast as prophets do), with an analyzer for each calamity among the
technologies of its class (slot 0x88). All read in the code; no recording says how well
they do.

**When it thinks** (004637de of each): in state 300, attacking, and as it gets into it. An
analyzer is asked if the prophet has the power for its calamity (00409d66), and if it's worth
looking (slot 0x18):

| calamities | worth looking when |
| --- | --- |
| fire, earthquake | the group has a building among its targets, and enough of them: 5, or as many as the group has units, or the prophet is hurt and attacked |
| plague, famine | the same with a unit on foot or the like (`mTargetStats` +0xc) |
| hurricane | the same with a ship |
| volcano | enough targets; and more than 8, or a building, or it stands in a choke point, or the last target is in a town |
| the four that lower morale (calamities 14, 20 to 22) | two targets, or as many as the group has units, or hurt and attacked |
| time warp, teleport | three targets, or as many as the group has units |
| shield | always |
| inferno, nano virus, anti-matter storm | one target of their kind |

**What it's worth** is a random number first, then factors for what it would hit. The seven
older ones multiply, and have no least value; those of the late epochs begin with 0.35 of the
random number, add to it, and forget it if it comes to less than a threshold.

| | random | what counts | least |
| --- | --- | --- | --- |
| fire | 0.75 to 0.95 | 1 + 0.75 for each neighbour of the target with most of them | |
| famine | 0.45 to 0.9 | 1 + 0.25 for each neighbour, 1 + 0.035 for each citizen | |
| plague | 0.45 to 0.9 | 1 + 0.15 for each neighbour, 1 + 0.055 for each citizen | |
| hurricane | 0.6 to 1 | 0.28 for each ship, plus the levels of all it can hit | |
| earthquake | 0.35 to 0.7 | 1.45 with a wonder, 1.35 in the enemy's largest town | |
| volcano | 0.45 to 0.95 | how keen the prophet is on attacking (+0x64) + 0.65, 1.75 in a choke point | |
| morale | 0.45 to 1 | the best target's worth: level, ship building, whether the group fights its kind, whether another of the group aims at it, attack | 0.12 |
| time warp | 0.45 to 1 | the same with other weights | 0.5 |
| teleport | 0.65 to 1 | 0.35 of the enemy's worth and of its own unit's: made against that enemy 0.3, out of reach now, strong | 0.8 |
| shield | 0.25 to 0.7 | an enemy that attacks one of the group; 0.5 for the one it attacks | 0.05 |
| inferno | 0.35 to 0.9 | 1 + 0.15 for each neighbour, 1 + 0.025 for each citizen | 0.45 |
| nano virus | 0.35 to 1 | 1 + 0.15 for each neighbour | 0.35 |
| anti-matter storm | 0.25 to 0.7 | 0.05 for each aircraft, 0.1 for some kinds and 0.3 for others, plus levels | 0.5 |

In a town of its own the value falls to 0.25 (volcano), 0.02 (plague) or 0.05 (fire, famine,
earthquake, inferno, nano virus) of it, whoever is there: so it hardly defends a town with
them. The others don't ask.

**Where.** Hurricane, anti-matter storm and earthquake go for the target that's nearest to the
middle of all they can hit (00409065); fire, plague, famine, inferno and nano virus for one of
those with neighbours, meant to be the one with most of them ([BUGS.md](BUGS.md)); the earthquake for a wonder
first; the volcano for a choke point, or any building. Whatever is chosen has to pass the
game's own test for a cast (004a8952), so range and power are honest. If none does, the value
is 0.

**What it casts** is the best, with an order at once (0045cbea). While it's about to cast
something else, that stays unless the best is worth more than 2.59 times as much. The random
part is drawn anew each time, but doesn't reach that factor by itself. It gets stuck to a cast
that isn't among its choices any more ([BUGS.md](BUGS.md)).

**After a cast** it walks 4 to 12 tiles away (slot 0x80), 13 tries for a place on the same
continent. It **gets away** (slot 0x74) when it has nothing to cast and an enemy that can hurt it is within
six tiles: at once from one that it can't hurt; from others only with 40 % of its health or less, or with
less than its caution allows, and if one that attacks it is made against it, or stronger.

**Heroes** cast in the same way if they can, and fight like any soldier otherwise. They get
away with less than a quarter of their health, from an enemy within seven tiles that can hurt
them. Which hero is trained is chosen as for other units (0049400d); nothing keeps one with
the units it would help, and nothing here knows what a hero does for those around it.

**What they know.** Only the group's targets count, which it has from the same search as other
soldiers, so prophets don't see farther than those. Beyond a player's view are: what the
enemy's towns are worth, seen or not (the earthquake), the order an enemy unit has
(the shield; getting away), and the exact upgrades of a target (attack, range, area).

**What it doesn't weigh:** its own units in the way, apart from standing in a town; how much
health the targets have; whether another prophet casts the same there; the way the targets go;
the power it would need for something better soon.

**Where a better choice plugs in:** slot 0x14 of an analyzer for how one calamity is judged,
slot 0x0c for its target, and 0040c03c for the choice among them, which could go over all the group's
prophets. `EECPASGUProphet::Slot84` makes the analyzers: other classes there replace all of
it, and leave the order, the test for a cast and the group as they are.

## Cheats

| | where | what | |
| --- | --- | --- | --- |
| **1 % prices** | 00430fbd, virtual +0x6c; factor 0043106b, rows 67 and 96 | Every price it pays, checks or gets back goes through this function. An `EEPlayer`'s returns it unchanged (004a0229), a computer player's returns 0.01 of it, rounded: anything up to 50 is free. At every difficulty | seen |
| **free epochs** | 0043f53d (+0xb4), 00431502 (+0x80) | Paying does nothing for the technologies 0 to 13. It does meet the condition of new buildings, which 0046c966 checks | code |
| **epochs in half the time** | 005bd685 | The research time of an epoch is halved unless the player is human (+0x74) | code |
| **free upgrades** | 0043d330 → 005bddbd | With an epoch it gets all of that epoch's unit upgrades (technologies of kind 7; there are 141 in all) at once. A human researches them one by one, 30 to 90 s each | code |
| **100 gold and iron** | 0043f91a, row 101 | on top of the starting resources | seen |
| **population limit** | 004311b9 (+0x7c), 0042f7a5 | Not the game's: (2.4 × the smaller of its real limit and the largest human population + 0.6 × its real limit) / 3 × the difficulty's factor. On Hard that can be 40 % over the limit, and training checks only this (0055574d). It also keeps it small while the human is | seen; going over the limit not |
| **all resources known** | 004312e3, 004307a7 | It walks the list of everything on the map that belongs to nobody (on islands, all but what is on
its own continent outside its first area). Areas for settlements come from that, explored or not. A citizen is only sent to a deposit on an explored tile (0048c204, 0048bba8) | code |
| **all enemies known** | 0047cbcc, 0047d11c, 0047d258 | "Intelligence" is a file for each player, made every 30 s, and again for each attack and each new group, from that player's own list of units: armies, types, buildings, places. Nothing asks what's visible. Targets, counters and defence all come from it | code |
| **an epoch's requirement for free** | 004860d6 | If nothing can be researched for a requirement of the next epoch, it is simply given it (005bd9b8). A human has to have it | code |
| **wonders announced** | 00472bc1 | It knows an enemy's wonder, and its place, the moment it's there | code |
| **the enemy's places for aircraft and ships** | 00443899, 0045f4f5 | Where aircraft and ships go next is taken from the table of influence, seen or not | code, emulator |
| **an enemy's farms** | 0044b30d | One landing in five is at a farm of the enemy's that is known only from its "intelligence" | code |
| **fire through the fog** | 00445c85, 00446026, 00446124, 004462ad, 004463a6, 0045ef78 | A group's unit may only take a target it sees (00631b64), except on Hard, where that is skipped for all but cloaked units | code |
| **safe building sites** | 004660b9 | Before it builds, or sends citizens to a bush or a deposit, it looks for armed units of others around the place in the game's own tables, on tiles it can't see too | code |
| **the enemy's strength in a region** | 0045e25a, 0045f234 | Whether an attack on a place begins and goes on is asked of the table of influence, which counts all units and buildings, seen or not | code, `make difftest` |
| **what the enemy sees** | 0045c48b | A subgroup can ask whether its enemy sees any of its units | code |
| **the way to its walls** | 004982ac, 004983f5 | The way it closes with a wall begins at an enemy's capitol or, without one, at his first unit, seen or not | code |
| **the coast known** | 00465e4f | The sites for docks are all tiles where the largest sea meets its continent, explored or not | code |
| **the human's level** | 0046d436, 0042f7a5 | reads humans' epoch and population. It's as much against itself as for it | code |
| **old units vanish** | 00482b10, from 0043d330 | At an epoch from the 10th on, its obsolete units of some types are killed (virtual +0x60, 005ed43f), which frees population. They have to be out of a human's sight; with several humans, out of one's is enough | code |
| **less damage by people** | 004d5f2c | By the difficulty, when one side is a person: on Hard people do less damage to a computer player and take more, on Easy it's the other way round | code |
| **orders by hand** | 005f05bd, 005e8908, 0062ef8a | It sets its units' goals, trains and places buildings in the objects themselves: no selection, no message, no delay to the next communications turn, any number at a time, all over the map | code |

**Not there**, and how that was checked:

- *More resources from gathering, or resources over time.* Its function to add to its
  resources (0042f783, +0x48) adds the amount it's given, like a human's (004a0215), and
  the gathering goal has no other case for it than where to drop things off (0060fdca).
  In the game what it had was what it began with, plus what it gathered, minus what it
  paid, to the unit. (seen)
- *Faster training, building or fighting.* Of all calls of "is it human" (+0x74) and of
  all uses of the player's pointer to its computer player (`+0x9b4`), none is about a
  unit's time, damage or speed. Only epochs are faster.
- *Technologies without what they need.* Availability is the player's own function
  (00555710), with the one exception of epochs.
- *A handicap for the human.* None in its own code. But it prefers a human as its
  target, 9 to 1. One rule asks for a human in shared code (0062e5d2, an area effect's
  targets: a human's can't hit another player's unit that has the flag `+0x345`); what
  the flag is isn't known.

### Seen

`hook/ee/computer.cpp` has probes at the update, at what a computer player gathers and
at what it pays ([HOOK.md](HOOK.md)). A skirmish on the default map, the human left
standing:

| | easy | medium | hard | hard |
| --- | --- | --- | --- | --- |
| game time | 276 s | 276 s | 276 s | 542 s |
| population (5 at first) | 14 | 17 | 18 | 39 |
| its limit | 38 | 49 | 76 | 74 |
| food: gathered, paid | 0, 0 | 0, 0 | 0, 0 | 0, 4 |
| wood | 45, 4 | 45, 4 | 60, 5 | 210, 9 |
| stone | 15, 0 | 15, 0 | 0, 0 | 120, 2 |
| gold | 0, 0 | 0, 0 | 15, 0 | 45, 4 |
| iron | 30, 0 | 30, 0 | 30, 0 | 90, 0 |

It has 100 more gold and iron than the human from the first update on. A citizen costs a
human 50 food; on hard, 13 more people cost it none of its 200, and 34 more cost it 4.
The first limits are what the formula gives with the human at 5 of 250: 54, times 0.7,
0.9 and 1.4. In every line what it has is what it had, plus what it gathered, less what it
paid: 1,175 amounts in three runs, no exception.

## Weaknesses

From the code. Playing would tell which matter.

- It's **timed, not reactive**: attacks, epochs and expansion come by the clock. The
  first attack takes 58 to 116 minutes on easy, 6 to 12 on hard. It doesn't strike when
  the enemy is weak, though it knows his army.
- **It keeps pace with the human.** An idle opponent keeps it small, by the limit's
  formula, and in its epoch.
- Five of ten tasks at a time: a player short of a resource stops building or exploring
  for 30 s and more.
- One building every 3 s from the list, one site at a time. A place that can't be
  reached is tried again, at the same tile.
- The first place that fits is taken, never the best of several, and most searches go
  outward from its start. A temple for which there's no room is forgotten.
- **Its economy isn't tested by its prices.** At 1 % it never runs short, so nothing
  shows how poorly citizens are spread; without the cheat the thresholds, which look at
  what is in stock, would stop most tasks. A fair version needs a new economy, not just
  honest prices.
- Attacks are sent by one plan at a time to one place, and the target is chosen once. A
  group on its way doesn't notice that its target is stronger now.
- **No diplomacy** at all: the manager is empty. Nor does it pay tribute: only the
  interface makes an `EEMPayTribute` (005c5e67).
- It trains by the order of its lists, not by need: what an attack waits for stands behind
  the orders of earlier epochs, and an order that can't be paid is tried again each time.
- Without the building for a unit it spends on all the kinds that make it.
- No wonders.
- Its defence is drawn to armies that are far away: within its reach an army counts for more the farther it is
  (004759ce, BUGS.md), and its own count for more against it, too.
- Defenders are few and are asked for one group at a time, minutes apart. A town at ease isn't looked at for 35 s.
- Prophets cast the best calamity of the moment, by themselves: nothing coordinates them
  with an attack, or with each other. Of crowded targets they take the least crowded.
- Settings that do nothing: rows 16, 17, 43, 45, 74 to 76, 80 to 85, 113, and 27 (the
  chance of revenge). Rows 25 and 26 are read, but on the wrong scale, so they decide nothing
  either. The scenario effect writes them. Row 91 (computers against computers) is the 10 % above.

Bugs are in [BUGS.md](BUGS.md).

## What a replacement needs

**Orders, as a player gives them.** A computer player should send messages through the
lockstep ([SIMULATION.md](SIMULATION.md), "Orders"), and there are two ways:

1. *Every machine computes it*, like now, inside the tick, from the simulation's state
   and the shared generator. Nothing goes over the network, a replay has it for free,
   and a lost host doesn't matter. It has to be deterministic to the last bit: no
   floating point that differs, no threads, no clocks, no order of pointers. Its orders
   should still go through the same functions as a message's `Execute`, with the
   selection and the delay a player has. `EECPWallManager` already does that: it makes
   an `EEMBuildWall` and executes it on the spot (00497c3f).
2. *One machine computes it* and sends its orders as that player's messages
   (`ProcessLocalUserInput`). Then it may be slow, use threads and be anything, a
   learned one included. It takes the bandwidth of a player, a host to run it and a rule
   for who takes over, and a recording has it like any player.

The second suits experiments, the first the game as shipped. An interface that takes
*what a player may see* and gives *orders* serves both.

**What it may see.** Of its own: everything the interface shows a player. Of the map:
tiles at the state it has them in, 0 unexplored, 1 explored, 2 and up visible (16 bits
per player and tile, at the tile's `+0xc`; 00404a8a explored, 0044e46e visible). Of
others: units that 00631b64 lets it see, with cloaking; and for buildings in the fog the
ghosts that a human sees (0040e70f; whether the game keeps them for a computer player
isn't settled). Not another player's `+0x450` (units), `+0xaf0` (resources), `+0xb10`
(population) or technologies, beyond what the statistics show everybody.

**What it may do.** The limits of a hand: as many orders a second as we allow it, a
selection at a time. That is also what makes difficulty honest: fewer orders, slower
reactions, less looking ahead, instead of prices.

**Where it plugs in:**

| place | for what |
| --- | --- |
| 0042f3cd, the call in 0042f395 | in place of the update of one player, or of all with 0042f395 |
| 0052599b | where the game's setup makes an `EEComputerPlayer`; ours can be another class or an `EEHumanPlayer` without a machine |
| virtual +0x6c, +0x7c, +0x80, +0xb4, +0x54 of `EEComputerPlayer` | back to `EEPlayer`'s, and prices, limit, epochs are honest |
| 0046f4ff, `EECPCombatManager` | whom it attacks and when: everything it knows of the enemies goes by here |
| 00455ecf, 00455d09, 0045462a, `EECPAttackGroup` | where a group goes next |
| 0047cbcc, `EECPIntelligencePlayerFile` | what it knows of a player. A file made only from what it may see makes its targets, counters and defence honest at once: all of them read only this |
| 00483a4d, 00483c59, 00482f68, `EECPPersonnel` | where every new and every free soldier passes, and every request for one: one's own army can take them here, and leave the economy to the original |
| 00499e20, `EECPWallManager` | walls and gates: a planner of ours needs only this call, and 00497c3f to build |
| 005bd685, 0043d330 | the epoch's half time and free upgrades |
| virtual +0xa4 (0043dcbf), and the others of `EEComputerPlayer`'s own | events: an epoch reached, a change of stance (+0xa8) |
| 0060fdca | where its citizens drop things off; to be left to ours |

A first step that needs no new player: the original's with the cheats off, one at a
time, against the same replayed human, with the probe. That shows what each is worth,
and gives the replacement something to beat.

**Scenarios.** Campaigns set variables, toggles and resources of the original's computer
player, down to its prices, and rely on it. It has to stay, as it is, for them.

## Fair

The port's computer players have the rules of people, unless the setup's difficulty is one of the three marked
"(original)". The choice is a bit of the difficulty (`kComputersPlayFair`, [EEGameOptions.h](../src/ee/EEGameOptions.h)), so saved games
and the network have it without a new format. Scenarios, campaigns, old saved games and recordings don't have the bit, and the
original's computer player with it. In the code it's `EEComputerPlayer::PlaysFair`.

It's the original's computer player with its cheats taken out, and a new economy ([FairComputer.cpp](../port/FairComputer.cpp)),
because the original's only works when everything costs 1 %.

**What it doesn't have any more:** the prices, free and faster epochs, free upgrades and requirements, the extra gold and iron, a
population limit of its own, and the damage by difficulty. It also doesn't hold back for a weak human.

**What it knows.** `EEComputerPlayer::Knows`: its own units; nature's on tiles it has explored; others' if it sees them or has seen
them, buildings for good and units for two minutes. Every 2 s it looks around (`LookAround`). Its files on other players, targets, building sites, the
strength of an enemy at a place (`GetKnownStrength`, in place of the table of influence), walls and wonders go by that. What it has
seen isn't in saved games: after loading it remembers the buildings on the tiles it has explored.

**What it does.** Every 2 s:

- *Citizens first*, up to a number by difficulty and epoch. As many gather food as it takes to keep the capitol training.
- *Soldiers* from 8 citizens on: more with more citizens and epochs, and always two more than it knows its enemies to have. The price of the
  next one, or of the first building that makes them, is put by before anything else is bought. Which one: attack times
  hit points for the price, and less of what it already has.
- *The next epoch* once it has what that requires: three quarters of the free gatherers work for it until it's paid.
- *Settlements* where three or more have far to carry, food wherever it has explored, a scout at 10 citizens, two builders at a site.
- *Attacks* when it has 8 soldiers, 4 more each epoch, and a fifth more than it knows its enemy to have; not by the clock alone.

**What is left of the cheats:** it knows the coast (00465e4f) and where resources are when it lays out its areas (004307a7), though it
only builds at and gathers from those it has explored; a remembered unit is known where it is now, not where it was seen;
a subgroup can ask whether its enemy sees it (0045c48b); and its orders have no delay and no limit to their number.

**How strong it is.** `tools/computers.py` plays it against the original's: 12 random maps (Plains, small, from the first
epoch) for 40 minutes at each difficulty. People it had at the end, on average, and the original's:

| | fair | original | |
| --- | --- | --- | --- |
| Easy | 37 | 17 | |
| Medium | 42 | 24 | |
| Hard | 19 | 32 | the original's pays nothing and attacks in the first minutes |

No computer player was wiped out in these games, so the numbers say who was ahead, not who would have won. Nobody has played against it at
length yet, and it has been measured much more in the early epochs than in the late ones. It's slow to advance: on Easy and Medium most reach the second epoch
after 20 to 40 minutes.

## Open

- Starting resources of kind 5 (009187fc; 4 is a deathmatch), with which every task is
  always on.
- What the cheats seen only in the code do in a long game. The epochs, for one.
- The Art of Conquest's differences.
