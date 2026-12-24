# Layout: the game as shipped

What the install holds, from looking at the player's own files in `orig/`.
None of them is in the repository.

## The release

GOG's Empire Earth Gold Edition, installer 2.0.0.3466 ("ddraw fix", build
75874). `orig/ee` is Empire Earth, `orig/aoc` The Art of Conquest;
`game.sha1` has every file but GOG's `ddraw.dll`. The older 2.0.0.2974
(25522) installer has the same game files; the `gog_v3` (78415) one has
different executables and renderers and doesn't match.

## The binaries

| file | module | what |
| --- | --- | --- |
| `Empire Earth.exe` | `ee` | the game: 4.3 MB of code, RTTI on (about 1900 class names), 110 source paths in its strings |
| `Low-Level Engine.dll` | `lle` | graphics, UI, files, network, sound, threads, utilities; 4432 exports, nearly all mangled C++ |
| `DX7HRDisplay.dll`, `DX7HRTnLDisplay.dll` | `dx7`, `dx7tnl` | the renderers, on DirectDraw and Direct3D 7 |
| `Default.dll` | `rmap` | the random map generator, a plug-in |
| `TCP Protocol.dll`, `Miles Sound System Mixer.dll` | `tcp`, `mss` | the network and sound plug-ins |
| `Language.dll` | | resources only: the game's strings |
| `sxlrt233.dll` | | Dinkumware's C++ library 2.33 (third-party) |
| `Mss32.dll`, `redist/`, `binkw32.dll` | | Miles Sound System and Bink (third-party) |
| `ddraw.dll` | | GOG's DirectDraw wrapper (2024, third-party) |
| `rmvparse.exe` | | a tool for the random map scripts |

The sources' paths name the developers' tree: the game (`Empire Earth\`,
with directories such as `Units`, `Calamities`, `Physics Thread`, `Graphics
Thread`), the RTS engine (`RTS Engine\`) and the low-level engine
(`Low-Level Engine\`). The class prefixes follow it: `EE`, `RTS`, and `GE`,
`UI`, `FS`, `NE`, `SE`, `TS`, `U`, `ES` for the engine's parts.

Compiler: Visual C++ 6. The Rich headers of `lle` and of the expansion's
executable say 12.00.8168 for C++, the release build; the other DLLs of
`orig/ee` say 12.00.8797 (service pack 5). `Empire Earth.exe` has no Rich
header: GOG's build of it was rewritten in 2017, so it stays to be settled
from code.

`.cms_t` and `.cms_d` in the executables are what SecuROM left. The game's
code in `.text` doesn't branch into them.

Libraries inside: zlib 1.1.3, libpng and libjpeg 6b in `ee`; libjpeg and
PKWARE's Data Compression Library in `lle`.

## The data

`Data/data.ssa` (163 MB) and the campaigns are archives (magic `rass`: a
count, then each member's name, offsets and size). `Data/Movies` is Bink,
`Data/Music` DirectMusic (segments, styles, DLS). `Random Map Scripts` are
text (`.rmv`).
