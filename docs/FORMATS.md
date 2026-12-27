# Formats

The game's file formats, each from the code that reads it. Tools that read
and write them live in `tools/`. Their output, which is the game's data,
goes in ignored directories (`dump/`, `build/`), never in the repository
(CLAUDE.md, "Nothing of the game").

Addresses are `module:address` (`config/modules.tsv`). So far: the `.ssa`
archives, their compression, where the game looks for a file, a survey of
what the archives hold, the `.dat` tables of the database, textures, models
and scenarios.

## The `.ssa` archives

`Data/data.ssa` and `Data/Campaigns/*.ssa`: 6 in Empire Earth, 5 in The Art
of Conquest. `lle`'s exported class `FSArchive` reads and writes them.
`tools/ssa.py` lists, extracts and rebuilds them. `make ssa-check` accounts
for every byte of all 11 and rebuilds each one byte for byte, compression
included. `make ssa-extract` puts the members in `dump/ssa/`.

Integers are little-endian. A string is a u32 length, which counts the
terminating zero, then that many bytes (`UString::Save`, lle:100803ee;
`UWideString::Save`, lle:100814b1, a multibyte string despite its name).

| part | what | read by |
| --- | --- | --- |
| header | `rass`, u32 1, u32 0; anything else is refused | `ReadHeader`, lle:1001f14f |
| directory | u32: the size of its entries in bytes, then the entries | `ReadFAT`, lle:1001ef2e |
| tags | u32: how many, then a name and a value each, both strings | `ReadTags`, lle:1001f1f7 |
| members | their bytes, one after another in directory order, up to the end of the file | `ReadFATFile`, lle:1001f081 |

The 1 and 0 are presumably a version. Each directory entry:

| field | type | |
| --- | --- | --- |
| name | string | relative to `Data\`, with backslashes, lower case |
| start | u32 | the member's first byte, from the start of the file |
| end | u32 | its last byte, inclusive: start + length - 1, or start if it's empty (`SetFATFileOffsets`, lle:1001f2e0) |
| length | u32 | its bytes in the archive |

`mStart`, `mEnd` and `mLength` are the original's names for the three, from
the assertions in `FSArchive::Create` (lle:1001e627). Reading a member uses
the start and the length only. The directory and the tags are both kept in
a `std::map`, so they are written sorted by name (`strcmp`), and names are
unique. `BuildFAT` (lle:1001e10c) makes the names lower case, and
`FindFile` (lle:1001ec77) does the same to the name it looks for.

### Tags

`data.ssa` has one, `Timestamp`: a decimal number. The game adds it to a
sum of the bytes of its loose `.dat`, `.tai`, `.cem` and other files
(ee:534814, ee:538257; kept at ee:919868), which looks like the check that
players' data agree.

A campaign has `AuthorEmail`, `AuthorName`, `BackgroundImage`,
`CampaignDescription`, `CampaignName`, `CampaignPassword` and
`RequiredCivName` (ee:00672f9f, 00673ca2). The password is encrypted by the
engine's `UEEncryptUString`; `RequiredCivName` is a space where any
civilization will do.

### Compression

A member is compressed when it is longer than 12 bytes and starts with
`PK01`; nothing in the directory says so (`GetIsCompressed`, lle:100613e3).

| field | type | |
| --- | --- | --- |
| magic | 4 bytes | `PK01` |
| size | u32 | the member's size once decompressed |
| | u32 | 0 when written (`Compress`, lle:10061214), not read |
| stream | | PKWARE Data Compression Library: `implode` lle:10082a30, `explode` lle:10083510 |

Every stream in the game is binary (type 0) with a 4096-byte window. The
type is fixed in `Compress`; the window is an argument of `Create`.

`FSMemoryFile::Compress` (lle:1002313f) leaves a member as it is when it's
12 bytes or shorter, or when compressing it, with the 12-byte header, would
make it larger. That rule alone decides which members are compressed in all
11 archives, so an extracted tree doesn't need to record it. A file that
itself starts with `PK01` can't be stored: `Compress` returns an error.

`tools/dcl.c` is our own reader and writer. The format leaves the
compressor free to choose, so `dcl_implode` follows the original's choices:

- Input comes in blocks of 4096 bytes. 516 bytes of each block, the longest
  copy, wait for the next one, except at the end.
- Of the earlier copies it takes the longest, and the nearest of those as
  long. A copy of 2 bytes has to be within 256.
- For a copy shorter than 8 it also looks one byte on. If the copy there is
  longer by two, or longer by one and the first one's distance is over 129,
  it writes a literal and goes on from there.
- Comparisons at the end of the data run on into whatever is in memory
  after it. The length is cut afterwards, but which copy won isn't
  reconsidered. The last bytes of some streams depend on it, so the window
  and the table behind it are laid out as in the original.

The port can use `dcl_explode`, or any other DCL reader (zlib's
`contrib/blast`). Only a byte-for-byte rebuild needs `dcl_implode`.

## Which copy wins

The game looks files up through `FSPath`, a list of directories and a list
of archives. `FSPath::FindFile` (lle:10023d29) asks every directory first,
in order, then every archive, in order, and takes the first that has the
name. **A loose file always beats an archive.** `AddDirectory` and
`AddArchive` (lle:10023c08, lle:10023b11) take a flag: append, or put it
first. The game always appends its archives.

ee:534f42 builds the list at start-up, so the order is:

1. `Data\` where the game runs from
2. `Data\` of the second install (below)
3. `Data\data.ssa` where the game runs from
4. `Data\data.ssa` of the second install
5. a campaign's archive, appended when one is opened (ee:5c1455), a
   scenario of one is started (ee:525c7c) or a saved game of one is loaded
   (ee:525eb1). ee:534f42 makes
   the list afresh to drop it.

The second install is a volume and a directory from the registry, `Installed
From Volume` and `Installed From Directory`:

- Empire Earth reads its own key, `Software\SSSI\Empire Earth` (ee:52826f,
  ee:5283ed), so it's the game's source or simply the same place again.
- The Art of Conquest has its own key but takes these two from Empire
  Earth's (EE-AOC.exe:5332fe, 533356; its list is built around 53ffa7). That
  is how the expansion finds everything of the base game that it doesn't
  bring itself, and how its own files override the base game's.

`tools/ssa.py resolve` and `overrides` apply this. Empire Earth holds no
name twice, with any one of its campaigns open. For the expansion:

```
tools/ssa.py overrides --root orig/aoc --second orig/ee
```

lists 324 names, all 58 of the base game's AI scripts and nearly all of its
tables among them.

A campaign can't replace a file of `data.ssa`, as it comes last. Their
members carry the prefix `een1ve1s_`.

## What the archives hold

All 11 archives together (`tools/ssa.py survey`), 6424 members. The sizes
are in bytes, decompressed and as stored. "Appears to be" is from the first
bytes and the sizes only. The kinds with a
section below have been read from the code.

| kind | in | EE | AoC | size | stored | appears to be |
| --- | --- | --- | --- | --- | --- | --- |
| `.sst` | `textures\` | 2095 | 22 | 151,458,304 | 96,500,001 | textures: see "Textures" below |
| `.tga` | `textures\` | 31 | 405 | 37,976,490 | 26,501,622 | plain TGA, uncompressed true colour |
| `.cem` | `models\` | 730 | 136 | 102,954,611 | 59,292,654 | models: `SSMF`, then a version; see "Models" below |
| `.dat` | `db\` | 39 | 39 | 15,344,965 | 837,143 | the database's tables: a u32 count, then rows |
| `.civ` | `civilizations\` | 21 | 23 | 3,338 | 3,207 | ready-made civilizations: see "Scenarios" below |
| `.tai` | `unit ai scripts\` | 58 | 72 | 135,366 | 59,146 | unit AI scripts, text: see [UNITAI.md](UNITAI.md) |
| `.scn` | `scenarios\` | 37 | 26 | 14,245,072 | 12,790,141 | scenarios: the map, its objects and triggers; see "Scenarios" below |
| `.txt` | `campaigns\` | 5 | 4 | 1,740 | 1,438 | the campaign's scenarios in order; see "Scenarios" below |
| `.mp3` | `sounds\` | 1120 | 606 | 224,960,439 | 221,772,925 | MP3, some with an ID3 tag |
| `.wav` | `sounds\` | 758 | 122 | 25,031,567 | 19,305,628 | RIFF WAVE |
| `.jpg` | `scenarios\` | 42 | 30 | 48,234,871 | 48,233,035 | JPEG: the scenarios' pictures |
| `.log` | `db\` | 2 | 0 | 539,483 | 120,887 | the output of the developers' database converter |
| `.scc` | `civilizations\`, `unit ai scripts\` | 2 | 0 | 1,328 | 855 | Visual SourceSafe's own files, shipped by mistake |

There is no separate terrain format in the archives: terrain textures are
`.sst` and its tables `.dat`, and the height map is in the `.scn`.

### Which look easy next

1. **`.dat`.** Done: see "The `.dat` tables" below.
2. **`.sst` and `.cem`.** Done: see "Textures" and "Models" below.
3. **`.civ`, `.txt` and `.scn`.** Done: see "Scenarios" below.
4. **`.tai`.** Done: see [UNITAI.md](UNITAI.md).

## The `.dat` tables

`db\*.dat` in `data.ssa` is the game's database: 39 tables in each game,
40 between them. `config/dat/tables.tsv` says which record each file holds,
its row size in each game and what loads it. `config/dat/fields.tsv` has
every field of every record: its offset in each game, type, name, what it
refers to, and the evidence. Those two are the schema. `tools/dat.py`
reads them, and refuses them unless the fields cover each row exactly.

`make dat-check` takes every table apart field by field and writes it back,
byte for byte. `tools/dat.py dump` writes them to `dump/dat/` as JSON, which
`dat.py build` makes a table of again, or as TSV. `dat.py schema RECORD`
prints a record.

### Files

A row is a C struct written from memory, so it has the compiler's padding,
and what lies behind a string's terminator is stale. Rows come in a few
layouts:

| layout | what | tables |
| --- | --- | --- |
| `rows` | u32 count, then the rows; in four tables each row follows its strings | all but these |
| `headed` | a u32, 10, before the count | `dbrandommap` |
| `bare` | the rows, always 2000, without a count | `dbeffects` |
| `events` | 1500 times: the row, a u32 count and that many u32 effects | `dbevents` |
| `techtree` | per epoch, 14 (ee) or 15 (aoc): a u32 number of techs, the epoch's own row and its parents, then each tech's row and parents; parents are a u32 count and that many u32 objects | `dbtechtree` |

The strings before a row are a u32 length and the bytes. Unlike the
archives' strings they have no terminator, and the length doesn't count one.
`dbsounds`, `dbterrain` and `dbterraingraytextures` have one, `dbgraphics`
33 (ee:4d1c66).

ee:536364 loads all but `dbobjects` (ee:62188d). `lle` loads the `dbui*`
ones itself (`UIManager::LoadDatabase`, lle:1007824a). `dbrandommap` is
broken and seems unused: its loader (ee:4d4647) takes the 10 for the count.
Nothing was found that reads `dbterraingraytextures` or
`copy of dbgamevariant`, an older copy left in Empire Earth's archive.

### Rows

Most rows have a `value`, their id in the database they were exported from,
and an `index`, their position in the table. Rows of things deleted from it
are still there, with an index of -1 (0 where a row was never used) and
stale memory elsewhere. 112 of ee's 724 `dbobjects` are.

A reference between tables is an index. The exception is a tech, which goes
by `dbtechtree.id`: a number below 1000 plus 1000 times one more than its
epoch, or for the epochs themselves just the epoch. 100000 is no tech. Names shown to the player are ids of strings in
`Language.dll`.

`converteroutput.log`, next to the tables in ee, is what the developers'
converter printed while it wrote them. It names several columns, which
fields.tsv quotes as "the converter's log". Other names come from the
labels of the dump the game writes when a multiplayer game falls out of
step (ee:5eb579), from the labels of the unit panel (ee:626e74) and, for
the `dbui*` tables, from `lle`'s exported getters. 297 fields have a name
and 815 don't. For those the type is what the values look like, unless the
loader shows it.

### How they fit together

| from | to |
| --- | --- |
| `dbobjects` (units, buildings) | the `tech` that makes it, the `build_techs` it offers, its button, graphic, sounds, effects (`dbgfxeffects`), `dbupgrade` and `dbunitbehavior` |
| `dbtechtree` | the `object` it makes, the `event` it fires, its button, four other techs, its parents: the objects that offer it |
| `dbevents` | its effects |
| `dbeffects` | an object or a `dbunitset`, and by its type a tech, graphic, sound, button or second object |
| `dbunitset` | up to 8 families, 8 objects and 2 other sets |
| `dbfamily` | the damage table: a row for the family that is hit, a column for the attacker's `ammo_type`, in percent (ee:407089) |
| `dbweapontohit` | percentages for the six kinds of armour |

When a tech is done, its event's effects are carried out (ee:5bf168; the
switch over an effect's type is ee:5ba0d2, over the attribute it changes
ee:5ba67e).

`dat.py refs` follows every reference of the live rows. 26,944 in ee and
30,865 in aoc find a live row or string, and 29 and 30 don't: in each game
11 objects name a tech that is gone and 17 or 18 string ids find nothing,
some of them 999999. The others are a tech's object in ee and a UI event's
control in aoc. `build_techs` and the tech tree's parents say the same thing
from both ends, and agree completely: 963 pairs in ee, 1126 in aoc.

### What The Art of Conquest added

A fifteenth epoch, and more rows in 21 of the tables. Four records grew:

| record | ee | aoc | added |
| --- | --- | --- | --- |
| `dbobjects` | 1948 | 1960 | two bools in what was padding, at 0x2eb and 0x381, which move the one or two after them; 8 bytes before `build_techs`, always 0; a bool at the end |
| `dbtechtree` | 264 | 268 | bools at 0xf6 and 0xf7, in what was padding, then 4 bytes of which three look like bools |
| `dbeffects` | 68 | 88 | 20 bytes at the end, mostly 0 |
| `dbcivilization` | 416 | 600 | 23 more pairs of floats after the 37 for bonuses, one for each civilization power; all 0 in the file, filled by aoc:681514 for one civilization it adds itself |

`dbcivpowers`, those 23 powers, is new (aoc:683124). The other rows kept
their layout. The shifts were found by comparing the columns of the rows
that both games have.
## Textures: `.sst`

2095 in Empire Earth, 22 in The Art of Conquest. `GETexture::Load`
(lle:100449b3) reads them, `GETexture::Save` (lle:10045190) writes them.
`tools/sst.py` describes them and exports PNG. `make sst-check` parses every
one to the last byte and writes it back byte for byte.

| field | type | |
| --- | --- | --- |
| compressed | u8 | what `GetIsCompressed` returns; 0 in every file, and `Load` ignores it |
| levels | u8 | sizes of each image: 1 in most, else 3 (22 files) or all down to 1x1 (21 files) |
| images | u32 | 1 in most, up to 16 |
| width, height | u32 each | of every image's first level |
| the levels | | image by image, the largest first, each half the size of the one before |

Each level is a u8 and a whole picture file. The u8 is the kind, as
`GESurface::Load` (lle:10038694) takes it: 0 TGA, 1 BMP (its loader only
returns an error), 2 JPEG, 3 two JPEGs behind their two offsets, colour and
alpha. Every level in the game is a TGA of 24 or 32 bits, uncompressed,
bottom row first. `LoadTGA` (lle:10037f54) also takes the descriptor's other
three orientations; it never looks at the image type, so a compressed TGA
would come out as noise.

- **Only an image's first level is used.** `Load` makes the smaller ones
  itself by scaling. In a file with more levels and more images it would take
  the first image's second level for the second image, but no file has both.
  Its other mode, one large surface for all images (asked for in
  `GETextureDescription`), does step over every level.
- **Several images** are the frames of an effect (`GETexture::SetFrame`),
  or the different textures of one model: a material says which it takes
  (`image`, below).
- Images of one file may differ in depth (3 files). `iwo_jimat.sst`'s second
  image is 64x64 where the header says 256x256: a mistake in the data.

`GETextureManager::LoadTexture` (lle:1004571b) adds the `.sst` to the name.

## Models: `.cem`

730 in Empire Earth, 136 in The Art of Conquest. `GEModel::Load`
(lle:1002e39e) reads them, a function per part, and `GEModel::Save`
(lle:10030321) writes them. `tools/cem.py` describes them, exports OBJ and
binary glTF (with the animation) and draws pictures. `make cem-check` parses
every one, checks what follows from the vertices against them, and writes
it back byte for byte.

A model is a mesh with its materials, tag points and frames, then its
sub-models, each a whole model again with its own magic. Integers are
little-endian and strings are the archives' (a u32 length that counts the
terminating zero). A point is three floats. The space is right-handed with z
up, and triangles are counter-clockwise from outside.

The file starts with `SSMF`, a u16 major and a u16 minor version. 855 files
are 2.0, 11 are 1.3.

### Version 2.0

| part | what | read by |
| --- | --- | --- |
| counts | seven u32: triangles (of the finest level), vertices, tag points, materials, frames, sub-models, levels of detail | `LoadCountsChunk`, lle:1002e573 |
| name | string: `Scene Root` for the outermost, as a rule | `LoadMiscellaneousChunk`, lle:1002e94c |
| centre | point: the middle of the boxes of all frames (`ComputeBoundingVolumes`, lle:1003136e) | |
| levels of detail | each a u32 count, then three u32 vertex indices per triangle | `LoadPolygonsChunk`, lle:1002e975 |
| materials | below | `LoadMaterialsChunk`, lle:1002e7c7 |
| tag points | a string each: their names | `LoadTagPointsChunk`, lle:1002ea85 |
| frames | below | `LoadFrameChunk`, lle:1002e67b |
| sub-models | each from its own `SSMF` on | `LoadCurrentVersion`, lle:1002e496 |

A material:

| field | type | |
| --- | --- | --- |
| name | string | empty, `player color` or the artists' |
| image | u32 | which image of the texture it takes; the first if there is no such image (ee:50b4ac) |
| triangles | two u32 for each level of detail | its first triangle in the level, and how many |
| vertices | two u32 | its first vertex, and how many. **The triangles' indices count from its first vertex** (`Verify`, lle:10032169) |
| texture | string | without the `.sst`. Not used, see below |

The materials share out each level's triangles completely. In most files
they also share out the vertices; in some, mostly the expansion's, every
material has the range of all of them.

A frame:

| field | type | |
| --- | --- | --- |
| radius | float | from the centre to the farthest vertex. 37 frames hold a slightly different one |
| vertices | 8 floats each | position, normal, texture coordinates (v = 0 is the picture's top row) |
| tag points | point each | their places |
| transform | 16 floats | to the parent's space: a 4x4 matrix row by row, the translation in the fourth column. Only turns and moves: `Save` puts scale into the vertices (`RemoveModelScale`, lle:100318d4) |
| box | two points | the vertices' least and greatest x, y and z |

Every sub-model has as many frames as its parent. The expansion's normals
are often all scaled by one factor, so they need normalising.

Three files go on after the model: `bld_tankfactory_10` and
`nav_bismarck_10` with 12 bytes, `bld_temple_02` with 24. They look like the
end of an earlier, longer version that the file was written over: they are
floats as at the end of a box, and in the two buildings they repeat the
last box's.

### How the game uses them

- **Level of detail**: the finest first, usually ten that go down in tenths
  of the triangles; 159 models have one. `DrawModelHierarchy` (dx7:100042d3)
  picks by the size on the screen, for each sub-model by itself.
- **Animation**: whole frames of vertices. The renderer blends positions and
  normals linearly between the current frame and the next
  (`CopyAndSmoothStdVertices`, dx7:10003c99) but takes the transform of the
  current one (`PrepareTransforms`, lle:100317f1). The file has no times and
  doesn't say which frames are which action.
- **Texture**: the game sets it for the whole model (`GEModel::SetTexture`,
  from ee:50b4ac), and it comes with the model's name from the tables
  (`dbgraphics.dat`). It never calls `LoadTexturesForScreen` (lle:1002eabf),
  which would use the materials' own names, and many of those name no file.
- **Player colour**: the materials named `player color` (ee:4d2f81). Their
  colour multiplies the texture.
- **Sub-models** by name (ee:4d1ad4), each turned within its own space
  (ee:50b4ac): `turret_...` about z; `orbital_cw_N` and `orbital_ccw_N` about
  z too, by a speed of N degrees (ee:5f8e8a; per which time isn't read yet),
  such as the B-17's four propellers; `wheel...` about y, with half its
  box's height kept as the radius (ee:6288a2). ee:4d1ad4 tells no others
  apart.
- **Tag points** by the start of their name (ee:4d2f81). `weapon_mount`,
  `attack` and `status bar` are looked for directly, the rest in a table of
  effects by number (ee:829924): `damage_trail`, `2ddebris`, `3ddebris`,
  `exhaust_trail`, `2dexplosion`, `3dexplosion`, `2dfire`, `3dfire`,
  `impact`, `water_splash`, `water_ripple`, `light`, `blast_wave`,
  `winter_breath`, `terrain_deformation`. What follows the name, `_01`, only
  tells them apart, except for a light: `light_R_G_B_ON_PERIOD_START`
  (ee:4db2df), the colour from 0 to 255 and three times that make it blink
  (ee:4db8e7): lit for ON of every PERIOD, from START on. Without them they
  are 500, ON and 0.

### Version 1.3

11 files, 14 models with their sub-models. The loader turns it into the
above (`ConvertLegacyModel`, lle:1002a974), and so does
`cem.py`. Versions 1.0 to 1.2 lack some of the parts and have normals as
points; no file is one of them.

| part | what | read by |
| --- | --- | --- |
| counts | eight u32: frames, materials, points, triangles, groups, vertices, tag points, sub-models | `LoadLegacyCountsChunk`, lle:1002c365 |
| name, centre | as above, then `field_after_centre`, a u8 that is 0, and a u32 for each point; both dropped | lle:1002c88c |
| triangles | three corners each: u32 vertex, texture coordinates, a colour that is white, four floats; the last seven dropped | lle:1002ca42 |
| groups | a name, a u32 count and u32 triangles. Only `player color` counts | lle:1002c904 |
| materials | a u32 count and u32 triangles, then a u8: if it's 1, the texture's name and a u32 that is 2, dropped | lle:1002c770 |
| vertices | a u32, its point, and a float, dropped | lle:1002cc2f |
| tag points | names | lle:1002ea85 |
| frames | radius, the points, a u16 normal for each vertex, tag points, transform, box | lle:1002c634 |

A normal's u16 is an index into 10086 directions, a 41x41 grid on each face
of a cube (`GetQuantizedVersion`, lle:10047b6c): column * 246 + face * 41 +
row, the faces in the order -x, -y, -z, x, y, z. Larger numbers mean none.
Each material becomes two, without and with the triangles of `player color`,
and a vertex used with different texture coordinates becomes several.

## Scenarios: `.scn`

37 in Empire Earth, 26 in The Art of Conquest. `tools/scn.py` describes
them, dumps them as JSON and builds them again, and draws their maps.
`make scn-check` takes every one apart field by field, follows its
references and writes it back byte for byte, compression included.

**A scenario is a saved game.** Both are written by the same function
(ee:54086a, by way of ee:540aca): the save dialog, a quick save
(`EEAQuickSaveLoad`, ee:5952d3) and an autosave through ee:4b890f, and what sets
up the scenario editor's default scenario `ScenDefault` (ee:65f6cd). Nothing in the
file says which it was. Every scenario has just the sections that the game
wants of a saved game (ee:5414d4), down to what the players have explored and
the effects that were running.

Saved games are `Data/Saved Games/*.ees`. Two made with the running game, a
skirmish at its start and one some minutes on, have the same eleven sections in
the same order, version 231, and `scn.py` reads them and writes them back byte for
byte, through JSON too. They hold one thing no scenario does: the
objects players remember on a tile (`remembered`, below).

- **Written** (ee:540da3): the whole file into memory, then to the disk in one
  go. There's no checksum over the file; the section `checksums` is the
  simulation's, for finding what differs. While a game is written or read
  the sound is off, and 642 ms pass first (ee:540bed).
- **Read** (ee:540a15): ee:54139e first reads the header and steps over the
  sections. It refuses a file with a newer version than the game's, or without one of
  the sections 1 to 7, 10 and 11 (ee:5414d4). Then ee:540d3b reads them, and the objects find each other by their IDs
  (`RepairPointers`).
- **In a game with others** a save is an order: `EEMLoadOrSaveGame`
  ([NETWORK.md](NETWORK.md)) has every machine write the file, and its
  `Execute` doesn't load one there.
- **Autosaves** are called `AutoSave` and the date; the oldest go when there are more than
  the registry's `Number Of AutoSaves` (ee:54062b).

These parts the classes are known to write, but no file has tried them:

- remembered complex objects
- calamities (ee:53d352, below): `scn.py` refuses a file with one
- effects of a kind other than the eight that occur: refused too
- most orders of a unit but going somewhere and gathering, storms,
  aircraft and their airfields, patrols, towns, improvements, groups, much of
  what the computer players plan, dialogs and pending effects: described, but
  untested

### The container

| part | what | code |
| --- | --- | --- |
| size | u32, the file's size less 4 | |
| header | below | `EEPSaveGameHeader`, ee:53f67e |
| sections | up to the end of the file, in the order the header lists | ee:54086a |

Each section is an `FSChunk` (lle:1002103c): u32 0, u32 version, u32 tag,
u32 size, then that many bytes, compressed as in the archives (`PK01`) under
the same rule. The tag says which persistent class wrote it (ee:534b1f), and
the section is what the class's `Save` writes, with nothing around it. All 63
files have the same eleven, in this order:

| tag | class | in `scn.py` | what |
| --- | --- | --- | --- |
| 1 | `EEPChecksum`, ee:53d67e | `checksums` | a bool, then names with a u32 each |
| 2 | `EEPTGeneric<unsigned long>` | `number` | a u32 |
| 4 | `EEMap`, ee:5138c9 | `terrain` | below |
| 3 | `EEPTRestorable<GE3DPoint>` | `view` | a point |
| 6 | `EEScenarioManager`, ee:5a4aca | `manager` | triggers, below |
| 10 | `EEEffectManager`, ee:4fc803 | `effects` | running effects: fire, smoke, farms' fields |
| 12 | `EEEnvironmentManager`, ee:5243ad | `environment` | storms, colours |
| 5 | `EEPPlayerHelper` | `players` | the players and all objects, below |
| 7 | `EEPWorldHelper`, ee:53feb8 | `world` | teams and settings |
| 8 | `EEPMultiplayerHelper`, ee:53ead5 | `multiplayer` | settings |
| 11 | `EEPCalamityHelper`, ee:53d352 | `calamities` | two counts, both 0 everywhere |

The version is Empire Earth's own, 231 (ee:5404a1), in all of its files and
in five of the lessons that The Art of Conquest ships again; its others have
248, 249 and 250. Empire Earth refuses anything newer than its own
(ee:5414d4). From 248 on some classes write more, at the end of what they
wrote before or as one entry more for the fifteenth epoch; `scn.py` names
those fields `aoc_` and the offset in EE-AOC.exe's class.

The header has the scenario's name and description, the version, the
players' names, the date it was saved, 16 slots of settings, some forty more
settings (ee:525538, ee:5248d5), the list of tags, and seven names of
pictures, sounds and films (ee:5b571e), a copy of the scenario manager's.

### Calamities

`EEPCalamityHelper::Save`. No file that we have has one, so this is from the code, which matches.
An s32 count and so many `EECalamity`s (ee:4a82ba), then the `EEContagionManager`: a u32 count
and for each a u32, which calamity it belongs to, and an `EEContagionHelper`.

| `EECalamity` | what |
| --- | --- |
| rectangle | 4 floats |
| 2 points | the target's place, and one more: 3 floats each |
| u32 count, s32s | which of its effects it has shown; six |
| u32 | the target's unit ID, -1 without |
| u32 | the kind: its row in `dbcalamity` |
| 4 floats | the part of an earthquake or storm that's at its middle, two for the kind, height |
| 2 s32 | for the kind |
| float | milliseconds since it began |
| u32 | the ID of who cast it, -1 for the scenario's |
| u32 | the player |
| 2 floats | milliseconds between its steps, and since the last |
| 2 s32 | a tile, for the kind |
| u32 | the graphic effect |
| 5 bools | two for the kind, has begun, has a place, has a unit |

An `EEContagionHelper` is a u32 count and the IDs of the units that have it, an s32 number (which a
calamity keeps to find it), and two floats, milliseconds since it spread. On loading, a
calamity whose caster is gone is dropped (ee:53d255), and a contagion without its calamity, too.

### Terrain

The map is a rectangle of `width` by `height` tiles that stands on a corner
in a square of `width + height`. x and y, for tiles as for objects, count in
that square. Row y has the tiles from
`max(height - 1 - y, y - height)` to
`min(height + y, 2 * width + height - 1 - y)`, neither past the square; the
tiles' corners have one row and one column more (`rows` in `scn.py`;
ee:518b88, lle:1003f4dd).

| part | what | code |
| --- | --- | --- |
| width, height, players | i32, i32, u32: 17 players | ee:519136 |
| each tile | f32 height, 2 bytes a player (rounded up to 4) that are 0 but for one scenario, a u32 count of the objects remembered on it, and those | `RTSTile` ee:519ff7, `EETile` ee:516d6b |
| width, height | again, for the mesh | `GETerrainMesh::Save`, lle:1003f757 |
| each tile | u8 terrain, a row of `dbterrain`; u8 water | |
| each corner | f32 height, u8 colour | |
| | u32, handed on with the water (`field_17c6dc`): 0 in 17 files, a large number in the others | |
| default terrain | u32, a row of `dbterrain` | ee:5138c9 |
| flags | u32, 0 everywhere: 1 islands, 2 no sea ([MAP.md](MAP.md)) | |
| cliffs | u32, a row of `dbcliffterrain`: 0 everywhere | |

- **The heights that count are the corners'.** Water stands at height 0: a
  corner below it is under water. A tile's own height is the mean of its
  corners' or the lowest of them, but for 1407 of the 2 million tiles.
- **water** is 0 on land and 1 under water. An odd number from 3 to 31
  marks a shore, a tile with corners on both sides. 128 is on 88,615 tiles of
  dry land; why isn't known.

- **remembered** is an object as a player last saw it, whatever has become of it
  since: a bool whether it's a complex one, u32 its ID, u32 the player who remembers it.
  For a complex one, such as a building, its transform and eight fields more follow
  (`EEDoppelganger` ee:5f3ca1, `EEComplexDoppelganger` ee:40698f). No scenario has any. The
  two saved games have 77, all of them simple ones of the world's, so the
  complex ones are untested.

### Players and objects

A u32 17, two u32 (the second is the local player), then 17 players: player
0 is the world, which owns the trees, rocks and animals. Each is an i32 kind,
0 human or 1 computer, an `EEPlayer` (ee:55aaa8) and, for a computer
player, its plans (`EEComputerPlayer`, ee:43ded9, and the `EECP` classes).
Most of a player's fields have no name yet. Those that do: `name`, `color`,
the `tech_tree` with each tech by its `dbtechtree.id` and the `epoch`, the
`civ` with the same ids as a `.civ` (below), and `units`.

`units` is a hash table of 128 lists; an object is in list `id % 128`
(ee:55fe79). 231,912 objects in all 63 files:

| field | type | |
| --- | --- | --- |
| dbobject | u32 | what it is: a row of `dbobjects`, a live one for every object |
| saved | bool | false for 2759, which are nothing but the two fields so far |
| complex | bool | an `EEComplexUnit` (ee:5e6c29): it moves, fights or was built. Else an `EEUnit` (ee:616ebf), a tree or the like |
| x, y | i32 | the tile; -10000 when it isn't on the map |
| id | u32 | its own, unique in the file. References to objects are ids |
| resource, amount | u32, i32 | what it holds to be gathered: 2 to 6 for the resources (ee:5b6fa0) |
| health | f32 | the part it has left of its hit points (ee:616ebf) |

A complex object goes on with some 130 fields and its orders
(`RTSUnitGoal`, by kind ee:62841c). `src/ee/EEComplexUnitSave.cpp` has them all, in order;
the versions differ at the end (ee:5e191d reads five):

| from version | more at the end |
| --- | --- |
| 201 | the bool +345; before, the object ends with the id +1f4 |
| 205 | a list of i32, +cc |
| 211 | two i32, +2dc and +2e0 |
| 213 | the point +124 |
| 226 | +31c |

Hit points, power, reload and flight time are the part that is left of the most
the upgrade gives, as f32, and turned back into points by ee:5e5e7a. Units are
their ids until all are loaded: ee:5e6024 finds them again.

A herd of animals (`EEHerd`, written by ee:49ebf2, read by ee:49e277), in the order of the file:

| type | what |
| --- | --- |
| u32 | the kind: its row in `dbanimals` |
| u32 | the player |
| 2 u32 | the leader's and the target's unit IDs, -1 without |
| 4 s32 | where it wanders: left, top, right, bottom |
| u16 | its number |
| f32 | not used by the class |
| bool | whether it breeds |
| u32 | the kind again, which a unit is compared with; 1000 for none |
| u32 | the ID of an area where it goes instead, if there is one |
| u32 | its state ([GAMECODE.md](GAMECODE.md), "Herds") |
| u32 | when the next is born, in milliseconds of the game like all its times |
| 3 u32 | not used by the class, when its next tick is, not used |
| s32, s32 | how far from it one may be to join, squared; how many it takes |
| u16 | its continent |
| u32 | when it hunts next |
| 2 s32 | the target's tile when it set out |
| 2 s32 | not used by the class |
| u32 count, u32s | its units' IDs |
| 3 u32 | two times for birds that visit ships (kind 10, then kind 11), and one that isn't used |

Reading goes on to the count whatever failed before it: an error up to there is lost. ee:49e6df then
finds the units by their IDs, drops those that are gone, and works out the hull anew.

### Triggers

`EEScenarioManager` holds lists of five things. Each has a name that the
editor's user gave it, an id, and refers to others **by their place in the
list**. In the lists of conditions, effects and objects place 0 is the game's
own "none", and in that of areas so are 0 and 1; these aren't in the file
(ee:59f9a8, ee:5a4aca), so place 1, or 2, is the file's first.

| list | files' | what | code |
| --- | --- | --- | --- |
| triggers | 4052 | conditions and effects | `EESMTrigger`, ee:5b99ae |
| conditions | 8399 | one test | `EESMCondition`, ee:5ab0e4 |
| effects | 14,628 | one thing to do | `EESMEffect`, ee:5af9ec |
| objects | 7322 | a description that finds objects | `EESMObject`, ee:5b7e6c |
| areas | 2433 | a rectangle or a point | `EESMArea`, ee:5aa4da |

Every 500 ms the game goes through all triggers (ee:5a1ed2, ee:5b93b0):

- Only an `enabled` one is looked at. Its conditions are taken in order, each
  perhaps `negated`; `connective` joins a condition to the next: 1 and, 2 or,
  0 the last (ee:5b95aa).
- If they hold, and have for `hold_seconds`, it is `fired`, and unless it
  `repeats` no longer enabled.
- Its effects follow, each after `delay_seconds`. Where the effects'
  connective is 2, or, one of the groups is picked at random.

What of a scenario is running is in the same block: the effects that wait
(place, when they're due in ms, whether they go on in a cinematic), the effects
to do at the start, the last id of each list, the time played, the dialogue
that waits and the last chat line (ee:5a3dfa, ee:5a4aca).

Older files are put right as they are loaded:

- a `player_action` over 11 loses 2, and becomes 0 if it's still over 11;
- in versions below 0.205 an object's `property` over 16, and the same number
  of an effect, get 3 more;
- a condition's `relation` over 1 is 1;
- a condition on an object without an object is dropped, which moves the
  places of those after it;
- a line of dialogue says whether it is a cinematic's only from 0.200 on, and
  an object whether its range is in percent from minor 21.

The game can still write minors below 42, but without fields that it always
reads: it can't load these itself.

A condition's `kind` (ee:5aa80b):

| kind | true when |
| --- | --- |
| 0 | always |
| 1 | `object` finds something |
| 2 | a player's `quantity` (ee:5aacc4: resources, counts and so on) stands in `comparison` to `value` or to another player's: 0 <, 1 <=, 2 =, 3 >=, 4 > |
| 3 | a player has the `tech`, or reached the epoch if it's below 14 |
| 4 | the `trigger` is enabled, or has fired |
| 5 | a player's `relation` to another is this one |
| 6 | the time played is between `time_from` and `time_to` seconds, the hour of the day has come, or the game has this `difficulty` |
| 7 | the last chat line contains `chat`, in whatever case |

An effect has a `kind` too (ee:5ad29b), and for each kind a field that
says which action:

| kind | on | field |
| --- | --- | --- |
| 1 | objects | `object_action`, 0 to 12 |
| 2 | players | `player_action`, 0 to 11 |
| 3 | `trigger` | `trigger_action`, 0 to 3 |
| 4 | the screen | `text_action`, 0 to 3 |
| 5 | the world | `world_action`, 0 to 6 |
| 6 | computer players | `computer_action`, 0 to 6 |

What each action does, each property of an object and each order is in
[GAMECODE.md](GAMECODE.md), "Scenarios".

An object (ee:5b5cae) is either a list of ids, `units`, or found afresh:
those of `players` that are a `dbobject` or of a `type`, `among_object`,
`in_area`, within `distance` of `near_object`, with a `property`
(ee:5b6fa0; 0 health, 2 to 6 resources) from `range_from` to `range_to`; and
between `count_from` and `count_to` of them. A `type` (ee:5b58a3) is 0 for
any; 1 to 14, one more than an epoch; 15 to 71, 15 more than a row of
`dbfamily`; 72 to 112, 72 more than `field_224` of `dbobjects`; from 113 on, 113 more than a row of
`dbunitset`. In the expansion's own files, with an epoch more, all but the
first are one higher.

`scn.py check` follows 251,138 references. All of these lead somewhere: a
trigger's conditions and effects, the areas, objects and triggers these name,
and their techs. The exceptions are 5 effects whose `object` is past the end,
1601 ids in the objects' lists that no object has, presumably deleted ones,
and 19 techs of players.

Open: most fields of the players, complex objects and computer players; the
three actions on computer players.

### `.civ` and the campaigns' `.txt`

`civilizations\*.civ`, 21 and 23, is a name, a u32 length without the usual
terminating zero and the bytes; then a u32 count and that many u32, 11 to 19
of them: the bonuses the civilization has bought. The same ids are in the
players' `civ`. An id is the row of `dbcivilization` times 64 and the kind of
the bonus, from 1 ([GAMECODE.md](GAMECODE.md), "Civilizations").

`campaigns\*.txt`, 5 and 4, has the file names of the campaign's scenarios
in the order they are played, as strings to the end of the file (the name
`ScenarioList.txt`, ee:6729ec).

## The scenario editor's elevation maps

`Data/Scenarios/Elevation Maps/`, for a new map in the scenario editor (ee:005957f7). GOG's
installation has none, but the editor lists those that are there. Two files with one name:

| file | what |
| --- | --- |
| `NAME.txt` | two decimal numbers with white space between or after them: the columns and the rows. The first 32 bytes are read |
| `NAME.dat` | columns * rows signed 16-bit numbers, little endian, row by row and nothing else: the heights. If it's shorter, it isn't used |

The new map gets the width that was asked for, and the height that gives it the picture's
proportions. The picture's corners are laid on the diamond's, and each of the map's points takes the
nearest number. A positive one is multiplied by "height" / "the greatest number" of the page, and no more
than the height comes out; a negative one likewise by the depth. Between 0 and -0.1 becomes 0.

`tests/ee/ScenarioEditor.cpp` writes such files, and makes maps of them with both sides.

The two that the editor's page for the triggers writes (ee:0058ca8c), `ScenarioTriggers.scn` and `.txt`
in the game's directory: the first is just the scenario's triggers ("Triggers", above) with
nothing around them, and is read again by ee:0058d34e. The second is for reading.
