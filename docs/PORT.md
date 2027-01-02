# The native port: what is in its way, and the order to build it in

Nothing of the port is written yet. This says what `src/` still needs before another compiler makes
a program of it, what can be checked at each step, and what has to be decided. The numbers are from
2026-12-27, x86-64 Linux, and all of them come from `tools/portcheck.py` and
`tools/portlink.py`.

## The check

```
make portcheck                 # every source read by clang: which pass, and what the errors are
make portcheck NAME=EETown V=1 # one source, each error
make portcheck WARNINGS=1      # what clang warns of, by kind
make portcheck SURVEY=1        # Windows' functions by area, and VC6's own things
make portlink                  # whether they are a whole program: who has each name that a source uses (V=1: the port's)
```

| | |
| --- | --- |
| `port/flags.txt` | the compiler's flags, each with its reason |
| `port/include/` | what of Windows, DirectX and VC6's library `src/` names, declared by us: only what is used, and no bodies. The constants were compared with VC6's own headers |
| `port/include/msvc.h` | read before every source: the standard library, and Microsoft's words for what others call something else |
| `port/blocked.tsv` | the sources that don't pass, and what each needs. One that isn't there has to pass |
| `port/unlinked.tsv` | what `src/` uses and doesn't have, and what the port has in its place. `make portlink` fails for a name that isn't in `src/`, the compiler's library or here, for one that two sources define, and for a row that nothing needs any more |

It wants clang (`$TD_CLANG`, or `clang++` in the PATH; `nix shell nixpkgs#clang` has one) and nothing of the
game. The first run takes a minute with two jobs, one with nothing changed under a second; `make portlink` likewise. CI runs both. The standard library is
the system's, not `src/dinkum/`.

`UNCHANGED` (`src/common/Types.h`) is `const` for the port and nothing for VC6. It stands before a parameter
that the function only reads, whose exported name has no `const`, and that callers pass a temporary to.

## The native build

```
make port                      # port/ and src/ by clang, into build/port/make/ (SANITIZE=1: build/port/sanitize/)
tools/port.py build --threads  # with the sanitizer for data that two threads use, into build/port/threads/
make porttest                  # its programs against our tools, on the player's files (NAME="maps" for some)
make port WINDOWS=1            # for Windows, into build/port/windows/; porttest and portplay take WINDOWS=1, too
make port WEB=1                # WebAssembly and the page, into build/port/web/, likewise with WEB=1
make portplay                  # the recorded games, against the original's hashes (docs/REPLAY.md, "Natively"; SAVES=1)
.env/bin/python -I tools/nativetest.py    # the tests of lle's functions, against what the original did under Wine
```

cmake, clang, libjpeg-turbo, FreeType and SDL3 come from `flake.nix` where they aren't installed.

| | |
| --- | --- |
| `port/platform/` | what of Windows the engine needs, over the standard library (`Host.h` has the few calls of the system): files, threads, events, time. A program names the folder that is `C:`; names of files don't care for case. A file opened without `b` is text as in Windows: `\r\n` is read as `\n`, and Ctrl-Z ends it |
| `port/render/` | the renderer in the place of `src/dx7`: turns models, ground, text and pictures into triangles for a `RenderDevice` (`Device.h`), with one kind of vertex and Direct3D 7's states as they were set. Without a device it draws nothing, as for the recordings |
| `port/picture/` | the device, OpenGL ES 3.0 or OpenGL 3.3, and the window, keyboard and mouse, both with SDL3. Only built where there is SDL3 |
| `port/network/` | the network plug-in, over datagrams ([NETWORK.md](NETWORK.md), "The port's transport") |
| `port/silent/` | a sound system and a network that say yes |
| `port/Replay.cpp`, `port/StateHash.cpp` | the recordings in place of the player and the clock, and the hashes of the state |
| `port/programs/` | a program for each step: `archives`, `media`, `maps`, `play`, and the game itself, `terrandomain` ([RUNNING.md](RUNNING.md), "The port") |
| `port/include/algorithms.h` | `std::sort` and the others whose order is the library's own, from `src/dinkum/algorithm` |
| `tests/lle/native.tsv` | a hash of what the original did in each test, so that `nativetest.py` runs without the game. `make difftest MOD=lle RECORD=1` writes it, and beside it, in `build/`, the records that say where a test differs |

The programs do as the original or our tools do with all of the game's archives, models and textures, with 300 random maps
after each of the generator's steps, and in all 110 tests of the engine's functions. The same with clang's sanitizers.

### For Windows

`flake.nix` has a second environment, `windows`: clang with MinGW's libraries and Windows 10's C library, on Linux. The
programs are for 64 bits, and `build/port/windows/` is all that a player needs: `terrandomain.exe` and the DLLs beside it. The
tests run by a 64-bit Wine, in a prefix of their own (`wine-port`).

- **The same results** (December 2026): all of `make porttest`, the 28 recordings on every tick, and 28 saved games. The simulation asks the
  C library for nothing that isn't exact but the cosines and arc cosines of its two tables. Those are rounded to six decimals,
  and no entry changes if the library is wrong by 64 of the last digits. So Windows' own library does as well as Wine's.
- **`windows.h` is the port's own there, too.** What needs the real one declares it by hand (`Host.cpp`).
- **Names of files are UTF-8**, by the programs' manifest (Windows 10 of 2019 and later).
- **OpenGL 3.3** is taken where a driver has no OpenGL ES.
- **FFmpeg** is built with Bink alone.
- Not there: the tests of the engine's functions (`nativetest.py`), which change code in memory by POSIX' calls.
- Not tried yet on a real Windows, only by Wine.

### For browsers

`make port WEB=1` makes the programs WebAssembly, by `flake.nix`'s Emscripten, into `build/port/web/`. Those that draw nothing run by
Node: `porttest` and `portplay` take `WEB=1`. The game is a page, `build/port/web/site/`, which any web server can give out
([RUNNING.md](RUNNING.md), "In a browser").

- **The same results** (December 2026): the archives, models, textures and random maps, the 28 recordings on every tick, and 28
  saved games. It is also the only build with 32 bits, and with clang's own C++ library. That one's `multimap::find` doesn't find the
  first of equal keys, as VC6's and gcc's do: `src/` may not count on it (`FindFirst` in `EECPPersonnel.cpp`).
- **The threads are workers**, and the first one is, too, so that it may wait. So the game's threads stay as they are, and nothing of the
  start or the end had to be cut into steps. A browser only gives a page memory that threads share if the server sends two headers
  (COOP and COEP). Not every server can, GitHub Pages for one: `headers.ts`, a service worker, adds them in the browser.
- **The files** are copied once from the player's folder, or unpacked from GOG's installer (below), into the browser's own storage
  (OPFS), as `TerranDomain/game`; `TerranDomain/own` has
  the settings and saved games. Each call of that storage goes to another thread and back, so `Files.cpp` keeps the lists
  of the game's folders and reads its files by 64 KB, and `Registry.cpp` writes the settings when none changed for a moment.
- **The picture** is OpenGL ES 3's calls, written to a list by the game's thread and done by the page's (`port/picture/WebGL.h`), one picture
  each time the browser asks for one.
- **SDL needs `SDL_PTHREADS`**, which it leaves off for browsers. Without it its locks do nothing, and about every second start lost
  the mouse and the keyboard.
- **The page** is `port/web/`, in TypeScript like all scripts (CLAUDE.md): `page.ts` (the menu, the copy), `headers.ts`, and `library.ts` for what C++ asks of it.
- **Its test** is `node tools/webplay.mts SCRIPT OUT`: Chromium without a window plays a script of clicks and keys on the page and takes
  pictures. The server gives no headers and has the page in a subfolder, as GitHub Pages. Seen that way (December 2026): the menus, the
  films, a random map at 60 pictures a second, sound, a game saved, loaded after a new start of the browser, and "Exit Game".
- **GitHub Pages**: https://doridian.github.io/TerranDomain/. `.github/workflows/pages.yml` builds the page and puts it there, for every push to
  `main` that has passed CI, or started by hand. `node tools/webplay.mts SCRIPT OUT --at URL` plays the published one. Seen there on
  2026-12-31, in Chromium: a random map at 60 pictures a second, sound, a saved game after a new start of the browser.
- Not tried yet: Firefox and Safari.

### Packages

`tools/package.py linux|windows|macos` makes what players download, into `build/package/`. It fetches the libraries' sources, each
checked by its hash, builds them, and then the port with them. `.github/workflows/build.yml` does so for every push to `main`.

| | made on | what it is |
| --- | --- | --- |
| `terrandomain-linux-x86_64.AppImage`, `-aarch64` | Ubuntu 22.04, clang of apt.llvm.org | the libraries linked in, free fonts beside the program; the system has to have glibc 2.35 or newer, and OpenGL |
| `terrandomain-windows-x86_64.zip` | Ubuntu 22.04, llvm-mingw | the program and its DLLs; CI starts it on a real Windows |
| `terrandomain-macos-arm64.dmg` | macOS 26, Homebrew's clang | an app for macOS 11 and later, signed ad hoc, not notarized |
| `terrandomain-web.zip` | `flake.nix`'s Emscripten | the page |

- **A release** is a tag: `git tag v0.1.0 && git push origin v0.1.0`. The workflow makes everything from it, has `terrandomain.exe` signed, and
  publishes all as the tag's release. `--version` says the tag.
- **Signing** is that of `Doridian/codesigning`: Azure's, without secrets here. It waits for an approval in the repository's `signing`
  environment, which only `v*` tags can use. A ruleset lets only admins make such tags.
- **On Windows the libraries stay DLLs.** The port defines functions with the names of Windows' own, which a library within the program
  would call instead of the system's.
- **Started from its icon**, the program looks for the game where it is, where it was last time and where GOG's installer puts it, and
  then asks for GOG's installer or the folder (`port/picture/GameFolder.cpp`).
- **GOG's installer** is unpacked by `port/installer/`, without running it: Inno Setup 5.6.2's format, in which GOG has each file in
  parts packed by zlib, with the names in the calls of its script. Every part is checked against its sum. It takes 3 seconds, 17 in a
  browser, where the program runs once for it (`--unpack`) and reads the chosen file piece by piece. `make porttest NAME=installer`
  compares all files of both games with `game.sha1`. Another version of Inno Setup is refused, with the advice to install the game.
  Seen with 2.0.0.2974 (both builds) and 2.0.0.3466.
- Seen (December 2026): the AppImage's program in a bare Ubuntu 22.04 up to the menus; the 28 recordings on every tick with the
  Windows package's build, under Wine. Not tried with the game: ARM and macOS, where CI only starts the program.

A test that is to run natively, too:

- `Put`s nothing that depends on 32 bits or on VC6 (`PutOwn` is for that): `BYTES_TO` for a part of a struct, not `sizeof`,
  which has the padding behind the last field; whether `memcmp` is 0, not what it returns.
- Leaves out what can't be the same with `t.IsNotForPort()`: a `new` that fails, the FPU's modes changed by another thread.
- Has no infinity or NaN compared: VC6 takes a NaN for less than, and for equal to, any number.
- Draws its random numbers one in a statement. The order within one is the compiler's.

## What the recordings can check

This is what decides whether the port plays the same game. The 28 recordings (`config/ee/replay/`,
[REPLAY.md](REPLAY.md)) are settings and orders of ours, as bytes. With them goes a line of hashes a tick from
the original. A native build that starts the same game, takes the same orders on the same ticks and writes the same lines
does what the original does, for as long as the recordings are. No other test says as much.

What a native build can write of a line: all of it, since `port/StateHash.cpp` makes it (REPLAY.md, "What is in the hashes").

| column | in a native build |
| --- | --- |
| tick, seed, number of units | the same numbers, as they are |
| clock | the seed, the tick's number and two floats' bits: the same |
| order | the units' ids in the order of the tick: the same |
| units | fields by their names, as numbers and floats' bits, and another object's number for a pointer: the same |
| world | the game's own checksum (ee:00545ebf), which is our code already and adds up ids and heights, not memory: **the same** |
| players | the same: lists as their length and elements |

What that took:

1. **The hash by names.** Done: `port/StateHash.cpp`, which the hook compiles with VC6, and the native build with clang.
2. **The reference stays the original under Wine.** Its hashes are kept by the machine that made them
   (`~/.local/share/terrandomain/replay`), all 494,000 ticks of them. `tools/nativeplay.py` compares the native program's with them.
3. **What the harness pins has to be pinned in the port's own code.** It isn't a wrapper there but the way the headless
   program works: ticks of 40 ms and CTs of 8 of them, no `EEMReportStatistics`, the seed from the recording, no autosaves, the server's CTs
   replaced by the recording's.
4. **Memory that the original never sets is 0**: the point a unit guards (+0x118), which units do read, and the
   player's fields that REPLAY.md lists. In the port the constructors set them.

A difference is found the same way as now: the first tick that differs, both runs dumped there, the fields
compared by name. What the bisection does with the hook (whose function is it?) has no native counterpart. In its place:

- **The tests of the functions** (`tests/ee`, `tests/lle`, `make difftest`) run ours and the original's on
  the same made-up inputs under Wine and compare what they `Put`. Written to a file, that is a test for a native build:
  the same source, our function, the same bytes. It needs `Put`s without addresses, and a function's float compared as a
  float, not as the double in the FPU's register. This finds a wrong function by its name, so
  it comes **before** the recordings, not after them.
- **The hook's own build as the reference.** Our functions in the original give the same hashes as the original's. So any
  function can be made to print what goes in and out on one tick, there and natively.

What the recordings can't check: the picture, the sound, the menus, the lobby and the network, and a mistake
that never reaches the state (REPLAY.md has an example of one that was called 285,943 times). The
random maps' generator is checked through the first tick: the map is in the world's hash after it.

### Floating point is where they will differ first

The original computes on the x87 at 53 bits and rounds to a float where VC6 stores one. It stores where it runs out of
registers or has to, not where the C++ has an `=`. ([SIMULATION.md](SIMULATION.md), "Floating point".) Three things follow:

- With plain SSE, `a * b + c * d` of floats is rounded after every step. That is wrong nearly everywhere.
  clang's `-ffp-eval-method=double` computes in doubles and rounds at a cast, an assignment or a call: tried on
  clang 23, it also compares unrounded and takes the root unrounded, as the x87 does.
- What's left is where the C++ has a local `float` or a function's `float` that VC6 kept in a register, unrounded.
  There the port's variable has to be a `double`, and only the matched code says where: the words below.
- VC6 changes the order of sums of three and more: `GE3DLine::Intersects` (lle:1002568d) adds in another order than its C++
  says. The source is written in that order where VC6 still compiles it to the same, else there is a `PORT` side.

The words (`src/common/Types.h`), all `float` for VC6:

| | in the port | for |
| --- | --- | --- |
| `KEPT` | `double` | a local without a place in memory; what a function returns, which is always in the register; a cast `(KEPT)`, as VC6's `(float)` doesn't round what is in the register |
| `PASSED` | a type of its own, passed as a `float` | a parameter that the function changes in the register |
| `KEPT_OF(T)` | `double` for a `float`, else `T` | the same in templates |

`tools/kept.py` finds them in VC6's own listing of a source that matches: a variable with a place in memory has a name there.
`--apply` writes them into the source. `--show FUNCTION SOURCE` prints what the FPU computes, line by line: the order,
and what is stored. Where a test differs in the last bits, that is the answer. By hand, then:

- A value that is stored and used on (`fst`) is unrounded for the uses right behind and rounded for the later ones.
  `--used` lists them.
- Where VC6 makes one expression of several assignments (`x = a * b; x += c;`), only the last is stored. The report has
  "assigned N times, stored M" for those.
- A value without a name is stored, too, where VC6 has to put it aside: in `f(a) < f(b)` the first one is a float while the
  second is computed, so of two equal ones the first can be "less". `std::sort` then puts them in an order that depends on
  it. `--aside` lists such places; the port's side is `(float)f(a) < f(b)`.
- An expression of constants is rounded to a float: `(float)(1.0f / kPi)`. So is the reciprocal that VC6 multiplies by
  where the source divides by a constant: `x / 0.9f` is `x * (float)(1.0f / 0.9f)`.
- A small class's fields can stay in registers, too, a point's for example. They become `KEPT` locals under `PORT`.
- An inline function's argument arrives unrounded (`UMFastMath::Sqrt`, `UMSin`). Templates in headers are only seen in a
  source that uses them (`--by`, `--show`).
- `sqrt`, `pow` and the others compute in `double` for a `float`, too, as VC6's do; C++ has overloads that don't
  (`port/include/msvc.h`).
- A `float` that doesn't fit the integer it is converted to is undefined in C++. VC6 takes the low bits of a 64-bit integer:
  `(unsigned char)(S32)x`, `(U32)(S32)x`. The sanitizers find them.
- `fistp`, where the source rounds with assembler, gives 0x80000000 for what doesn't fit and for NaN: `URoundAsFPU`
  (`src/lle/UFloat.h`).

All of `src/` has been gone through. What was overlooked shows as a recording that differs.

gcc with `-mfpmath=387` and the FPU at 53 bits is the same arithmetic as the original's, but it chooses its own places to store,
exists on x86 only, and WebAssembly has no such thing. It is good for finding out whether a difference is one of rounding.

### Order is where they will differ second

- **`std::sort` puts equal elements in an order of its own**, and there are 123 calls, most of them the computer player's. The port takes
  the algorithms from `src/dinkum/algorithm` (sort, stable_sort, the heap's, random_shuffle), which match the
  original's (`port/include/algorithms.h`). `std::random_shuffle` doesn't exist any more from C++17 on, and the order in which it draws random numbers is part of the game.
- `map`, `set`, `vector`, `deque` and `list` go through their elements in an order that the standard fixes, so the
  compiler's own will do. `multimap::insert` puts a key that's already there behind the others, as the original's does.
- **Nothing in the simulation goes by an address**, as far as the types show. No `std::sort` without a
  comparison is of pointers (checked by the compiler). Of the containers with a pointer as
  the key, those in the simulation are only searched (`EEWorld::mUnknown9a4`), or gone through where the order makes no
  difference (ee:0041b8a6). The others are for drawing.

## What is in the way

All 769 sources pass (a source of `dx7` counts twice, as `dx7tnl` has them too), and `port/blocked.tsv` is empty.

| | how much | what the port does |
| --- | --- | --- |
| VC6's dialect | nothing left, of about 955 errors | |
| Inline assembly | 14 places, all with a `PORT` side | rounding: `lrint` and its like |
| A pointer kept in 32 bits | 16 of 22 calls of the message box (`FUN_0065c6e5`): what goes to the button's callback is a `U32`, and is a form, a file or an action | done: the argument is a `UPTR` |
| | a timer's `DWORD user`, MCI's and the registry's handles | go with what replaces Windows |
| A number in a pointer | about 370 casts: a saved game's references are numbers until all is loaded; threads' messages carry numbers | nothing: it works on 64 bits, gcc wants `-fpermissive` or a cast more |
| Differences of pointers | `UMemoryPool::Delete` cut one to 32 bits, and took an item of the heap for one of a chunk | compared in full (`PORT`) |
| `bool`s that are neither 0 nor 1 | scenarios have some that were never set when they were saved; for VC6 all but 0 is true | `-fno-strict-bool=nonzero`, which a recent clang knows (`port/CMakeLists.txt`) |
| Files read into structs | the interface's six tables (`UIDbForm` and the like), two pictures' headers, the ambient sounds' table. The game's other tables have a reader for the port (`DbRowReader.h`) | works on x86-64, ARM and WebAssembly as it is: fixed widths, no pointers. The rule of the repository asks for readers all the same |
| Text | multibyte in the system's code page (`mbs`, `_tcs`: `UWideString`) | a decision, below |
| Lines that are there for VC6 | 430 `SPEND`s, 57 `#pragma`s | nothing: `SPEND` is empty there (`src/common/Spend.h`), and no compiler makes anything of the others |
| `delete` for `new[]` | 9 places | works with the usual libraries; a sanitizer complains |
| `this`, references compared with NULL | 3 | `-fno-delete-null-pointer-checks` |

**Whether it is all there.** The hook binds what `src/` only declares to the original's; a program of our own has
nothing there. `make portlink` compares what the 752 sources (the renderer aside, `port/platform/` with them) define and use, as a linker does:

| | | |
| --- | --- | --- |
| names that one source uses of another | 6,005 | defined, and once each |
| of the compiler's library | 186 | there |
| Windows, Miles, DirectInput, libjpeg | 75 | `port/unlinked.tsv`, by part: what comes in their place |
| WON's lobby | 41 | the same; "The lobby" below |
| three plug-ins' `PIMGetName`, `PIMGetType`, `PIMIsValid`, `DllMain` | 4 names, defined by each | they are linked in, so each needs a name of its own |

What `src/` has for the port alone (`#ifdef PORT`), as the original's linker had it from somewhere else or the original has
what we don't write down:

- `EEUIESSEOpen::ProcessEvent` (ee:005d12ac) and the file's name `DAT_00919760`: the original has them with
  encrypted texts, which stay out. So the name is empty, and no file is left out of the checksum.
- `UIListBox<UWideString>` as a whole and one function of the rooms' list: instances that VC6 folded with others'.

A variable that has a value in the original's data has the same here. Many names of `EmpireEarth.h` were no variables, but fields
of the settings (`DAT_00918ea8`), the state (`DAT_00917588`) and the world, and are used as those.

**The lobby.** WON's part isn't decompiled (`config/ee/leftout.tsv`); how a game comes about without it is in
[NETWORK.md](NETWORK.md), "Where a new lobby goes in". What the game calls, and so what a port has to fill or cut:

| | who calls | what the game needs |
| --- | --- | --- |
| `DAT_00919850`, an `EEWonNet`, NULL without a lobby | everyone below asks for NULL first, but for the forms | a port without a lobby leaves it NULL |
| `EEWonNet()`, `FUN_004c9e16`, `FUN_004c91a3`, `FUN_004c676d` | `EEUIEMultiplayerEvents.cpp` | begin, sign in, a lost password: the forms' |
| `FUN_004c9df8`, `FUN_004cb163` | `EEServer.cpp`, `EEUIEGameSetupEvents.cpp` | **read and tell a game's data** (`Class_004c2fc1`), so that others see it change |
| `FUN_004ca0f5`, `FUN_004c86a0` | `EEClient.cpp`, `EEAJoinOrHostAGame.cpp`, `EEABootClientFromCanceledGame.cpp`, `EEUIEGameSetupEvents.cpp`, `EEWorld.cpp`, `EEUIEPostGameSummaryEvents.cpp` | **the game is over or didn't come about**: quiet, and back to the room |
| `mUnknown186` | `EEAJoinOrHostAGame.cpp` | **this machine is behind a firewall** |
| `FUN_0067d702` | `EEServer.cpp` | **this machine's address as others see it** |
| `FUN_0067f2a5`, `FUN_0067c6a0`, `FUN_0067dcef` | `EEClient.cpp`, `EEServer.cpp`, `EEUIEMenuEvents.cpp` | **whether the lobby on the screen has begun this game**, how joining went, and "Multiplayer" in the menu |
| `FUN_0067e7c6`, `FUN_0067e7cc`, `FUN_0067e7d2`, `FUN_0067c58f`, `FUN_0067e811`, `FUN_0067e81d` (`LobbyWindow.h`), `FUN_004ca0ff`, `FUN_004ca114` | `EEUserInterface.cpp`, `RTSGraphics.cpp` | the lobby's own window: there is none, it doesn't show. Nothing |
| `FUN_005248d4` | `EEClient.cpp`, `EEServer.cpp` | nothing |
| `FUN_004ca0fa` and the rest of `EEWonNet`, `WONAPI::DirEntity`, `FUN_006a17e0` | `EEUIEWonNetEvents.cpp`, `EEUIEGameSetupEvents.cpp`, `EEAWonNet.cpp` | rooms, chat, accounts: the forms' of the older lobby, which go with it |
| `WONAPI::CDKey` | `EEUIEMultiplayerEvents.cpp` | nothing: a port asks for no key |

What has to be replaced, by calls:

| area | calls | in files | becomes |
| --- | --- | --- | --- |
| time (`Sleep`, `timeGetTime`) | 141 | 41 | `std::chrono`; a `Sleep` that waits for another thread becomes a condition variable ([GAMECODE.md](GAMECODE.md)) |
| network (Winsock) | 133 | 1 | `src/tcp` as a whole, by the new transport; until then one that hands messages over in the same process |
| errors (`GetLastError`) | 95 | 24 | the functions that report them go |
| GDI (fonts, bitmaps) | 63 | 12 | a font library of the port |
| windows and messages | 62 | 9 | SDL3 |
| threads and locks | 55 | 18 | `TS` (`TSThread`, `TSLocks`, `TSScheduler`) on `std::thread` |
| registry | 44 | 1 | `URegistry` over a file |
| files | 42 | 10 | `FSFileSpec` over `std::filesystem`; names there don't care for case, and have `\` |
| CD audio (MCI) | 31 | 2 | nothing: GOG's music is files |
| input method, clipboard, modules, COM | 76 | 12 | SDL3; the plug-ins are linked in |
| DirectInput, DirectMusic, DirectDraw, Direct3D 7 | | `src/lle/IS*`, `SEConductor`, `src/dx7` | SDL3, an audio library, a renderer of our own ([ENGINE.md](ENGINE.md), "What a port replaces") |
| Miles, Bink | 34 functions | `src/mss`, `src/dx7` | an audio library behind `SPIM.h`'s 30 functions; a decoder for Bink |
| libjpeg, PKWARE's DCL | 17 functions | `src/lle` | libjpeg-turbo; `blast` from zlib, and a compressor or saved games written unpacked |

Most of it is behind interfaces that the original has: one source calls the registry, one the network.

## The picture

```
make pictures                    # some ticks of the recordings, ours beside the original's, into build/pictures/
make pictures REC=skirmish:248 OURS=1
tools/nativeplay.py --draw       # the recordings with drawing on: the hashes have to stay the same
```

The same tick is drawn by both with the same view and compared. Between 0.03% and 1.5% of the pixels differ (December
2026): the water, the effects and the pointer, which go by the clock and differ between two runs of the original, too, and
the text.

- **Textures are ordered by when they were made** (`src/lle/GETextureOrder.h`). The original sorts them by their address,
  and draws the ground's layers in that order: another heap gives another beach.
- **The unused bits of a pixel** (`X8R8G8B8`) aren't part of the transparent color, and a channel of 4 bits is spread over
  all of 8, so that 15 is 255.
- **Surfaces stay on the device.** One that was drawn on is read back only when the game locks it. Copies between surfaces
  and text on them are drawn; letters come from a texture of those used so far (`port/render/Text.cpp`).
- **`ShowScene` flips**, as in the original's full screen: the pointer's thread saves what is behind the pointer from the
  first surface, which has to have the picture that is shown.
- **Pixels are at whole numbers** in Direct3D 7 and at halves in OpenGL, so flat pictures are moved by half a pixel.
- **Fonts**: the original writes with Windows' Arial, Tahoma, Times New Roman and Courier New. The port takes them if the
  system or the folder in `TD_FONTS` has them, else Liberation's, which are as wide, and DejaVu Sans Condensed for Tahoma,
  which is only nearly so.
- **The mouse** is free: the pointer is where the system has it. It's held only while the game scrolls by dragging.
- **The window** can have any size, and the picture follows it ("The look", below).
- **The threads** are still the original's: the pointer, the drawing and the physics take turns by its locks.

An unsigned index that goes below 0 wraps to the same place in 32 bits and to 4 GB further in 64: `GETerrainMesh::UpdateFogOfWar`
did at the map's edge. `SANITIZE=1` with `--draw` finds such.

## The look

`terrandomain` differs from the original's picture in what `src/common/Look.h` lists; the other programs don't, so that they
can be compared. `TD_LOOK=original` turns all of it off, `-fill`, `-smooth`, `-edges`, `-sharp`, `-far`, `-shadows`, `-waves`, `-light` or `-comforts` one part. None of it changes the simulation.

**The picture fills the window** (`fill`). It has the window's own pixels, menus included, and follows a window whose size changes,
in a running game, too (`EEUserInterface::FollowWindow`). The size isn't a setting any more: the settings' page offers only the window's.

- **Everything is laid out for 4:3** in parts of the window. In a wider one, `UILayoutUtility::CalculateRectangle` works out the
  place at 4:3, as high as the window, and moves it: menus and dialogs to the middle; what has the whole width keeps that.
- **The game's own form** goes to the sides (`PlaceAtSides`): the unit's panel and its buttons to the left, the map and the saved
  groups to the right, the epoch and the resources to the middle. The database doesn't say what belongs where, so it goes by the place.
  The bars between have more tiles, not wider ones.
- **Backgrounds of the menus are stretched** over the window: their frame and title are part of the picture.
- **The view** is as high as at 4:3 and shows more to the sides. The original's 30 degrees are the width's. Units, trees and ground
  in view have more room for it, up to 32:9.
- **Narrower than 4:3** the picture stays 4:3, with bars.
- **Letters grow with the picture.** The original's fonts have sizes in pixels, chosen for 1024x768. `LookGetTextSize` gives the
  size for the picture's height, for the fonts of the controls' table (`UIFontTable::GetScaledFont`) and the executable's own
  (`FollowTextSize`), and for what was 20 pixels beside them: drop-downs, scroll bars, check boxes, radio buttons. They don't get
  smaller than four fifths of the original's. Open forms follow when the window's size changes.
- **Open forms follow the window's size**, in a running game too: `RelayoutControl` moves each control, and `StretchPictures` is for what
  a control has made for its old size. A control that makes pictures or parts from its rectangle needs its own.
- **The scenario editor** stays at 800x600, scaled, as parts of it are at fixed pixels.

**More pictures than ticks** (`smooth`). The original draws as often as it can, but units and the camera move only with the
ticks, some 44 a second. `port/Smooth.cpp` keeps the camera and each unit in view (place, turn, frame of its animation, turrets, wheels) as of the
last two ticks and draws what is between them by the time, so the picture is one tick behind. What leaps isn't mixed. Effects that
move with the ticks still do so, and what the mouse picks is what is seen.

Measured at 750 pictures a second: scrolling goes at 45 to 50 tiles a second from one picture to the next, and a citizen's walk at 0.77 to 0.78.

**Smooth edges and sharp ground** (`edges`, `sharp`). In perspective the device draws with four samples for a pixel, from where the game
clears the depths to the first thing that is flat; the interface has none, as its edges would become half transparent. Textures
seen at a flat angle are filtered along it (anisotropic filtering, 8 times). What is cut out of a texture by its alpha
has the same edges as before. Models are chosen by the pixels they really have, not by those they would have at 800x600, so
they are finer.

**Further** (`far`). One sees 110 tiles far instead of 35, with the fog over the same share of the distance, and the wheel goes on to twice the
original's farthest camera, looking down at the same angle: the zoom ends at 2, not 1. A game starts as before. At 32:9
12,300 triangles of ground were seen at once, where the original has room for 12,000 and the port for 64,000. The editor
and pictures of maps are unchanged.

**Shadows** (`shadows`). Before a frame, the units and trees in view are drawn once by the game's own functions as the light sees them
(`EEROUnits::DrawShadows`, `port/render/Shadows.cpp`), into a picture of their depths, 4096 pixels wide, 2048 in a browser. The ground, units and
trees compare with it, and have only the ambient light where something is before them. The painted shadows aren't drawn then; the
setting for shadows turns both off.

- A low sun makes shadows no longer than what casts them is high; they end 90 tiles away.
- Hills cast none.
- What is just outside the view casts none, so a tree's shadow comes into view with the tree.

**Light** (`light`). The sun is the only light the game sets. It's computed for each pixel of a model instead of each of its points, and what comes from
everywhere is a little brighter from above than from below, so that things in the shade have a shape too. The ground's stays the original's,
by its points.

**Water** (`waves`). The original's animated textures and the slow swell stay; over them the shader makes finer waves, which reflect the
colours of the sky (the horizon's and the one above it) more the flatter one looks at them, and glitter where they mirror the sun. Waves smaller than a
pixel are left out, or they would flicker. Shadows fall on the water too. What it doesn't do: reflect units, trees or hills.

## Sound, films and music

```
make porttest NAME="sounds music"        # every sound read, every piece played
build/port/make/tunes orig/ee Balance.sgt 0 60 FILE  # a piece at a level (0 to 3), its seconds; the sound as raw floats
```

**Sound** (`port/sound/`) is a mixer in the place of `src/mss`, below the interface that `lle` has for its sound plug-ins.
It has Miles' 32 channels and its levels, as measured, at 44100 Hz (Miles was set to 22050, but the speeches are at 44100). MP3s
are read by libmpg123, and SDL3 has the output. Without an output, time passes all the same, because the game waits for sounds to end.

**Films** (`port/film/`, `port/render/Movie.cpp`) are read by FFmpeg, which knows Bink. It's optional: a build without it skips the
films, as `--no-films` does. The game has three, all of the introduction; a scenario can bring its own.

**Music** (`port/music/`) is a player for DirectMusic's files with a synthesizer of our own for DLS, level 1. It stands behind
`CoCreateInstance`, so `SEConductor` and `SEScore` are the original's, unchanged. It was compared with Microsoft's DirectMusic
under Wine: at the calmest level all 373 notes that were compared are the same on the tick, and all 19,531 recorded notes of
"Balance", at all four levels, are explained by the same rules. The loudness without reverb is within 0.5 dB for most tenths of a second.

How the pieces work, as far as the game's eight use it:

- A segment (`.sgt`) has one tempo, chord, band and time signature. Its style (`.sty`) has patterns for the groove levels 1 to
  4, the game's mood (0 to 3) and one. At the end of a pattern the next is drawn among those of the level, the same one
  again included. A part of a pattern has 32 variations, drawn as well; only some ten parts have variations that differ.
- When a segment ends it starts again: the band is applied anew, and notes that sound go on.
- A note is an octave, a position in the chord, steps in the scale and an accidental. The octave counts from 1.
- A note may begin before its pattern's bar line, so the next pattern is drawn half a beat early.
- `AutoTransition` goes on until the next bar line that is more than about a second away, plays one bar of a pattern of the new
  level, and then the new piece from its start.
- Volume and velocity are squared (40 log10). Pan is the square root of a side's share, and at least -25 dB. An envelope falls
  through 96 dB; its attack is linear.
- The reverb's mix is a crossfade of equal power.

Ours has 64 voices for DirectMusic's 32, and 44100 Hz for its 22050.

## The order to build it in

Each step ends with something that runs and is compared. No step needs the next one.

1. *(done)* **`src/` passes** and has everything it needs: `port/blocked.tsv` empty, and `make portlink` content, so only what is
   replaced. No new files, only `src/`. *Test: `make match` as ever.*
2. *(done)* **`lle` without a window**: `FS`, `U`, `UM`, `GE`'s mathematics and models, `TS`, `TM`, `ES`. A program on the command line reads
   the archives. *Test: every member of every `.ssa` the same as `tools/ssa.py`'s; every `.cem` and `.sst` read to the
   end; the tests of `tests/lle` natively against what they print under Wine.*
3. *(done)* **The random maps** (`rmap`), as a program from settings and a seed to a map. Small (14 files), whole, full of
   floats and random numbers: the first proof of the arithmetic. *Test: `tests/rmap`, and the maps against the original's
   for some hundred seeds.*
4. *(done)* **The simulation without a picture**: `ee`, with a renderer that draws nothing. The game can't do without one: a
   map registers textures, a unit asks its model for frames. `GERasterizer`, `GEScreen`, `GESurface` and `GEMovie` have
   about a hundred functions to fill in; most return "fine", and a surface is memory. The sound likewise: 30
   functions that say yes. The server and the client talk within the process, or aren't there. *Test: the recordings. First `orders-fire`, the
   shortest (2,500 ticks); then `skirmish` for the computer player; then all. Then saved games: written natively and by the original on the same
   tick, compared section by section.*
5. *(done)* **The picture**: SDL3's window and input, the renderer. *Test: pictures beside the original's (`tools/run.py`), and the
   recordings again with drawing on: it must not change a hash.*
6. *(done)* **Sound, music, films, the menus**, the rest of the program's start and end. *Test: by hand, with
   the lists of docs/GAMECODE.md*: every menu, the editors, a scenario and the end of a game, by scripts in the sanitized
   build. Not tried: a film in a scenario, because the game has none, and a game with others, which needs a transport.
7. **Windows** *(done, but for a try on a real one)*, **then the browser** *(done, in Chromium)*. Windows is the same code with another compiler and is worth building from step 2 on. *Test:
   the recordings on both, compared with each other.* The browser has threads, too, as workers.
8. **The bugs** (docs/BUGS.md), after the tag that says "as the original" (`port-original`), each with a switch (below).
   *Thirteen of its first twenty are done; four come with the network, one is a rule for the settings, two turned out to be none.*

From step 2 on, clang and gcc both, with their sanitizers (`address`, `undefined`), in CI, where there's no game:
what the original gets away with, such as reading behind an array, isn't the same there.

## Comforts

The original has most of what one expects: orders in a queue, saved groups, the next idle citizen, rally points onto a resource, five at once
with shift, and of several selected buildings the one with the least to do trains the next unit. `port/Comforts.cpp` adds (`TD_LOOK=-comforts` leaves it out):

| what | how |
| --- | --- |
| Health bars for units that aren't selected | F6 goes through: only the selected, also the damaged ones, all. The settings keep it (`Health Bars`); at first it's the damaged ones |
| How many gather each resource, and how many citizens are idle | the numbers left of the pictures at the bottom; the idle in yellow, by the population |
| All idle citizens; all others that are idle and can move | Ctrl+Tab; Ctrl+`,` |
| All units of a class on the whole map | Ctrl and a double click. Without Ctrl it's those in sight, as before |
| One rally point for several buildings | selected together, all get it. In the original it's only the first |

In a browser Ctrl+Tab is the browser's own. Tab still goes through the idle citizens one by one.

None of it is the simulation's: selections and rally points go out as the original's messages, so others in a network game don't notice.

## Rules to choose

Three things that the original seems to have meant but never did change how every game plays. They are boxes in the setup of a random map, below
"Cheat Codes", and off until somebody ticks them. In a network game the host chooses for all, and everybody sees what is chosen.

| box | what it does | where |
| --- | --- | --- |
| 125 Ticks a Second | The simulation takes 125 steps a second where the slowest machine needs 2 ms a step or less, in place of 44. Movement and aim are finer, and it costs about three times as much of the processor. With slower machines it's fewer, as before | lle:10055099 |
| Weather | Rain comes and goes, snow where the ground is cold; a quarter of the storms are heavy. Up to three at once, a new one every two minutes or so for each, for 2 to 5 minutes. These numbers are ours: with the original's it would always rain in three places. It's only to be seen and heard, but for the breath of units, which shows in snow | ee:00524554 |
| Prices by Building | A technology's price goes by the building that researches it. In the game's table that means 8 entries that are free in their second building, and nothing else: five of farming in the better granary, the Sea King and its upgrade at the airport, and the wealthy citizen at the capitol. The zeros look like an oversight of who filled the table | ee:005bf6b3 |

They are bits of the difficulty (`kRules` in `src/ee/EEGameOptions.h`), as the computer players' rules are, so saved games and messages
have them without another format, and older saved games have none. The settings keep them as `Rules`. A recording for `play` chooses them with the
line `rules` and the sum of the bits. `tools/fixtest.py` tries prices and weather; the rate isn't to be seen there, as recordings have their own.

## Greater maps

A random map can be larger than Gigantic, which is 220 tiles a side: Enormous (320), Colossal (440) and Planetary (640,
over 8 times the area). They are sizes 6 to 8 of `Map Size` (`src/ee/EEGameOptions.cpp`), in the game's setup and the
editor's. The maps' scripts know six sizes, so for them these are Gigantic: as many players, and land and water in the same
proportions, but larger. The small map's picture of the units has more pixels there (`GetMiniMapWorldSize`).

The largest takes about 500 MB of memory, and 1 GB in a browser. Copies of version 10 and older can't join such a game.

## The Art of Conquest

`terrandomain --conquest` plays the expansion. It is unfinished: its data is there, what its program does otherwise mostly isn't
([ROADMAP.md](ROADMAP.md), phase 7).

- **One program is both games.** `IsConquest()` (`src/common/Edition.h`) says which it is, set before anything of the game runs.
  The sizes that grew, such as `kEpochCount`, are constants for VC6 and variables in the port. Classes that only the expansion
  has are in `src/aoc/`.
- **Two folders.** The expansion brings only what it adds or changes and takes the rest from Empire Earth's folder. It is found beside that one, as
  in the Gold Edition, or unpacked from GOG's installer. Its settings and saved games are its own. For `play` the expansion is GAME and
  `TD_BASE` is Empire Earth. Not in browsers yet.
- **What works**: random maps of all types, the five in space and two of ours with seas on the planets too ([RANDOMMAP.md](RANDOMMAP.md#planets-with-seas)), with the fifteenth epoch, and the 26 scenarios, which play and can be saved and loaded.
- **What is only kept**: fields of its saved games that nothing uses yet are called `mConquest` and the original's offset. They are read and written, so that
  nothing of a file is lost.
- **Space**: nothing that walks or sails enters it, and no way leads through it but for what flies there.
- **Spaceships** (`src/aoc/EEUCSpaceship.h`, `EEPMSpaceship.h`) derive from ships, as in the expansion, and find their way like them, at a height of their own. A space dock sends them out
  into the nearest space behind it. A space transport lands its passengers on the shore of another planet.
- **Aircraft** have four kinds of airport in place of two: airports, carriers, navy yards (seaplanes) and space carriers (space fighters). One that can't enter space stays over its planet:
  the next point on its way is moved back to the edge, and it circles to the side that is still over ground.
- **Planets** are the continents that touch each other without space between them (`EEAIContinentManager::FindPlanets`), worked out from the map, so they aren't in saved games.
- **The priest tower** is a building that does what priests do. Their functions are compiled a second time for it (`src/aoc/EEUCBuildingAsPriest.cpp`), as the expansion calls them with a
  class that isn't a priest's.
- **The civilizations' powers** (`src/aoc/Powers.h`) are bonuses in a category of their own, from `db\dbcivpowers.dat`. What several of them do is a technology, which has to stay out of what
  a later start researches: two new columns of `dbtechtree` say so. Three have orders of their own (`src/aoc/PowerMessages.h`): Fanaticism, the market, and Just In Time Manufacturing. Crusaders
  fight unless the order to attack says to convert.
- **Terrain is asked of the player's class** (`EEUnitClassUpgrade::CanEnter`), not of the class: Pathfinding lets units through woods and over cliffs.
- **The panel** has its orders (`EEUIFMGStatusButton::GiveConquestOrder`): Fanaticism, Just In Time Manufacturing on and off, where paratroopers gather, and the market, which buys in its
  first row and sells in its second, five lots at once with Shift. A crusader converts only by the button; a click on an enemy is an attack. What comes through a teleporter needs its
  power. The data also has orders to pack and unpack, but no button for them, so they are left out.
- **Carbon** (`EEWorld::mUsesCarbon`) is what Mars has for wood: another name, another picture and a look of the panel. Maps of Mars have it, and scenarios for which the editor says so.
  What a citizen carries would have no picture, as the original's points at an empty corner of its texture: ours is the panel's.
- **Keys**: S and W select space fighters and planetary fighters as A, B, D and F do other planes; Ctrl with M, U, Z, `/` and `\` markets, universities, hospitals, priest towers and missile
  bases. Ctrl+Tab and Ctrl+`,` are the expansion's own, too.
- **Three campaigns**, Roman, Pacific and Asian. A saved game of them doesn't open their scenarios for the player who loads it.
- **Names of textures** can have an extension in its data. Where a number is added, it goes before that.
- **Calamities** (`src/aoc/Calamities.h`) are nine kinds more. Several are orders rather than calamities: a special attack only makes the unit's next shot another one (flaming arrows,
  a pilum, a capital ship's weapon). Of those selected, the units that can do it do, and the others attack as usual. A unit halted by mind control or a logic bomb can still be attacked,
  which is why the reason is kept with it.
- **Paratroopers** (`src/aoc/Paratroopers.h`): an airport's plane is filled where it's made, drops all with one parachute, and leaves the map as nobody's. The radio man's comes from the
  map's edge. The airport's orders for these planes are a queue of their own, the fourth.
- **Its effects** are six kinds more (`src/aoc/EEE*.h`): energy walls, the cloaking capitol's rings, a flash, mining beams from the Nano Age on, air that leaks from ships, and what fighting
  leaves on the ground. The ends of leaking air are points of the models with a name that Empire Earth doesn't know (`kEffectPointNames`). A wall's energy, a building's fire and
  a citizen's beam are kept with the unit and end with it. The video settings' "Battlefield ambients" turns off marks, and blood with them. The market's ticker
  is shown while it is selected, and is the interface's: it isn't saved.
- **Texts of triggers** can name numbers (`EESMEffect::GetFilledText`): `/#OA` and the four digits of an object's ID is its property, `/#PA` and a condition's what its player has,
  `/#OC` and an object's how many units it means. No scenario that comes with the expansion uses them. What a player has includes how many may gather at one place (61).
- **Ships in space rock** when shots and beams hit them, for less than half a second (`RockShip` in `src/aoc/EEPMSpaceship.h`). A carrier that is destroyed takes its places for planes with it.
- **The missile base** (`EEUnitClass::LaunchMissile`) makes missiles that stay in it, five at most, and launches them one at a time at what it's told to attack, if the player sees that. They
  count as units of the player's until they hit. If the target dies, the missile goes on to where it was. The base's script knows no attack on the ground.
- **Each planet is its own battlefield** (`EEAIContinentManager::IsOnOtherPlanet`): nothing but ships, space turrets and planes that can fly through space attacks another one. Earthquakes
  stay on one, planes explore only their own, and airports face its middle. Maps without space offer no space docks, turrets, orbital stations or meteor storms, and maps of Mars no docks,
  navy yards, lighthouses or hurricanes.
- **Reloading** takes between 0.8 and 1.2 times as long as the unit's data says, by chance (`EEComplexUnit::StartReload`).
- **A selected priest tower** shows how far it reaches, as a circle on the ground.
- **Space docks** (`src/aoc/SpacePlaces.h`) stand half on a planet's edge, or with one tile or three on it at a corner, and turn towards space. Navy yards turn to the side with the most water.
- **Computer players** build docks, turrets, batteries and missile bases, keep carriers and batteries where they belong, and send fighters, corvettes and transports with troops to other planets
  (`src/aoc/EECPASGSpace.h`, `EECPSpaceDefense.h`, `EECPSpaceBuildings.cpp`). Where Empire Earth asks whether two places are on the same continent, for a citizen or a building site, the expansion asks
  whether they are joined (`EEAIContinentManager::AreJoined`): with Pathfinding cliffs don't part them. Three things differ from the original. Citizens work on farms until the farms are
  robotic, where the original stops them in the Space Age, six technologies too early for who starts in it. A building that has no place doesn't hold up what later
  epochs would build. And on a map of planets their coast is that of their own sea, not of the largest.
- **Computer players' powers** (`src/aoc/ComputerAttacks.h`): when one of their units gets a target, crusaders may convert it, archers burn a building, a capital ship uses its special shot, the units of
  Fanaticism use that, a cyber ninja or a commando goes for a building worth it, and a plane with paratroopers drops them there. Citizens who have to fight become soldiers with Bundeswehr. The original's
  computer players have no use for the market or Just In Time Manufacturing either.
- **Ways in space** are searched like those of ships: around others that stand, away from the edge of space, and with a small price for each turn, which the expansion's ships at sea pay, too
  (`src/ee/EEAIPathGoalModifiers.cpp`). Its short searches at sea take other ships for what they are; the original's look for those in space there.
- **The Teleporter** is a fortress whose units come out at any place its player sees. That takes power, by how many of them leave, and each player can have one (`src/ee/EEUCFortress.cpp`).
- **Robotic farms** take the place of the others around a granary once they're known, each turned to fit its place, and nobody works at them (`src/aoc/Farms.cpp`).
- **What isn't there yet**: the rest of what its unit scripts say.

`make conquesttest` plays random games, a battle in space (`config/ee/conquest/space.tsv`, whose outcome is checked), a game in which the computer players have to build docks, turrets and a carrier, one in which a computer player uses its powers (`port/ComputerChecks.h`), two games in which a player uses each power and casts each calamity (`port/PowerChecks.cpp`, `port/CalamityChecks.cpp`, checked, too) and every scenario without a picture. Each is saved half way, `tools/scn.py` has to know every byte of the file, and the
game loaded from it has to go on, twice the same. Then it goes through the menus in a hidden window that the processor draws, to each campaign, the editor's pages and the summary after
a game: every step has to lead somewhere else, and `build/replay/native/conquest/menus` has the pictures. Nothing compares them with the original yet: the hook is for Empire Earth's program.

## Fixes that can be switched

Once bugs are fixed, the port no longer does what the original does, and the recordings,
which are the only test of the whole, would be worth nothing. So every fix can be turned off, and with
all of them off the port stays the original, tick for tick.

- **One place**, `src/common/Fixes.def`, a line for each fix: its name, whether it changes the simulation, and the address in
  [BUGS.md](BUGS.md). The enumeration, the names for the command line and the list of defaults all come from it.
  `FIX(LargeUnitsWaitInAJam, sim, "ee:00548a3c")` for one. The name says what is right with the fix, not what was wrong.
- **In the code** a fix stands beside the original's line, as `fix` does already ([HOOK.md](HOOK.md)), but in the port only:
  `#ifdef PORT`, and in it `if (IsFixed(kFixLargeUnitsWaitInAJam))`, with the original's
  way in the `else`. `make match` never sees it. `IsFixed` reads one bit of a set that is filled before a game starts.
  One bug that is in several functions is one fix with one name.
- **All on for a player**, and there is nothing in the options: these are mistakes, not matters of taste. What people may want
  to choose, such as computer players that cheat, is a rule of the game and belongs to its settings (it's in the difficulty,
  [COMPUTERPLAYER.md](COMPUTERPLAYER.md#fair)).
  So are the [rules to choose](#rules-to-choose).
- **All off for a recording of the original.** `play` has none and `terrandomain` has all, but for `TD_FIX` in the environment, which takes `all`,
  `none`, or names with `+` and `-` before them. `none,+LargeUnitsWaitInAJam` tries one alone, which also tells which of them a difference comes from.
- **The two kinds.** Those that don't change the simulation (a sound, a form, a saved game that isn't lost) are each
  machine's own. Those that do are part of a game, like its seed: set when it starts and never changed while it
  runs. In a network game all need the same ones: a mark of those in force (`GetSimulationMark`) is part of the version that the menu shows
  and that a host compares, as the original does, and who has another can't join and is told both. `kSimulationVersion` in it goes up with any
  other change of the simulation. BUGS.md's last column says which kind a fix is.
- **A crash's fix counts as one that changes the simulation**, though no recording can show it: the original has no ticks after
  the crash. But a machine without it would be out of the game where the others go on. One that only looks whether a pointer is there, and that
  no recording was found for, has no switch; `kSimulationVersion` goes up with it. So it is with any other fix that no recording
  shows: with all switches off the 28 recordings still go as the original does.
- **The two fixes that the hook needs** (ee:00540bed, lle:10057f9d) have no switch: without them it doesn't run under Wine.
- **A saved game** has no list of fixes: it goes on with those of who loads it, so a player's with all of them, a recording's with none.
- **What isn't a fix** has no switch: limits that are lifted (the size of the window, more units), and what the platform asks for.

**The test of a fix** is a recording that shows the bug, in `tests/fixes/` under the fix's name: `make fixtest` plays it natively. (`tools/fixtest.py` with `TD_WINDOWS=1` or `TD_WEB_BUILD=1` does it on the others; WebAssembly can read address 0, so there only the fix is tested, not the crash.) With `none` it has to go as the original does, with only this
fix it has to differ, for the first time where the bug shows, or go on where the original crashed; and all other recordings that don't meet
the bug have to stay the same. Recordings with `all` have no original to compare with. Their hashes are ours, made anew with each fix, and
tell only whether two machines, compilers or versions agree.

What only a network game meets is tried with one of several copies, natively (`TOGETHER` in `tools/fixtest.py`). What shows in a
single function of `lle` is tried with that function's own test, which has to differ from the original with the fix (`FUNCTIONS`).

The switches can go some day, when nobody compares with the original any more. Until then each costs one test of a bit.

## Decided

On 2026-12-28, all as recommended.

| | decided | because |
| --- | --- | --- |
| How floats are computed | clang, SSE2, `-ffp-eval-method=double`, and `double` where VC6 kept a value in a register | The only one of the ways that's the same on x86-64, ARM and WebAssembly. gcc has no such flag there; it is a compiler for finding mistakes, not for the game, until the simulation's types say `double` themselves |
| Which compiler makes the game | clang, on Windows too (`clang-cl` or MinGW's libraries) | follows from the row above |
| The library's containers | the compiler's, with our algorithms from `src/dinkum/algorithm` | `src/dinkum` as a whole defines what the compiler's own headers define too, and doesn't compile beside them; and nothing depends on it but the order in `sort` |
| Where the recordings are run | on a machine with the game, before each merge, as now; the hashes stay there | the simulation reads the game's tables, models and maps, so CI can't run it, with hashes or without. CI has the tests of the functions, whose inputs are made up |
| 32 or 64 bits first | 64 at once | 32 would give the player's column of the hash for nothing, but the types are ready, and it would have to be done twice |
| Text | UTF-8 inside, the game's files read as the code page that the language of the installation has | `mbs` functions go by the system's locale, which is another on every machine. It touches the interface and names, not the simulation |
| Films | FFmpeg's libraries, optional | they read Bink; the game can be played without the introduction |
| Music | a player and synthesizer of our own | nothing free plays segments, and recordings couldn't follow the mood. The instruments are the game's, but for General MIDI's ([RUNNING.md](RUNNING.md), "The port") |
| Threads | the original's, in browsers as workers (2026-12-31; before: physics and drawing in turn on one thread) | they work as they are on all three platforms, on GitHub Pages too, and nothing has to be rewritten |
| `src/` or a copy | the same `src/` for VC6 and the port, with `#ifdef PORT` where they part | what matches stays what is ported. Files that go as a whole (`src/dx7`, `src/tcp`, `src/mss`, `IS*`, `SECD`, `SEConductor`) are left out of the build, not changed |
