# The low-level engine's interface

`Low-Level Engine.dll` (`lle`) exports 4432 names, all but a few with MSVC's
mangling, which holds a member's class, access, constness, calling
convention, return and parameter types. With the RTTI that's most of its
headers. This is what the names show, and an order to decompile it in.

    make exports MOD=lle      # build/map/lle/: exports, imports, slots, sizes, classes/*.h
    tools/demangle.py NAME    # one name's declaration

| file in `build/map/x/` | what |
| --- | --- |
| `exports.tsv`, `imports.tsv` | address or slot, mangled name, declaration; for imports how often `.text` names the slot |
| `classes/X.h` | a class's bases, size, virtual functions in slot order (pure ones as a derived class declares them), other members, statics |
| `slots.tsv` | every slot of an exported vtable, with its function's name |
| `sizes.tsv` | sizes of 124 classes |

`make analyze` puts the types into Ghidra (`tools/signatures.py`): signatures,
a structure of the right size per class, typed vtables, and in `ee` the
imports and the 1500 or so virtual functions that override one of `lle`'s.

## How it's found and checked

- **The demangler** agrees with `llvm-undname` on 4756 names, every C++ name
  the modules export or import. The one other the linker cut at 512
  characters (`UReferenceCounter::sReferenceDebugInfo`).
- **The signatures**: what each function pops (`ret N`) is what its name says,
  for all 4133 in `lle` where that can be read, and all of `dx7`'s and `dx7tnl`'s.
- **Folding.** The linker folded equal functions (`/OPT:ICF`): the 4432 names
  are at 3585 addresses, and 45 names share one empty `ret`. Such a function
  is `shared_<address>` in Ghidra, with only what all its names agree on.
- **Slots.** An override has its base's slot, name and parameters, so the
  classes of a family together name a slot even where folding made it
  ambiguous. 1910 of 1985 slots have one name. Of the slots that classes of
  other modules inherit, 3799 import the function that the slot's name says;
  the 3 others are overrides that only call another function.
- **Sizes** are from the vector deleting destructors (`??_E`), which VC6 makes
  for an exported class: they step through an array. All 80 that
  `classes.tsv` has too, from `operator new`, are the same.
- **What isn't known**: names of parameters and fields; 44 slots, all pure, that no
  class exports a function for (nearly all of `NESynchronousClient` and
  `NESynchronousServer`, whose implementations are `ee`'s); and which slot is
  which for a few pairs, 31 slots (`slots.tsv` lists both names).

## Subsystems

Bytes are those of the functions next to a class's exports in `.text`, so
they're approximate. "ee" is how many of the names `ee` imports, and how
often its code names them.

| prefix | classes | exported names | bytes | ee: names, uses | what |
| --- | --- | --- | --- | --- | --- |
| `U`, `U2D` | 15 | 330 | 29k | 112, 7062 | utilities |
| `UM`, `UE` | 1 | 21 | 4k | 13, 224 | math; encryption of strings and codes |
| `ES` | 5 | 55 | 9k | 14, 411 | errors, assertions, checksums, profiling |
| `TS`, `TM` | 8 | 98 | 4k | 42, 898 | threads and locks; time and timers |
| `FS` | 11 | 321 | 31k | 148, 833 | files, archives, persistence |
| `PIM` | 1 | 14 | 1k | 5, 9 | plug-ins |
| `IS` | 8 | 137 | 11k | 2, 3 | keyboard and mouse (DirectInput) |
| `GE` | 44 | 1161 | 171k | 265, 3195 | geometry, models, terrain, textures, the renderer's interface |
| `SE` | 7 | 245 | 31k | 45, 253 | sound, music, CD audio |
| `NE` | 41 | 739 | 54k | 130, 455 | lockstep client and server, messages |
| `UI` | 47 | 1295 | 134k | 511, 3858 | forms, controls, events |

The rest of the 595k: about 73k is libraries and the runtime, from
`lle:10081662` on (`config/lle/regions.tsv`), and the others aren't next to one
class's exports. What follows is from names and signatures, so a role may be
off where no code was read.

**U.** `UString` (16 bytes) and `UWideString` (20; multibyte text, despite its
name: it's made from a `char *` and calls `_mbslen`), the two most used
classes of all. `UReferenceCounter` (8 bytes, a vtable and a count) is the
base of 12 classes here and 217 of `ee`'s directly. `UResourceFile` reads
`Language.dll`'s strings, `URegistry` the settings. `URandom`,
`U2DFractal`, `UDataCompression` (over PKWARE's DCL), `UGraph` (the
statistics' series), `U2DSparseArray...`, and the templates `UList`,
`UMemoryPool` and `U2DPoint`.

**ES.** `ESVerify` is the assertion, with the source file and line: 357 places in
`ee`. `ESChecksum` with its entries compares the state of the machines in a
game. `ESProfile` times code, `ESCallerLog` and `ESDumpStack` log who called.

**TS, TM.** `TSScheduler` with `TSThread`, `TSEvent`, `TSCriticalSection`,
`TSReadWriteLock` and `TSLockable`; `TMTimer`, `TMPoll`, `TMGetTime`.

**FS.** `FSFile` is the abstract file of 40 slots: a `Read` and a `Write` per
type. `FSBasicFile`, `FSFileSpec` (a file by its path) and `FSMemoryFile` go
from it. `FSArchive` is the `.ssa` archive ([FORMATS.md](FORMATS.md)),
`FSPath` the search path over directories and archives. `FSRestorable`,
`FSPersistent`, `FSPersistentList` and `FSChunk` are the saved game's.

**IS.** `ISDevice` (keyboard, mouse) has `ISEntity`s: keys, buttons, axes. The
UI is their only user but for its set-up. See "What a port replaces".

**GE.** The math (`GEVector`, `GE3DPoint`, `GETransformation`, the most used,
`GEBoundingBox`, `GEQuaternion`, `GERectangle`, `GERhombus`);
`GEModel`, `GEModelManager` and `GEPhysicalModel` with the `GELOD` classes
for its levels of detail; `GETerrainMesh`, 51k of code and an object of 1.5 MB;
textures, bitmaps, fonts and text. `GERasterizer` (78 slots), `GEScreen`,
`GESurface`, `GEMovie`, `GEVertexArray` and `GEPolygonArray` are the
interface that a renderer implements.

**SE.** `SESoundManager` (samples, a pool of `SESMInstanceNode`), `SEMixer` (the
plug-in), `SEConductor` and `SEScore` (music, through COM: `CoCreateInstance`), `SECD`
(MCI). See "What a port replaces".

**NE.** `NESynchronousCommunications` is the base of the lockstep client and
server, which `EEClient` and `EEServer` derive from. A command is an
`NEMessage` (12 slots; `NEM` here, `EEM` in `ee`). `NEProtocol` is the
plug-in, `NERecordPlayback` records messages, timestamped, and plays them back,
`NELagLossSimulator` is for testing with a bad connection.

**UI.** `UIManager` has `UIForm`s, a form `UIControl`s, a control's trigger a
`UIEvent`, of which `ee` derives 369. Buttons, lists, combo and edit boxes,
sliders, labels, graphs and movies derive from `UIControl`, the backgrounds from
`UIBackground`. `UIControlsTable`, `UIFontTable` and `UIBackgroundTable` read
the definitions from files.

Most used by `ee`, by uses: `UWideString` 2806, `UString` 1624,
`UReferenceCounter` 1188, `GETransformation` 971, `UResourceFile` 563,
`UIEvent` 527, `UIControl` 484, `UIComboBox` 428, `UIManager` 407,
`UIForm` 366, `UITextLabel` 329, `FSFileSpec` 308.

## How ee uses it

`ee` calls all of it through the import table (`call [slot]`), so its headers
said `__declspec(dllimport)`. Its 477 `jmp [slot]` thunks for `lle` are only
for vtables: a derived class's inherited slots. They're in
`config/ee/symbols.tsv`, with the 27 of other DLLs.

It also uses 19 private members of `lle`'s classes, which only code in the
headers can: inline functions, such as `PIMModule::GetFirstModule`
(it uses `sType`, `sDirectory` and `GetModule`) and `UIManager`'s that read
`sLMouseButton`. 127 protected ones are from derived classes.

**`ee` has no copies of `lle`'s inline functions.** VC6 expands an inline member
of a `dllimport` class or calls the export, and never compiles one of its
own (tried at `/O1`, `/O2` and `/Ob0`). `ee` does have functions with the same
bytes as an exported one, such as `ee:00453baf` and
`GERectangle::Extend`; they're another class's of the same shape, so
they get no name from this. The template `UIListBox` is the clear case: four
more instances of it, over other types, are `ee`'s own.

## The plug-ins

A plug-in is a DLL that exports three C functions, `PIMGetName` (a
`UString`), `PIMGetType` and `PIMIsValid`, and then those of its type.
`PIMModule::GetModule` (`lle:100575d2`) loads every `*.dll` of a directory in
turn, and keeps one whose `PIMGetType` is the type looked for.
`PIMModule::GetEntry` is `GetProcAddress`.

| type | who looks for it | exports | in ours | becomes |
| --- | --- | --- | --- | --- |
| `'rast'` | `GEInitialize` | `RPIMGetRasterizer` | `dx7`, `dx7tnl` | a `GERasterizer`: C++ from there on |
| `'ntwk'` | `NEInitialize` | 30 `NPIM*` | `tcp` | an `NEProtocol`, which calls them |
| `' snd'` | `SEInitialize` | 30 `SPIM*` | `mss` | an `SEMixer`, which calls them |
| `'rmap'` | `ee:0066d4bc`, `0066d771` | 11 `EERMPIM*` | `rmap` | `ee`'s own |

An export without mangling says nothing of its parameters: they're to be read
from the code on both sides. For the port, these four interfaces are where
SDL3 and a modern renderer go in. The renderers derive from `lle`'s abstract
classes, and `dx7` exports those (`DX7Rasterizer`, `DX7Screen`, `DX7Surface`,
`DX7Movie`, the vertex and polygon arrays), so the pure slots have names.

## The renderer's interface

What a renderer has to do, for the port's own. The interface is
`src/lle/GERasterizer.h`, with `GEScreen`, `GESurface`, `GEVertexArray`,
`GEPolygonArray` and `GEMovie`: six abstract classes. What follows is read
from `dx7` (addresses without a module are `dx7`'s); `dx7tnl` exports the
same classes and one more. The names of the constants are ours.

**Getting in.** `GEInitialize` (lle:1004a2cc) loads every `'rast'` plug-in,
asks each if it's valid and keeps its `GERasterizer` in `sRasterizers`. The
plug-in calls `AddValidScreen` for each monitor it can use. `Activate` calls
`ActivateRasterizer`, and from then on it's `GetActiveRasterizer()`: lines,
points, rectangles, textures and models all ask that for their arrays, so
none can be made before.

**Screens.** Nearly every function takes the screen's index. `GERasterizer`
has the states of each, a viewport first (`GERasterizer::Screen`). A
renderer's setter compares with the state, sets the device, and calls
`GERasterizer`'s to store it. So a renderer that keeps to that never needs a
copy of its own.

- `ActivateScreen(screen, textures, window, back buffers, hasZBuffer, format)`:
  makes the surfaces: full screen a chain that flips, in a window the
  desktop's and one to draw on. Then it sets every state to its default, all
  0, but blending one and zero, projection, shading and shading colour source
  1.
- `ActivateRenderingSurface(screen, textures, window, width, height)`: only a
  surface to draw on, for pictures that aren't shown.
- `GEScreen::Capture` comes before `SetMode`. `CreateSurface` fills in what
  the description leaves open. The kinds of surface and the pixel formats are
  in `GESurface.h`.

**A frame** is `BeginScene`, `Clear` and `ClearZBuffer`, the drawing,
`EndScene`, `ShowScene`. `ShowScene` flips, or copies to the window, and works
out the statistics every 12 frames. `BeginScene` and `EndScene` return 9 when
the surface is lost, 1 for any other error; a surface's `Clear`, `CopyTo` and
`Flip` return 13 when it's lost. `RestoreAllSurfaces` and the texture
manager's `RefreshAllTextures` are there for that.

**2D and 3D.** Each `Draw` sets its own mode. In 2D (`GEBitmap`, `GELine`,
`GEPoint`, `GERhombus`) points are pixels, y down, and the colours are the
vertices'. In 3D a model is drawn with its matrices, the viewport's camera and
projection, and lights if lighting is on.

- **Vertices** are of two types: standard (point, normal, texture coordinates;
  white and opaque), and coloured (with a colour and an opacity).
  `CreateVertexArray(type, size)`; an array is a renderer's own class, seen
  only through its functions, and `CopyFrom` is only called with one of the
  same type.
- **A rectangle's** four vertices are drawn as the triangles 0 1 2 and 2 1 3.
- **A texture with several images on one surface** (`GetFrameUVSize()` isn't
  1) has its coordinates scaled and moved to the current image when it's
  drawn.
- **`Draw(GEModel *, screen, lodScale, orthographic)`** draws the models below
  it, too (`DrawModelHierarchy`, 100042d3): `PrepareTransforms` must have been
  called. For the first one, the level of detail is
  `(1 - pixels * 800 / view width / lodScale) * levels`, `pixels` being
  `GetPixelSize`; the ones below it use level 0 here. Between two animation
  frames, vertices are interpolated by `GetFractionalFramePosition()`. A
  model outside the view is skipped, those below it aren't. Each material is
  a range of triangles and one of vertices, with its texture for the screen.

**States.**

| state | values |
| --- | --- |
| compare (alpha test, z) | 0 never, 1 less, 2 less or equal, 3 equal, 4 not equal, 5 greater or equal, 6 greater, 7 always |
| blending | Direct3D's `D3DBLEND` less one, from 0 zero, 1 one, 4 source alpha, 5 its inverse, to 12 |
| culling | 0 none, 1 clockwise, 2 counterclockwise; of all screens |
| draw style | 0 solid, 1 wire frame, 2 points |
| shading | 0 flat, 1 Gouraud |
| shading colour source | 0 the material, 1 the vertices |
| projection | 0 orthographic, 1 perspective |
| z buffer | bit 0 write, bit 1 test |
| fog, lighting, colour keying | on if 1, exactly |

`SetTexture(texture or 0, screen)` promotes the texture, takes a reference,
and applies its stage (`GETStage` in `GETexture.h`): how colour and opacity
are made (0 the vertices' only, 1 the texture's only, 2 the product), outside
of 0 to 1 (0 clamp, 1 mirror, 2 wrap), and the filters. It does so again when
`HasChanged()`, then calls `ValidateChanges()`. Without a texture it's white
times the vertices' colour.

**What `dx7` leaves empty**, and a renderer may as well: `GetCaps` (always 0),
`CreateTextureHandle`, `DemoteTexture`, `PromoteTexture`,
`DestroyTextureHandle`, `SetDisplayNoTextureMode`, `SetDisplayOverdrawMode`.
The first three are one function there (1000a1ae, `return 0`), so its code
can't settle slots 72, 73 and 76, and neither can `lle`'s: 72 is
`CreateTextureHandle`, as `GETexture`'s constructor calls it, and 73 and 76 are
called by nobody. They are
taken in the order of the alphabet, which all others keep. There are 8 lights:
`AddLight` returns 7 when there's no room, `RemoveLight` 9 for one that isn't
there.

### Drawing the same picture

What `dx7`'s code (`src/dx7/`) sets on Direct3D 7 for each call, so what a new
renderer has to give. `dx7tnl` is the same but for the few functions
[below](#dx7tnl).

**Screen.** Monitors come from `DirectDrawEnumerateEx`; one counts if it has
`DDCAPS_3D` and a device that rasterizes in hardware. `Capture` takes it
exclusively, `SetMode` sets one of the modes that were enumerated, with its
refresh rate. Full screen: a chain that flips, with or without waiting for the
vertical blank (`mWaitForVSync`). In a window: a surface of the window's size,
copied to its client area. The depth buffer belongs to the surface that is
drawn to. Colours are 16 or 32 bits, depth 16, 24 or 32. There is **no gamma**:
no slot, no ramp, no brightness of the renderer's own. Nothing is read back
from the device but surfaces (`Lock`, `CopyTo`).

**What the game can ask.** `Get32BitDeviceSupport` and `Get32BitTextureSupport`
are found out by making a device and a texture (`Test32BitSupport`); without
them it stays at 16 bits. `GetCanModulateTextureAlpha` is false only for a card
whose name has both RAGE and PRO and that has 8 MB or less.
`GetSupportsDirtyRectangles` is false for two cards (1002:5046, 121a:0009). A
modern renderer answers yes to all four. Nothing asks for the largest texture
or the number of stages, so no more than one stage is ever used, and textures
are as large as the texture manager makes them.

**Fixed for good**: no specular light, normals normalized by the device, the
viewer at infinity, fog per vertex and linear, one texture stage (the second is
disabled), texture coordinates 0.

**Vertices.** One format: point, normal, diffuse colour, one pair of texture
coordinates, 36 bytes (FVF 0x152). They go through a buffer of 2442 of them,
filled from where the last call stopped and discarded when it's full. That is
also the most one call can draw: a material's vertices have to fit,
`DrawGridLines` leaves out the lines past it, and `DrawTerrainHighlight` draws
in parts. A new renderer can have any size. The standard vertices (point,
normal, coordinates) are made into these, white and opaque. Indices are 16
bits.

**2D** (`Set2DMode`). The projection makes a point a pixel of the view, y down
(x * 2 / width - 1, 1 - y * 2 / height), view and world are the identity, and
clipping is on. The colour is the vertex's times the texture's as the stage
says. Lines are moved by 0.001 so that they end up in the right pixel. A text
without a clip rectangle is written with GDI into the surface (so it has the
system's fonts, and `Lock`s the frame), and if the font is an outlined one, the
text first a pixel to the right and down, in black, or in white if its red,
green and blue are 0.1 or less together. With a clip rectangle, and a bitmap
font, its letters are bitmaps.

**3D** (`Set3DMode`). World is the model's transformation, view is the camera's
inverse with y and z exchanged (the game's z is up), projection the viewport's,
perspective or orthographic. The view and projection are only set again when
the viewport or the mode changed.

**Models** (`Draw(GEModel *, ...)`). Per material: ambient and diffuse the
material's colour, diffuse alpha its opacity times the model's, no emission.
What light multiplies is this or the vertex's colour, as the shading colour
source says. Lights are Direct3D's: directional or point ones with three
attenuations and a range, one ambient for all. A model that's all inside the
view is drawn with clipping off, any other with it on: a renderer can always
clip. The interface has nothing for shadows: what the engine wants of them, it
draws with these calls.

**Terrain.** `TransformToCamera` comes first, for both layers: it moves the
visible points into the camera's space on the processor, and sorts the
triangles of each material into those that are wholly inside the view and those
that cross its edge, and drops the rest (all three points outside of one same
plane). Water and the ground under it move: with `phase` growing by time * the
first number of `SetWaterRippleEffect`, and `wave = sin(x * y + phase)`,

| what | its height |
| --- | --- |
| ground deeper than -0.5 | z - wave * the third number |
| water over ground below 0 | wave * the second |
| water elsewhere (the shore) | (wave - 1) * the second / 2 |

If the camera hasn't moved, only those points are done again. The planes at the
top and bottom are a pixel's width further out than the viewport's. A port can
leave all of this to the GPU: the result is only the point after the camera,
and which triangles to skip.

`Light(mesh)` computes the vertices' colours, on the processor too: the ambient
colour plus, for each directional light, its colour times the cosine to the
normal (if positive), limited to 0..1, times the point's own colour. Water is
lit as if flat. Point lights don't light the ground.

`Draw(mesh)` then has lighting off, for each material its texture and two lists
of triangles: those inside without clipping, those at the edge with it. A
vertex's colour is the lit colour times the visibility of its tile (the fog of
war: 0 black, up to 1), its alpha the polygon corner's opacity: ground
materials overlap, and are blended by that. `DrawWater` is the same for the
water's materials. When no tile of the map is in view, black triangles cover
the view at the distance where the map would be.

| call | what it draws |
| --- | --- |
| `DrawTerrainHighlight` | the tiles of a rectangle, each two triangles of one colour and opacity, at the ground's height, without a texture; only tiles whose four corners are visible |
| `DrawGridLines` | lines along the tiles with a texture, at the ground's height but not below 0, and only if both ends are visible; the texture is moved along by `position`, for lines that march |
| `DrawTerrainGrid` | the edges of all visible tiles in red |
| `Draw3DLine` | a strip of points with a texture along it; each point has the length to the next one in textures, `position` is the first one's |

Where the game uses them: `DrawTerrainGrid` in the scenario editor (T goes through its sizes, which all
look the same); `DrawTerrainHighlight` for the editor's brush; `DrawGridLines` around the area in which a
selected building works, the capitol's for one. Nothing ever gives `Draw3DLine` a line
([GRAPHICS.md](GRAPHICS.md)). A movie (`DX7Movie`) is one of the three at the start, one that is asked for by
`kInterfaceMovie`, or a control in a form (`UIControlsTable::CreateMovie`). In December 2026 the first three and the
movies at the start ran with ours and with the original, in both renderers. The pictures are the same but for the
water's animation, the lines' phase, where the camera stood, and which of a movie's images was caught.

**States** go to the device as they are: alpha test (the reference value is a
float 0..1, times 255), z compare, fog colour, start and end (linear, in the
camera's depth; the density and type are stored and not used), shading,
dithering, antialiasing, culling. Blending is off when it's (one, zero) and on
otherwise. The z buffer is on when it's tested or written, so writing alone
still compares. Clears are of a rectangle, rounded to pixels.

**Texture filters** (`GETStage`): 0 point, 1 linear, 2 anisotropic when it's
made smaller, "flat cubic" when it's made larger. Mip maps are off, the
nearest, or blended, with the stage's bias. Textures have the 8 colour formats
of `GESurface.h`, or DXT1.

**The numbers** the statistics want back: triangles drawn, their area (if
profiling asks), texture changes, all per screen, added up in the drawing
functions and divided every 12 frames in `ShowScene`.

**What is only there for the cards of 2001**, and a renderer for Vulkan or WebGPU
doesn't need:

- the buffer of 2442 vertices with its rest given up when it's full, and what
  follows from it: lines left out of the grid, highlights drawn in parts;
- one texture at a time and one stage: the states change with each material, and
  nothing asks for more;
- `Test32BitSupport`, the two cards without dirty rectangles and the one that can't
  modulate alpha: the answers are yes;
- clipping switched on and off, and the terrain's triangles sorted into those
  inside and those at the edge;
- the terrain moved and lit on the processor, and the points kept from one
  picture to the next if the camera stood still;
- 16 bits for colours and textures, the choice among depth formats, and the
  capture of a screen in a certain order.

What does have to stay, because the game sees it: the states are kept per screen
and read back through the interface, `Lock` on surfaces (texts are written into
them, textures and pictures loaded), lost surfaces answered with the same errors
or never lost, triangles counted, and the order of drawing: but for the
terrain's two lists, what is drawn is drawn at once and in the order of the calls.

<a id="dx7tnl"></a>
### dx7tnl: the other renderer

`DX7HRTnLDisplay.dll` is `dx7`'s source compiled again and one more file.
Compared by their instructions, without addresses, 579 of its functions are
`dx7`'s; what is left are the static initialisers, which the linker put in
another order, and these, all of the class `DX7TnLRasterizer` that derives from
`DX7Rasterizer`:

| function | how it differs from `DX7Rasterizer`'s |
| --- | --- |
| `GetIsScreenValid` (`dx7tnl:1000f4b7`) | the same, with a callback (1000f081) that wants a device with `D3DDEVCAPS_HWTRANSFORMANDLIGHT` as well as `HWRASTERIZATION` |
| `ActivateTheScreen` (1000f0ea) | makes the device from `IID_IDirect3DTnLHalDevice`, not `IID_IDirect3DHALDevice`. It doesn't look at the card: alpha can always be modulated, and whether dirty rectangles are supported is never set, so it's whatever was in the memory (docs/BUGS.md). The same render states and starting values otherwise |
| `CreateVertexBuffers` (1000f438) | without `D3DVBCAPS_SYSTEMMEMORY`: the driver chooses the memory. The same format and size |
| constructor, copy, destructors (1000f0c7, 1000189e, 100018b6, 1000f0df, 100018c8) | only call `DX7Rasterizer`'s |

`RPIMGetRasterizer` returns one of these. Our `dx7tnl` is made the same way: `src/dx7` compiled with
`DX7_TNL` defined, and `src/dx7tnl` for that class. So everything drawn, the terrain
moved and lit on the processor included, is `dx7`'s, and the table in "Drawing
the same picture" holds for both. In a skirmish loaded from the same saved
game, their pictures (1024x768) differ in under 0.1% of the pixels.

Terrain's functions: `TransformToCamera` (dx7:10007204), `Light` (10006d19),
`Draw(GETerrainMesh &...)` (10004dcc), `DrawWater` (10006a87), `DrawGridLines`
(100057fb), `DrawTerrainGrid` (10005d04) and `DrawTerrainHighlight` (10006137);
what they do is under Terrain.

## Terrain

`GETerrainMesh` (`src/lle/GETerrainMesh.h`) is the ground and the water in one
object of 1.5 MB, most of it the triangles and vertices of what's in view. A
game has one. The renderer's side is `src/dx7/DX7DrawTerrain.cpp`.

### The map

- A diamond in x and y, for the camera looks along y at a map that's turned by
  45 degrees: `CreateFlatMesh(width, height)` (lle:1003918d) makes width + height
  rows of tiles, each with its first x and its length. The edges are at constant
  x + y and y - x. A tile is 1 by 1; points are the tiles' corners.
- A point has a height, a colour (a place in a table of 256) and a normal, one
  of `GEVector`'s quantized ones. `ComputeVertexNormal` makes it of the eight points around.
- A tile has a texture set, how many units see it, and a byte for the water:
  whether there is any, and which corners are at the shore (`ComputeShorelines`,
  lle:10038e18, from the eight tiles around).
- The colour of the ground is a fractal's (`U2DFractal`, 64 by 64 and repeated,
  roughness 10.5, its seed saved with the map): it picks one of the terrain's set of
  colours. Below the water, the depth picks one of the water's
  (`SetColorSet`, `SetWaterColorSet`).

### What the simulation takes

These have to stay the same to the bit, and are tested so (`make difftest`):

| function | what |
| --- | --- |
| `GetMeshZ` (lle:1003b6ac) | the height anywhere: a tile is two triangles, divided from its lower left to its upper right |
| `GetMeshNormal` (lle:1003b584) | the four corners' normals, by distance |
| `Intersects` (lle:1003be69) | a line and the ground, tile by tile. Its triangles (`DoesLineIntersectTile`, lle:1003c71d) are divided from the upper left to the lower right: the other way than `GetMeshZ`'s and than the drawn ones |
| `GetClosestTile` (two) | a line's or a point's place on the map, moved in from beyond the edges |
| `GetZ`, `SetZ`, the tiles' getters | inline in the original's header, so they're also in `ee`'s code |

All else is for the eye. Two things cross the line: `UpdateFogOfWar` gets its
counts from the simulation's `ReferenceTile` and `DereferenceTile` but writes only
to the vertices, and `GetVisibileWaterTilePercentage` is about the view.

### Drawing it, on the CPU

Steps 1 to 5 are done when the view changes (15 times in a skirmish of a minute with
the camera moved once), 6 and 7 every frame (8731 times).

1. `UpdateVisibleTerrain` (lle:1003cd4d) starts from nothing each time. The camera's
   volume gives eight points; their convex hull on the plane z = 0 (`U2DConvexHull`)
   is walked edge by edge and gives the first and last tile of each row
   (`GetTileRowsInVolume`, lle:1003c154). Heights aren't looked at.
2. For each tile, up to five passes of two triangles (one at the map's edges),
   put into a list per texture:
   - an opaque one with the texture that's first in memory (the lowest address)
     among its own and those of its neighbours to the left, below and below left;
   - then a blended one for each of these four that has another texture, with
     an opacity of 0 or 1 at each corner. That's all the blending there is: a
     tile's texture fades out over the tiles to the right and above. Which one is
     under the others is up to where the textures were allocated.
3. A texture set has columns and rows of textures, each over n by n tiles
   (`mTextureTileCoverage`). The coordinates are (x mod n) / n, with 1 in place of 0 at the far
   side. There's no level of detail: one tile is two triangles at any distance.
4. Water is a separate list: two triangles for a tile that has some, opacity 0.5
   and 0 at the shore's corners, each tile with one of the set's images.
5. Beyond the map's edges, black triangles go on to the rear clipping distance
   (`Generate*EdgePolygons`, `Generate*Corner*`), from the points at the edge down.
6. `UpdateFogOfWar` gives each point the sum over its four tiles of 0.25 where
   somebody sees it now, 0.125 where somebody once has: the colour is multiplied
   by it. So the fog is as fine as the tiles, and changes at once.
7. The renderer's `TransformToCamera` (dx7:10007204) and `Light` (dx7:10006d19) go through every
   visible point: the camera's matrix, the clipping planes, and for each of up to
   eight directional lights max(0, normal * -direction), times the point's
   colour. The results are single colours at the points; the card gets transformed
   lists of 0x24 bytes a vertex (dx7:10006789) and a texture at a time.

The limits are 101 by 101 visible points, 12000 triangles of ground and 5000 of
water, and nothing checks them: a farther view needs larger arrays first, or none.
For a remaster the whole map can be in one static vertex buffer, with the fog, the
texture sets and the blending done in a shader from small textures of a texel per tile;
the arrays above are only between `lle` and the renderer.

### Water, and space

- **The level is z = 0, everywhere.** It isn't stored: a point is under water when
  its z is less than 0 (lle:1003c5a0, dx7:10007204), and the surface is drawn around 0.
- **The look is the whole map's.** `SetGlobalWaterState` (lle:1003c5a0) takes one
  texture set, one set of colours, one speed and one depth. The renderer has one
  amplitude, one speed and one wave height for all of it.
- **A tile only says water or not** (and its shores): one byte, of which bits 0 to 4
  are used, saved with the map ([FORMATS.md](FORMATS.md)). Bits 5 to 7 are free (The Art of
  Conquest has space in bit 7), but
  the original's `GetIsWaterTile` takes any value but 0 for water.
- The images are the texture set's textures, in a pattern of 33 by 33 random
  places (seed 1). `UpdateWaterAnimation` moves every tile on by one image each
  `mWaterFrameTime` ms.
- The waves are the renderer's: the surface's points go up and down by a sine of x * y and the
  time, and so does the ground more than 0.5 under water, a little.

Space, as the port draws it for The Art of Conquest (`src/aoc/GETerrainMeshSpace.cpp`, `src/aoc/SpaceSky.cpp`):

- A tile with bit 7 has no ground. Where it meets ground, its corners (bits 0 to 3, as a shore's) say which
  of 16 shapes of rim it gets, and some of them a cliff that hangs down from the rim.
- Under everything are two shells of stars, drawn before the ground; there is no sky and there are no clouds.
- The fog can't darken what has no ground, so on these maps it is drawn as black polygons over it, with the
  opacity that is missing from what is seen.
- What falls over a rim fades until it is 6 deep, then it is gone (the units' scripts do that, [UNITAI.md](UNITAI.md)).

Water of different looks on one map still needs a kind per tile (or per body) in
place of that one state: its own texture set, colours, waves (none) and opacity,
and with them a list of materials for each kind, as `mWaterMaterials` is one for
all. Heights needn't change if space keeps z < 0 for its ground; what `ee` asks of
"water" (who may go there) is a question for `ee`'s terrain types.

## Models: what's used

`src/lle/GEModel*.cpp` has everything of `GEModel`. Files of version 1.3 (11
of the game's, docs/FORMATS.md) go through `GEModelLegacy.cpp`: a skirmish loads
three of them, so a port needs it, or the files converted.

Neither game's `ee` imports these, nor does a plug-in; they were for the tools
that made the models: `Save`,
`ComputeLODReduction`, `ComputeOptimalDataOrdering`,
`ComputeVertexCacheEfficiency`, `ComputeMemoryLocalityEfficiency`. `ee` itself
uses `GEPhysicalModel`; of `GEModel` only `ComputeModelNormals`, for the models
it makes (`GEModelManager::CreateModel`).

`U2DPolygon`, `U2DConvexHull` and `U2DGrahamsAlgorithm` (lle:1003fab2 to
10041c99) are templates that only the terrain uses, and aren't exported.

## What a port replaces: input, sound, music

`IS` and `SE` are decompiled (`src/lle/IS*`, `SE*`, `SPIM.h`), and so is the
sound plug-in (`src/mss/`). What follows is what they ask of DirectInput,
DirectMusic, MCI and Miles, which SDL and an open audio library have to do instead.

### Keyboard and mouse

DirectInput 7, the system's keyboard and mouse, each with a buffer of 256
events. The keyboard isn't exclusive. The mouse is while the game is in front
(`ISMouse::Resume`), and only then: `Suspend` gives it back. Both only work in
front (`DISCL_FOREGROUND`), and one that's missing is an error of `ISInitialize`.

- `Refresh` is called once a frame, and reads the buffered
  events; if there were too many, the state as it is. Every key and button has
  a counter that goes up at each press and each release, so its lowest bit is
  "down", and the difference to the last frame's is how often it was pressed.
  A press and release within a frame isn't lost: keep that.
- **Key codes** are DirectInput's (`DIK_`: the keyboard's place codes, with
  0x80 for the extended ones), 0 to 255, and the index of the entity. SDL's
  scancodes need a table. 0xe0, 0xe1 and 0xe2 stand for either control, shift
  and alt. The modifiers are 1 shift, 2 control, 4 alt.
- Keys' names come from the resource file (121 ids in a row), or are the
  English ones in the code if there's no file.
- The mouse's entities are 0 to 2 the axes and 3 to 6 the buttons. X and Y are read
  as they are now (`GetDeviceState`), the wheel from the events, 120 a
  notch. The motion is relative, in the mouse's own counts: `ee` makes the
  cursor from it and draws it itself. `SDL_SetWindowRelativeMouseMode`, without
  the system's acceleration, is that.
- A second press within `gDoublePressTimeDelta` (250 ms) is a double one; a key has
  200 ms more.

### Sounds

`SESoundManager` decides what plays, and the plug-in plays it: 30 functions in C
(`src/lle/SPIM.h`), on *channels* and *samples*. A replacement has to:

- open the output at 22050 Hz, 16 bits, stereo (Miles' own mixer, over
  DirectSound), and say how many channels there are: as many voices as
  DirectSound says are free in hardware, if that's 1 to 64, else 16. `ee` uses the
  part of them that a setting says, but at least 8;
- load a file whole, from a path or from memory (a sound in an archive), in
  any format that Miles knows by the file's name. All samples of it share the
  data;
- play a sample on a channel, once or for ever, from any place in it (it must
  be able to tell and set the place, and the time played and left);
- change volume (0 to 1), pan (-1 to 1) and pitch (a factor of the playback rate)
  while it plays. Miles takes volume and pan in 128 steps. There is a master volume;
- mix ahead 500 ms while a file is loaded (`SPIMSetLatency`), so that a slow
  disk isn't heard. With a thread of the library's own that isn't needed.

There is **no 3D sound** in the interface. `ee:0062ecd1` computes volume and
pan from where the place is on the screen ([GAMECODE.md](GAMECODE.md), "From a place to a volume"); pitch is always 1. `ee:0053bfa4` sets them again for sounds that go on
(`SetSoundParameters`).

The rules of `SESoundManager`:

- A sample has a category (`ee` has 50), and up to so many instances at a time. A
  category has a share of the channels and a priority, 0 the most important.
  `ee` gives category 49 priority 0 and all channels.
- Without a free channel, a sound that isn't playing any more gives up its own, then
  the least important one. A sound that's played once and gets none is
  dropped. One that loops waits in a queue.
- A thread of the manager's own looks every second: it frees the channels of sounds that
  are over or below a volume of 0.01, puts loops that are too quiet in the
  queue, and gives free channels to those that can be heard, by priority and
  then volume, each from a random place. Everything is under one lock, which
  `ee`'s calls take too.

### Music

`SEConductor` plays DirectMusic segments (`.sgt`, with their styles) from the
folder `Data\Music\`: MIDI with instruments of its own, through the software
synthesizer. The game asks for:

- a piece (`SEScore`) and its repeats, and changes to another by a
  transition that DirectMusic composes (`AutoTransition`: a fill, break, intro
  or end);
- an intensity: DirectMusic's master groove level;
- volume and reverb, as the port's properties;
- word of a piece that starts, ends, is about to end or is stopped, which
  comes on a thread of the conductor's.

`ee`'s `EEMusicManager` runs all that on a thread of its own. There is no library but
DirectMusic that plays segments, so the port has a player and a synthesizer of its own
([PORT.md](PORT.md), "Sound, films and music", which also says how the files work).
Nothing breaks without music: the
conductor can be off (`SetConductorState`), which is a setting of the game's.

### CD audio

`SECD` plays audio tracks by MCI. `ee` starts the engine without it
(`SEInitialize`'s last argument is false), so a port can leave it out.

## The user interface

All of it is decompiled (`src/lle/UI*`): events, hot keys, `UIForm`, `UIManager`, the
backgrounds, `UIControl` and every control, the tables of fonts, backgrounds and controls,
and the input method's window.

### Where forms come from, and their layout

`UIManager::LoadDatabase` reads seven tables of the game's database: fonts,
forms, backgrounds, controls, control events, form events, hot keys
(`UserInterface.cpp` has the names). Controls are made when their form opens and
deleted when it closes, except in forms that code makes. `ee` adds kinds of
forms, controls, backgrounds and events by overriding `Create...` and with two
callbacks. `UIManager` keeps a stack of open forms. Only the top one gets input;
those below stay visible unless one above covers them.

`UILayoutUtility` places each edge of a form, control or background by an offset
and a kind: from the left or top, from the middle (either way), from the right or
bottom, in proportion (0 to 1), or from its own left or top. A form lies in the
window, the rest in the form. `RelayoutAllForms` does it again for another size.

What ties the menus to one size:

- Offsets are pixels, and nothing scales them. `mDesignedWidth` and `Height` of
  a form serve only for the size of its fonts.
- The controls' pictures are 20x20 in one texture (`textures\UIControls`), and
  that's the size of check boxes, scroll bars and their buttons.
- Tiled backgrounds use the texture's pixels, and so does the part of a texture
  that a background shows. `UIBFull` and `UIFullBackground` stretch a grid of
  textures over the form or window, so wide screens distort them.
- Constants: margins of 1 and 6 pixels, a tool tip 32 below the pointer with a
  shadow of 3, half a pixel off everywhere for Direct3D 7.

So the simplest for a port is one factor for all of the UI: lay out in a virtual
window as high as the design (and as wide as the screen's shape gives), draw with
the factor, divide the mouse by it. Proportional and right or middle edges then
make use of a wide screen by themselves. Fonts have to be made at the drawn size
but measured in virtual pixels, or lines break elsewhere.

### Drawing

Two threads. The logic thread changes the controls. `CopyData`, under
`mCriticalSection`, copies what's needed to fields named `mCopied...`, and the
graphics thread draws from those: all visible forms' `DrawPolygons` within the
scene, then `DrawText`. A control that's `SetDirty` is drawn as often as there
are back buffers, and a form keeps a list of dirty rectangles with such a count.
A port that draws everything in each frame needs neither the counts nor the lists.

### Pictures and fonts

`GESurface` reads and writes the pictures: TGA of 24 or 32 bits without compression, from any corner,
JPEG, and "JPG2", which is two JPEGs in one file, the colours and then the alpha as grey, after two
numbers that say where the second begins and ends. BMP is only written. Reading converts
to the surface's format with `GEPackColor` for 16 bits, and to A8R8G8B8 for any of 32. A file's
functions work on one that is open already, within an archive too: `FSFileSpec::FOpen`
gives libjpeg its `FILE`. A port decodes to 32 bits in memory and needs none of the formats but one.

`GEFontBitmap` draws a font's characters with GDI on textures of 256x256 (A4R4G4B4, the green as
alpha), as many as it takes, from the font's first to its last character but one, by single bytes. It's
only for texts drawn as polygons, so for none of the database's forms, and not for a text of the code pages with
two bytes a character. A port's font renderer replaces it whole.

### Text

`GEText` is a text with a `GEFont`, whose size is in points at the screen's
`LOGPIXELSY`. It's drawn in one of two ways, by the form's `mUseGDIForText`: GDI on
the back buffer (what the database's forms use), or polygons from a
`GEFontBitmap`. GDI's text goes over everything, so `UIForm::DrawClippedText` cuts
its rectangle around the forms, open lists and the input method's window above it. With
polygons that isn't needed.

It's measured by GDI (`GetTextExtentPoint32`) in both cases. Labels break lines by
adding up words, each measured alone, and `UIGetStringCutOffIndex` single
characters. Another font renderer gives other widths, so texts may need a line more.

Texts are multibyte in the system's code page, walked with the `_mbs` functions.
`UWideString` has separate lengths in characters and bytes. A port wants UTF-8 and
needs to convert the game's texts.

### Focus and keys

- The mouse goes to the control that captured it, otherwise the one under it. The
  keyboard goes to the control that captured it, otherwise to the tab stop.
- Tab goes by the controls' index in the form. Neighbouring radio buttons are a
  group, of which it stops at the checked one.
- Hot keys are tried those with the most keys first. A form's groups of them can
  be switched off.
- Typed characters come from the window procedure (`UpdateTranslatedKey`), all
  other keys from `ISKeyboard`'s state. The number pad counts as the arrows with
  NumLock off, and a repeat count of 16 or more is ignored.
- The input method's texts go to the control with the keyboard; its window of
  candidates is drawn by the game, 0.2 by 0.35 of the window.

### Lists and edit boxes

What else in them depends on the size, for a window that changes it:

- A list shows as many whole lines as fit within its borders, and only
  `SetLocation` counts them again, not `ChangeWidth`. An edit box counts them
  once, in its constructor: neither changes its height later, so a layout for
  another size has to make it anew or needs a function of its own.
- The scroll bar is 20 pixels wide (`kScrollBarWidth`) and taken off the text's
  width. An edit box gets narrower by that when its lines fit again
  (`CheckScrollBar`).
- An edit box breaks its lines as they are typed and keeps them broken: it adds
  up each character's own width. After a change of width or font the text would
  have to be put in again.

Input and text:

- `UILBString` jumps to the next line that begins with the typed character,
  whatever its case. The arrows, Page Up and Down, Home and End move the selection.
- An edit box repeats held keys itself, from `ISKeyboard`'s state: 50 ms apart
  after 500. The cursor blinks every 500 ms, and dragging past the edge scrolls every 25.
- Ctrl with X, C, V works on the clipboard as `CF_TEXT`, so in the system's code
  page; Ctrl+A selects everything, Ctrl+L empties or deletes the line. Enter fires the
  trigger 0x3f1, in a box of several lines only with Ctrl.
- Carets and selections are counted in characters, the input method's part of the
  text comes from `ImmGetCompositionString` with an attribute for each byte. A box that
  loses the keyboard cancels what's being composed. In a browser all of this, and the
  clipboard, comes from the page's own events instead: `AddIMEResult`, `AddChar`,
  `Copy` and `Paste` are where to put it in.

### The other controls, and what they take for granted about the size

`UIControlsTable` is a row of the database's controls. `Create` makes the control as its form
opens, `RelayoutControl` gives one that exists its rectangle and font again for another size. `SetupFont`
is where fonts follow the window, for the rows with `mScalesFont`: texts of several lines, lists, combo and edit boxes take
the font's size times the window's height by the form's `mDesignedHeight`, all others the height of
the control without its borders.

- **Combo boxes.** The database's rectangle holds the line and the open list. `Create` cuts it into the line, 20
  pixels high or with `mScalesFont` the font's height and two borders (always 20 in a
  `UIFileComboBox`), and what's left for the list. `RelayoutControl` doesn't: it sets the control's whole
  rectangle, and the line, button and list within stay where they were.
- The list opens below the line, or above it if it doesn't fit and there is more room there, cut
  to the room in the window (`GEWindow::GetHeight`). A size that changes has to close it first.
- **`UIStatusBar`** keeps the rectangle of its bar and of its text apart from its own.
- **`UITLScrolling`** breaks its text into lines by its width and scrolls by whole pixels with a
  timer, at so many lines a second: a new width needs the text again, as in an edit box.
- **`UIScalableButton`** stretches the middle of a picture between its two ends, whose width stays in
  the texture's pixels: any width, but a higher one looks squeezed.
- **`UIGraph`, `UILineGraph`** work out all places from their rectangle at each `CopyData`, so they follow it,
  with margins in pixels.
- **`UIIMECandidate`** takes two factors of the window as it opens, at the control that has the keyboard.

So a window of any size needs these from the menus: `RelayoutAllForms` with the lists closed; the
parts of combo boxes, status bars, lists and edit boxes placed again; new line breaks for labels, edit boxes and
scrolling texts; and the constant 20s scaled. With one factor for all of the UI (above) and a virtual
height that never changes, only the width is left of that.

## An order for decompiling

Leaves first, by the calls between classes' exported functions. Except where
noted, each step only calls earlier ones.

| step | what | bytes |
| --- | --- | --- |
| 1 | `UString`; `UM` functions, `TSCriticalSection`, `URandom`, `UReferenceCounter` | 7k |
| 2 | `UWideString`, the `U` functions, `ESChecksum` (they call each other) | 7k |
| 3 | `TM`, `TS`, the `ES` functions, `FSBasicFile`, `FSFileSpec` (one cycle: assertions log to a file, files lock) | 11k |
| 4 | the rest of `U`, `UE` and `ES`: registry, resources, compression, sparse arrays, graph, profile, caller log | 26k |
| 5 | `FSMemoryFile`, `FSArchive`, `FSPath`, then `FSDebugFile`, `FSPersistentList`, `FSChunk`; `PIMModule` | 26k |
| 6 | `GE` math: vector, line, transformation, points, plane, box, quaternion, rectangle, rhombus, viewport | 30k |
| 7 | `IS` | 11k |
| 8 | `GESurface`, `GETexture` and its manager, `GEMaterial`, font, text; `GERasterizer`, `GEBitmap`, `GEFontBitmap` (one cycle); the small ones left | 37k |
| 9 | `GELOD...`, `GEModel`, `GEPhysicalModel` | 52k |
| 10 | `GETerrainMesh` | 51k |
| 11 | `SE` | 31k |
| 12 | `NE`: messages (20k, much alike), protocol, record and playback, client, server | 54k |
| 13 | `UI`: tables and backgrounds first; the other controls, `UIForm` and `UIManager` call each other (127k) | 134k |

All of it is written, and the containers' members, too (`src/lle/*Instances.cpp`). What of `lle` has no function of
ours that takes its place is either in `config/lle/statics.tsv` (281 functions that VC6 makes for variables, where ours are
the same) or in `config/lle/unwritten.tsv` with its reason (83, 2.3 KB): variables that nothing uses, members of
`vector` that the linker folded for more than 12 types, and the few that ours have inline. One more is written, but ours
is only compared as a helper: `100609ab`, `UComputeCenterPoint`.

Steps 7, 11 and 12 only need 1 to 5, and 9 and 10 don't need each other, so
several can go in parallel. The renderers can follow step 8, `tcp` and `mss`
step 5. Steps 1 to 3 are the base of everything, and small.
