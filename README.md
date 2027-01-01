# TerranDomain

A port of Stainless Steel Studios' *Empire Earth* (Windows, 2001), built
from a decompilation of its executable and engine. The goal is a modern
native game for Linux and Windows (x86-64 first), with working modern
multiplayer in place of the WON servers, and the old bugs fixed.

**You need your own copy of the game** (GOG: Empire Earth Gold Edition).
None of the game's files are in this repository: the port reads the player's own
install.

Status: the decompilation is complete (2026-12-27). All of the developers' code
is written again in C++, the original's bugs included: the game, its engine and
its plug-ins. 17,900 of the functions compile to the original's bytes. The other
1,050 are tested against the original's with the same inputs, but for one that
was only read. Whole games, campaigns and network games were played with both, and
no difference was found that is a mistake of ours. The online lobby is left out
on purpose, as its servers are gone.

The port plays: skirmishes, campaigns, scenarios and games with others, over a
network or the internet, with the picture as large and as wide as the window.
docs/ROADMAP.md has the plan, and docs/PORT.md how the port is made.

## Playing it

- **In a browser**: <https://doridian.github.io/TerranDomain/>, which puts the
  game into the browser from GOG's installer or from your own folder.
- **On Linux, Windows or macOS**: a package of the
  [releases](https://github.com/Doridian/TerranDomain/releases). It asks for
  GOG's installer, which it unpacks by itself, or for the folder where the game is installed.

docs/RUNNING.md, "The port", has the options and how to play with others.

## The original with our code in it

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
touched. Multiplayer is only tested
between copies on one machine (`make netgame`). If something is wrong, see whether the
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
