# The computer player

The opponent that builds, researches and attacks: how the original's works, how it
cheats, where it's weak, and what one of ours needs. What a single unit does by itself
is [UNITAI.md](UNITAI.md).

Written so far: `EEComputerPlayer`, its resource areas (`Class_0048737e`),
`EECPCivilizationManager`, `EECPResourceManager`, `EECPBuildManager` and `EECPUnitManager`
(without what chooses its units, from 004929ab on), in `src/ee/`. The other managers have
headers with only what these need.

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
sends a group there and says so in the chat, or says why not.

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

**Research**: every 100 s, first anything that helps citizens, then something cheap that
it has the building for.

**What it trains** (00494f0d): it takes the enemy's army as it is now, counts the unit
types, and picks counters to them for 80 % of the group (40 % on islands), the rest by
its favourite types, drawn again each epoch (00430492, 004305bd, 00430367). Then it adds
by chance up to 3 priests, 1 prophet and heroes, each 2 to 20 % of its population at
most (0049400d).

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

**Attacks** (0046f4ff), when the time has come:

1. With an enemy human and an enemy computer in the game, humans with 90 %, computers
   with 10 % (row 91).
2. Among those: 71 % the one whose land overlaps its own most, or else is nearest; 20 %
   one who holds a resource that it needs and has none of; the rest, 9 %, who hurt it
   most (`+0xa70`). Where one of the three doesn't exist, the others share its part.
3. The group (00450f36) is gathered from its soldiers, or trained for. A place comes
   from the target's list of buildings, weighed by value and defence (0047d258). Land,
   sea, air, helicopters, submarines and transports have subgroups of their own
   (`EECPASG*`), a unit in one a state machine (`EECPASGU*`).
4. If it's losing its last buildings (under 9) after its first attack, it sends
   everything (00475120).

A player who gets a wonder is attacked at once (00472427): by everything it has if the
allied wonders are enough to win or it's a capitol, else with 5 to 10, 10 to 25 or 25 to
40 % of its soldiers by difficulty.

**Defence** (00476428, every 8 s): 45 % of its soldiers at most, spread over
chokepoints, heights, towns and shores by weights. It measures the enemy armies within
55, 30 or 55 tiles (easy, medium, hard; easy only for a human ally, else 15), and sends
for help. It also helps allies.

**Calamities.** Every prophet weighs each calamity it can cast with an analyzer for it
(`EECPASGUProphetCalamityAnalyzer*`), casts the best, and changes its mind only for one
2.59 times as good (0040c03c).

**Random draws** all come from the shared generator (`gPhysicsThread` `+0x18`): times,
the shuffles, the kind of target, group sizes, favourite types.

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
| **all enemies known** | 0047cbcc, 0047d11c, 0047d258 | "Intelligence" is a file for each player, made every 30 s from that player's own list of units: armies, types, buildings, places. Nothing asks what's visible. Targets, counters and defence all come from it | code |
| **fire through the fog** | 00445c85, 00446026, 00446124, 004462ad, 004463a6, 0045ef78 | A group's unit may only take a target it sees (00631b64), except on Hard, where that is skipped for all but cloaked units | code |
| **safe building sites** | 004660b9 | Before it builds, or sends citizens to a bush or a deposit, it looks for armed units of others around the place in the game's own tables, on tiles it can't see too | code |
| **the coast known** | 00465e4f | The sites for docks are all tiles where the largest sea meets its continent, explored or not | code |
| **the human's level** | 0046d436, 0042f7a5 | reads humans' epoch and population. It's as much against itself as for it | code |
| **old units vanish** | 00482b10, from 0043d330 | At an epoch from the 10th on, its obsolete units of some types are killed (virtual +0x60, 005ed43f), which frees population. They have to be out of a human's sight; with several humans, out of one's is enough | code |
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
- Prophets cast the best calamity of the moment, by themselves: nothing coordinates them
  with an attack.
- Settings that do nothing: rows 16, 17, 43, 45, 74 to 76, 80 to 85, 113, and 27 (the
  chance of revenge, which is what's left). The scenario effect writes them, no code
  reads them. Row 91 (computers against computers) is the 10 % above.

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
| 005bd685, 0043d330 | the epoch's half time and free upgrades |
| virtual +0xa4 (0043dcbf), and the others of `EEComputerPlayer`'s own | events: an epoch reached, a change of stance (+0xa8) |
| 0060fdca | where its citizens drop things off; to be left to ours |

A first step that needs no new player: the original's with the cheats off, one at a
time, against the same replayed human, with the probe. That shows what each is worth,
and gives the replacement something to beat.

**Scenarios.** Campaigns set variables, toggles and resources of the original's computer
player, down to its prices, and rely on it. It has to stay, as it is, for them.

## Open

- Read only in part: what chooses the units (`EECPUnitSelector`, 004929ab to 0049633f), the walls (from 00499e20, from the third epoch on), how groups
  board transports, the use of aircraft, defence groups' places (004769f7), the state
  machines of the units in a group.
- Starting resources of kind 5 (009187fc; 4 is a deathmatch), with which every task is
  always on.
- What the cheats seen only in the code do in a long game. The epochs, for one.
- The Art of Conquest's differences.
