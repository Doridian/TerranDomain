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
