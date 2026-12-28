# Bugs in the original

Bugs and limits found in the original's code, for the port to fix. Each has
its address, what goes wrong, and how sure it is: *code* (read in the
original's instructions), *seen* (in the running game). The decompiled code
keeps the original's behaviour, and a fix is `#ifdef PORT` or a `fix` hook.

| where | what goes wrong | sure |
| --- | --- | --- |
| lle:10055099 (`TuneForSlowCPU`) | The simulation's rate, 1000 / (average ms per tick * 100/30), is cut to a byte before it's limited to the range 15 to 125. A machine that needs 1 ms a tick or less gets 300, so 44 ticks a second in place of 125, and jumps to 124 once ticks take 2 ms ([SIMULATION.md](SIMULATION.md)) | seen: 2500 ticks in 57.6 s, so 43 a second |
| ee:004bee57 (`EEMStartLoading`) | A game's seed is one `rand()` after `srand(time)`: 32768 different random maps for given settings | code |
| ee:0066b631 | Whether a random map is valid: every tile of each player's start area should be dry, but the inner loop's y never goes back to its start, so only the leftmost column is looked at. A start with water in the middle passes ([GAMECODE.md](GAMECODE.md)) | code |
| ee:0066d402, 0066b434 | After eleven invalid random maps the last is taken. Such a map was left where it was found invalid: it has heights but no textures, resources or start units, and `FUN_0066d402` says that all is well | code |
| ee:0052599b, 0066dc35 | With an "any" starting epoch a random map's script gets 14 for `$StartEpoch`: the epoch is drawn after the map is made, and into another copy of the options | code |
| ee:004d4647 | `dbrandommap` is loaded wrongly: the header's value 10 is taken for the number of rows. The table seems unused ([FORMATS.md](FORMATS.md)) | code |
| lle:10053460 (`NESynchronousServer`'s constructor), 10051d37 | A game crashes as it starts, single player too, when its port (UDP 33334) is taken, by a second copy of the game for one: the server then has no `NERecordPlayback`, and `ProcessLocalUserInput` uses it unchecked | seen |
| lle:1005e59a (`InitializeMixers`), ee:005383da | The game quits when there is no sound device ([RUNNING.md](RUNNING.md)). The plug-in's `PIMIsValid` (`mss:100011da`) says no when Miles can't open a device, `InitializeMixers` deletes the mixer, `SEInitialize` returns `kErrorNotFound`, and the start-up (ee:00538360) has that in an `ESVerify`. All code after it uses the mixer without asking, so a fix is a mixer that plays nothing, not a skipped check | seen; the way there: code |
| ee:005221dc (the switch `update_saved_games`) | Deletes each saved game and scenario after converting it, whether that worked or not: what can't be loaded is lost | code |
| ee:00540bed | Before a game is saved or loaded, the map gets its colours back, also when there is no map, as in `update_saved_games`: `RTSMap::FUN_00518435` then reads a list at 0x1816b0. That memory is empty in the original's process, but not with the hook's DLL loaded, and it crashes. The hook has a `fix` | seen |
| ee:00540b4a | A saved game's file is deleted before the new one is written: when that fails, both are lost | code |
| ee:00540aca | Reads a counter of the network's object without looking whether there is one | code |
| ee:005414d4 | Says exactly what is wrong with a saved game (too new, a part missing), into a global and not where it was asked to; ee:0054139e then puts a general text there | code |
| ee:0053fd52 (`EEPWorldHelper::Load`) | Ignores every error of reading | code |
| ee:0053ead5 (`EEPMultiplayerHelper::Save`) | Has a branch for version 0.12, which the line before has sent away | code |
| ee:00522a36 (the command line) | `-` and `/` start a new switch inside quotation marks, too: `loadgame` can't load a file with one in its name | code |
| ee:0052823c and what reads the settings after it (`Class_0052aa81`) | Three settings go wrong: when `Last Scenario File` is missing, the last saved game's name is written as its default; when the two for MIP levels to drop (buttons, terrain) are missing, 0 or 1 is written in place of the number; `Victory Allowed` is read and never used | code |
| ee:005b9fe0 (`EEEvent::Create`) | Ends without a result, and the start checks one. What is in the register happens to pass | code |
| ee:00534814; `FSArchive::ReadIntoMemoryFile`, `GESurface`, `NERecordPlayback`, `NESynchronousServer`, `UITextLabel`, `UWideString` (lle) | Frees with `delete` what it got from `new[]`. Harmless with Microsoft's library, as the things in it have no destructor | code |
| ee:0053bd15 | Activates each renderer in turn, asks each screen for its modes and makes a list of them, which nobody reads. It costs time at the start | code |
| ee:004d4435's callers in `EEMusicManager` | Whether a piece of music could be loaded isn't checked: one that is missing plays as silence until the next | code |
| ee:0052aa81 (writes the settings) | The settings in percent (mouse, scrolling, volumes) are multiplied by 0.01 as they are read and by 100 as they are written, and then cut, not rounded: for 80 of the numbers from 1 to 100 one less is written, once: 15 becomes 14 and stays there | seen, with the mouse's; the numbers: computed |
| ee:0052823c | Full screen only: the flag is set to 1 in the code, and no setting changes it | code |
| lle:10057f9d (`SEConductor::EventHandler`) | Frees a DirectMusic message without looking whether it got one: `S_FALSE` counts as success, and the pointer isn't cleared before. Under Wine, which doesn't clear it either, the last message is freed twice and the game crashes a few pieces later ([RUNNING.md](RUNNING.md)). The hook has a `fix` | seen |
| lle:1001ed7f (`FSArchive::ListFiles`) | Never goes on to the next file: an endless loop, also for `FSPath::ListFiles`, if an archive has a file in it | seen (`make difftest`) |
| lle:10023edb (`FSPath::GetFileArchiveStatus`) | Always returns false, found or not | code |
| lle:1002152b (`FSDebugFile::ReadText(unsigned char &)`) | Reads with `%u`, an `int`'s format, into a byte on the stack | code |
| lle:100218b8 (`FSDebugFile::WriteText`) | Never sets how much it wrote | code |
| lle:1001c2a6 (reads `Filter.txt`) | Lines that start with `;` aren't skipped: the character is taken for a length | code |
| lle:100544f9 (`ProcessCommunicationsTickResponse`) | Takes the inputs of an answer without looking whether the slot has answered that tick already. When the tick was sent again and both answers arrive, the inputs are queued twice ([NETWORK.md](NETWORK.md)) | code |
| lle:10053196 (`NESynchronousClient::RecordPlaybackCallback`) | A pause or unpause that comes again isn't answered. If the first answer was lost, the player is thrown out after 40 repetitions, two minutes | code |
| lle:10054652 (`NESynchronousServer::ProcessPendingPlayerInputs`) and lle:10052a16 (`NESynchronousClient::ProcessCommunicationsTickMessage`) | **Who goes on giving orders while the connection hangs is thrown out of the game.** A client's answer to a tick takes along all orders that have waited since the last one, 255 at most and whatever their size, but the server reads into 512 bytes. A longer answer is refused by Winsock and gone. The server asks again, the client sends the same answer again, and after two rounds of 22 s the server throws the player out, though the connection is fine. The client hears nothing for 75 s more, takes the host for gone, and plays on alone as its own host. Some 45 orders are enough, or one order for a hundred selected units with their IDs; the client lets 11 pass in a second, so it takes about 4 s without a tick, as when another player's machine hangs, and somebody who goes on clicking. A fix: stop filling the answer at 512 bytes, as the server does for its ticks (0x240); the rest goes with the next | seen in ten games of two copies, one of them with the original on both ends; the sizes logged with ours: the answer of 628 bytes sent nine times, and nine datagrams refused |
| lle:10052903 (`ProcessUserInputMessage`) | Within the second of the throttle, a message that does *not* count towards it is dropped: the condition is the wrong way round | seen (`make difftest`) |
| lle:1004cfee (`ConvertMemoryToMessage`) and all of `NEMessage`'s imports | Never get the packet's length, so a short or wrong packet is read past its end, through counts and text lengths that aren't checked either (lle:1004e01c, 10081146). For the port to check | code |
| lle:1004e01c (`NEMPlayerInput::ImportMessage`) | An input of an unknown type is skipped without moving on, so the rest is read from the wrong place. Inputs may be of any type, also ones with inputs, to any depth. For the port to check | code |
| lle:100544f9, 10054652 | The slot that a message comes from is overwritten with the connection's only on the outside: inputs in an answer keep what the client wrote. For the port to check | code |
| lle:1004eef5 (`NEMXferMessage::ImportMessage`), 10052d3f (the client's `Receive`) | The size of a piece of a file isn't checked against the 1024 bytes there are, nor does the file's name have to end in them. For the port to check, and what a name may contain | code |
| lle:10009b6a (`NEMXferMessage`'s constructor), 1004f7e2 (`ProcessXfers`) | Copy as many bytes as they're told into 1024, the host's file name among them | code |
| lle:1004f7e2 (`ProcessXfers`) | Loses 1 KB for each piece of a file: `ExportMessage` replaces the buffer that was made for it. A file that can't be opened is dropped without a status. A failed one ends like a whole one for the client | code |
| lle:10052d3f (the client's `Receive`) | A connection for files that fails in the middle of a piece leaves the next file's pieces out of step | code |
| lle:100540ee (`GetSlowestClientCPU`) | Returns the last player who has measured anything, not the slowest: the sum isn't compared. That one's reported as the lagger | code |
| lle:1004e4df (`NEMPhysicsTick::ExportSize`) | 12 for 11 bytes, and the ticks per second aren't exported. It's never sent | code |
| lle:10057347 (`NETimestampedMessage`'s constructor from bytes) | Skips the size that its export writes, and takes an unknown type for a message. Playing a recording doesn't use it | code |
| lle:10052b68 (`NESynchronousClient::ProcessMessage`), 100546ab | Pause, unpause and stop messages are never freed, nor a request to connect when the game isn't waiting for players | code |
| lle:100525a0 (`ConnectForXfer`) | Returns an error whatever happened; nobody looks | code |
| lle:1007e5ac (`UReferenceCounter::GetBucketMap`) | Always returns 0 | code |
| lle:100602a8 (`U2DSparseArrayPointContainer::Insert`) | A point to the left of the first one is dropped without a word if its x is 0 or less; to the right of it any x goes | seen (`make difftest`) |
| `UList::SetPoolSize`, `DumpPoolStats` | Work on a pool that nothing else uses | code |
| ee:004da278 (`EEE2DFireTrail`) | The wind moves it by its whole vector once a tick, without the tick's length, so it goes further the more ticks there are in a second. The other effects take the length into account | code |
| ee:004f9927's callers, `EEE3DMarchingLine`, `EEE3DIcon`, `EEE3DTeleport`, `EEE3DTimeWarp`, `EEE3DStorm` (saving) | Give the file's major and minor version to the base the wrong way round. The base doesn't use them | code |
| ee:004ea39c (`EEE3DMarchingLine`) | Whether writing the first unit's number failed isn't looked at | code |
| ee:004ea7f0-004ea9e7 (`EEE3DNuclearExplosion`) | Moves the texture coordinates of the models themselves, which all such explosions share: each goes on where the last one stopped, and two at a time move them twice as fast. With several ticks to a frame only the last one's step counts | code |
| ee:004f233c, 004f2508 (`EEE3DTimeWarp`) | Neither its constructor nor its start sets its time (84), which each tick adds to: it lasts by what was in the memory before | code |
| ee:004da3e3, 004da894 (`EEE2DImpact`) | One made for a place has no unit, but if its row ties it to one (`mField_dd`), each tick reads the unit's hit points without looking: a crash | code |
| ee:004dc7e0, 004dc9f8 (`EEE2DLinearProjectile`); `EEE2DWinterBreath` | Save and load their path, or their roll, twice. Harmless, but the port's files have to have it | code |
| ee:008d2178 (`EEE2DLightGlow`) | Makes a model of eight points that is never drawn | code |
| ee:004e3c55, 004f44fd, 004e83d8 (`EEE3DDisease`, `EEE3DVirus`, `EEE3DHurricane`) | Their frames are animation 13's, but whether one is at its start is asked with the first frame of animation 0; and the next frame is counted from 0, not from animation 13's first. Right only for models where that is 0 | code |
| ee:004e30fc (`EEE3DDamageSmoke`) | Uses the unit's points and looks only afterwards whether there are any: a crash with a model that has none | code |
| ee:004e83d8 (`EEE3DHurricane`) | Plays its sound at 0, 0, 0: the place is never set. Its age is a share, but is compared with milliseconds, which changes nothing | code |
| ee:004eb498 (`EEE3DParticle`) | One that jumps off the ground stops in the air at the map's edge until its time is over. `EEE2DParticle` also stops when the game is over, this one doesn't | code |
| ee:004ec36d (`EEE3DParticleEmitter`'s constructor) | For a unit whose point it uses (`mField_dc`) the constructor sets its place from memory that wasn't set. The first tick puts it right | code |
| ee:004ed963, 004efdce (`EEE3DRain`, `EEE3DSnow`) | Read the tile's kind first; rain then looks whether there is a tile. A storm with a tile off the map crashes | code |
| ee:004ee24b, 004f082e (rain, snow) | At most 65 new drops a tick and 1,400 in all, whatever the storm's size, so large storms are thin, and thinner at fewer ticks a second ([GRAPHICS.md](GRAPHICS.md)) | code |
| ee:004e405c, 004f4905 (`EEE3DEarthquake`'s and `EEE3DVolcano`'s destructors) | Use the model without looking: a saved game that breaks off in one of them crashes while it is cleaned up | code |
| ee:004f494b (`EEE3DVolcano`) | Whether the picture of heights could be read isn't kept: the check after it looks at the result of finding the file a second time. The highest ground is counted from the smallest number above 0, so a volcano on ground that is all below 0 is as high as if that were at 0 | code, `make difftest` |
| ee:0051af47 (`EEAmbientSoundManager`) | The wind, the owl, the wolf and the dog ask for their chance the wrong way round: each is played unless the random number is under it. With the table's 2.5 to 16 % they're played nearly every time they are due, and the one that is meant to be rarest, the wolf, the most surely. The rooster, crow, goat and hawk ask rightly (0051a7ea, 0051b856) | code and table, `make difftest` |
| ee:004e72bb (`EEE3DFarm`) | Asks for the number of the plants' points and drops the answer | code |
| ee:005f0fe9 (in 005f0f7e), aoc:005ff2e8 | The check that should have idle units look around only every 350 ms is the wrong way round: `Idle` is evaluated while the 350 ms *haven't* passed. So it's evaluated every tick, and a unit whose evaluation pauses for longer than that stays blind in `Idle` until something else changes its state ([UNITAI.md](UNITAI.md)) | code |
| ee:0063969a, 006399ca (a unit's search for a target) | Nothing keeps count of who shoots at what already, or of the hit points left: units beside each other choose alike and all fire at a target that one shot would finish ([GAMECODE.md](GAMECODE.md)) | code |
| ee:00630013 (a new target near the old one) | Computes how far each is and doesn't use it: it takes the first that will do, not the nearest | code |
| ee:006399ca, in a goal to attack a unit | Reads the present target without looking whether there is one. Whether such a goal can be without is open | code |
| ee:0062a199 (how high the ground under a ship is) | A tile outside the mesh sets the height to 0 and forgets the higher ones before it. Submarines at the map's edge then take their depth from that | code |
| ee:0063379d (the tiles between two) | Asked for lines without gaps at corners, it leaves some: one of the four patterns puts the next tile where the corner's filling should be, and the joints between steps get none | code |
| ee:00635463 (lines of tiles around a building, for ships) | Leaves out a line that ends where the last one did, but compares x or y where it should compare both: lines to other tiles of the same row or column are lost | code |
| ee:0062e73b (which parts of a wall get a post) | Looks at the first unit of a tile only, as often as there are units on it. Its differences between tiles have no sign, so planned tiles to the left or below never count | code |
| ee:00637c09 (whether a wall is in the way of a shot) | Adds the ground's height twice | code |
| ee:00630466 (where to flee to) | The gap between the last enemy and the first isn't looked at. With one enemy, the way straight away from it isn't used | code |
| ee:006291a0 (smooths ships' ways) | For the first points of a way that it looks at, the last one kept counts as 0, 0, not as where it is: one more point is kept than needed, or its tile is checked in the map's corner | code |
| ee:0062d696, 0062a522 (whether a unit gets to its target) | The search for a way ends after at most 35 steps, for the computer's groups after 10 regions, or 25 if the target is more than 64 away (the square): what is near but has a long way around is taken for unreachable, and `005e8651` then keeps it out of the next searches | code |
| ee:004ac207 (`EECCTeleport`) | A way into the bug above: the calamity suspends the unit's script and resumes it without entering `Idle` again (ee:005ef8a8 does that only for a unit with a goal). An idle unit that was teleported should then ignore enemies until it's ordered or hit. How long the suspension lasts wasn't measured | code, the effect not seen |
| `stationary target tracking.tai`, which `defending building.tai` includes | `UnitNotInWeaponRange` is a trigger that no code tests, so it's never true: a tower whose target is out of range doesn't turn to who attacks it. The Art of Conquest too | code |
| the same | In `UnderAttack` the range that's tested is the present target's, not the attacker's (`UnitInWeaponRange`). The Art of Conquest added `AttackerInWeaponRange` | code |
| `generic air movement.tai`, `eagle.tai` | `BoardedTransport` is never true either: only code can end `BoardTransport`. No effect known | code |
| `citizen.tai`, `land garrison.tai`, `land priest.tai`, `priest prophet.tai`, `military prophet.tai`, `military healer prophet.tai` | Triggers after one that always decides never run, 1 to 3 in each; `tools/tai.py lint` lists them. No effect known | code |
| ee:00619b9d | The reader of `.tai` reports nothing: a missing file or a word it doesn't know is skipped. `priest prophet.tai` includes a file that doesn't exist | code |
| lle:1004becc (`ISKeyboard::Refresh`) | Counts the buffered events in a byte: with exactly 256 of them, and no overflow, an endless loop | code |
| the same | The state of shift, control and alt is turned round at each press and release of either key, so releasing one of two that are held clears the modifier | code |
| lle:1004becc, `ISExtendedKey` | `JustDoublePressed` of the three keys that stand for a left and a right one is never true | code |
| lle:1005b17b (`SESoundManager::GetVolume`) | Enters the lock twice and never leaves it: every other thread that uses the sounds then waits for ever. `ee` doesn't call it | code |
| lle:10057f9d, 1005817c (`SEConductor::EventHandler`, `GetCurrentlyPlayingScore`), 10059d8f (`SEScore::CreateSecondaryScores`) | Never release the segment or the style that DirectMusic gave them | code |
| lle:1005858f (`SEConductor::InitializePorts`) | Uses a null port if there is none with the effects it wants | code |
| lle:100587ff (`SEConductor::LoadScore`) | Says it's fine, without giving an id, when the instruments can't be loaded | code |
| lle:10058c08 (`SEConductor::SetIntensity`) | Sets 0 whatever it's asked for while the conductor is off | code |
| lle:10058e79 (`SEConductor::SetVolume`) | Takes 1000 ln(v) for hundredths of a decibel, where 2000 log10(v) would be right: half the volume is 6.9 dB less, not 6.0 | code |
| lle:10059061 (`SEConductor::UninitializeConductor`) | Waits for ever if the thread for DirectMusic's events couldn't be started | code |
| lle:10057d69, 100579de (`SECD::Stop`, `Notify`) | Close the CD drive and open it anew. If that fails the old device's id stays, and `Stop` says it's fine | code |
| lle:1005b223 (`SESoundManager::Load`) | A category that wasn't set up before has no percentage, only what was in the memory | code |
| ee:00548a3c, 0054f84c (ships) | A large unit (diameter 1 or more) that touches a standing one twice without a way round within 50 nodes drops its order for good, without waiting. In a gap one tank that stops makes all behind it stop ([PATHFINDING.md](PATHFINDING.md)) | seen: 19 of 24 tanks; the ships from the code |
| ee:005498c4 (`EEPhysicsModel`), 00551fdc (submarines) | A unit pushes its neighbours in a loop, and whether it pushes is kept from one to the next. After a citizen at work or an open gate, which it mustn't push, it pushes none of those that follow in the list either, until another worker or gate sets it again. So units near a mine or a gate slide into each other, depending on the list's order | code |
| ee:00549179 | Two units on exactly the same spot are both pushed to the same side, equally far if they're of one size, so standing still they never come apart | code |
| ee:0054e275, 00550300 (ships), 005521a8 (submarines) | When the next tile is blocked, the unit that was found on it (also one that could be passed) is remembered while the step along x or y alone is tried. If that way is blocked by terrain, and is the tile of the last waypoint, the unit takes the other one for the obstacle and stops there as if its way were taken: result 2, so its next failure ends the order | code |
| ee:0054bc24 (`EEPMAirplane`) | The tick that brings an aircraft to a halt computes where its last speed and turn take it, then puts it back where it was: it neither glides on nor turns, only its speed runs down | code |
| ee:0054f6c8 (`EEPMNaval`) | A sinking ship tips over at most as fast as its class *moves* (tiles a second), not as fast as it turns | code |
| ee:00426abd (the path area of a tile that is of another kind now) | Once a diagonal neighbour of its kind can't be entered past the corner, no neighbour looked at after it joins the tile to its area any more, so it may get an area of its own beside one of its kind. A building's id is compared with that of the area the tile was in, not of its new one | code |
| ee:0041404d (what the target's strength adds to an attack group's way) | A group without a target player asks for player -1, which reads the 8 bytes before the region's list. It returns the strength + 1, so the tests whether there is any are always true | code |
| ee:0041b9c9, 0041ec45, 0041adf8 and the grids of continents and hills | Leftovers without an effect: half of a grid is cleared again that its constructors cleared already, a forest's number in a subsector's search is always 0, the sum of a hill's levels is never set to 0, and nothing reads either | code |
| ee:0042434f | The size of the path finding's sectors is chosen by the map's size up to 220 and left at its initial 7 above, the value for the smallest. A campaign map of 225 x 165 exists | code |
| ee:00424a53 (the rectangles of a scenario) | Counts them without those off the map, makes the vector that large, and then makes all of them: their numbers can go past its end | code |
| ee:00423e3f (what ships and what land units reach) | Compares a tile's terrain with 3, a cliff's number among path areas, where a cliff's terrain is 9: so corners never connect cliffs here, as they do for the continents (00423452) | code |
| ee:004a36f3 | A gate or a lost building should change the path finding's graph at once, but not if a new building is waiting for its 10 s: then it waits, too | code |
| ee:0041cca8 (at 0041cd40), 0041230d | Whether a blocked goal is reached from a diagonal neighbour is tested with the goal's own tile and the one behind the neighbour, not the two beside. So it never is, and a goal whose four straight neighbours are blocked too costs the search its whole limit | code |
| ee:004a3641 | The path finding's graph takes in a new building only 10 s later, one sector per 100 ms, and only in a tick when no search of it is queued: units go for a way that is closed | code |
| `GELight::operator=` | Copies the intensity twice and leaves out the computed fields | code |
| `GETransformation::MakeLookAtTransform` | Fills only two rows of the matrix | code |
| ee:0066044d, 00660456, rmap:1000bb19 | With English as the user's locale but a comma as its decimal symbol, Microsoft's C library takes the comma for `setlocale("English")`, and a random map's scripts lose their decimals: the map has no units, and the game is over at once. (A player also remembers units that fire without a pause with some of Windows' format settings. Nothing found explains that: the simulation reads no decimals from text, and four scenarios came out the same.) The port must never read or write data by the user's locale | seen with the comma forced ([REPLAY.md](REPLAY.md)), as Wine's C library doesn't take it; the firing only remembered, its cause open |
| `EEPlayer` +0xaf0, +0xaf4; `EEComputerPlayer` +0xc8c | Never set, so they hold what was in memory. No effect found | seen |
| rmap:10014c21 (`EERMPIMGenerateResources`) | When a script wants fish for the players and the map has no deep water, it takes tile -1 of an empty list and crashes. For the neutrals the same code checks (rmap:100154cf) | seen, in `tools/rmap_test.py` |
| rmap:10014c21 (`EERMPIMGenerateResources`) | When a script wants fish for the players and the map has no water tile at all, it takes tile -1 of an empty list and crashes. For the neutrals the same code checks (rmap:100154cf). Not seen with the game's own scripts | code; seen with an empty list in `tools/rmap_test.py` |
| rmap:1001568e (ring resources) | When no tile has the right distances, it takes the one that came nearest, but compares a squared distance with limits that aren't squared, so it goes for a distance near the square root of the greatest one | code |
| rmap:10002c87 (`EERMPIMGenerateShallows`) | With shallows on and no tile of land in any area, it takes the first point of an empty list and crashes (at 100049c9). The game's own scripts have shallows off | seen, in `tools/rmap_test.py` |
| rmap:1000c268 (`EERMPIMSetRandomMapValues`) | A wall's y's widen the start's extent in x, not in y. No wall in the game's own scripts | seen, in `tools/rmap_test.py` |
| rmap:1000dfb6 (`PlaceWorldUnitInRing`) | Goes on into `ShallowsElevation` and sets it to 0. The game's own scripts set it again later | seen, in `tools/rmap_test.py` |
| rmap:1000fb67 (conditions) | The check for a function that isn't for conditions is `< 1000 && > 1001`, never true; such a one counts as false | code |
| rmap:1000d40c (`Infinity`) | Stands for `0xFFFFFFFF`, which is read with `%d` and gives 0. No script of the game's uses it | code |
| ee:005b0581 (`EESETSETSetAIAttribute`), rows 88, 114, 115, 116 | A scenario's effect stores minutes where the computer player keeps milliseconds: 00431697 multiplies the same rows of `dbcpbehavior` by 60000. After the effect its defence and town guard updates are always due | code |
| ee:005b65a5 (`EESMObject`: where a new unit goes) | "Not in the area" never keeps a unit out of a rectangle: the four comparisons are joined by "and", so no tile is outside of it, and none is found. For the area of a town or continent it looks among the wrong tiles, a list that is still empty, so all are allowed | code; the same in `make difftest` |
| ee:005b6fa0 (an object's property) | 14, power, goes on into 15 and gives the time until it has rotted away. 22 and 44, the third armour, give the second | code; the same in `make difftest` |
| ee:005b8823 (an effect sets a unit's property) | 1, the resource, gives it a random one, then goes on into 2: always stone | code; the same in `make difftest` |
| ee:005b80ff (an effect changes a class's armour) | What is left is what the upgrades added plus the change, without the class's own armour, though the sum is what is kept everywhere else | code |
| ee:005acd49 (an effect's new aircraft) | Turned to the middle of the map by a wrong y: x - y of its place, not half the map's size - y | code |
| ee:005ad29b (an effect's signal on the map) | Crashes if the object's first unit is gone or is no complex unit | code |
| ee:005ac7f5 (an effect on a player's statistic) | Adding goes to the statistic after the one that setting changes | code |
| ee:005ac31b (a copy of an effect) | Leaves out `mUnknown3c`, and of a camera's whether it stays at a unit and follows its target (`mUnknown18a`, `18b`) | code |
| ee:005b0581, row 12 | One setting of the computer player is written twice, so the first number has no effect | code |
| ee:005b0dba (same), row 67 | The effect scales the price on medium by 0.01, and 0043106b does again. Rows 96 (easy, hard) are scaled once. After the effect, medium pays a hundredth of what was meant | code |
| ee:005b0795 (same), row 12 | Writes its second value over the first (`+0xc64` twice), so the first is lost and `+0xc60` never changes | code |
| ee:0048098a, `dbcpbehavior` row 4 | The setting for how many troops help an ally (15) is used as the pause between two calls for help for a human ally, in ms. For its own towns and computer allies the pause is 25 s and up | code |
| ee:00482b10 | A computer player removes its obsolete units when *one* human can't see them, not when none can: the loop stops at the first who can't | code |
| ee:006048ab, `dbcpbehavior` rows 16, 17, 27, 43, 45, 74 to 76, 80 to 85, 113 | The computer player's diplomacy does nothing, and nothing reads these settings, though scenarios can set them ([COMPUTERPLAYER.md](COMPUTERPLAYER.md)) | code |
| dx7:10008c73 (`AddFoundScreen`) | Keeps the screens that aren't valid and drops the valid ones. Only for a Windows without `DirectDrawEnumerateEx` | code |
| dx7:1000c195 (`DX7Screen`'s constructor) | Tests the card's capabilities with `\|`, not `&`: every card is said to filter when it stretches or shrinks a surface | code |
| dx7:1000cb74 (`EnumVideoModeCallback`), 1000cd4b (`SetMode`), 1000c6f1 (`CreateSurface`) | A video mode of a format that isn't known gets format 14, and both others look it up in a table of 12 | code |
| dx7:10002616 (`DX7Movie::Initialize`) | Forgets the rectangle that the constructor was given: a movie is always drawn at its own size | code |
| dx7:10002835 (`DX7Movie::PlayBink`) | Writes to the movie after it gave up its reference to it | code |
| dx7:10002d9f, 10002fc5, 1000316c (`Draw` of a bitmap, line, point) | For a texture with several images, change the texture coordinates of the thing itself, so the second time it's drawn from another place. The line only changes its first end's | code |
| dx7:10003f5a (`Draw3DLine`), 100057fb (`DrawGridLines`), 10005d04, 10006137 | Leave their own view matrix behind and don't say so (`mHasViewportChanged`), as the terrain does: what is drawn next in 3D has it, until the mode or viewport changes | code |
| dx7:10003f5a (`Draw3DLine`) | With no points it reckons with -2 vertices, takes that for too many and draws 1222 points that aren't there. Nothing calls it | code |
| dx7tnl:1000f0ea (`DX7TnLRasterizer::ActivateTheScreen`) | Never sets whether the screen supports dirty rectangles, and neither does the constructor: the answer, by which the game chooses how to draw its interface (`EEGraphics`), is whatever the new memory held | code |
| dx7:1000a87c (`DX7Rasterizer::SetAlphaTestingCompareState`) | Compares the new value with whether alpha testing is on, not with the last compare state, so a change can be skipped | code |
| dx7:1000a508 (`DX7Rasterizer::LockVB`) | Doesn't pass on that the lock of the vertex buffer failed, and nobody asks: without memory for it, the next triangle is written to address 0. Seen with the original alone, where the hidden display leaves it too little ([RUNNING.md](RUNNING.md)) | code, played |
| lle:10045190 (`GETexture::Save`) | Returns what closing the file returned: an error in writing is lost if the function opened it | code |
| lle:100625e6, in `UGraph::CombineGraph` | A series' value at an x between two of its points should be the earlier one's. It's found, then overwritten with the later one's | code |
| lle:100318d4 (`GEModel::RemoveModelScale`) | Calls `GetNormal` where it should call `SetNormal`: the corrected normals are thrown away | code |
| lle:100314e0 (`GEModel::ComputeModelNormals`) | Doesn't clear its sums between frames, so each frame's normals have the earlier frames' in them | code |
| lle:10030993 (`GEModel`'s empty constructor) | Leaves the counts of sub models, frames and materials unset: destroying a model whose loading failed early uses garbage | code |
| lle:10028892 (`GEModel::ComputeInitialTriOrdering`) | A triangle with the same vertex twice puts it into the cache twice; the count of misses then goes below 0 and the loop up to it hardly ends. The game never calls it | seen (`make difftest`) |
| lle:1002a974 (`GEModel::ConvertLegacyModel`) | Leaks: an array of pointers and each material's list of triangles, for each file of version 1.3 | seen (`make difftest`) |
| lle:1002ece3 (`GEModel::ComputeLODReduction`) | Triangles in the player's colour should cost twice as much to take away, but the least cost so far is kept without the factor, so a dearer edge can win over a cheaper one. Leaks three lists too. The game never calls it | code |
| lle:1003200c (`GEModel::SortTagPoints`) | Frames that share their tag points get them swapped once per frame. Only `Save` calls it, and the game never does | code |
| tcp:100024ba (`Crypt`) | Keeps the cipher's lock when the key's number is 0, as in a datagram whose first byte is 0, or when there is no table. The lock counts, so its own thread goes on; any other thread that sends or receives then waits for ever. A single datagram from anyone does it. For the port: no such scrambling | code |
| tcp:1000264c (`NPIMReceiveFrom`), 10002ec6 (`FindGames`) | The service and the name in a search or an answer are taken as strings without looking for their ends. When a datagram of a joining player comes and no new connections are allowed, the result is success with the size and the slot never set | code |
| tcp:10002ec6 (`FindGames`), 1000264c | Copy the game's service and name into 65 and 69 bytes without a check: a long name writes past the datagram on the stack | code |
| tcp:10001bee (`FindAddressIndex`), `NPIMEnumerateNetworkAdapters` | Delete the pointer they went through the adapters' list with, not the list: leaks 6400 bytes when it reached the end, else frees an address inside the block | code |
| tcp:`NPIMCloseConnection` | Also closes the server's socket for files, and fails when there is none, as on every client | code |
| tcp:10001f9a (`NPIMPublish`) | Asks for events of the files' socket twice; the second call replaces the first, so one of the two events never comes | code |
| tcp:10002269 (`MakeServerSocket`) | Shuts the plug-in down and starts it again, with the locks a searching thread may be using | code |
| tcp:10002ec6 (`FindGames`) | Doesn't close its second socket when it fails, for one because port 33334 is taken: the searcher leaks one each second | code |
| tcp:`NPIMAcceptForXfer` | Finds a file connection's player by address only: of two behind the same one, the first gets both | code |
| lle:1003cd4d (`GETerrainMesh::UpdateVisibleTerrain`) | Nothing checks how much is in view: more than 101 points in x or y, 12000 triangles of ground or 5000 of water are written past their arrays ([ENGINE.md](ENGINE.md)) | code |
| lle:1003cd4d | Which of two neighbouring textures fades into the other goes by the textures' addresses, so it can change from one start to the next | code |
| lle:1003c71d (`GETerrainMesh::DoesLineIntersectTile`) | Divides a tile into triangles from the upper left to the lower right, `GetMeshZ` (1003b6ac) from the lower left to the upper right: on uneven ground a line meets another surface than units stand on | code |
| lle:100061b6 (`GETextureSet::GetTextureIndices`) | Gives only the column, never the row | code |
| lle:10041048 (`U2DPolygon::Contains`) | Compares each corner with the one before as seen from the point, not with the point. Convex hulls have their own | code |
| lle:10041642 (`U2DConvexHull`'s scan) | Rounds 0 and whole negative numbers down to the tile below, so a view that ends exactly there has one more row | code |
| lle:100429de (`U2DGrahamsAlgorithm`'s scan) | With the same point twice in a list said to be valid, reads and writes before its stack. The game's only caller says it isn't valid | seen (`make difftest`) |
| lle:1007f894 (`UIGetStringCutOffIndex`) | A tab counts as five characters in what it returns, not as one, so a line cut after a tab goes on in the wrong place | seen (`make difftest`) |
| lle:10076281 (`UILayoutUtility::OffsetRight`) | Looks at the left edge's type, not at the right one's | code |
| lle:10077cd6 (`UIManager::CreateBackgrounds`) | A tiled background gets its number in the table for an ID, the other kinds their background's | code |
| lle:100718cf (`UIForm::RemoveHotKey`) | Counts an unsigned index down to 0 and on, so it reads before the array | code |
| lle:10071113 (`UIForm::GetControlById`), 100781ed (`UIManager::GetFormByID`) | Read one before the array, or one after it, when there is none with that ID | code |
| lle:1007109f (`UIForm::GetAvailableIndex`) | Gives the index above the free one, which a control has, and says no if the last is free | code |
| lle:1007246c (`UIForm::Tab`) | If radio buttons are the last controls, it can look at one past the end | code |
| `UIButton::ButtonUp` | Plays the sound for pressing the button; the one for letting go only decides whether | code |
| lle:1007a04e (`UIScrollBar`'s constructor) | `x + (style == vertical) ? a : b` in place of `x + (style == vertical ? a : b)`, so a horizontal one gets a wrong rectangle | code |
| lle:10019b0d, 1006eaa5 (`UIListBox::InsertLine`) | The place of a new line is worked out from an iterator that the insertion may have made invalid: the selection can move to a wrong line | code |
| lle:10014f12, 10015181 (`UIListBox::ButtonDown`, `DoublePressed`) | A click below the last line fires the line's event all the same | code |
| lle:1006cdca (`UIEditBox::Paste`) | Never deletes its buffer, and puts in what happens to be in it if the clipboard's memory can't be locked | code |
| lle:1006a916 (`UIEditBox::AddChar`) | In a box for numbers, characters that it refuses count towards the most it takes, so a pasted text can end early | code |
| lle:1006db34 (`UIEditBox::ScrollRight`) | Works with the caret's line, then puts the caret into line 0. No effect with a single line | code |
| `UIEditBox::ProcessShiftInput` (lle) | Shift+Delete deletes the character before the caret, like Backspace | code |
| lle:1006f1ec (`UIFontTable::DeleteAll`) | Lets go of the fonts but keeps the pointers. No effect at the program's end | code |
| ee:00667ef7 (saves a civilization) | Asks whether to overwrite, or says that the name is the game's, in a box that only opens and returns, and gives it the address of a local variable or a parameter for later. ee:00668089, the answer, reads it when the function is long gone: whatever is on the stack then says whether the forms are closed | code |
| ee:006685be (reads a `.civ` file) | Reads the name into 512 bytes on the stack with the length that the file says, and doesn't look at whether that worked: a file can overwrite the stack. **For the port to check**: such files are passed around | code |
| ee:00668783 (the host, a player's civilization) | Believes the player's number in the message; compares each bonus with all the points, not the sum; without custom civilizations only a sum of name and bonuses is compared, so other bonuses pass ([GAMECODE.md](GAMECODE.md), "Civilizations") | code |
| ee:005219f8 (what a bonus costs) | Asks the options of the *next* game (`EEGameOptions::DAT_0091881c`) whether custom civilizations are allowed; its caller 00668783 asks the running one's | code |
| ee:0066952c, 00669ade (a bonus' category) | Look into the table without asking whether the category exists: up to 1023, of 35. What is behind it is still the program's memory, so the price is wrong and nothing crashes | code |
| ee:00668465 (a civilization's file for a player of a scenario) | Works out whether it is one of the game's, unchanged, and forgets it | code |
| ee:0066696d (fills the list of the bonuses to buy) | Takes out the bought ones by `remove_if` without `erase`: as many of the last bonuses are in it twice | code |

Not bugs, but limits to lift: the menus are 1024x768 whatever the
resolution (ee:00538b41); the maths tables are rounded to six decimals,
which multiplayer between the original and a port would have to keep.
| ee:005c335a (custom campaigns), 005c388e | The first never frees the `FSPath` that it looks for files with; the second makes two events and never lets go of them: a leak each time | code |
| ee:005c1f05 (a campaign's scenarios) | Leaves its `FSFileSpec` behind when a scenario's header can't be read | code |
| ee:005c2b74 (the chat's log) | Drops the lines over 40 in a loop that compares with the number that is left, so with several too many only half of them go. They come one at a time, so it doesn't show | code |
| ee:005c53a4, 005c5995 (diplomacy) | Read the own player's number before they ask whether there is one | code |
| ee:004b4aa6 (`EEMChangeFormation`) | `ImportMessage` leaves out the last field, +0x14, that `ExportMessage` writes. Every machine then puts a byte of whatever was in the memory into the group's formation (+0x5c), each its own. Nothing reads it there | code |
| ee:004b1a29 | Executes orders by the selection of the sender, but the messages that name a unit or a player themselves don't check that it's his: `ResearchTechnology`, `ImproveUnit`, `ImmediateCargoUnload`, `ScrambleAircraft`, `BuildWall`, `BuildGate`, `CivUpgradesRequested` ([NETWORK.md](NETWORK.md)). For the port to check | code |
| ee:004b3357 (`EEMAddRemoveResources`), 004ba6be (`EEMPayTribute`), `EEMHackANewUnit` | Give any player resources or units, whoever sends them. A tribute isn't taken from the sender: the dialog did that before, with the first of these. For the port to check | code |
| ee:004bcd9d (`EEMSelectTheseUnits`), 004b9446 (`EEMLoadTransport`), 004b49bc (`EEMChangeFormation`) | An unknown unit, passenger or formation crashes the game: the result of the search is used unchecked. In a network game that needs no odd order: it arrives some ticks after the click, and a unit that's gone by then crashes every machine at once. The bar of unit icons sends `EEMSelectTheseUnits` | seen in `tools/netgame.py` for the units (004bcdda), else code |
| ee:004be5fc (`EEMSetRallyGoal`), 00558f8d | At its end, has the selection's first unit answer without looking whether there is one. In a network game the selected building may be gone when the order arrives: every machine crashes | seen in `tools/netgame.py` |
| ee:005f063a (`EEComplexUnit::FUN_005f05bd`) | An order that sends a group along a way it has already uses each unit's action, and a unit that was made in this tick has none yet: a crash | seen with orders at random (REPLAY.md) |
| ee:005df0fc (`EEActiveGroup::FUN_005f6e9e`, a unit leaves its group); the crash is in 005dfad6 | Two orders one after the other to a selection with a naval mine in it crash the game, every machine's in a network game. ee:005dd18b, which makes a group of the selection for an order, first gives the unit its reference to the new group; the function that takes units in (005db455) then refuses a mine (kind 0x182), so the group stays empty, the order drops it, and the mine alone holds it. At the next order the mine leaves that group: 005df11d drops the last reference, which deletes the group, and 005df133 goes on with the deleted group's map of places. A fix: 005f6e9e holds a reference of its own until it is through (which is right for any unit that is the last to hold its group), and 005dd18b gives the unit the group only if it was taken in | seen with orders at random, on the same tick each time; with the first fix put into ours for a trial, the games that crashed there (r703, r713) play their 20,000 ticks, and all 48 last references in three games were of one unit each |
| ee:00651a55 (`EEUIFMGMainGroup`), called by 004bc636 (`EEMSavedGroupSelect`) | Selecting a saved group can crash its player's machine: the panel uses a unit without looking whether there is one. The harness gives the order from the simulation's thread; it isn't known whether it happens from the interface's | seen with orders at random |
| ee:0063892e (sends off who stands where a building is to be), crash at 00638a6b | Uses the tiles below the building without asking whether they are on the map: for a building that reaches beyond the edge, the tile is NULL and its list of units is read at address 8, as soon as a citizen comes to build. Such a building can't be placed with the mouse (next but one row, 0061d80b). A fix: skip the tiles that aren't there, as 0063797d does; and 0061d80b's, which lets no such building be | seen with orders at random, once, over the network; by the code, and the address fits |
| ee:00552947 (`EEPPatrolGroup`) | A patrol's new point is made as a unit without looking whether that worked: where none can stand, the game crashes (00552994) | seen with orders at random |
| ee:004ba255 (`EEMPatrol`) | With a patrol's point selected, takes the point's group without looking whether it has one: a crash (0055266d) | seen with orders at random |
| ee:0060a9cf's `EEUGPatrol` (copies the goal), crash at 00615733, called by 004fcdf9 (`EEGraphicalGoalManager`) | **Setting the rally point of a building on the first flag of a patrol route crashes the game** as soon as the building's rally point is drawn, which is at once while it is selected. The copy that each selected building gets starts at the flag before the one clicked, for a unit goes on to the next; before the first of a route that isn't closed there is none, and the goal's flag is NULL. Where the goal leads (0061572c) is asked without looking. A patrol to that flag that is queued behind other goals is the same. Only the machine whose player has it selected crashes; the others lose him. A fix: 0061572c takes the route's first flag if it has none, and leaves the place alone if the route is empty | seen with orders at random, 23 of 60 games; the last order was `EEMSetRallyGoal` on a flag (kind 223) in each of the four looked at; with that fix put into ours for a trial, three of them (r608, r609, r610) play their 20,000 ticks |
| ee:004cffc0, called by 0063fa2b (`EEUIBSavedGroup`) | The button of a saved group copies the picture of its first unit from the unit's own button without looking whether the texture is loaded: a crash of the interface | seen with orders at random, on another tick each time |
| ee:00633452 (`FUN_00633413`), called for a shot that's deleted | A shot in flight without a target or goal crashes the game when `EEMKillUnit` deletes it. Nobody can select one | seen with orders at random |
| ee:0060d63d, 0060bd46 | `EEMBuildUnit` for a technology without a button (scaffolding, 1055) crashes the game. No menu offers it | seen with orders at random |
| ee:004b9866 (`EEMLockUnlock`), 006022e3 (called by `EEMBuildGate`) | The game crashes if a selected unit isn't a gate, or if there aren't five parts of a wall where the gate is to be: neither is checked | seen (a recording with just that order) |
| ee:0061d80b (levels the ground under a new building) | Takes the corners' heights from the terrain mesh's rows without checking that a row is that long, as ee:004c0201 does. A building on the outermost diagonal of the map gets its height, and the ground there too, from whatever is behind the row in memory: a granary by the average, others by the lowest corner. In a network game the machines get different ground, and are out of step. It also writes the new height there, into whatever the memory is. The mouse can't place one: the building shown at the cursor (`EEGhostUnit`, 005f4189) asks for every tile, as do farms (0061efd9). But the order itself, `EEMBuildUnit`, only looks at the building's first tile and that one's neighbours (00638d96), and `EEMHackANewUnit`, a trigger that makes objects (`EESMEffect`) and the scenario editor don't ask at all: so it takes a scenario, or a changed program. A fix: 0061d80b asks `GetIsValidPoint` for each corner, and `EEMBuildUnit` for every tile | seen: another height in every process, r600 and r606 among the games at random (REPLAY.md); with the reads bounded in ours for a trial, those are the same whatever is in the memory. The search with filled memory (REPLAY.md) found no other mistake of this kind that changes a game |
| ee:004e4f4a (`EEE3DFarm`, makes a farm's ground), crash at 004e5622 | Reads the heights and normals of a farm's corners from the terrain mesh without asking whether they're on the map, as 0061d80b does. A normal is a pointer there: for a farm on the outermost diagonal of the map it's whatever is behind the row, and the game crashes, or not, by what that is. The mouse can't place one (0061efd9), but `EEMBuildUnit`'s order isn't refused. A fix: refuse the order as the mouse does, which is 0061d80b's fix, too | seen in games with orders at random, with the original in two copies and ours in two, all at this place |
| ee:005e8394 (`EEComplexUnit`'s constructor) | Doesn't set the point the unit guards, +0x118: a new unit has whatever was in that memory, now and then the point of one that is gone. The states that go back there (CheckRange) read it, so machines of one game could part ways if it's read before it's set; whether that happens isn't known: with new memory filled with 0 in one run and 0xcd in the other, 91 games went the same way | seen: 10 of 300 plays of `orders-air` with the original, 3 of 300 with ours, always the same unit and value |
| ee:004bd2c4 (the reader of packed units) | Stops only when it's exactly at the size given, so a list that ends within a group is read on, past the message | code |
| ee:004b6bd4, 004bee57, 004b642f and others | The game's speed, its start and its settings are taken from every slot, not just the host's ([NETWORK.md](NETWORK.md)) | code |
| ee:004c26ff (`EEServer`, joining) | Who asks to join a game that has started gets the error 0x2751, which is a text's number. The client knows 9 for that, which nothing sends, so it shows nothing | code |
| ee:004c470e (`EEServer::OnLaggers`) | Makes the bit for a slow player in a byte, `(unsigned char)1 << n`: from the ninth player on it's always 0, and nobody sees who is waited for | code |
| ee:004c4503 (`EEServer`, a new vote) | Votes for those who haven't, slot by slot, until the count is right, and never stops if fewer slots than votes are missing. Votes are no longer in the game | code |
| ee:004c4be4 | Tells everyone a player's settings, but leaves out what the place was before (+0x04), so for a saved game it's lost on all other machines | code |
| ee:004b02fc (`EEClient::OpenIncomingFile`) | For a name under 5 characters, calls a function of an object it hasn't made. If there's another file of that name and the new one can't be made, gives back one that isn't open | code |
| ee:004b0cbe, 004c3f1a (`FullPlayerInformation`, `PlayerSlotInfo`), 004c3839 (`ClientReconnectionRequest`) | Use the message's player as an index without looking whether there is one | code |
| ee:004b7044 (`EEMHackANewUnit`) | Reads the kind of a unit class that it has just found to be missing: `(p != NULL && kind == 0) \|\| kind == 1` | code |
| ee:004c6b0c (`EEWonNet`, a game in the lobby) | A game's password is part of its data, which everyone in the lobby gets. The host itself doesn't ask for it, so who connects to the address is in | code |
| ee:0040164c (`EEAServerMigration`), or what follows | In a game of two, when the host's program was ended, the client's crashed as it was to take over: a jump to no code, 75 s later. The cause isn't known. It didn't come again when `tools/netgame.py play --end-host` ended the host in 16 games of two or three copies, eleven of them with the original among those left: each took over or reconnected, and went on. By the code the simulation's thread is locked out meanwhile, and the client's threads are waited for Nor did it at the game's real speed, on a machine with other work: eight hosts ended, and six that stood still for 80 s or more, with two or three copies | seen once |
| ee:004d4ec4 (`ModelPoint_004d4d8e`, the place of a point of a model), called by ee:00620830, the ripples of who wades | Takes the points of the model's present frame, and the frame had none: address 0x24, in the simulation. The cause isn't known; by the code the frame and the model are set together, except while the models of a unit are still being loaded. Only a machine that sees the unit gets there | seen once, in one of four copies, which was ours; the functions are the original's byte for byte. 84 citizens made one after another didn't bring it back, with either |
| ee:004b1b31 (`EEMessage`'s factory) | A message of a type from 0x41 to 0xfd that the game doesn't have ends the receiver's program, by a failed `ESVerify`. For the port to check | code, `make difftest` |
| ee:00616968 (`EEUnit`'s text for the debug view) | Shows the share of hit points as a percentage without multiplying by 100: 1.00% for a unit at full health | code |
| ee:0061648e (whether a unit stands next to it) | Notes the next of three seconds to look in as (ms + 2) / 1000, probably meant 2 s: it's the present second, so it may look again at once | code; the effect not seen |
| ee:005ea87e (`EEComplexUnit`: whether a unit stands next to it) | For a neighbour that has no complex unit, asks whether that missing one is hidden: reads address 0x339 and crashes. Only one of a class with a speed gets that far, and we don't know of a simple unit that has one | code |
| ee:005ea87e | Means to tell all parts of a gate or wall, but sets its own two flags again for each part | code, `make difftest` |
| ee:005e979b (a unit takes over another's state) | Copies the other's two lists of area effects to themselves. The copy clears its target first, so the other unit loses them and this one gets none | code |
| ee:005e979b | Copies the address of the getter 005f348e in place of what it returns, so +0x343 is always true afterwards | code |
| ee:005ec9bb (units it can't get to) | Once the time of one entry is over, erases it and every entry behind it, whatever theirs | code, `make difftest` |
| ee:005ee5b3 (units have become others) | Puts the buildings it's to build back once for each unit that was replaced: a building of the pair comes back both as the old and as the new one if there's another pair | code, `make difftest` |
| ee:005ef0e4 (stops seeing) | Uses the tiles without asking whether they're on the map, which 005ea210 (starts to) does | code |
| ee:005e191d, 005e6c29 (a unit's load and save) | An error at +0x304, and in the save also before the queues' and three lists' counts, is overwritten by the next result | code |
| ee:0060cdcf (`EEUGBuildRepair`, whether someone is in the way of a building) | Keeps the answer for the last tile only: units on the others don't count | code |
| ee:006286af's version of `EEUGExplore` | Saves an empty list of the tiles that can't be reached, so a loaded explorer tries them again | code |
| ee:006285c3's version of `EEUGAttackUnit`, 00613a5c (`EEUGLoadContainer`'s save) | An error in reading the target's id, or in writing any passenger's but the last, is lost with the next result | code |
| ee:0060aaa1's versions of `EEUGCastCalamity`, `EEUGHealUnit` and `EEUGLoadContainer` | Texts for the debug view: five values for three places; a share as a percentage without multiplying by 100; a first line that is made and never added | code |
| ee:0055691a (`EEPlayer`, the nearest of its towns) | Once a nearer town than the first is found, its distance is measured from the point to itself, so it is 0 and no other can be nearer, and the town that's returned stays the first; only the point is the nearer one's | code |
| ee:0055be2c (`EEPlayer`, paying for a technology in the other way) | For a price that any one resource may pay, takes it from the first that has *no more* than the price; the test that allowed it (00556ed1) looked for one that has enough | code |
| ee:0055574d (`EEPlayer`, whether it can have a technology) | Last it looks whether one of the technology's objects is researched, in a loop that ends at once if there are any: having some is enough | code |
| ee:00557115 (`EEPlayer`, whether it can pay for so many) | When the usual resources don't suffice, asks 00556ed1 about the other way with the count for the class, and 1 for the count | code |
| ee:00556ed1 | Such a price counts as payable if any resource suffices, one that costs nothing of it, too | code |
| ee:0055f047 (loading a player's events) | Results of the reads are ignored | code |
| ee:0055aaa8 (saving a player) | Goes on after an error in a queued improvement or in several of the lists, and may return success | code |
| ee:004a2214 (cuts a new path off where the unit is now) | Rounds the result of the comparison in place of the number: `floor(y == tile)`. A path's places are in the middle of tiles, so it never cuts anything, and the unit goes back to where it was when it asked, unless 004a2b29 finds a short way to join ([PATHFINDING.md](PATHFINDING.md)) | that it never cuts: seen (`make difftest`, a unit on its new path each time); that a unit turns back in the game: code |
| ee:0042ca9d (what trees a forest has) | Counts each of the three kinds, then takes the last kind of which there is any, not the one with the most | seen (`make difftest`) |
| ee:0042ee4c (the continent of a rectangle of the map) | The same: counts the tiles of each continent, then takes the last one that has any | code |
| ee:004a6380, 004a6339 (where a way ends that can't reach its goal) | Has the open node and the closed node that are nearest to the goal, and takes the one with the smaller total, not the nearer: a unit may stop farther from its goal than it could ([PATHFINDING.md](PATHFINDING.md)) | code, `make difftest` |
| ee:004a1065 (the path finder's part of the out of sync dump) | Casts the queues' nodes to the searches they hold, which they aren't, so it says of each only that it doesn't know it. For the graph's it would read the other queue | seen (`make difftest`) |
| ee:004a26e3 (a group's way over the graph) | The length it gives is the sum of each place's distance from the *first* one | seen (`make difftest`) |
| ee:0041f876, 00420259 (a search's grid) | On a map of another size than before, clears the new grid by what was looked at on the old one, and writes outside it. The machines are deleted between games, so it doesn't happen | seen (`make difftest`) |
| ee:004125dd, 0041cfff (what a step costs a big unit) | Asks for the path area of the tile itself where it looks at the ones around it | code |
| ee:005f70a3 (dividing a group for its path) | Goes through the submarines with an iterator compared with the end of the aircraft's list | code |
| ee:005f670a (a group's search) | Lets go of the path request it got, and only then tests whether it got one | code |
| ee:005f93f3 (the area of a selection) | Means to take the area most of the units are in, but compares pairs whose first part is the area: it gets the one with the highest number | code, `make difftest` |
| ee:005db641 (`EEActiveGroup`, places for a walk) | The direction there is made one of length 1 with x already divided when y is, so it's skewed; that direction is what units and places are sorted by | code, `make difftest` |
| ee:005db641 | From far away, gives each of the formation's places to a unit without asking whether there are as many units | code |
| ee:004bd8c9 (`EEMSetAirportCommand`, command 15: all three kinds of aircraft) | With a target to attack puts one and the same goal into three queues, and each of them deletes it | code |
| ee:00545ebf (the dump of a game out of sync) | Prints 0 for the overall checksum, always: the sum is only computed after the dump is written | code, `make difftest` |
| ee:005bf6b3 (`EETechTreeNode`'s assignment, for each player's tree) | Takes over the other's data, which all trees share, before it empties its own costs after an object, and so empties the shared ones; there's nothing left to copy. A technology costs the same whatever it's asked for, after the first player's tree is made | code, `make difftest` |
| restarting a random map from the game's menu | Crashes now and then: twice in eight tries of the original under Wine (a minute of a skirmish, F10, restart, yes), each time at another address and before the new game shows. With the hook twice in five | seen; the cause not looked for |
| ee:005f4dda (`EEGhostUnit`s of an airport) | Tests the runway against every picture that was there before, not just the airport's | code |
| ee:00619ac0 (the reader of the scripts) | Makes the state `Idle` before anything has registered the states' names if the first script asked for is missing or empty: its name is then copied from past the end of an empty map | code; garbage or a crash, seen while writing its test |
| ee:0046de8c (`EECPCivilizationManager::SetNextEpochAdvanceTime`) | The factor that is to make the time to the next epoch longer for a computer player ahead of the humans and shorter for one behind, 008d0f40, is never set and so 0. Ahead, the time has come at once; behind, the division gives infinity, so 2^31 ms: it stays behind until another player advances ([COMPUTERPLAYER.md](COMPUTERPLAYER.md)) | code |
| ee:0046cd18 (how many buildings it lacks) | As long as it has no farm, the number of farms is that of the kind counted just before, the temples | code |
| ee:0046e2c7 (`EECPCivilizationManager::Update`) | If the technology 14020 made no building or unit, it would be given to 00485f32 as the number of a unit class, far past the end of their table | code; it makes one |
| ee:004305bd (`EEComputerPlayer`, its favourite ship) | Remembers its favourite on land in the list of earlier favourites instead of the ship it has just chosen | code |
| ee:0043fb96 (`EEComputerPlayer`, finds its resources again) | With exactly one area goes on past the end of the list of areas | code |
| ee:00430ed6 (`EEComputerPlayer`, the path area around a unit) | If no tile around the unit is in an area, reads the end of an empty map | code |
| ee:00488a50 (a resource area) | Computes the area's middle and doesn't use it | code |
| ee:0048d0a2 (`EECPResourceManager`, shares out the gatherers) | The number of deposits isn't set back between stone, gold and iron, so the limit for gold counts the stone too, and that for iron all three | code |
| ee:005d8267 and after (`EEUIESPERandomMap`) | Of the 14 players that a skirmish begins without, the *place* is set to 4, the number for a closed type, and the type stays `open`, as the constructor sets it | code |
| ee:005d73f9 (`EEUIESIEOpen`) | Two references leak: the event for the introduction when it has nothing to show, and the one that starts the game instead. | code |
| ee:005d1ef6 (`EEUIEPCECustomCampaign`) | Keeps a reference to both events that it gives the form, so each visit leaks two | code |
| ee:005d862d (`EEUIESPLELoadFile`) | A saved game that is found but can't be opened: nothing happens, no message, and the file's object is never freed. Nor is it when the game doesn't fit, but then there is a message | code |
| ee:005bfdc8, 005c0042 (the campaign editor asks whether to save before a new campaign, or before another is loaded) | "Yes" saves by a message to the same thread and empties the form, or loads the other, straight away. By the time it saves, the form has something else: for a new one there is only the complaint that a campaign needs a scenario, and what was made is lost | seen, with the original too |
| ee:00675f8a (the civilization from the scenario before) | Lets go of its `FSPath` only when a civilization came out of the archive, so the first scenario of each campaign leaks one | code |
| ee:005d0937 (`EEUIEMGOELoadScenario`, the list of scenarios from a game's menu) | Notes that the scenario is to be loaded like a saved game, and leaving the list again doesn't take it back (005d7f52). The next scenario of a campaign, or of the learning campaign, then can't start: "not valid" (string 7153). It's right again after that | seen with the original alone: a skirmish, the list opened and left, the game ended, the learning campaign's first scenario |
| ee:005ca51d (`EEUIELEChangePlayerType`, set-up of a game on the network) | When the host gives a player's place another use, the line is counted down for a list without the player, but looked up in the one with him: "open" leaves the place a human's, "computer" makes it open, "closed" a computer's | code |
| ee:005ca702, 005ca733 (the answer to whether that player goes) | The copy of the player's options is freed without its destructor, so its strings stay | code |
| ee:005c9d54, 005cb5df (a saved game or a scenario for the set-up) | The file's object is never freed | code |
| ee:005cf2e5 (`EEUIELEGameType`, the kind of game in the set-up) | A reference to the event that fills the list of files leaks each time it's opened | code |
| ee:005d3143 (`EEUIEPGSEExit`, from the statistics to a campaign's scenarios) | The form takes references of its own to the two new events, and the first ones are never given back | code |
| ee:005cb9af (players of a saved game or a scenario get their places in the set-up) | Works out an error if there is no human player, and then forgets it: the players are sent as if all had gone well | code |
| ee:005c76a2 (the settings) | The box for antialiasing (105, hidden) is read when the form opens, but never when it's stored: the value is always written as off | code |
| ee:0048bba8 (`EECPResourceManager`, finds a forage bush) | At the first bush on a tile it hasn't explored it stops looking, instead of trying the next area | code |
| ee:0048c760 (`EECPResourceManager`, units become others) | For the new unit it asks whose the old one is, even when there's no old one | code |
| ee:0046580a (`EECPBuildManager`, starts a building) | If the farm it is to work on is gone, it queues the farm again and still sends the citizen, with an order that has no building | code |
| ee:00466c95 (`EECPBuildManager`, a place for a dock) | If a place fits but no citizen can get there, it says it has found one without giving it: the dock is then tried at whatever place the caller had, the map's corner | code |
| ee:00467d18 (`EECPBuildManager`, loads it) | Reads where the player started and doesn't keep it | code |
| ee:0048eb80 (`EECPUnitManager`, takes back orders) | Counts orders that weren't begun off the number in training (`mTrainedCount`), not off the number still to train (`mToTrainCount`, `mCounts`), and skips the order after one that it takes out | code |
| ee:0048ee84 (`EECPUnitManager`, a new building shares the queues) | What is queued was paid when it was queued, and is paid again when it's put into another building's queue. It is dealt out by the number of all such buildings, though only those of the same continent get any: the rest all goes to the new one | code, `make difftest` |
| ee:0048fb70 (`EECPUnitManager`, a new order) | Whether a building is to come first is decided by comparing the building's class with the transport's, which is never the same: a dock for a transport on islands doesn't come first | code |
| ee:0048fe8d (`EECPUnitManager`, forgets everything) | Empties the lists of the first 7 of 14 epochs | code |
| ee:00511de6 (the map's part of the checksum) | At the end of a row of 64 by 64 squares it goes on at (y + 64) * (x + 64) instead of the next row's start, so from then on the squares lie askew and parts of the map are never compared. All machines do the same | code |
| ee:0051241d (`EEMap::Load`) | Loses the error of the tiles' part (`RTSMap::Load`): the next read's result takes its place | code |
| ee:0062028b (`EEUnitClass`) | Compares `class_type` with 366, which is the index of the volcano in `dbobjects`: no type is that large, so the exception for volcanoes never applies | code |
| ee:00620b3a (`EEUnitClass`, the next tile that suits) | When no tile is on the right continent it returns one of the wrong ones, as if it were found | code |
| ee:00623d3e (`EEUnitClass`) | Reads the row of a technology without looking whether the technology exists | code |
| ee:005ff597 (where a citizen takes what it carries) | Compares a granary's distance with itself, so once it has one no other is nearer: of several around a farm the first counts, or the storage of before | code, `make difftest` |
| ee:0060147b (a plane leaves its hangar) | For an order to attack that has lost its target, the way there is made from the target anyway: a null pointer | code |
| the same | With orders of the building's own that aren't attacks, it asks the order before, not this one, whether the plane can do it and where it is | code, `make difftest` |
| ee:005fd3d6, 005fd69d, 005fd966, 005fdc2e (the way down to an airport) | Read the height of the tile at each waypoint without looking whether it's on the map: a null pointer for an airport near the edge | code |
| ee:005fd3d6, 005fd69d | How near the plane is to the start of the way down is measured on the wrong side of the airport, `start - width` where the waypoint is at `start + width`. The other two directions have it right | code |
| ee:005fcaa8 (the way down to a carrier) | Measures the same from the carrier's west, whichever way the carrier faces | code |
| ee:005fb8e7 (a plane's way to its order) | Uses the result of a cast to `EEUGAttackUnit` without looking at it | code |
| ee:005fbba0 (a plane's new state) | `Land` and `RecalculateLanding` read the plane's airport without looking whether it still has one | code, `make difftest` |
| ee:006092f3 (whether a unit can get out of a transport) | Can be given no transport, as ee:00607410 does. In the case of one area a land transport or a fortress reads it anyway. Ships don't | code |
| ee:004aa638 (`EECCEarthquake`'s tick) | A part of a wall or gate that is protected against calamities shows the effect of that and is hurt all the same; other buildings aren't | code, `make difftest` |
| ee:004ad368 (`EECCVolcano`), 0055b4ad (`EEPlayer`, a new building) | A unit in the way that has no way out is moved to every free tile around in turn, the nearest first, instead of to the first: it ends on the farthest | code, `make difftest` |
| ee:004a98ed (`EECCAreaEffect`) | Takes the height of its effect from the ground at its target, or 0 over water, by whether the tile of who casts it is water, not the target's | code; only what's drawn |
| ee:0052f853 (how all have done, at a game's end) | Looks for the person who gathered most, to make up the computer players' numbers, and reads him without looking whether there is one. Without a person among the players it lists, the game crashes. One who resigned is still listed (seen). A person is left out when `mUnknown467` is set and `mUnknowna30` and `mUnknownb44` are not. Whether that can happen to the last one is open | code |
| ee:004a6eef (`EETown`, a building leaves a town) | Counts down with `x = x > 0 ? x-- : 0`, which stores the old value again: how many of each kind a computer player's town has (`+0x7c` to `+0x90`) never goes down. Only what the town is worth does (`+0x78`) | code |
| ee:00473ce2 (`EECPCombatStrategy`, how many of a group fly, are at sea and on land) | Divides two whole numbers, of the army of one player by that of both, before it makes a decimal of it | code |
| ee:00492faa (`EECPUnitSelector`, favourites) | If the favourite aircraft or ship can be made, it's asked for, and then as many again on land: the group gets too large. Only the way over a random class clears the number | code |
| ee:005ac03f (a scenario's effect for a computer player's attack and defence) | It adds an order to attack to one list (0046f289, `mAttackTasks`), but calls it off by 004716f9 and 004718ba, which look only in the list of defence (`mDefenseTasks`): an order to attack stays | code, `make difftest` |
| ee:005ab55d, 005ab8be (a scenario's effects that have a computer player make a group) | How many units are still to be found becomes the size of the group and the last object's number on top (`mLeft = mSize + number`): with one object, twice as many as wanted | code, `make difftest` |
| ee:005ab55d, 005ab8be, 005ac03f (the same for several computer players) | The town, the place and the target that one player's part finds are kept for the next one: one without a town defends the town of another | code, `make difftest` |
| ee:004858d9 (`EECPResearchManager`, whether a technology helps citizens) | Reads an effect without looking whether it exists. Its one caller only gives it some that do | code |
| ee:00486924 (`SetNextRandomResearchTime`) | Writes a whole number to the log as a decimal | code |
| ee:00660c45 (the interface's messages) | Two cases have no end of their own. The one for a player who lags (`0x442`) goes on into the one for how much a player has loaded (`0x443`), and takes the value it was given for a control's number: if the form for loading shows, a bar moves that has nothing to do with it. That one goes on into `0x431`, and sets an event that is meant for whoever waits until the messages are done | code, `make difftest` |
| ee:0049f405 (`EEHerd`, birds that fly around a ship) | Only a failed new round ends it: when the ship is gone or the time is over, nothing sets the state back, so these birds never wander again | code |
| ee:0049f333 (`EEHerd`, birds that sit down around a ship) | Tests its time the other way round than ee:0049f405 does: goes on once the time that was just set has passed, so the next tick ends the visit | code |
| ee:0049f4fb (`EEHerd`, after a hunt) | Sets the time of the next hunt to a random span without adding the present time, and so the next hunt may begin at once; the prey isn't let go of either | code, `make difftest` |
| ee:0049e022 (`EEHerd`, chooses its prey) | Works out how far each animal of the nearest herd is and doesn't use it: always takes the first of the herd | code, `make difftest` |
| ee:0049d5f7 (`EEHerd`, an animal wanders with its young) | After sending each of the young it sets when the parent goes next, not when that young one does | code |
| ee:0049cc37 (`EEHerd`, birds sit down around a ship) | Never frees the formation it makes, and limits the number of a waypoint to how many there are, one past the last | code, `make difftest` |
| ee:00624df8 (a tick of a building that makes units) | An airport asks its first order where it is, but forgets to say that it has one unless that is an attack, so what it makes comes out on any side instead of the one towards the order | code, `make difftest` |
| ee:005035ad (the entry of a unit remembered in the fog) | For a building that was unfinished when last seen, looks up its owner's building-site graphic by the entry's `mPlayer`, which it never sets: it is still the number of whatever unit the entry was used for before. The wrong player's upgrade can be asked, so the site can look like another epoch's | code; only what's drawn |
| ee:00502622 (a unit's entry) | The colour of a waypoint's mark comes from the id of its unit: one part is `id % 6 * 0.2`, but the others `(id + 1) * 0.2` and `(id + 2) * 0.2`, without the remainder, so for nearly all units they are over 1, and there are far fewer colours than meant | code; only what's drawn |
| ee:0050af9b (a tree's status bar) | Takes only the graphic's own point for the bar, not where the tree is, so the bars of all selected trees and the like are drawn over the world's origin, the map's corner, which is mostly out of view | code |
| ee:0050e9e9 (what is in the selection rectangle) | Looks only for the centre and the model's points in the rectangle. A small rectangle in the middle of a big triangle, on a building's wall for one, selects nothing | code |
| the same | The mark of a waypoint is put in the list of shadows by the test for the unit it belongs to | code; only what's drawn |
| ee:00658a41 (attack ground, by the mouse) | Nearer than the unit's least range no order goes out, but the mark of an order is shown at the place all the same, and the mode ends | code, `make difftest` |
| ee:00659a3b (the keys in a cinematic) | F1 is only looked for if the keyboard has no Escape key, so it never ends a cinematic | code |
| not found (unloading, by the mouse) | After the chat box was opened by its button at the top right and closed with Escape, a left click in the mode for unloading does nothing, and the mode stays | seen, with and without our code; the cause is open |
| ee:0064c3a1 (the main form's list of classes to make units of) | Goes through 767 of the 768 classes, so one with the index 767 would be missing from the list | code |
| ee:0064f86c, 0064f92a (start placing a gate or wall) | Read the technology's data before they look whether there is one | code |
| ee:006518bb (the panel for the selected units) | Looks for the first selected unit that lives, but keeps the last one it saw: when all are dead, that one is shown | code |
| ee:00655e96 (the status box) | Shows the resource a unit carries in `mAttributes[mAttributeCount]`; with all nine in use that's one past the end. Whether any unit has nine isn't known | code |
| ee:0064a0b9 (`EEUIEMGAttackPlayer`) | Ignores the player that it's made for and sends the player's own number. Both that are made name player 0 | code |
| ee:0046f4ff (`EECPCombatManager`, whom it attacks), rows 25 and 26 | Draws from 0 to 1 and compares it with settings from 0 to 100 (71, and 71 + 20): the first candidate, an enemy next to it or the nearest, always wins if there is one. Who gathers what it wants, and who hurt it most, are only attacked without one | code, `make difftest` |
| the same | If it's to stop a victory by wonders (`mUnknown60`) and finds no wonder of that team, it goes on with a NULL and crashes. It isn't known whether that can happen | code |
| ee:0047111d (a computer player answers a flare) | Counts who is on the way already, against a limit by difficulty, and then overwrites the answer. On a continent it also makes a new group every time, even if the caller doesn't want one (`canBeNew`), as soon as another group goes | code, `make difftest` |
| ee:00453cf1 (`EECPAttackGroup`, a new soldier) | Sorts the subgroups within 18 tiles by distance, the farthest first, and takes the first: he goes to the farthest | code, `make difftest` |
| ee:0047c94a (`EECPIntelligencePlayerFile`, joins armies) | To find the largest it compares the number of tiles of one with the power of the largest so far | code |
| ee:0047cbcc (`EECPIntelligencePlayerFile`, a team's wonders) | Keeps the share of the time that is left until the team wins, and 0046f4ff, which looks for the player nearest to it, takes the largest: the one who is farthest from it | code |
| ee:0047d258 (`EECPIntelligencePlayerFile`, his places to attack) | The order they're sorted by isn't one for two that are worth the same: each can come before the other | code |
| ee:004759ce (`EECPDefenseCommander`, how safe a town is) | An army outside the town counts for its power times (1 + distance by reach): the farther away, the more. Its own counts for its power times distance by reach, so those next to the town count for nothing | code, `make emutest` |
| ee:004759ce (the same) | For an army inside the town, the place that needs help is looked up from what was nearest to the army before it | code |
| ee:004759ce (the same) | One `EECPThreat` serves for all places and isn't emptied: a new place begins with the attack and defence of the one before it | code |
| ee:0040c03c (`EECPASGUProphet`, which calamity it casts) | Its loop goes over all that it weighed, best first, but looks at the first each time. If what it's about to cast isn't among them any more, it isn't compared with anything and stays | code, `make difftest` |
| ee:0040721a and its like (the order of crowded targets) | Sorts those with most neighbours to the front, and all who use it take from the back: the one with fewest, and of those the nearest. Fire, plague, famine, inferno and nano virus are aimed so | code |
| ee:0040a48e (`...AnalyzerEarthquake`) | Sorts the wonders with the nearest first and takes from the back: the farthest one that it can cast on | code |
| ee:00409ec0 (`...AnalyzerVolcano`) | Finds a place in the choke point, but never says so: its caller then chooses a building after all, and without one that will do gives the calamity up. The place is lost | code |
| ee:0040a0c0 (the same) | The buildings are shuffled with a seed that is a random number from 0 to 1, rounded: two orders in all | code |
| ee:0040c74f, 00407089 (when prophets and heroes get away), 00407901, 00407a99 (`...AnalyzerTeleport`) | The square of a distance (ee:00406d5e) is compared with twice an enemy's range, not squared. An enemy with a range of 20 is noticed from 6 tiles, not 40 | code |
| ee:0052369c, 00523739 (`EEAIBPGModifierStormShaper`) | A storm's shape is to have 45 to 135 tiles, but nothing counts them: only the limit of the search, 110, ends it | code |
| ee:00524554 (`EEEnvironmentManager`, the weather) | With less than three storms it draws whether a new one comes, looks up the rain's effect, and stops there: no rain or snow ever comes by itself. Storms exist only in what is loaded | code |
| ee:00523cf6 (`EEEMStorm`) | The strength of a storm goes by the hour, which is always 10. So it is 0.4, and those of the heavy kinds are no heavier | code |
| ee:00474835 (`EECPDefenseCommander`, a group for a place) | Looks for a group as strong as what is lacking at the last place, not at all of them. The task it makes for the group is thrown away | code |
| ee:00474e85 (`EECPDefenseCommander`, helps an ally) | Shuffles the players with a seed of a number from 0 to 1, rounded: there are only two orders | code |
| ee:004769f7 (`EECPDefenseCommander`, work for idle groups) | The chance that a scenario's order to defend is taken is the larger of 0.9 and 0.05 for each + 0.5, not the smaller, so it can't be under 0.9. A group that is given to a town gets the role for it, and at the end the common one again | code |
| ee:004761b8 (`EECPDefenseCommander`) | Reads the town it is given without looking whether there is one | code |
| ee:0047b395 (`EECPExplorationManager`, its update) | Takes the unit of a request that is fulfilled without looking whether it still exists | code |
| ee:0045462a (`EECPAttackGroup`, what ships guard) | The chance for a place that a scenario names is the *larger* of 0.9 and 0.5 + 0.05 for each, so never under 90 %. The smaller was probably meant | code, `make difftest` |
| ee:0045720d (`EECPAttackGroup`, better units) | Looks for a class it has listed already in the wrong list, so one can be there several times | code |
| ee:00455ecf, 00455d09 (`EECPAttackGroup`, where a group goes) | The functors that are to sort the enemy's places for this group say 0 for each, so only the order of the list counts, which knows nothing of where the group is | code, `make difftest` |
| ee:00445c85 (`IsLandTarget`, which targets count) | A group that waits for its transport within ten tiles leaves out all enemies with more than 15 % of their health, so fresh ones shoot at it unanswered | code, emulator |
| ee:0044b30d (`EECPASGLand`, a landing place) | One time in five it's at a farm of the enemy's; else 16 random tiles are tried, and if none will do, there's no landing | code, emulator |
| ee:00449c96, 0044a450 (`EECPASGLand`, the costs of its ways) | When deep water can be passed the factor of gates is set (index 2), probably not the one that was meant. If the request can't be made the modifier is never freed | code, emulator |
| ee:0044bdbf (`EECPASGLand`, a way in several parts) | The ways to choose from are shuffled where they seem meant to be sorted | code, emulator |
| ee:00447342 (`EECPASGLand`, the costs of an attack) | The weight is divided twice by the same number | code, emulator |
| ee:0044aa6b, 0044c324 (`EECPASGLand`, saved games) | An error before the list of bad places is lost: the result of its count replaces it | code, emulator |
| ee:004491dd (`EECPASGLand`, state 2004) | Asks whether its task goes on (1002) and does nothing with the answer | code, emulator |
| ee:004428dd (`EECPASGAir`, its way home) | Uses the place it's from without asking whether there is one, when it's in the air | code |
| ee:00443271 (`EECPASGAir`, where to) | Tests the same place twice | code, emulator |
| ee:0044ed11 (`EECPASGSea`, its states) | Nothing leads out of 2001, and a patrol (6008) goes to 0, not back to its guard, as on land | code, emulator |
| ee:0040cfc7 (`EECPASGTransport`, a random order) | The number that begins the order is only ever 0 or 1, so there are two orders | code, emulator |
| ee:0040deda (`EECPASGUTransport`) | Its share of health is a division of whole numbers: it counts as hurt as soon as a point is missing | code, emulator |
| ee:00406e50 (`EECPASGUAirFighter`, from a saved game) | Forgets to set what kind it is | code |
| ee:00463173 (a unit's choice of a target) | Asks how well it hits its own class, not the enemy's | code, emulator |
| ee:00461854 (a target's worth) | How many attack it already is meant to be compared with the average, but the average is taken off and added again. At its end the distance is computed for nothing | code, emulator |
| ee:00462981 (gets away from a calamity) | Looks for the nearest building of its type 39 (the university, as it seems), then asks how far the *last* in the list is, so with several it may stay | code, emulator |
| ee:004620df (a unit's best target) | Asks the selected group whether the unit is in it, for nothing | code, emulator |
| ee:00459de3 (`EECPAttackSubGroup`, leaves a lost fight for a town) | Goes through the allies to find the nearest town of any of them, but asks for its own player's nearest town each time (0055691a on `mPlayer`), so it never goes to an ally's | code, `make emutest` |
| ee:0045bfc9 (`EECPAttackSubGroup`, splits by speed) | The part that is to go is `FUN_005531c2(3, 7) / 10`, a division of whole numbers, so always 0. Only the 65 % that take half instead split anything off | code, `make difftest` |
| ee:0045a11d (`EECPAttackSubGroup`, the next place to guard) | Sets the place it finds, and always says that it found none. Its caller doesn't ask | code, `make emutest` |
| ee:0045f234 (`EECPAttackSubGroup`, is its attack over) | Is to end when as many units as it has are counted in `mStats.mUnknown24`, which nothing counts up | code |
| ee:0045cfea (`EECPAttackSubGroup`, loads a saved game) | An error from loading one of its units is overwritten by the next result, so the game goes on loading | code, `make difftest` |
| ee:00452361 (`EECPAttackFormation`, circles in one another) | Each circle is to be wider than the one inside it, by 1.5 and 1.0 tiles, but the radius is passed as the distance (`+0x6c` of the node), which nothing reads. All have a least radius of 1.0 and are otherwise as wide as their own units need, so two of as many units stand in the same places | code, `make difftest` |
| ee:00451db0 (`EECPAttackFormation`, who is protected) | A unit's hit points are divided by the most it can have as whole numbers, so of the quarter that is nearest to breaking everyone who is hurt at all counts as below the limit | code, emulator |
| ee:00451db0 (`EECPAttackFormation`, a single one of family 6 that shoots) | Is added to the other shooters and not taken out of its own list, so it's in two circles and gets two orders | code, emulator |
| ee:00474e82 (`EECPAttackFormation`, which way it faces) | Does nothing, so the direction that 00452c88 is given is lost | code |
| ee:00495033 (`EECPUnitSelector`, aircraft and ships), rows 111 and 112 | Two settings are swapped: the weight for ships (`mNavalUnitWeight`) moves the share of aircraft towards the enemy's, the one for aircraft (`mAirUnitWeight`) that of ships. The scenario editor's names for them say which is which | code |
| ee:0056278e (what undoes an action), 0066226d | Empty in every action of the scenario editor, so "undo" takes the action off the list and changes nothing ([GAMECODE.md](GAMECODE.md)) | code |
| ee:00560ec7 (`EESEInstructions`) | The label and the box of the history have the IDs of the hints' (0x456, 0x457), and those of the after math are made and never shown, so that text can only be written by importing it | code, played |
| ee:005662ca (`EESEInstructions`) | Chooses the film in its list twice | code |
| ee:0058ca8c (`EEUIESaveScenarioTriggersOnly`) | When it lists the objects that nothing uses, it also compares an object's number with the effect's `mObjectiveList`, which says which list of objectives is meant. So an object with a low number can pass for used | code |
| ee:0058d34e (`EEUIELoadScenarioTriggersOnly`) | Doesn't show the triggers that it has loaded: the page still has the old ones, and when it's left, what its boxes say is written over the first of the new ones | played, original and ours |
| ee:0056b3cf (`EESETSEScenarioComboBox::ChangeSelection`) | Takes the conditions' tab for the effects': another trigger chosen in a condition makes the name of the effect anew, not that of the condition | code |
| ee:0056b47b (right click on what a condition refers to) | Goes to that entry's tab, but the buttons of the conditions' and the objects' tabs are swapped, so the wrong one looks pressed. The same function for the trigger's lists, 00585a7f, has them right. Both keep a reference of the button's event each time | code |
| ee:0057e942 (`EESETSETTrigger`, lays out its controls) | Makes an event each time and never lets go of it | code |
| ee:0057b1ea (`EESETSETPlayerTechnology`, shows an effect) | Asks for the event of its list of technologies, but then goes on with that of the players' list: choosing a technology from then on does what choosing a player does. It has let go of that event once already | code |
| ee:005b5cae (`EESMObject`, which units it finds), 005822ec | "Seen by" (`mUnknown74`) asks the players of "selected by" (`mUnknown60`). The players that the editor lets you choose for it go into `mUnknown58`, which is saved and copied and never asked. So unless both are the same the object finds the wrong units | code |
| ee:005822ec (`EESETSObject`, shows an object) | When the object that it has to be among isn't in the list, the list of the object that it has to be near is set to the first line, not its own | code |
| ee:00581e3b (`EESETSObject`, writes an object) | From more than to: the second box gets the number of the first. The other way round, for which there is a line of its own, asks the same again, so it's never done. The same for the range of the property | code |
| ee:0057adde (`EESETSETPlayerResource`, fills the list of what a player has) | Two of the statistics aren't used, and the condition's list says so in place of their names (0056fdc1). The effect's looks at the counter of an earlier loop, so the names stay | code |
| ee:0057c8e6 (`EESETSETSetAIAttribute`, writes an effect) | Divides by the row's divisor as it is; the code that shows a setting takes 1 when it's 0 (0057cb17, 0057d409). For a row of `dbcpbehavior` with 0 there, no number at all goes into the scenario. Of the rows that the editor shows, 30 have 0 there and no third number to choose. For two of them, 97 and 98, 005b0581 reads one all the same: how long a computer player at the highest level waits before it expands, and its population factor | code |
| ee:005ad29b (an effect: a signal on the map at an object's first unit) | A unit that isn't an `EEComplexUnit`, such as a tree, is taken for one, and the game crashes (005ae9e0) | played, original and ours |
| ee:005bf31e, called by 005ad29b (an effect: a technology can be researched) | Doesn't ask whether the player's tree has it: with one of another civilization the game crashes | played, original and ours |
| ee:0060bad0 (`EEUGAttackUnit`) | Takes a target of NULL in two places and not in the first, 0060bb19. Seen when many effects gave orders to the same units | played, original and ours |
| ee:0046cd18 (`EECPCivilizationManager`, how many buildings of a kind) | Divides by the settings "one for so many units" (rows 30 to 42) without asking whether they're 0. The editor's lists begin at 1, so it takes a scenario made in another way | played, original and ours |
| ee:0057503c, 00575aa8 (the lists of calamities and of graphic effects) | The vector with the numbers for the lines is never emptied: each time the controls are laid out it gets all of them again. Only its first part is used, so nothing is wrong to see | code |
| ee:005957f7 (a new map by an elevation map) | Never frees the heights it read. A file for the size with nothing but digits in its first 32 bytes is read past the end of the line's buffer | code |
| ee:0059a706 (`EESEASaveScenario`) | Makes an event for the save dialog that it then forgets, and makes another | code |
| ee:0062c963 | Aiming ahead at a target that moves: the heights are added in two places where they have to be multiplied, in the dot product of its way with the direction to the shooter and in the square of the length of that. Right on level ground; when the shooter stands higher or lower the shot goes elsewhere, and there may be a root of a negative number. Only for targets with more than one waypoint left | code |
| ee:00630c57, 00631236 | The tiles around a building: for the third corner the tile that is tested is at `height + 1`, not at `y + height`. So a corner may be missing, or one off the map or behind a wall be among them | code |
| ee:006311a8 | Which part of a wall a unit goes to: a gate that it may pass, found first, isn't remembered as found, so the next part always takes its place | code |
| ee:0060af6f, 0054da82 (a unit that attacks a gate) | Takes the part of the gate that isn't open as its target. When all are open there is none, and the next tick of its movement reads the target without looking: a crash (at 0054db83). A gate in a wall always has its posts; one that `HackANewUnit` makes is the door alone, and crashes the game as soon as an enemy attacks it while it's open | played, original and ours |
| ee:00637b76 | An angle of more than a whole turn becomes `ceil(turns) - turns` of one: turned the other way | code |
| ee:0062d5a4 | An angle beyond a half turn is brought back by a half turn, not a whole one. `atan2`'s results never are, so it does nothing | code |
| ee:00629859 | Dealing out the parts of a wall never ends for a group without units. Nothing is known that asks for that | code |
| ee:00633413 | Without a target given, uses the unit's goal unchecked | code |
| lle:10038395 (`GESurface::SaveAsTGA`) | Width and height are the wrong way round in the file's header, so only square pictures come out right | code |
| lle:10036a8f (`GESurface::SaveAsBMP`) | The file's size in its header is counted from the width in place of the height. Readers don't mind | code |
| lle:100375ad, 100378d9 (`SaveAsJPG`, `SaveAsJPG2`), 10036d3d, 10036e18, 100370db (what reads one) | Keep libjpeg's `error_exit`, which ends the program: with a damaged JPEG, or when the surface can't be locked for writing | seen (`make difftest`) for the lock, code |
| lle:10037f54 (`GESurface::LoadTGA`), 10036e18, 100370db (`LoadJPG`, `LoadJPG2`) | A picture is written to the surface by the file's size, not the surface's: one that is larger goes past its end. For the port to check | code |
| lle:100279de, 10027c12 (`GEFontBitmap::Draw`) | A text drawn as polygons takes each character's first byte as an index, signed: bytes from 0x80 on are looked up before the table's start. The forms of the database use GDI, so it isn't seen | code |
| lle:1006e769 (`UIFileComboBox`'s constructor) | Ignores the number of lines it's given | code |
| lle:1006e9a2, 1006ee99 (`DeleteSelectedFile` of `UIFileComboBox` and `UIFileListBox`) | With several extensions, each is added to the name that already has the one before, so only the first one's file is deleted. An extension is taken to be 4 characters long | code |
| lle:1007464a (`UIGraph::DrawGridText`) | The numbers along x are written by `FormatYValues`, those along y by `FormatXValues` | code |
| lle:10073e32 (`UIGraph`'s constructor) | Its timer of 2 seconds is never started | code |
| lle:100765c9 (`UILineGraph::DrawSeries`) | Looks whether a line is within the graph with top and bottom the wrong way round, and does nothing with the answer: lines aren't cut off at the edge | code |
| lle:10068776, 10068a09, 1006972f (`UIControlsTable`: `CreateButton`, `CreateCheckBox`, `CreateRadioButton`) | The sound for the button's way down is given to `SetButtonUpSound`, too, in place of the one for the way up | code |
| lle:10069c63 (`UIControlsTable::CreateTextLabel`) | A help label's text is set to the number of the string, not the string | code |
| ee:0051facd (the list of cheat codes) | Shows two codes twice: lines 3 and 4 have one new code less than there is room for, and what was there in the line before stays. Lines 5 and 6 empty it, so it was seen there | code |
| ee:00520d2e (the cheat code that fills the tanks) | Sets a flag of an aircraft whose tank is empty (+0x335) only if it's set already, so it does nothing | code |
| ee:0052bda2 (`EETeam::Load`) | Loses what went wrong with the list of players: only the result of the wonders' part is given | code |
| ee:0063f05d (`EEUIBMapBackground::LoadBackground`) | Doesn't let go of the image when the file can't be read | code |
| ee:004aee76 (`EEContagionHelper`, a loaded game's units) | Asks whether a unit is still there, and then references it all the same: one that isn't crashes the game | code |
| ee:0046f289 (`EECPCombatManager`, a unit asks for help) | Asks whether the unit is there, and then makes the task with it all the same | code |
| ee:004dd406 (`EEE2DMarchingIcons`) | Asks whether the player has a selection, and for two kinds of unit uses it all the same | code |
| ee:005eb579 (a unit's lines in the out-of-sync dump) | Prints `mConversionPercent`, a float, with `%d`: the number is wrong, and on x86-64 it's what happens to be in a register | code |
| ee:00641dfe (`EEUICPing`'s constructor) | Asks which piece of the bar it is, to color it, and gives all of them the same green | code |
| ee:0064a2a3 (`EEUIEMGChangeGameSpeed`) | At the highest or lowest speed it still sends the message for a new one, with the old speed | code |
| ee:00647c16 (`EEUICWonNetStatBox`'s constructor) | Gives its own list, not constructed yet, to `UIListBox`'s constructor. The lobby is gone with its servers | code |
| ee:00647d31 (`EEUICWonNetStatBox::DrawText`) | Divides by a player's number of games, also when it's 0 | code |

## Units that fire without a pause (open)

A player remembers this from Windows, with some settings for dates and numbers. The cause
isn't known. The addresses are the callers of what reads text, clocks or settings, by the
import tables of all modules.

Ruled out:

- **A unit's reload time as text.** It's a float in a record of `dbobjects`, times 1000
  (`EEUnitClass`), copied to the player's upgrade and from there to the unit. ee:005fe95c
  runs it down by the physics' `mTickMilliseconds`, not by a clock.
- **The attack speed in saved games.** Loading and saving (ee:0053dee3, 00540da3) make an
  `FSDebugFile`, which reads and writes decimals as text (lle:100215a7), but hand on the
  binary `FSMemoryFile`.
- **Decimals read by the user's locale.** `setlocale` is only called at ee:00660446 to
  0066045a and 006a1944 (which only asks). What reads decimals from text: ee:004db503 (a
  light's glow), 00520add and 00520b05 (`goto` in the chat), 005f8f15 and 005f8f91 (an
  orbital's turning speed), 007f3a0f (libpng) and rmap:1000bb19. None is about attacks.
  Four scenarios came out the same with a comma ([REPLAY.md](REPLAY.md)).
- **ee:004d3f2d**, an `fscanf`: its format is `%s`, for a list of music. ee:005d37f1 reads
  `%s%s`. No other `sscanf` of the executable has a decimal, except those above.
- **C++ streams, OLE and `GetNumberFormat`.** No module imports a stream's operators or a
  conversion of OLE's.
- **`GetLocaleInfoA`** (ee:007bc0b0, the code page) and `localtime`, `mktime`, `strftime`:
  the WON API's. The one other place, ee:00540939, makes the text of the date with `asctime`,
  whose format is the same everywhere, for ee:005404a1, which saves a game.
- **The game's speed** (`EEWorld` +0xc0, ee:009183c0). ee:005476c1 is its only way into the length of a
  tick, and five places write it, none from text:
  - the world's constructor, 1;
  - ee:0052eb72, the start of a game, from its `EEGameState` (+0x4dc). That is 1 (ee:005258b8), a row of
    the database picked by the lobby's setting 0 to 3 (ee:005266b8; ee:00524ac7's copy takes 1 for
    anything above), or four bytes of a saved game's or scenario's header (ee:0053fe75);
  - ee:004b6bdc, the message `EEMGameSpeed`. Only ee:0064a2a3 makes one, for the keys, and stays between two
    rows of the database. Whoever receives it checks nothing;
  - ee:005ad53f, a trigger's effect: a tenth of (its number + 1);
  - ee:005a1c46, the end of a cinematic: what it was before (ee:005a1d12).

  The Art of Conquest has the same five, and the same eleven that read it (aoc:00930e00).
- **Settings.** All that is read from the registry are whole numbers and strings (`URegistry` has nothing
  else), and only the two `atof` above, in the chat's `goto`, make a decimal of a string.
- **The units' scripts** have no numbers ([UNITAI.md](UNITAI.md)), and an animation's frame times are
  whole numbers in a binary table.
- **The clock alone.** It decides when ticks run, never how much a tick takes off a reload: `mTickMilliseconds`
  is computed from the ticks a second that the server gave out. A clock that runs fast makes the whole
  game fast, walking and building as well.
- **The FPU's precision.** Reload times are whole milliseconds, taken off as whole numbers. The tick's
  length, 1000 * speed / ticks a second, is one rounding of a float: with 24 bits it's the same
  millisecond, or the next one if it was half way between two.
- **The Art of Conquest** as a witness: `setlocale` twice (aoc:00677a3a, 006a63e4), `atof` twice, and the
  same number of `sscanf`, `fscanf` and `strtod` as `ee`. If it has the bug, it has the same cause; nothing
  was changed there that looks like a repair.

Shown, from the code: a unit fires when its attack animation passes one frame (ee:0062405b), or at once on
entering `kStateAttackEnemyUnit` or `kStateAttackLocation` if the animation begins with that frame (ee:0060ab08 and
its like). **Neither looks at the reload time.** Only a trigger in the unit's script does, which lets it into the state again. So
a unit fires without a pause if its script gets into the state again and again, if its reload time is 0, or if a tick is
longer than the reload time. That last takes a speed above 100, at which everything else goes wrong as well.

The scripts have two triggers for it. `Reloaded` (ee:0061b677) is true when the reload time has run out; 15
scripts use it. `ReadyToFireAgain` is the same in a goal to attack a place (ee:0060ac49), but **the wrong way
round in a goal to attack a unit** (ee:0060b5cb, at +0x174): true while the time is still full, so straight after
a shot. Only `volcano.tai` uses it, in both games, and not with such a goal as far as is known, so
it does nothing in the game as shipped. A changed script that used it would give exactly this bug, and a loose script
wins over the archive's.

Guesses, with nothing to show for them: that the player saw such a speed, or a random map whose decimals
were lost (the row above), whose rules differ from what he expected; or that a program between the
game and Windows did it, as GOG's `ddraw.dll` does today.

The player doesn't remember a mod, but can't rule out changed files (2026-12-26). That keeps the
loose script above possible, and leaves open whether the regional settings had anything to do with it.

Still to look at, none of it possible here:

- The clock of 2001. GOG's executable was patched to use `timeGetTime` (`src/lle/TMTimer.cpp`), the disc's
  used `QueryPerformanceCounter`, so the player's game may not have been ours.
- The original on a real Windows with such a setting: here only Wine was used, whose C
  library doesn't take the user's decimal symbol. If it's seen there, note `EEWorld` +0xc0, and the unit's
  +0x2a0 and its upgrade's +0x138 (reload times, ms).
