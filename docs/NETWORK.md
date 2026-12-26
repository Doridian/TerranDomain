# The network protocol

What `lle`'s network classes (`src/lle/NE*`) send, when, and what happens when
it doesn't arrive. How the simulation uses it is in
[SIMULATION.md](SIMULATION.md). All of it is read from the code, whose functions
match or agree with the original's (`tests/lle/Network.cpp`), unless a line says
otherwise. Names of functions that `lle` doesn't export are ours, as are the
threads' purposes.

## Messages

Little-endian, without padding, no length of the whole anywhere: a reader only
knows it by reading. The header:

| byte | what |
| --- | --- |
| 0 | reserved, always 0 |
| 1 | type |
| 2 | slot it's for: 0xff all, 0xfe the server |
| 3 | slot it's from; the server overwrites it with the slot of the connection it came by |

A `UWideString` (*text* below) is u32 size, size bytes in the ANSI code page
(the size has two zeros in it). The engine's types:

| type | name | after the header |
| --- | --- | --- |
| 0x20 | `AddPlayer` | u8 player, text name |
| 0x21 | `AddPlayerResponse` | |
| 0x22 | `ClientConnectionRequest` | u8 is behind a firewall, text version, text player's name, u32 checksum of the executable |
| 0x23 | `ClientConnectionRequestResponse` | s32 error, u8 UI slot, u8 slot from now on, u32 current CT, text version |
| 0x24 | `ClientDisconnectionNotification` | u8 is exiting |
| 0x25 | its response | s32 error |
| 0x26 | `CommunicationsTick` | u32 number, u8 PTs, u8 PTs per second, u8 send a checksum, u8 out of sync (every machine writes its dump), inputs |
| 0x27 | `CommunicationsTickResponse` | u32 last CT the simulation has done, u32 the CT answered, u16 ms per PT on average, inputs |
| 0x28 | `PhysicsTick` | u32 number of inputs, u8 PTs, u8 send a checksum, u8 out of sync. Never sent |
| 0x29 | `PlayerConnectionCheck` | u32 the sender's time |
| 0x2a | its response | u32 the same |
| 0x2b | `RemovePlayer` | u8 player, u8 out of sync, u8 game is exiting, u8 was thrown out |
| 0x2d | `StartGame` | u32 time to the start |
| 0x2e | its response | u32 the client's time at the start |
| 0x2f, 0x30 | `StopGame` and its response | |
| 0x31 | `WorldDatabaseChecksum` | u32 PT, u8 dump. Nothing in `lle` sends it |
| 0x32 | its response | u32 CT, u32 checksum |
| 0x33, 0x35 | `PauseGame`, `UnPauseGame` | u32 unique ID, u32 the CT it was sent at (`SendToAllAndWait`'s ID) |
| 0x34, 0x36 | their responses | u32 unique ID |
| 0x37 | `ClientReconnectionRequest` | u32 current CT, u32 player |
| 0x38 | its response | s32 error, u8 new slot, u32 current CT |
| 0x39 | `ClientRequestPause` | |
| 0x3a | `ServerIsAlive` | |
| 0x3b | `XferMessage` | u8 what (below), u32 size, 1024 bytes |
| 0x3c | `XferStatus` | u8 slot, u8 percent, u32 transfer, u8 status |

*Inputs* are a u8 count (255 at most) and then whole messages, headers included.
Their "from" is what the sender wrote: the server overwrites only the outer one's.

Messages go as datagrams, one in each. The server's receive buffer has
0x200 bytes, the client's 0x240. A CT is filled while its size, the next
input's and 0x1c stay under 0x240. Nothing limits a client's response but
the count.

## The game's messages

Types 0x41 to 0xaa are `Empire Earth.exe`'s (`src/ee/EEMessage.h`,
`EEMessages.h`), all from one source file, ee:004b12a2 to 004c203d. A game's
inputs are these. After the header each has a u8, the **selection serial**, and
then what the table says; a bool is a byte. `config/ee/messages.tsv` has the
addresses and sizes. A field without a name goes by its offset in the object.

An order doesn't say whose it is or which units it's for: that's the slot it
came from, and what the player of that slot has selected on every machine. So
two functions stand before `Execute`:

- ee:004b18c5, for what changes a selection: executes it, and the player's
  serial is the message's from then on. If the newest such message of this
  machine's own player has come back, his predicted selection becomes the
  real one.
- ee:004b1a29, for an order: executes it only if its serial is the player's.
  Otherwise his selection had changed by the time it arrived, and it's
  dropped. `GameRestarting` always passes, and on a client
  `MigrationSlotInfo`.

An unknown slot does nothing. What sends the type registers itself with the
engine through ee:004b18a8, for all types up to 0xfd; ee:004b1b31 makes the
object. It has no 0x45, 0x69 and 0x9d (`EndCinematic` stays on its machine), and a type
it doesn't have fails an `ESVerify`, which ends the program. While a game is paused only the 32
classes go out whose `GetCanSendWhilePaused` says so.

*From*: **P** a player, as an order; **L** a player's machine, in the lobby or
while loading; **H** the host; **D** a developers' key or the editor; **-**
nothing found. It's who the original sends it from. **Nothing checks it**:
every type is taken from everyone, so *unchecked* lists what matters if the
sender isn't an honest copy of the game. That a unit, once looked up, may be
missing or dead is checked unless the table says otherwise.

| type | name | from | after the serial | what it does | unchecked |
| --- | --- | --- | --- | --- | --- |
| 0x41 | `EdictProposal` | P | u16 edict | Starts the vote on an edict, and its clock |  |
| 0x42 | `EdictVote` | - | u16 edict, u8 +0x12, u8 +0x13 | Nothing. The edicts were left out of the game |  |
| 0x43 | `NewEdictEnacted` | - | u16 edict, u16 +0x12, u16 +0x14, bool +0x16 | Nothing |  |
| 0x44 | `PayTribute` | P | u32 resource2, u32 resource5, u32 resource6, u32 resource4, u32 resource3, u8 player | Gives the player each amount, and shows a line | That the sender has paid: the dialog takes it before with `AddRemoveResources`. The player |
| 0x46 | `EdictPreProposal` | - | u16 edict | Nothing |  |
| 0x47 | `EdictPreProposalResponse` | - | u16 edict, u16 +0x12 | Nothing |  |
| 0x48 | `SelectUnit` | P | u32 unit ID | Selects a unit |  |
| 0x49 | `AddUnitToSelectedGroup` | P | u32 unit ID | Into the selection, or out of it if it's in |  |
| 0x4a | `RemoveUnitFromSelectedGroup` | P | u32 unit ID | Out of the selection |  |
| 0x4b | `UnselectAllUnits` | P |  | Selects nothing |  |
| 0x4c | `AttackUnit` | P | u32 unit ID, bool is queued | The selected units attack one |  |
| 0x4d | `PathTo` | P | f32 yaw to face, f32 x, f32 y, bool is forced move, bool should face, bool is queued, bool use group movement | The selected units go somewhere |  |
| 0x4e | `SelectUnits` | P | u8 size, packed units (below) | Selects units | The size |
| 0x4f | `AddUnitsToSelectedGroup` | P | u8 size, packed units (below) | Into the selection | The size |
| 0x50 | `AddAndRemoveUnitsFromSelectedGroup` | P | u8 size, packed units (below) | Each into the selection, or out of it if it's in | The size |
| 0x51 | `GatherResource` | P | u32 unit ID, bool is queued | The selected units gather |  |
| 0x52 | `ResearchTechnology` | P | u32 unit ID, s32 technology, bool is five | A building researches or makes something | Whose building it is |
| 0x53 | `RemoveTechnology` | P | u32 unit ID, s32 technology, bool +0x18, bool is five | Takes something off the selected buildings' queues |  |
| 0x54 | `SetWaterLevel` | - | u8 +0x10 | Nothing |  |
| 0x55 | `MakeWorldVisible` | D |  | Shows the sender all of the map, or no longer | Whether cheats are allowed |
| 0x56 | `BuildUnit` | P | 2 f32 point, s32 technology, bool is queued | The selected citizens build something |  |
| 0x57 | `RepairUnit` | P | u32 unit ID, bool is queued | The selected citizens repair one |  |
| 0x58 | `HaltSelectedGroup` | P |  | The selected units stop |  |
| 0x59 | `BuildWall` | P | 2 f32 start, 2 f32 end, s32 technology, s32 player | A player's selected citizens build a wall | The player, and that he is the sender |
| 0x5a | `Chat` | L | u8 +0x24, text | A line in the lobby |  |
| 0x5b | `FullPlayerInformation` | H | u32 player, u32 type, u32 +0x28, text name, f32 ping, u32 color, u32 team, u32 civilization, bool is ready, bool +0x40, bool +0x42 | Its `Execute` is empty; who reads it is open |  |
| 0x5c | `KillUnit` | P | bool is whole group | Deletes the first selected unit, or all |  |
| 0x5d | `StartLoading` | H | u8 num human players, u32 seed | The settings are final: sets the seed and the number of people | The sender |
| 0x5e | `StartLoadingResponse` | L | u8 slot, u8 player, u8 +0x12 | The host counts them; with the last, `LoadMainScreen` | That the slot is the sender's |
| 0x5f | `GameSpeed` | H | f32 speed | The game's speed | The sender, the value |
| 0x60 | `GameOptions` | H | u32 option, u32 value, text | One of the lobby's settings | The sender, the value (the settings check it when they are copied) |
| 0x61 | `DropoffResource` | P | u32 unit ID | The selected citizens bring what they have to a building |  |
| 0x62 | `ToggleDayNight` | D |  | By its label the day; a message to the simulation's thread | The sender |
| 0x63 | `SnapToDaylight` | D |  | The same | The sender |
| 0x64 | `LoadOrSaveGame` | H | bool is loading, bool +0x1d, u32 +0x14, s32 +0x18, bool is auto save, u32 send to all and wait message ID, text file name | Everyone saves the game (ee:004b890f). Loading is only done without other people | The sender, the name |
| 0x65 | `ToggleCollisionDetection` | D | s32 +0x10, s32 +0x14 | Sets 008abc80, or counts up the bits at 00918e7c, which the simulation tests | The sender |
| 0x66 | `SetRallyGoal` | P | 2 f32 point, u32 target ID, u32 unit ID, bool is queued | What the units a building makes will do |  |
| 0x67 | `LoadTransport` | P | u32 unit ID, u32 passenger ID, bool +0x18 | The selected units, or one, go into a transport | That the passenger exists: a crash without |
| 0x68 | `UnloadTransport` | P | s32 +0x10, s32 x, s32 y | The selected transports unload at a place |  |
| 0x6a | `PlayerSlotInfo` | H | u8 +0x24, u8 +0x25, u8 +0x26, text name | Its `Execute` is empty; who reads it is open |  |
| 0x6b | `HackANewUnit` | D | s32 object, 2 f32 point, u8 player | A unit out of nothing | Anything: any unit for any player, from anyone |
| 0x6c | `IncrementEpic` | D |  | The sender's next epoch | Whether cheats are allowed |
| 0x6d | `RecordFrames` | D | bool is recording | Writes pictures of the game | The sender |
| 0x6e | `CameraLocationInfo` | - | 3 f32 location | Nothing |  |
| 0x6f | `ZoomInfo` | D | f32 zoom | The view, while pictures are written |  |
| 0x70 | `AttackPlayers` | D | s32 player, bool +0x14 | Every computer player attacks one | The player, the sender |
| 0x71 | `LoadUnitData` | D | s32 object, bool +0x14 | Loads an object's models for `HackANewUnit` | The object |
| 0x72 | `AddPatrolPoint` | - | 2 f32 point | A new patrol point. Nothing sends it |  |
| 0x73 | `Patrol` | P | u32 unit ID | The selected units patrol a flag's route |  |
| 0x74 | `SelectPatrolGroup` | P | u32 unit ID | Selects a route's flags |  |
| 0x75 | `CastCalamity` | P | u32 unit ID, u32 target ID, s32 x, s32 y, s32 technology | A priest or prophet does something |  |
| 0x76 | `AlwaysAddUnitToSelectedGroup` | P | u32 unit ID | Into the selection |  |
| 0x77 | `ImproveUnit` | P | u32 unit ID, s32 improvement | Pays an improvement for a unit's kind | Whose unit it is: its owner pays |
| 0x78 | `ChangeFormation` | P | s32 formation, bool +0x14 | The selected units' formation | That the formation is one of eight: a crash without. The last byte is written, but never read |
| 0x79 | `Explore` | P |  | The selected units explore |  |
| 0x7a | `UpdatePingStat` | H | u8 player, f32 ping | A player's ping, for the lobby | The player |
| 0x7b | `LoadGarrison` | P | u32 unit ID, s32 +0x14, bool +0x18 | The selected units go into a building |  |
| 0x7c | `MigrationSlotInfo` | H | u8 player, u8 slot | After the host was lost: a player's new slot | The player, the sender |
| 0x7d | `InGameChat` | P | text | A line in the game, to whom the player has chosen |  |
| 0x7e | `CivUpgradesRequested` | P | u8 player, s32 name string ID, u8 count, u16 upgrades, text name | The host checks a civilization's price, and answers with the next (ee:00668783) | That the player is the sender |
| 0x7f | `CivUpgradesPurchased` | H | u8 player, s32 name string ID, u8 count, u16 upgrades, text name | The player has these upgrades | The sender |
| 0x80 | `SetAirportCommand` | P | 2 f32 point, s32 command, u32 target ID, bool is queued | An order for the selected airports' flights |  |
| 0x81 | `ReplantFarms` | P | u32 unit ID | Farms are planted again | With one unit, whose it is |
| 0x82 | `SavedGroupAddSelection` | P | u8 group | A numbered group into the selection | The number |
| 0x83 | `SavedGroupCreate` | P | u8 group | The selection as a numbered group | The number |
| 0x84 | `SavedGroupSelect` | P | u8 group, bool is centering | Selects a numbered group | The number |
| 0x85 | `CheatCode` | P | s32 cheat, s32 argument | A cheat, if the game allows them (ee:00520339) |  |
| 0x86 | `BuildGate` | P | 2 f32 point, s32 technology, s32 direction, s32 player | A wall's five parts around a point become a gate | The player, and that he is the sender; that the five parts are there |
| 0x87 | `ClearAirportCommands` | P |  | The selected airports, carriers and aircraft forget their orders |  |
| 0x88 | `EnterShiftMode` | P | s32 +0x10 | The player holds the key that queues orders |  |
| 0x89 | `ExitShiftMode` | P | s32 +0x10 | And no longer |  |
| 0x8a | `StopActiveGroup` | P |  | The selected units stop |  |
| 0x8b | `RemoveImprovement` | P | u32 unit ID, s32 improvement | Takes back an improvement that's still to be paid |  |
| 0x8c | `LockUnlock` | P | bool is locked | Locks the selected gates | That they are gates |
| 0x8d | `ChangeSelectedUnitCollisionSphere` | D | bool is growing | Makes all units of the selected one's kind bigger or smaller | The sender |
| 0x8e | `IncrementRallyTimer` | P | u8 flight | The selected airports' flights start a minute later |  |
| 0x8f | `SmartFarmers` | P | u32 unit ID, bool is queued | The selected citizens spread over the farms around a building |  |
| 0x90 | `ReturnToBase` | P | u32 unit ID, bool +0x14 | The selected aircraft land |  |
| 0x91 | `GameRestarting` | H |  | Clears a flag of the `EEServer` or `EEClient` | The sender |
| 0x92 | `HealUnit` | P | u32 unit ID | The selected units heal one |  |
| 0x93 | `SavedGroupClear` | P | u8 group | Empties a numbered group | The number |
| 0x94 | `LoadPercent` | L | s32 player, u32 percent | How far a player has loaded, 100 at most | The player |
| 0x95 | `ImmediateCargoUnload` | P | u32 unit ID, u32 cargo ID, bool +0x18 | One out of a transport or building, at once | Whose they are |
| 0x96 | `SelectTheseUnits` | P | u32 count, u32 unit IDs | Selects units | That they exist: a crash without |
| 0x97 | `LoadMainScreen` | H | bool +0x10 | Everyone has loaded, or back to the loading screen | The sender |
| 0x98 | `LoadMainScreenResponse` | L | u8 slot, u8 player | The host counts them; with the last, `StartGame` | That the slot is the sender's |
| 0x99 | `SetDiplomaticStance` | P | s32 player, s32 stance | The sender's stance to a player |  |
| 0x9a | `LoadOrSaveGameResponse` | L | u32 message ID | The answer that `LoadOrSaveGame` waits for |  |
| 0x9b | `AddRemoveResources` | P | u32 amount, s32 player, s32 resource, bool is adding | Gives a player a resource, or takes it if he has that much | Anything: any amount for any player, from anyone |
| 0x9c | `SendFlare` | P | 2 s32 point | A flare for the player's allies |  |
| 0x9d | `EndCinematic` | D | s32 +0x10 | Skips the rest of a scenario's film |  |
| 0x9e | `SetUnitBehavior` | P | s32 behavior | The selected units' behavior, a row of `dbunitbehavior` | The row |
| 0x9f | `AttackGround` | P | f32 x, f32 y | The selected units fire at a point |  |
| 0xa0 | `ScrambleAircraft` | P | s32 x, s32 y, u32 unit ID | An aircraft flies to a place at once | Whose it is |
| 0xa1 | `SelectPlayerChatType` | P | s32 chat type | Whom the player's chat goes to |  |
| 0xa2 | `SelectCustomPlayerForChat` | P | s32 player, bool is selected | One player in or out of those | The player |
| 0xa3 | `Resign` | P |  | The player gives up |  |
| 0xa4 | `Disband` | P |  | The selected units go, for part of their price |  |
| 0xa5 | `SelfDestruct` | P |  | Destroys the selected units |  |
| 0xa6 | `ReportStatistics` | P | s32 +0x10, s32 +0x14 | Two numbers for the screen after the game that only the player's own machine knows | The numbers |
| 0xa7 | `CivTimerExpired` | H | bool is warning | The time to choose a civilization is over, or nearly |  |
| 0xa8 | `LagStatus` | H | u16 +0x10, bool +0x12 | Which players are waited for | The sender |
| 0xa9 | `FullGameOptions` | H | bool allow custom civs, bool +0x53, bool cheat codes, u32 difficulty level, s32 ending epoch, u32 game speed, u32 game type, u32 game variant, bool lock speed, bool lock teams, u32 map size, bool record game, u32 starting resources, bool reveal map, s32 starting epoch, u32 game unit limit, bool victory allowed, u32 wonders for victory, text map type | All of the lobby's settings | The sender |
| 0xaa | `PlayerInformation` | L | u32 value, u32 option, f32 ping, u32 player | One of a player's settings in the lobby | The player, and that he is the sender |

**Packed units.** The size counts all that follows. First the player, u8, the top
byte of every ID. Then groups of units whose IDs have the same middle 16
bits: a byte with the number of units in its low 6 bits and in its high 2 how
many bytes of the middle follow, 0 to 2, the higher first; those bytes; the
units' low bytes. 0xff alone stands for no units. At most 63 units go in; the
rest of a larger selection is left out (ee:004bd15a). The reader (ee:004bd2c4)
stops only when it's exactly at the size.

The lobby's settings, `GameOptions`' option: 0 kind of game, 1 map size,
2 map type (the text), 3 starting resources, 4 and 5 first and last epoch,
6 unit limit, 7 wonders for victory, 8 variant, 9 difficulty, 10 speed, 11 record the
game, 12 custom civilizations, 13 reveal the map, 14 lock teams, 15 lock speed,
16 cheat codes, 17 victory allowed. `PlayerInformation`'s: 0 type, 1 ping,
2 color, 3 team, 4 civilization, 5 ready.

**Loading.** The host sends `StartLoading`. Every machine answers with
`StartLoadingResponse`; with the last answer the host sends all slots and
`LoadMainScreen`. The answers to that, less the players who are gone, bring
`StartGame` (ee:004beffb, 004b844a).

## Threads

| end | thread | what it does |
| --- | --- | --- |
| client | `CommRecv` | packets into a queue, transfers into files, notices silence |
| | `CommMain` | the queue through the lag simulator and the recorder to `ProcessMessage`; connecting |
| server | `CommMain` | packets, the game's state, waiting for answers |
| | `CommSend` | the CTs |
| | `CommXfer` | files to clients |
| both | `CommRecPlay`, `CommLagLoss` | playback, delayed messages; not in the shipped game |

All set the FPU to 53 bits. `CommMain` on both ends, `CommRecv` and `CommSend`
have priority 15.

What this guarantees:

- **The order of the inputs is the server's queue**: under one lock, the
  clients' as their packets are read, the host's as its game's threads call
  `ProcessLocalUserInput`. A CT carries them in that order, and everyone gets the same bytes.
- `CommRecv` waits until `CommMain` has emptied the queue before it reads
  another batch, so messages are handled in the order in which they came. With
  the lag simulator on that's no longer so.
- A CT is made under two locks. A reconnecting client is taken in under the first,
  and a message is queued for `SendToAllAndWait`, or its end noted, under the second, so
  neither falls into the middle of a CT.
- The host's own player gets a CT directly, on `CommSend`, before the function
  that sends it returns, and its answer is logged at once.
- How far the simulation is, and its average time per PT, are written by the
  game's thread and read by these without a lock: single words, `volatile`.

## The communications tick

`CommSend` sends the next one 50 ms before the interval is over (`SendCommunicationsTick`,
lle:10054ab8). PTs per CT is PTs per second * interval / 1000, 254 at most. It's
0 while the game is paused, while `SendToAllAndWait` waits, when players are out of
sync, and while the server's game says it isn't ready in a multiplayer game. Before the
game runs it's 0xff, "execute the inputs at once".

**Client** (lle:10052b68 and what it calls):

- A CT with a higher number than the last is handed to the game, then
  answered. The answer takes the queued *guaranteed* inputs, all there are.
- The last one again: the same answer again, kept for that, inputs included.
- An older one: an answer without inputs.
- A gap isn't noticed. There should be none, as the server waits for all answers
  before the next CT, except for the one that says players are out of sync.

**Server**: one CT is out at a time. While an answer is missing, `ServerIsAlive` goes out
in place of the next one, so that the clients don't take the server for lost.

**Inputs that aren't guaranteed** go out at once in a datagram of their own, and nobody
notices when one is lost. Either way only ten that count
(`GetCountsTowardsPlayerInputThrottle`) and the first of all pass in a second.

**A repeated answer's inputs.** `ProcessCommunicationsTickResponse` (lle:100544f9)
passes the inputs on before it logs the answer, without looking whether that CT was
answered already. So if the answer was only late, and the server had sent the CT
again, the client's kept answer brings the same inputs a second time, and nothing in `lle`
drops them. Read, not seen; the port should drop inputs of a CT that the slot
has answered.

## How the server waits

`TuneForSlowNetwork` (lle:100551b1) runs before each CT and says whether it may go out:

| state | then |
| --- | --- |
| new tick | as the next; but the second CT after a late one waits an interval |
| waiting | all answered: change the interval (below), and send. Else wait; after two intervals, late |
| late | if still not all have answered, send again to those who haven't |
| very late | the same every third interval, and the interval goes to its maximum. The players concerned are reported to the game as laggers. After ten of these, given up |
| given up | who hasn't answered is thrown out. In a running game another round comes first if the last late CT was just before this one |
| always slow | the same for the slowest player alone |

An answer in time after "late" ends the matter.

The interval, 350 ms to begin with, after all have answered:

- the slowest average response takes longer than the interval: that + 125 ms. Over 2250
  it's 2250, and after 20 times of that, "always slow";
- ten late intervals since the last change: + 125 ms;
- else down by 10 ms (from 500 ms on 20, from 1000 on 100), while the result stays above 350.

The average is over the last ten answers, and is computed anew after every tenth.
An answer's time counts from when the CT was last sent.

`TuneForSlowCPU` (lle:10055099) sets the PTs per second to 1000 / (ms per PT of the
slowest machine * `PT Rate Tuning Threshold`), between 15 and 125. At
15 it counts 2, above 125 it takes 1 back; at 15 the slowest is reported as a lagger.

`NEMessageManager` keeps the last 50 messages with who has answered them. Sending again
stores the message again, so 50 of anything push an unanswered one out. The CTs can't,
as only one is out; `SendToAllAndWait`'s can.

## Sent to all, and waited for

`SendToAllAndWait` (lle:10054e7c) queues a message (pause, unpause, saving). The next
CT's turn sends the first of the queue with the CT's number as its ID, and that CT and those after it
carry no inputs and 0 PTs until all have answered. It's sent again every 3000 ms, and who
hasn't answered after 40 such waits is thrown out. The client drops one with an ID
that isn't higher than the last one's, without an answer: if its
answer is lost, sending again doesn't help, and it's thrown out after two minutes.

## Connecting, losing, reconnecting

- A client asks, again after 10 s and then every 5 s, up to the number of tries set.
- It counts silence in steps of 10 s, tells the game after each, and takes the
  server for lost at 75 s.
- When the host is lost the game finds a new one. That server waits 20 s
  (`StartWaitingForReconnects`) for `ClientReconnectionRequest`s, takes the lowest CT among them as the one to
  go on from, and goes on 3 s after the last one expected.
- `PlayerConnectionCheck` goes out every 3 s, only while no game runs.

## The checksums

From CT 40 on, every CT of a multiplayer game that has PTs. The server keeps them by CT
(`LogChecksumResponse`, lle:10054154) until all of `mNumHumanPlayers` have answered.
Then: all the same, forget them and all older ones. Two players: the client is out of
sync. More: all who aren't with the most frequent value; of two that are
equally frequent the host's, or the lower one if the host has neither. The next CT has the
out-of-sync flag and no PTs, and right after it the players are removed.

A machine's second checksum for a CT counts as another player's. A checksum that
never comes leaves its CT in the map until a later one is complete.

## Files

A second connection. The server sends messages of 1033 bytes (0x3b):

| what | data |
| --- | --- |
| 0 | begins: u32 transfer, u32 file, the file's name with its zero |
| 1 | the next 1024 bytes, fewer at the end |
| 2 | the end, also after an error of reading or sending |
| 3 | aborted: the client deletes the file |

One piece for each player in turn (lle:1004f7e2), one file at a time for each. A beginning
that can't be sent is tried again 1000 times. The game hears the status: 0 started,
1 running (every 2 s), 2 done, 3 aborted, 4 failed. As 2 is sent for a failure too,
the client can't tell a cut file from a whole one.

## Recording

`NERecordPlayback` writes u32 start time, then for each message u32 time, u32 size and the
message. `NETimestampedMessage`'s constructor doesn't read back what its
export writes ([BUGS.md](BUGS.md)), but the player does it itself. It goes by
the wall clock, 45 times slower in its slow mode, and takes 30 ms off each wait.

## On the wire

What `tcp` puts below the messages (`src/tcp/TCPProtocol.cpp`), so what another
transport has to give, or can leave out:

- **Ports**: 33334 (0x8236) for the game, UDP and TCP, and 33335 (0x8237), TCP,
  for files. Both are fixed; a server listens on all interfaces. The game only
  asks for datagrams, and files go over a stream.
- **A message is one datagram.** There's no sequence, acknowledgement, checksum or
  length: whatever is lost, comes twice or in another order is left to the messages above
  (the ticks' resending, "Sent to all, and waited for").
- **Each datagram is scrambled, not protected.** Byte 0, the message's
  reserved one, is replaced by a random number 1 to 254. The rest is RC4 with the 7 bytes at
  that number less one in a table of 261, made anew for each datagram. The
  table comes from `URandom` with the seed 0xffffffff, so it's the same in every copy of
  the game. A port that talks to the original needs `URandom` exactly; our own transport
  needs none of it.
- **Streams are bare**: the pieces of a file follow each other, not scrambled.
- **A client is its address and port**, as the server sees them. A datagram
  from an unknown one is only taken if it's of 4 bytes or more and of type 0x22 or 0x37 (joining and
  rejoining), and while the server allows new connections; it then gets the next slot. The slot of a
  client that left stays, with port 0. A client takes nothing that isn't from its server.
- **Files**: the client connects to 33335, and the server takes it for the slot with the same
  address, without the port. So two players behind one address get mixed up.

Finding games on the local network:

| datagram | bytes | after the key's byte |
| --- | --- | --- |
| search | 67 | 0x15, char[65] service |
| found | 136 | 0x16, char[65] service, char[69] name |

A search goes to 255.255.255.255:33334 (when connecting to an address, to that host only) from
any port, and the answer to port 33334 of whoever asked, whatever port that was
from. So a computer that looks for games can't run one, and only one game per
address is found. A server answers for its own service while it allows new connections, unless
it's hidden or told not to answer. The searcher collects answers for 1 s, and its thread starts again
50 ms later until it's stopped. Publishing a game searches first, and fails if there is one
of the same name.

## The plug-in

`tcp` (modules of type `'ntwk'`, [ENGINE.md](ENGINE.md)) gives `lle` 30 functions by name,
`NPIM*`; `src/lle/NEProtocol.h` has them with their types. `lle` calls them for everything
above, so a port only needs those, or `NEProtocol` with another transport. The lobby
and the firewall helper aren't part of them.

## What a port has to check

The original trusts every packet. The places are in [BUGS.md](BUGS.md); what
they come to:

- give the import functions the end of the packet, and refuse a message that goes over it;
- refuse an unknown type instead of going on, and inputs inside inputs;
- set the "from" of the messages in a response, too;
- check a transfer's size against 1024, end its name, and allow no path in it.
- take a message only from who may send it (*From* above), and drop **D**
  outside of the editor;
- in an order that names a player, take the sender's number instead, and check
  every index and unit;
- let `PayTribute` take the amounts from the sender itself.
