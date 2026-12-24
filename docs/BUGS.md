# Bugs in the original

Bugs and limits found in the original's code, for the port to fix. Each has
its address, what goes wrong, and how sure it is: *code* (read in the
original's instructions), *seen* (in the running game). The decompiled code
keeps the original's behaviour, and a fix is `#ifdef PORT` or a `fix` hook.

| where | what goes wrong | sure |
| --- | --- | --- |
| lle:10055099 (`TuneForSlowCPU`) | The simulation's rate, 1000 / (average ms per tick * 100/30), is cut to a byte before it's limited to the range 15 to 125. A machine that needs 1 ms a tick or less gets 300, so 44 ticks a second in place of 125, and jumps to 124 once ticks take 2 ms ([SIMULATION.md](SIMULATION.md)) | code |
| ee:004bee57 (`EEMStartLoading`) | A game's seed is one `rand()` after `srand(time)`: 32768 different random maps for given settings | code |
| ee:004d4647 | `dbrandommap` is loaded wrongly: the header's value 10 is taken for the number of rows. The table seems unused ([FORMATS.md](FORMATS.md)) | code |
| start-up | The game quits when there is no sound device ([RUNNING.md](RUNNING.md)) | seen |
| ee:0052823c | Full screen only: the flag is set to 1 in the code, and no setting changes it | code |
| lle:1001ed7f (`FSArchive::ListFiles`) | Never goes on to the next file: an endless loop, also for `FSPath::ListFiles`, if an archive has a file in it | code |
| lle:10023edb (`FSPath::GetFileArchiveStatus`) | Always returns false, found or not | code |
| lle:1002152b (`FSDebugFile::ReadText(unsigned char &)`) | Reads with `%u`, an `int`'s format, into a byte on the stack | code |
| lle:100218b8 (`FSDebugFile::WriteText`) | Never sets how much it wrote | code |
| lle:1001c2a6 (reads `Filter.txt`) | Lines that start with `;` aren't skipped: the character is taken for a length | code |
| lle:1007e5ac (`UReferenceCounter::GetBucketMap`) | Always returns 0 | code |
| `UList::SetPoolSize`, `DumpPoolStats` | Work on a pool that nothing else uses | code |

Not bugs, but limits to lift: the menus are 1024x768 whatever the
resolution (ee:00538b41); the maths tables are rounded to six decimals,
which multiplayer between the original and a port would have to keep.
