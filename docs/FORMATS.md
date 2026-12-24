# Formats

The game's file formats, each from the code that reads it. Tools that read
and write them live in `tools/`. Their output, which is the game's data,
goes in ignored directories (`dump/`, `build/`), never in the repository
(CLAUDE.md, "Nothing of the game").

Addresses are `module:address` (`config/modules.tsv`). So far: the `.ssa`
archives, their compression, where the game looks for a file, a survey of
what the archives hold, and the `.dat` tables of the database.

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
`CampaignDescription`, `CampaignName` and `RequiredCivName`.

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
bytes and the sizes only. None of these has been read from the code yet.

| kind | in | EE | AoC | size | stored | appears to be |
| --- | --- | --- | --- | --- | --- | --- |
| `.sst` | `textures\` | 2095 | 22 | 151,458,304 | 96,500,001 | textures: a 15-byte header (00, two counts, width and height), then an uncompressed 24- or 32-bit TGA, or several |
| `.tga` | `textures\` | 31 | 405 | 37,976,490 | 26,501,622 | plain TGA, uncompressed true colour |
| `.cem` | `models\` | 730 | 136 | 102,954,611 | 59,292,654 | models: `SSMF`, then a version; 855 are version 2 and 11 are 1 with a 3 |
| `.dat` | `db\` | 39 | 39 | 15,344,965 | 837,143 | the database's tables: a u32 count, then rows |
| `.civ` | `civilizations\` | 21 | 23 | 3,338 | 3,207 | ready-made civilizations: a string, a u32 count, u32 ids |
| `.tai` | `unit ai scripts\` | 58 | 72 | 135,366 | 59,146 | text with `//` comments |
| `.scn` | `scenarios\` | 37 | 26 | 14,245,072 | 12,790,141 | scenarios: a u32, the file's size less 4, then strings; `PK01` blocks inside |
| `.txt` | `campaigns\` | 5 | 4 | 1,740 | 1,438 | the campaign's scenarios in order: strings, each with a u32 length |
| `.mp3` | `sounds\` | 1120 | 606 | 224,960,439 | 221,772,925 | MP3, some with an ID3 tag |
| `.wav` | `sounds\` | 758 | 122 | 25,031,567 | 19,305,628 | RIFF WAVE |
| `.jpg` | `scenarios\` | 42 | 30 | 48,234,871 | 48,233,035 | JPEG: the scenarios' pictures |
| `.log` | `db\` | 2 | 0 | 539,483 | 120,887 | the output of the developers' database converter |
| `.scc` | `civilizations\`, `unit ai scripts\` | 2 | 0 | 1,328 | 855 | Visual SourceSafe's own files, shipped by mistake |

There is no separate terrain format in the archives: terrain textures are
`.sst` and its tables `.dat`, so the height map must be in the `.scn`.

### Which look easy next

1. **`.dat`.** Done: see "The `.dat` tables" below.
2. **`.sst`.** Little more than TGA. The two counts (one for nearly all) and
   the order of several images are what's to be found out.
3. **`.civ` and `.txt`.** Trivial, once the ids are known from the tables.
4. **`.tai`.** Text; the work is the parser's grammar.
5. **`.cem`.** `lle` exports a function per chunk (`GEModel::LoadHeaderChunk`
   and its siblings, lle:1002e39e on), each of which names its part.
6. **`.scn`.** Last: large, compressed in parts, and it needs the objects'
   own save code.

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
