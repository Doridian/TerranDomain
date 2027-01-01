TerranDomain
============

TerranDomain is a port of Empire Earth (Stainless Steel Studios, 2001), built
from the game's decompilation: https://github.com/Doridian/TerranDomain

Nothing of the game is in this package. You need your own copy, installed:
GOG's Empire Earth Gold Edition (version 2.0). It is only read, never changed.
The expansion, The Art of Conquest, isn't ported yet.

Starting it
-----------

Start terrandomain.exe on Windows, the app on macOS, the AppImage on Linux. The
first time, it asks for the folder where Empire Earth is installed, the one
that has "Empire Earth.exe", and remembers it. On Linux and macOS, GOG's
installer can be unpacked with innoextract.

From a terminal:

  terrandomain --game FOLDER
  terrandomain --fullscreen
  terrandomain --size 1920x1080
  terrandomain --join CODE          a game over the internet, by its code

Files
-----

Settings, saved games and logs are in

  Windows  %LOCALAPPDATA%\TerranDomain\game
  Linux    ~/.local/share/terrandomain/game
  macOS    ~/.local/share/terrandomain/game

macOS: the app is signed ad hoc, not notarized. If it is refused the first
time, allow it in System Settings, Privacy & Security.

Licenses
--------

TerranDomain is free software under the GNU Affero General Public License,
version 3 or later (LICENSE). NOTICES.md says what it is adapted from, and
licenses.txt has the licenses of the libraries in it. Empire Earth is its
owners'. This project isn't connected with them.
