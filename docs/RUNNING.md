# Running the original

The later hook DLL and replay harness need the original game running, on
Linux under Wine, without a window (or a sound) on the desktop.
`tools/run.py` does that:

```
tools/run.py start            # Xvfb, the Wine prefix, the registry, the game; returns once its menu is up
tools/run.py shot [FILE]      # a screenshot (default build/run/shot.png)
tools/run.py click 512 268    # a click at a pixel of the screenshot; `move X Y`, `key Return`, `type TEXT`
tools/run.py start --hook     # the same with our functions in it (docs/HOOK.md)
tools/run.py stop             # the game, the prefix's Wine processes, the Xvfb
```

**To play it yourself**, `make play` (`tools/run.py play`): in a window on your
desktop, heard, with our functions in it, until you quit in the game.
`--original` leaves ours out, `--size 1920x1080` makes the window larger than
the menus' 1024x768 (they stay in its corner), `--movies` keeps the intro. It
sets a resolution and 32 bits the first time only: from then on the settings
are the player's.

It needs Wine, `Xvfb`, `xdotool` and ImageMagick's `import`. On Arch:
`pacman -S wine xorg-server-xvfb xdotool imagemagick`. Tried with Wine
Staging 11.23 (a 32-bit build). A start takes half a minute to a minute.

`build/run/` holds copies of the player's files (clones where the file
system can), and the game writes only there. The prefix is
`~/.local/share/terrandomain/wine-game`, or `$TD_WINEPREFIX`. With
`TD_RUN=NAME`, every command works on an instance of its own: `build/run-NAME/`
and the prefix's path with `-NAME` after it. Instances run side by side;
within one prefix the game refuses a second copy of itself (a named mutex,
ee:0053883f).
Each has a private network with only a loopback device (`unshare`, `nsenter`, `ip`), as two
games would want the same port and the second crash ([BUGS.md](BUGS.md)).
Copies that are to play together: [REPLAY.md](REPLAY.md), "Several copies".

## A skirmish, scripted

At 1024x768, from the main menu:

```
tools/run.py click 512 268          # Single Player
tools/run.py click 745 145          # Play Random Map
tools/run.py click 640 730          # Start Game; about 5 s on the default settings
tools/run.py click --sync 341 433   # a click on the map
tools/run.py key F10                # the game's menu
```

Leave a second or two between the clicks for the next screen. Right clicks
are `--button 3`. In the save screen, click the name field before typing.

**Function keys go by keycode.** By name (`F10`), xdotool presses Alt with them, by Xvfb's
keyboard map, and Wine then sometimes doesn't hand the key to DirectInput: 22 to 24 of 30
presses arrived, with the original and the hook alike, and all 30 by keycode. `run.py key F10`
sends the keycode. The same with others (`shift+F4`), and with the keypad's + - * and /: with Alt held the
game never took + and - for its speed's keys.

To start in a saved game without the menus, see the switches below:
`tools/run.py start 'loadgame "name.ees"'`.

**The cursor.** The game reads the mouse through DirectInput as motion. It
moves its cursor by `motion * (width / 640 * sensitivity + 1/16) * 4 / least`,
where `least` is the smallest motion it has seen so far, from 100 down
(ee:00510e5d; `width` is that of the area the cursor may be in, 640 is measured,
the rest is the code). `run.py` sets the sensitivity that makes the factor 1 at
the scenario editor's 800x600 and 1.21 at 1024x768: with less than 1 the cursor
wouldn't reach the edges, where Wine stops the pointer. It makes a 1-pixel
motion first, takes both the pointer and the cursor into a corner, and allows
for the factor. From then on a pixel of the screenshot is a pixel for `move`. It
does that again when the resolution has changed. The game puts its cursor in the
middle when a game starts or loads, so the first `move` or `click` after that
needs `--sync`. `drag X Y X2 Y2` holds a button on the way. While the game draws
a selection's rectangle, the cursor may only be in the view, so it's slower and
stays behind; `run.py` finds it again before the next move. Edge scrolling is set to its slowest, so that this hardly moves the
map; the arrow keys and the minimap still work.

## The port

The [releases](https://github.com/Doridian/TerranDomain/releases) have packages for Linux, Windows and macOS; the README in them says how to
start them ([PORT.md](PORT.md#packages)). From the sources:

```
make terrandomain                          # build it and start it with orig/ee
build/port/make/terrandomain --game DIR    # by hand; without --game, $TD_GAME, or it looks for the game and asks
```

| | |
| --- | --- |
| `--game DIR` | the game's folder; or GOG's installer (`setup_empire_earth_gold_….exe`), which is unpacked once, into `installed/` of the own folder, without running it |
| `--own DIR` | where saved games, settings and logs go; default `~/.local/share/terrandomain/game`. Nothing is written into the game's folder |
| `--size WxH`, `--fullscreen` | the window's size, which the picture has, too, and follows when it changes |
| `TD_LOOK` | in the environment: `original` for the original's picture (its resolution from the settings, 4:3, units that move with the ticks), `-fill`, `-smooth`, `-edges`, `-sharp`, `-far`, `-shadows`, `-waves` or `-light` for one part of that ([PORT.md](PORT.md#the-look)) |
| `--no-films` | starts without the introduction. Escape, the space bar or a click skips one film |
| `--join CODE` | joins the game with this code, or at this address |
| `--server ADDRESS` | another server for games over the internet than the public one |
| `--script FILE`, `--hidden` | clicks, keys and pictures from a file, for tests (`port/picture/Window.h` has the lines); with a window that isn't shown, and no sound |
| `TD_FIX` | in the environment: which of the original's bugs are fixed (`src/common/Fixes.def`), `all` if it isn't set; `none` plays as the original does, `-NAME` leaves one out ([PORT.md](PORT.md#fixes-that-can-be-switched)) |
| other switches | the original's, below |

For Windows: `make port WINDOWS=1` ([PORT.md](PORT.md), "For Windows"). `build/port/windows/` then has `terrandomain.exe` and its
DLLs. Put them into a folder of their own and start it with `--game`, or in the game's folder without. Its own folder is
`%LOCALAPPDATA%\TerranDomain\game`.

### With others on a network

"Multiplayer" in the main menu, on computers of one network, or of a VPN:

- **Hosting**: "Host Network Game", a name for the game, "Host". The setup waits for the others; the game starts once all are ready.
- **Joining**: "Join Network Game" lists the games of the network. "Join By IP Address" takes the host's address, for when the list stays
  empty (a VPN without broadcasts); the host finds it by "Show my IP address".

The host's computer has to let UDP port 33334 in; the others need nothing. Everybody needs the same version of TerranDomain and another
player name; the first one is `Player` and a number. It doesn't play with the original game.

### Over the internet

"Multiplayer", "Play on Internet", in the program or in a browser, which can play with each other:

- **Hosting**: the list's first line, `< Host a game >`. The setup's chat then shows the game's code. The game is also in everybody's list,
  by the name under "Host Network Game", until it starts.
- **Joining**: a game of the list, or a code under "Join By IP Address", or `terrandomain --join CODE`. For a browser the code can be part of a
  link: `https://doridian.github.io/TerranDomain/?join=CODE`.

No port has to be opened. The games are found by a server at `netplay.doridian.net`, which the port asks only for these games. The players'
programs then try to reach each other directly and so see each other's addresses; where that fails, and always for browsers, the game goes
through the server ([NETWORK.md](NETWORK.md#over-the-internet)). Use `--server ADDRESS` for a server of your own (`make server`).

### In a browser

`make port WEB=1` ([PORT.md](PORT.md), "For browsers"), then any web server on this machine for `build/port/web/site/`:

```
python3 -m http.server -d build/port/web/site 8000 --bind 127.0.0.1    # and open http://127.0.0.1:8000/
```

The page asks for GOG's installer, which it unpacks, or the game's folder, and puts the files, about 400 MB, into the browser's
storage. They aren't sent anywhere. Settings and saved games are kept there, too, for this address only: another port or name is another page to the browser. Its
button for removing the game's files leaves the saved games. From another machine it has to be https. A switch
goes into the address: `?argument=--no-films`.

`settings.txt` in the own folder has what the original keeps in the registry.

**The music** needs one more file to be complete. A few of its channels (drums, a harp, a choir) are for General MIDI's
instruments, which came with Windows (`gm.dls`, in `System32\drivers`) and not with the game. The port takes the file in
`TD_GENERAL_MIDI` (a `.dls` or a `.sf2`), else Windows' own, else a SoundFont where Linux distributions put one
(`port/music/GeneralMidi.cpp` has the list; Fluid R3 is a free one). Without any, those channels are silent and the rest plays.

Closing the window during the introduction does nothing, as in the original ([BUGS.md](BUGS.md), "The interface").

## The registry

The game needs no value to be there. Its options object reads each one at
start-up (ee:00527b5a) and creates the ones it misses with their defaults, all
under `HKCU\Software\SSSI\Empire Earth` and its subkey `Game Options`, through
`URegistry` (lle:1007ec4a and on). `run.py` sets these on every start and
leaves the others as the game last saved them:

| value | set to | why |
| --- | --- | --- |
| `Installed From Volume`, `Installed From Directory` | the run directory | else a checkout's path stays in a shared prefix; the default is the current directory's volume and path |
| `Rasterizer Name` | `Direct3D` | `DX7HRDisplay.dll`, the game's default. `--tnl`: `Direct3D Hardware TnL`, `DX7HRTnLDisplay.dll`, which GOG sets. Both work |
| `Game Window Width`, `Game Window Height` | 1024, 768 | the menus' size, which is fixed (ee:00538b41). The default is 800x600 |
| `Game Bit Depth`, `Texture Bit Depth` | 32 | default 16 |
| `Wait for VSync` | 0 | |
| `Mouse Sensitivity`, `Side Scroll Speed` | 15, 0 | see above; whole percents |

GOG's installer script sets the same key's install path, renderer, 32 bits,
1920x1080, `Take JPG Screenshots` and `UseCandidateWindow`, plus keys the
expansion reads. Others worth knowing, all in the same place: `Number Of
AutoSaves` (10), `AutoSave In Milliseconds` (600000), `Music Enabled`, `Debug
OOS Handling` (1), and the skirmish's settings in `Game Options`, among them
`Map Type`, `Map Size`, `Game Speed` and `Reveal Map`.

**No CD key is needed** for the menus or a single-player game: none is in the
prefix. `HKLM\Software\Sierra\CDKeys` is read only by the WON code (ee:00410707,
004107aa, 004c91a3, 007512d0), when signing in to the servers that are gone.
GOG's script writes keys there; `run.py` doesn't.

## Switches

`WinMain` (ee:00535ca7) hands its command line to ee:00522a36 once the engine
is up. It splits it at every `-` and `/`, and each switch at every `"`:

| switch | what |
| --- | --- |
| `loadgame "name.ees"` | loads `Data/Saved Games/name.ees` and goes straight into it. Tried |
| `hostgame "a" "b"` | hosts a multiplayer game with these two strings (ee:005227e4) |
| `joinbyip "a" "b"` | joins one (ee:0052290d) |
| `update_saved_games` | loads all saved games and scenarios, saves them again as `UPDATED` and their name, and ends the game; logs to `saved game conversion.log` (ee:005221dc). It deletes each old file even when that failed. Tried: the original converts a game, and so does the hook. It's a good check of loading and saving: the two results differ only in the date and time. For the hook it needs the `fix` in `FUN_00540bed` ([BUGS.md](BUGS.md)): without it the game reads memory that is empty on its own, but isn't with the hook's DLL loaded, and crashes, also with none of our functions on |

`hostgame` and `joinbyip` end at the lobby of the servers that are gone, in the original too (`hostgame` compared). Because of the splitting, a name can't
contain `-` or `/`, and the quotes must arrive as they are: Wine escapes them in
an argument, so `run.py` starts the game from a batch file when there are
switches. There is no switch for a window, a debug mode, a seed or a recording.

## Movies, window, sound

- **Intro movies.** ee:00538867 plays three from `Data/Movies` and passes over
  any it doesn't find, so `run.py` leaves that directory out. With `--movies`
  they play, for about two minutes; Escape, space or a mouse button ends one
  (from the code).
- **Window mode.** None that a setting can choose: the full-screen flag
  is set to 1 beside the settings (ee:0052823c), with no value read for it. In
  Wine's desktop that's a window of the desktop's size.
- **Music.** The untouched original crashes under Wine after some minutes, as a later
  piece of music starts: `SEConductor::EventHandler` (lle:10057f9d) frees a message that it
  has freed already. It asks DirectMusic for a message, and frees what its pointer shows
  unless the call failed or the pointer is 0. When there is no message, the call succeeds
  all the same (`S_FALSE`), and Wine 11.23 leaves the pointer alone, so it's still the last
  message. Freeing that takes one reference too many from the performance, Wine deletes the
  performance, and `SEConductor::Play` calls it: a jump to anywhere, so the crashes looked
  different each time.
  The hook has a `fix` for it, which **isn't part of the original's code**: the pointer is 0
  before each call. Seen with pieces shortened to 45 seconds and Wine's trace: without the
  fix, two of two runs were lost after 3 and 4 pieces, 141 and 184 seconds in, with a message
  freed twice; with it, three of three went through all their 600 seconds and 13 pieces, no
  message freed twice, though the call came back empty 7, 4 and 4 times.
  For the untouched original, `Music Enabled` 0 is a way round it, but not always: with a
  campaign's second scenario, some three minutes in, 4 of 4 runs were lost, 2 of them with that
  value (one had its stack in `SEConductor::Play` again; why there is music at all isn't known).
  To compare with the original on longer ways, use the hook with only the fix:
  `--hook --hooks-off '* !lle:10057f9d'`.
- **Sound.** Without a sound device the game quits just after its first
  mode change ([BUGS.md](BUGS.md) says where). So by default it gets one that swallows
  everything: Wine's ALSA driver on a configuration with only the `null` device.
  `--sound` uses the system's.

## Wine

- **DirectDraw.** Wine's own works. GOG's `ddraw.dll` is DDrawCompat, which
  hooks Windows' display driver interface; under Wine it aborts as it loads
  (exception c0000409, `--gog-ddraw`). So `run.py` overrides it with Wine's.
- **Address space.** Xvfb renders with llvmpipe, inside the game's 2 GB in a
  32-bit Wine. Its threads, one per core, use up what the game leaves (it maps
  `data.ssa` twice, 156 MB each): on 32 cores the main menu ended in
  `GL_OUT_OF_MEMORY` and a crash. `run.py` sets `LP_NUM_THREADS=4`, which leaves
  about 400 MB in one piece.
  A campaign's scenario seems to need more than that: the untouched original
  crashes within seconds of its start (a write to address 0 in one of the
  system's libraries). On one walk through the menus into a scenario it was 8 of 8
  runs, 4 of them the original alone, all at the same place; with
  `LP_NUM_THREADS=1` none of 8. So play scenarios with that.
  It isn't enough for the first scenario of the learning campaign: that ends the same way with 1,
  with the original alone as with the hook (one run each).
- **A Wine desktop.** Xvfb has no window manager, and DirectInput needs the
  game in the foreground; in `explorer /desktop=...` Wine sees to that.
- **DEP.** No section of GOG's `Empire Earth.exe` is marked executable. It runs
  because the image doesn't ask for DEP either (no `NX_COMPAT`). A loader of ours
  must keep DEP off for the process.
- **Slow starts.** Here Wine's services wait 10 s each for three drivers
  (`MountMgr`, `nsiproxy`, `NDIS`) that don't answer, whenever a session starts.
  `run.py` uses one session for the registry and the game.

## What the game writes

All relative to the directory it starts in:

- `Data/Saved Games/*.ees` (also the autosaves and quick saves),
  `Data/Scenarios/`, `Users/<player>/Civilizations/`.
- `0_Error.log`, `1_Error.log`...: the engine's log (`ESBeginRecording`,
  lle:1001bf13). Empty in every run so far.
- `OOS <date>.log`: the state dump when multiplayer goes out of step
  (ee:00545ebf), with the units' state and the random generator's seed.

**Debug output** goes to `OutputDebugString` through `ESDebugOut`
(lle:1001bfee). `start --debug +debugstr` has it in `build/run/wine.log`, with
Wine's other messages. A `Filter.txt` in the game's directory filters it by
substring, one a line (lle:1001c11a). A first line of `-` (the
default) shows all but those, `+` only those; `;` starts a comment line.
With `--debug err+all` a crash is reported there too; Wine's crash dialog is off.

## For the replay harness

- **The random generator** is `URandom` (lle:100020cc): `seed = (seed *
  0x343fd + 0x269ec3) % 2^31`, seed 1 if given 0.
- **A game's seed.** The start button's handler (ee:005c9b91) calls
  `srand(TMGetTime())` and sends one `rand()` to every player in
  `EEMStartLoading`, at +0x14. Its handler (ee:004bee57) stores it in the
  physics and the interface thread's objects. So a skirmish has one of 32768
  seeds, and nothing outside sets it, but this one value is the place to fix it.
  The multiplayer staging does the same (ee:0067e1d6). `loadgame` sends the time
  itself (ee:00521f94), but the saved game's own seed replaces it (`EEWorld::FUN_0052e7c8`).
- **`NERecordPlayback`** (lle) sits between the network and the game's message
  handling, in the client (+0xb4) and the server (+0x16c), both reachable through
  the exported `GetRecordPlayback`. Its modes are 1 pass, 2 record and 3 playback
  (+0x28). Recording to a file writes the start time, then for each message its
  time, its size and its bytes. Playback runs a thread that delivers them on
  their recorded times, with an exported switch between slow and normal. The
  variants that take a name and not an `FSFileSpec` say they aren't
  implemented.
- **The game never turns it on.** `ee` imports none of its functions. The option
  `Record Game` only travels between the settings, the setup screen and the
  other players (its flag is read by ee:005cef89 alone). What's left in `ee` are
  two messages acted on only during playback, `EEMRecordFrames` (ee:004bb007)
  and `EEMZoomInfo` (ee:004bfde4), so the developers did replay games
  with it. Turning it on takes a hook that calls the exported `RecordMode` and
  `PlaybackMode` with an `FSFileSpec`.
