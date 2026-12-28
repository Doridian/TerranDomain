# TerranDomain

A port of Stainless Steel Studios' *Empire Earth* (Windows, 2001), built
from a decompilation of its executable and engine. The goal is a modern
native game for Linux and Windows (x86-64 first), with working modern
multiplayer in place of the WON servers, and the old bugs fixed.

**You need your own copy of the game** (GOG: Empire Earth Gold Edition).
None of the game's code or data is in this repository, and none ever will
be: the port reads the player's own install.

Status: decompiling, and nearly done. 99 % of the developers' code (by size,
2026-12-27) is written again in C++: the game, its engine and its plug-ins.
That doesn't count the online lobby, which is left out on purpose, as its
servers are gone. There is no native port yet, but the original game already
plays with our code in the place of its own functions, under Wine on Linux.
docs/ROADMAP.md has the plan, and docs/PORT.md the way to the port.

## Playing it

Once, on Linux, with Wine and [uv](https://docs.astral.sh/uv/) installed:

```
make setup                       # the tools' venv
make import                      # GOG's installer from empire_earth_gold_edition/ into orig/, every file checked
tools/get_vc6.sh DISC.iso        # the compiler, from your own Visual C++ 6 disc
make analyze-all                 # the maps of the originals (build/map/), needs Ghidra 11.4+
```

Then:

```
make play                        # builds what has changed, and starts the game in a window with our code in it
tools/run.py play --original     # the untouched original, to compare
tools/run.py play --size 1920x1080      # a larger window, for larger resolutions (Game Settings)
```

Quit in the game's menu as usual. Settings and saved games stay in
`build/run-play/` and a Wine prefix of its own; your installed game isn't
touched. Multiplayer isn't tested. If something is wrong, see whether the
original does it too (docs/BUGS.md lists its bugs); `hook.log` and `wine.log`
in `build/run-play/` say more about a crash.

## Working on it

```
make setup     # once: the pre-commit hook and the tools' venv
make import    # GOG's installer from empire_earth_gold_edition/ into orig/, every file checked
make import GAME=/path/to/setup.exe     # or from elsewhere
make analyze-all   # the Ghidra project (ghidra/) and the maps (build/map/), needs Ghidra 11.4+
make selftest  # what CI runs: nothing of the game tracked, config/ well-formed
```

CLAUDE.md has the rules, docs/LAYOUT.md what the game is made of.

Empire Earth is a trademark of its owners. This project isn't affiliated
with or endorsed by them.
