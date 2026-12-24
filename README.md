# TerranDomain

A port of Stainless Steel Studios' *Empire Earth* (Windows, 2001), built
from a decompilation of its executable and engine. The goal is a modern
native game for Linux and Windows (x86-64 first), with working modern
multiplayer in place of the WON servers, and the old bugs fixed.

**You need your own copy of the game** (GOG: Empire Earth Gold Edition).
None of the game's code or data is in this repository, and none ever will
be: the port reads the player's own install.

Status: phase 1, the map of the executable. Nothing plays yet.
docs/ROADMAP.md has the plan.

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
