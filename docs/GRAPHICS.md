# The graphics thread

How the game makes a picture out of the world: `Empire Earth\Graphics Thread\`
(`ee:004d8391` to `0050fc0d`), its base in `RTS Engine\Graphics\` (`0050fc0d` to
`005112d5`), and the camera (`0051c9fc` to `0051f98b`). What the renderer does
with the calls is in [ENGINE.md](ENGINE.md), "The renderer's interface"; the
ticks are in [SIMULATION.md](SIMULATION.md). All addresses are `ee`'s.

In short: one thread draws, as fast as it can, from the world as the last tick
left it. **Nothing is interpolated between ticks**: units and their animations
move at the ticks' rate, whatever the frame rate. Only effects, water, swaying
trees and the fades go by the clock.

## What is where

| Range | What |
| --- | --- |
| `004d8391`-`004e1bc7` | the flat effects, `EEE2D*`, 22 classes on `EEEffect2D` |
| `004e1bc7`-`004f7e3a` | the solid ones, `EEE3D*`, on `EEEffect3D`; `004f7e3a` `EEEDamagedEffect` |
| `004f8270`-`004fad0a` | their bases: `EEEffect` (21 slots, the renderer's states), `EEEffect2D`, `EEEffect3D` |
| `004fad0a`-`004fcb50` | `EEEffectManager`: makes effects (`004fae07` for a unit, `004fb4df` for a line, `004fb6d4` and `004fb842` for a place, among eight), loads them (`004fbf64`), has them go on at each tick (`004fc94e`) |
| `004fcb50`-`004fec18` | `EEGraphicalGoal`, `EEGraphicalGoalManager` (`+0x24` of the effects' manager) |
| `004fec18`-`004ffe5b` | `EEGraphics`, the thread's class |
| `004ffe9d`-`004fff53` | `EEMouse` |
| `004fff75`-`00506796` | `EERenderObject`: the lists of what is to be drawn, made anew for each frame, and helpers for the renderer's states. All static |
| `00506796`-`00506ea0` | `EEROEffects`, `EEROGroundShadows` |
| `00506ea0`-`00509a7b` | `EEROTerrain`: ground, sky, grid lines, highlights |
| `00509a7b`-`0050de4c` | `EEROUnits`: units, trees, status bars, names |
| `0050de4c`-`0050e403` | `EEROUserInterface`, `EEROWater` |
| `0050e403`-`0050fc0d` | `EEUnitPicker`: which unit is under the mouse (`0050ec37`) |
| `0050fc0d`-`005105e6` | `RTSGraphics` |
| `005105e6`-`005112d5` | `RTSMouse`, `RTSMousePointer` |
| `0051ca95`-`0051f98b` | `EECameraControl` |

Ghidra misses one function: `00500379`, 1165 bytes, which makes the lists
(message `0x503`).

## The threads

`005386dd` (`Empire Earth.cpp`) makes the threads: music, mouse pointer,
graphics, pre-loading, physics. `EEGraphics` is made with the renderer
(`00919794`), the screen's number (`00919428`), the mouse, the interface's
manager and priority 0.

- **Main thread**: Windows' messages, the interface's events, the camera
  (`006603c4` calls `0051ee75` with the seconds since the last time).
- **Physics**: the ticks. It moves the camera too (`00546c63`).
- **Graphics**: everything below.
- **Mouse pointer** (`005110fe`): draws the pointer on the screen's surface
  while no frame does, so that it's smooth at a low frame rate.

`RTSGraphics::Main` (`0050fe16`) loops until it's told to quit:

1. takes one message, if there is one (slot 2);
2. sets the FPU to 24 bits and rounding to nearest, if something changed it;
3. unless the lobby shows, or it's paused: reads the mouse's position and
   draws a frame (slot 4);
4. `Sleep(1)`.

So there is no cap on the frame rate but the `Sleep` and, with `Wait for
VSync` in the registry, the screen's. `+0x24` is an event that the physics
sets after each tick ("render now" in the check's text); nothing here waits
for it.

### A frame

`0051015d`, with virtual functions which `EEGraphics` adds to:

| Slot | | Does |
| --- | --- | --- |
| 3 | `004fed2d`, `0050fdf0` | **builds**: takes the locks, calls slot 0 of each render object |
| 5 | `0051033c` | slot 1 of each |
| | | clears the screen if `+0x10` says so, `BeginScene` |
| 6 | `00510363` | **draws**: slot 2 of each |
| | | `EndScene` |
| 7 | `004fefd1`, `0051039e` | slot 3 of each: text, on the surface |
| | | the pointer, `ShowScene`, the pointer's background back |
| 1 | `004feec9` | only when the surfaces were lost: restores them, has everything drawn again |

While a movie plays (`+0x44`), it is drawn instead.

A game has six render objects, put in this order by `00504daf`: `EEROEffects`,
`EEROTerrain`, `EEROGroundShadows`, `EEROUnits`, `EEROWater`,
`EEROUserInterface`. `00504e21` leaves the interface out (screenshots). They
have no state of their own; it is all static, in `EERenderObject`.

### Locks

`EEGraphics +0x70` says what is locked:

| Mode | |
| --- | --- |
| 0 | reading the world (`009183b8`) and the interface, only while building |
| 1 | the same until the frame is drawn |
| 2 | writing the world, while building |
| 3 | writing the world, until the frame is drawn |

It is 0, and nothing was found that sends message `0x502`, which changes it. So **drawing
happens beside the next tick**, and must not look at a unit: everything it
needs is copied into the lists. What the lists point to (graphics, models,
textures) has to live longer than a frame.

### Messages

`RTSGraphics` (`0050ff22`): `0x401` quit, `0x402` pause, `0x403` resume, `0x404`
add a render object, `0x405`, `0x406` clear them, `0x407` another renderer and
screen, `0x408` hide or show the world (then draw the interface again), `0x409`
another interface, `0x40a` `+0x5b`, `0x40b` vsync, `0x40c` play a movie, `0x40d`
end it, `0x40e` show how often each pixel is drawn, `0x40f` leave the textures
out.

`EEGraphics` (`004fedef`): `0x502` the locks, `0x503` make the lists, `0x504`
free them, `0x505` a screenshot, `0x506`/`0x507` fade the light in and out, `0x508`/`0x509`
fade the bars above and below a cutscene, `0x50a` set `+0x6c` (`004ffe0b`
posts it and waits: all before it is done), `0x50b` draw the interface again.

## The lists

The render object that comes first builds them for all. `00503b83` goes over
the rows of tiles that `GETerrainMesh` says can be seen, and over the units on
each tile, with their children and what is left of them in the fog
(`005008b8`: does the player see it, is it in view?):

| List | Entries | Most | Filled by |
| --- | --- | --- | --- |
| units, `008d2d30` | 0x148 bytes | **512** | `00502622`, and `005035ad` for doppelgangers |
| simple objects (trees), `008fbd30` | 0x3c bytes | **1536** | `00501dff`, `00502224` |
| buildings being placed, `008d2d00` | 0x420 bytes | | `00501c29` |
| effects, `008d2c78` | five lists | | `005010a9` |

What is beyond the limits isn't drawn. Maps by texture and by model
(`008d2cb8` to `008d2cf4`) put the entries in an order with few changes of
state. The five lists of effects are drawn with the shadows, after the units,
with the terrain, the units and the water.

An entry of a unit is a copy: where it is, how it's turned, its parts'
matrices, the player's colour, opacity, scale, status bars, name, and its
**animation, frame, next frame and the fraction between them, as the tick left
them in the unit** (`+0x178`, `+0x23c`, `+0x308`). Its class and graphic are
pointers. `005044d7` finds the opacity: under construction, see-through by the
option `00919448`, or fading near the top of the view.

How they fade, the least of these counts:

- With the option at 1, whatever a unit stands behind (slot `+0x40`), and at 2 every
  class with the flag `+0x618`, is drawn at 0.35.
- What is left of a unit goes from 1 to 0 while it rots away.
- A cloaked unit has its own opacity (`+0x218`). An enemy's that one sees through is stretched
  from between 0.6 and 1 to between 0 and 0.6.
- Classes that say so (slot `+0x54`) fade in the front half of the view's depth, to nothing at
  the near plane, unless there's no perspective.

Trees vary by their id alone, so it's the same on every machine and in every frame: moved by
an eighth of their size to one of nine places, one of eleven sizes (1 to 1.25), and somewhere
else in the sway. The sway is no more than the fraction between the first two frames of the
model. A tree between two others, on the tiles at two opposite corners of its own, has no shadow.

`0050130d` sets up the frame: the clock, the light by the time of day
(`00918e74`, between 17 entries of colours and directions, `008d2ac4` to
`008d2ba8`), fades, the bars, and a copy of the camera's viewport (`00919470` to
`008d2768`). It comes with the lists, under the lock.

## The light

`0050130d` interpolates between 17 entries, an hour and a half apart: 0 is sunrise, 8
sunset. From 0.5625 to 0.9375 of the day the light comes from `EEWorld +0x980`, else from
`+0x98c`. The ground is transformed again when the view has changed, and otherwise every
100 ms at most (`00503a7f`). Trees sway by a counter that grows by 2 every 34 ms
(`009128e8`).

## The camera

`EECameraControl` (`EEWorld +0x9d0`, `src/ee/EECameraControl.h`) always is on its way from
one state to another, or at its end. A state has four parts, and where the camera is
(`0051d2f2`) is made of them in this order:

1. the **offset** from the place, in the directions of
2. the **orientation** around the place (a quaternion);
3. the **place** itself, then all of it is kept above the ground (`0051cc45`);
4. a **turn** of the camera where it is (a quaternion), for scenarios.

`0051e79c` starts a way: from where it is now (`0051ebb0`) to a new state, at 15 tiles in a
second, or as fast as the unit it follows, but in 0.4 seconds at most. `0051ee75` goes on by
a number of seconds, follows the units (the one it's at, `+0xd0`, and the one it looks at,
`+0xd4`), and sets the viewport: the camera, the field of view, near and far (`0051ce31`).
Waypoints (0xa4 bytes each, `0051cc26`) are gone through one after the other (`0051d29c`);
until then nothing else moves the camera.

`0051ddd7` is behind nearly every order to it: go to a unit or a place, look at another,
with a zoom and a time. Scrolling is `0051e2e6`: along the ground, not beyond the map's
edges. How far away it is comes from one number, the zoom, `+0xe0`: 0 near, 1 far, which is
where one plays. The pitch comes from it too (`0051da2d`), in four modes (`+0xf4`): the
usual one, one (1) that looks down earlier as it goes away, one that keeps its
orientation, and one from close to a unit (3).

It moves by real time, whatever thread calls it, so a port can call it once a frame.

## What a new renderer has to reproduce

The order of a frame matters, as most of it is blended or drawn without the z-buffer. All of
this is decompiled, but for the effects themselves (below, "What is left").

**Making the lists**, once per tick (`009128cc`), however many frames are drawn from it:

1. The frame's light and camera (`0050130d`), the ground's points; the old lists are emptied.
2. The rows of tiles in view, one after the other. For each unit on a tile: its entry
   (`00502622`), or that of a tree (`00501dff`). A thing on more than one tile is listed once.
   Gates are listed by their first part and go on through the others (`+0x1d0`).
   After each tile that the player doesn't see now, what he remembers there (`005035ad`, `00502224`).
3. The buildings being placed (`00501c29`), which don't count towards the 512.

The same pass does three things that aren't drawing, and a new renderer that replaces it has to
keep them: it fills the unit picker (`EEUnitPicker`), so what isn't listed can't be clicked;
it finds the units in the selection rectangle; and it chooses the music (below).

**Drawing**, in the order of the render objects:

1. Effects of the first list.
2. The ground (`00508390`): the terrain, then the sky behind it, the clouds if `00919453` is set,
   the highlight of the area that the scenario editor's tool is on (white, at half opacity) and
   those of the map's own list, then in front of all of it (a depth range of 0 to 0) the terrain's
   grid, the edges of areas, lines in space (`009128b0`: nothing ever adds one), and the effects
   that lie on the ground.
3. Shadows on the ground.
4. Units (`0050d90e`): in front of the ground (a depth range of 0 to 0) the circles under what is
   selected, trees first, and the rings of morale; then trees, units, see-through units, see-through
   trees, buildings being placed; the circles of selected aircraft, which are hidden by what is
   before them; in front of all again the status bars; then the units' effects.
5. Water, and the effects over it.
6. The interface, over a part of the z-buffer that is cleared for it.

Within a list the order is by texture, not by distance, for see-through things too. Two
see-through units over each other can so come out in either order.

**The sky** (`0050750a`, `00509219`) is a model of 20 points: five rings of four corners, 10000 beyond
the corners of the map's rhombus, at the heights -4500, 0, 150, 1000 and 10000. Each ring has one
colour, the two lowest the same, mixed between 17 entries for the time of day (`00912910`). The
horizon's colour is also the fog's (`008d2a80`). It is drawn without fog and light, with the far
plane at 20000 and a depth range of 1 to 1, so behind everything.

**The clouds** (`00507029`, `00508a49`) are one flat ring of 8 points at the height 200: opaque up to
3000 beyond the map, and nothing at 4500. The texture repeats every 4000 and moves the same way on
both axes. They are drawn like the sky but always in perspective, even when the rest isn't.

**The terrain** is blended by its points' alpha, writes the depth, and doesn't test alpha.

**Units and trees** (`0050b4ac`, `0050ae59`):

- The alpha test's reference is the graphic's own (`dbgraphics`), or 0.03 when the thing is
  more see-through than that. What has an opacity of 0.6 or less doesn't write the depth.
- The player's colour is a material's colour, which the graphic lists for each animation (`004d33c5`).
- All materials but the first take the image of the texture that their own index says, or the first
  image if there aren't so many.
- Turrets and what turns beside them (yaw), wheels (pitch) and gates (which move away from
  their first frame's place) are parts of the model with a matrix each, set just before drawing.
- `00919418` picks the detail: the graphic's own factor for the levels of detail, half of it, or 1.
- Without `0091944f` a model doesn't move between two frames of its animation.
- A **tint** is made with fog: of the tint's colour, 500 deep, and starting so far before the
  unit's centre as the tint is strong. The unit has no other fog then. A renderer with shaders
  just mixes the colour in, by `mTintShare`.
- Where the hardware can't multiply the texture's alpha by the opacity, see-through things are added
  to the picture instead (one, one) with less light. No renderer of today needs that.

**Circles** are models in three sizes, for a radius up to 0.75, up to 1.5 and more, drawn at 1.3 times
the radius for units, without the 0.3 for trees and aircraft. The ring of morale
is eight triangles, as many in green as the effect is strong, the others light blue.

**A building being placed** (`0050a4a1`) is the building, see-through, on a grid of its tiles: dotted
lines over the ground, whose dots move with the water's waves. Around the tiles that can't be built on
are lines in another colour, only where such a tile meets one that is free. Both are in
front of everything (a depth range of 0 to 0), at the heights that the pass over the tiles copied.
If the place is no good, the model is red: by fog, as a tint is.

**Status bars** (`0050bc0b`, `00509fdd`) are in pixels: 24/1024 of the window's width (24 at least) and
2/768 of its height (2 at least), the rows 5/768 apart. The place is the graphic's own point over the
unit, on the screen, rounded down to a whole pixel. A bar goes from its colour to bright grey at three
quarters of its length, and back; the lost part is a second such bar in the other colour. Health is
green over red, one row for each unit in a transport; power is blue over white. They are shown for
what is selected and what is under the mouse.

**Names** (`0050bd9d`) are Tahoma 9, 12 from 1280 pixels of width on and 16 from 1600 on, and are
cut off where the interface begins.

**Effects** (`EEEffect`, `EEEffect2D`, `EEEffect3D`) aren't among the lists: `EEEffectManager` has them all,
runs each once per tick (`004fc94e`), and each says whether the camera sees it (its virtual `004f8512`).

- A *flat* effect is a number of pictures, each a square with a place, a size, a turn, a colour, an
  opacity and a frame. All frames of all flat effects are on one texture (`004f842f`). Where they
  are comes from the model of its unit: one at each point of the model that is named for that kind
  of effect, or one at the unit.
- The pictures go into two batches of up to 512 (`004f9569`, `004f9658`), drawn when a batch is full
  and after each list. One adds to the picture (one, one), without fog: each colour is made darker
  by the share of the fog at its depth instead. The other is blended by its alpha, with fog. At the
  end of a list the blended ones come first. Both test the depth and don't write it, show both
  sides, take the points' colours as they are, and the alpha test's reference is the lowest of the
  pictures in them.
- A *solid* effect has a matrix, and a model of its own class's.
- An effect belongs to a tile, and is seen when the player sees that. One that is on his side only
  (`mIsForPlayer`), such as his marks, no other player sees.
- A damaged unit (`EEEDamagedEffect`, `004f8048`) has the more fires the less is left of it, up to one for each
  point of its model that is named for them. They are effects of their own.
- The marks for orders (`EEGraphicalGoal`) are effects, too: a line from each place to the next, and a flag of
  one of five kinds at the place, 0.02 over the ground. They are found anew each tick from
  the orders of what the player has selected (`004fcdf9`), with those that haven't come back from
  the server yet.

### Each kind of effect

Which class an effect is comes from its row in the database (`EEGraphicEffect`), as do its texture or model and its
numbers. In the tables *from* and *to* are the row's two sizes (`mField_78`, `mField_7c`), *time* its duration
(`mField_8c`, in ms), *age* the share of that which is over. "Added" is one, one, with the fog's
share taken off the colour; "blended" is by alpha, with fog. All of them test the depth, and only those marked
z write it. What an effect does is done once per tick, in the game's time; the graphics thread draws what
the last tick left (each class's `mDrawn...`), so nothing moves between two ticks, but for the particles.
A new renderer can interpolate all of them the way it does the units.

The flat ones:

| Class | Made for | Moves | Looks | Ends |
| --- | --- | --- | --- | --- |
| `EEE2DExhaustTrail` | exhaust | stays; its pictures turn once a second, all the same way | blended, grows through its frames | after the last frame |
| `EEE2DExplosion` | explosions | stays | added, size *to* | after the last frame |
| `EEE2DFire` | damage | with the unit, at its points; the more pictures the less is left of it | added, size *to*, frames in a loop | repaired above `mField_b0`, or gone |
| `EEE2DFireTrail` | burning things that fly | with the wind (a whole step each tick, whatever the tick's length), up 0.0002 a ms | added, *from* to *to*, darker with age | time |
| `EEE2DImpact`, `EEE2DMuzzleFlash` | hits; shots, at the weapon | stays | added, size *to* | after the last frame, or, if it is to repeat, with the unit or the time |
| `EEE2DImpactBlood` | hits on men | stays | the same, blended | the same |
| `EEE2DLightGlow` | lamps | at the model's points; each has a colour, a delay, a period and how long it's on in its name | added | with the unit |
| `EEE2DLightning` | lightning | stays | added; only the first and third frame are seen | after the last frame |
| `EEE2DLinearProjectile` | shots | a line, at the row's speed | added | at its end |
| `EEE2DParticle` | smoke, dust, splinters | thrown, falls, is slowed, goes with the wind, may jump off the ground | added or blended | time |
| `EEE2DPlasmaPulse` | glow | with the unit | added, size *to*, frames in a loop | with the unit |
| `EEE2DPulseWave` | a ring around a unit | with the unit; wider by `mField_ac` a tick up to `mField_b4`, once hurt back to `mField_b0` | added, on the ground | time, or the unit |
| `EEE2DShockwave` | a ring | stays; 1 - (1 - age)^4 of the way from *from* to *to*, or (1 - age)^4 | added, fades in its second half | time |
| `EEE2DSmokeMuzzleBlast` | guns | the way it was fired, slowing down | blended; three clouds, each `mField_84` ms after the last, 0.7 and 0.55 of the size and turned by 60 degrees | time |
| `EEE2DSmokePlume`, `EEE2DVelocityParticle` | smoke | rises, with the wind the more the older; the second is thrown, too | blended, *from* to *to*, fades | time |
| `EEE2DVortex` | - | with the unit; a model whose parts turn | blended, z, blinks | time |
| `EEE2DWaterRipple` | rings on water | stays, at height 0 | blended, on the ground, *from* to *to*, fades in its second half | time, or at once on land |
| `EEE2DWinterBreath` | breath in winter | from the mouth, slowing down, with the wind | blended, up to three clouds as above | time |
| `EEE2DCircularMarchingIcons`, `EEE2DSquareMarchingIcons` | a selected unit's area effect | around it, along the edge of the area, on the ground | opaque (one, zero), with the alpha test | when it isn't selected |

The solid ones. "Lit" have the units' light, the others none (white, or the fog's share):

| Class | Made for | Moves | Looks | Ends |
| --- | --- | --- | --- | --- |
| `EEE3DAdditivePass` | a unit that shines | is the unit: its model in its frame, drawn again | added, with the effect's texture | with the unit |
| `EEE3DBlastWave` | blasts | stays, or at the unit's weapon | added, grows, fades | time, or never |
| `EEE3DCommandConfirmation` | an order | stays, flat on the ground | blended, no fog; shrinks from *from* to *to* (times 1.25 of the unit's own size) as a cosine; red, yellow, orange, green or purple, by the order | time |
| `EEE3DDamageSmoke` | damage | - | nothing: starts another effect at the unit's points, every `mField_84` to `mField_88` ms | above `mField_b0` of the hit points, or dead |
| `EEE3DDestructionSmoke` | a building that falls | - | nothing: throws many of another effect outwards | at once |
| `EEE3DDisease`, `EEE3DVirus` | a unit with one | with the unit; parts turn; the second's texture moves | lit, blended, z; fades in the last tenth | time, or the unit |
| `EEE3DEarthquake` | the calamity | a crack along a line, five points wide and a row for each tile, laid on the ground anew each time; opens in the row's duration, stays 15 s, closes as slowly | blended, with the shadows | when it's closed |
| `EEE3DFarm` | a farm's field | the ground of the field and rows of plants, whose tops go round in a circle of 64 steps, every second one the other way | blended, with the shadows, as remembered in the fog of war | with the farm, and with what the player remembers of it |
| `EEE3DHurricane` | hurricanes, and the anti matter storm | with its unit; parts turn; grows from 0.1 to 1 in 1.8 s and shrinks again; starts another effect at its points every `mField_90` +- half of `mField_94` ms | lit, blended, both sides | when its unit is dead and it has shrunk |
| `EEE3DIcon`, `EEE3DGoal` | objectives | over the unit or place; parts turn; larger and smaller by turns by `mField_c4` a tick | blended, z, or added; the second with the time left as text | time, or never if that's 0 |
| `EEE3DLinearProjectile` | things that fly | a line, in the row's duration +- an eighth; parts turn | blended, fades in the last fifth | at its end |
| `EEE3DMarchingLine` | objectives | a line of one pixel from place to place | blended, no fog, from all to 0.3 | time |
| `EEE3DMultiEffect` | - | - | nothing: starts two others | at once |
| `EEE3DNuclearExplosion` | the bomb | two halves of a mushroom that turn their textures and grow | lit, blended, z; before that a square that's added as a flash | `mField_ac` ms |
| `EEE3DParticle` | splinters | thrown, falls, is slowed, goes with the wind, may jump off the ground, as `EEE2DParticle`; turned at random, once | blended or added, *from* to *to*, fades; colour and a random brightness from the row | time |
| `EEE3DParticleEmitter` | what burns, smokes or bursts | at a unit's point or weapon, or thrown itself | nothing: throws `mField_98` of another effect every `mField_90` +- half of `mField_94` ms, in a direction and at a speed with a spread | time, or the unit |
| `EEE3DPulseCannonBall` | a shot | a line, then stays for half its time | added, two models; 1 and 1.25 times the size by turns, at the end 2, 4, 8, 16 and 32 times | 1.5 of its way |
| `EEE3DRain`, `EEE3DSnow` (`EEE3DStorm`) | weather, below | over a list of tiles | blended, with the water | time; snow when the last flake is down, too |
| `EEE3DShield` | a unit's shield | with the unit; its texture moves up and down | lit, blended, z; `mField_c0` seen after a hit, then less down to `mField_bc` | time, or the unit |
| `EEE3DSmokeGenerator` | - | - | nothing: starts another effect nearby every `mField_84` ms | time, or the unit |
| `EEE3DTeleport`, `EEE3DTimeWarp` | a unit that goes or comes | down or up over it | **not seen: writes only the depth**, and so hides what is drawn after it | time |
| `EEE3DTracerBeam` | beams | from the unit's weapon to the other or a place, found anew each tick | added or blended; a model stretched to the way and as wide as `mField_b4` to `mField_b8`, its texture runs along it | time, or with its unit |
| `EEE3DTracers` | shots | a line, at the row's speed | added, in the player's colour or with a texture | at its end |
| `EEE3DShells` | shells | the same | lit, blended, fades in the second half | at its end |
| `EEE3DVolcano` | the calamity, below | grows out of the ground, 6 by 6 tiles | with the ground | time, then sinks |
| `EEE3DWaterSplash` | a fall into water | stays | lit, blended, *from* to *to*, fades in the last tenth | time |

#### Weather

`EEE3DRain` and `EEE3DSnow` are one effect for a whole storm: a list of tiles, and drops that belong to it and
are no effects themselves. The row gives the speed (`mField_ac`, negative), the height they start
at (`mField_b0`), how many there are for each tile and second (`mField_b4`) and how long it lasts (`mField_8c`).

- Each tick makes as many new ones as are missing, **at most 65**, and none above 1,400. So a large storm is thinner
  than its row says, and how thick depends on the ticks a second. Each starts over a random tile of the list and
  falls straight down, a flake with a slight sway; there is no wind. The first 6.5 s of rain have 0.4 of the density, the first half second of snow 0.2.
- A drop is one triangle, a flake a square that turns. Both only turn to the camera's yaw. Each is **one call of the
  renderer**. Flakes less than 1 from the camera are fainter.
- Drops that fall on water start a ring there, one in sixteen (the effect's number, 13, is in the code).
- Rain has a sound, by its distance, and thunder every 5 to 14 s, one of two sounds. Nothing is seen of the lightning.
- A saved game has only the number of drops. They are made again, at random heights.

The port has weather as a rule to choose ([PORT.md](PORT.md#rules-to-choose)), and rain and snow were seen with it. In the original,
neither the game nor a player starts a storm in 2.0: what is left of that in the world's weather takes a random number and
makes nothing. Storms come only out of saved games and scenarios there, so the original's own have not been seen: what the port draws is checked against the code alone.

#### Calamities

A calamity (`EECC*`, [GAMECODE.md](GAMECODE.md)) does the damage and starts the effects; those only look. What
is seen of each:

| Calamity | What draws it |
| --- | --- |
| earthquake | several `EEE3DEarthquake`, one for each crack |
| volcano | `EEE3DVolcano`, the mountain; its smoke, fire and what it throws are `EEE3DParticleEmitter`, `EEE3DSmokeGenerator`, `EEE3DParticle`, `EEE2DParticle`, `EEE2DSmokePlume` and `EEE3DAdditivePass` |
| hurricane, anti matter storm | a unit that moves, with an `EEE3DHurricane` |
| plague, mech virus | `EEE3DDisease`, `EEE3DVirus` on each unit |
| `EECCLeprosy` (the priests' 1016) | many `EEE3DLinearProjectile` |

The volcano's model is made once (`004f494b`) from the six by six tiles of ground under it and a picture of 19 by 19 pixels: three
points for each tile, and one. The picture's alpha is the height over the highest ground, its colour the
mountain's in the middle; towards the edge the ground's own colour and height take over and the model fades out. While it
grows, each point goes from its height on the ground to that of the mountain, and shakes the more the nearer it is to the middle and
the less has grown. This is done **by the graphics thread** (`004f6838`), with random numbers of its own, so
the simulation's aren't touched. All other random numbers of effects are the effects' own as well.

A burning building is no effect of its own kind either: `EEEDamagedEffect` starts an emitter for each point it burns
at, and the flames and the smoke are `EEE2DParticle` and `EEE2DSmokePlume`. As it falls, `EEE3DDestructionSmoke` throws the dust.

#### For a remaster

What to replace, by what it's worth:

- **Particles** (`EEE2DParticle`, `EEE2DSmokePlume`, `EEE3DParticle`) are most of what is seen in a fight, tens of
  thousands of steps in the 100 seconds of `orders-fire`. The emitters' numbers are data and can stay; the particles can live on the
  graphics card alone, since nothing of the simulation asks for them. Then they can also be soft where they
  meet the ground, have light, and move between ticks.
- **Weather** can be drawn around the camera, in one call, with the storm's tiles as a mask. The limits of 65 and 1,400
  should go; the row's density is then what it says.
- **Cracks, fields, rings and marks** on the ground are models laid on it by hand. Decals do that better, and don't
  need the 0.01 that keeps them over the ground.
- **The volcano** can be a displacement of the ground, by a shader with the share grown as its input.
- **Fire and explosions** are pictures in a row, without light on what is around them. The effect's row says enough to
  put a light there.
- An effect's row names its texture or model, so new ones need no code. What is made in code has names of
  its own: `raindrop` and `snowflake` in `textures`, and the models of particles, cracks and fields.

`EEE3DTeleport` and `EEE3DTimeWarp` work only because units are drawn after the effects of the second list. A renderer
that sorts by itself has to do it another way: a plane that cuts the unit's model off gives the same picture.

Shaders can replace all of it but the numbers: a port can draw both batches in one, with
premultiplied alpha, sorted by distance, and needn't stop at 512.

**Under the mouse** (`EEUnitPicker`, `0050ec37`). A new renderer needs the same answer, or orders go
to other units. The picker has its own copy of the units that were listed, with their models:

1. Each is tried against the line under the mouse: first its boxes, 1.2 times as big as it is seen, then
   those that were hit by their triangles, at the usual size. Trees are at 0.9 both times.
2. One whose box but no triangle is hit is a *miss*. It counts only if it's smaller than 17 % of the
   screen's width, and never for a tree.
3. Of the hits the nearest is taken. Two within 3 units of depth count as equally near, and with the
   option for see-through things all do; then the kind decides: enemy, resource (when gatherers are
   selected), friend, mine, tree, building or wall, other. The misses are compared the same way.
4. A hit goes before a miss, unless something is selected and the miss is of a higher kind.

What is less than 0.35 opaque can't be picked, nor can projectiles and path points. The rectangle
(`0050e5ba`) takes what has its centre in it, or its bounding sphere and a point of the model, of a
coarser level of detail: units, or if there are none, one of the buildings.

What an entry says beyond a model's place and frame:

- A building under construction is scaled in height by its hit points over the most it can have,
  with the graphic of its building site beside it.
- Units whose class says so (`+0x1a0`) always face the camera: the yaw is the camera's less
  45 degrees.
- The status bar's value is -1 for none. Morale has the kinds 2, 5 and 6.
- Circles for ranges have a mode; `009128d0`, which looks like a switch for them, is only read.

**The music** goes by what the pass sees, every 250 ms: the share of units in view that fight.
None is calm (1). From calm, a share of a half or more starts the mood of battle (3), less that of
a skirmish (2). From 2 it takes 0.65 to get to 3, and 3 stays until nobody fights.
The numbers are the game's, the names are ours. More in view (a wide screen, a camera further
out) means a smaller share, so a port should count in the original's view, or accept it.

**A picture of the whole map** (`004ff1c1`, F9 with Ctrl or Alt) is put together from views
without perspective, side by side: it changes the camera, draws a frame, copies it, and puts
everything back. It zooms in by steps of 0.1 until a view fits the screen's surface, and halves the
picture's width when that isn't enough. In the scenario editor a view is 800x600. A new renderer
needs a target that can be read back, and a frame drawn on demand with the lists made again.

**Limits of the old one**, beside the table below: 512 units and 1536 trees, and what comes after
that in the rows of tiles, so at the near or far edge, is missing; one texture and one place of
the light per frame for all units; entries that keep what they aren't given (one bug comes from
it, [BUGS.md](BUGS.md)); the state of the world as the last tick left it.

## Where things are fixed

For the port, bigger resolutions, wide screens and more frames.

| What | Value | Where |
| --- | --- | --- |
| Resolution | registry `Game Window Width`, `Height`; bits `009193f4` | `00527b5a` reads them to `009193fc`, `009193f8`; `005392e9` finds the mode, or takes 800x600x16 if the screen hasn't got it |
| Menus | 1024x768 always | `00538b41` |
| Aspect ratio | the world's view is lines 35 to 1085 of a screen of **1600x1200 units**, scaled to the real one: 4:3 is built in | `005351e8`; the bars in `0050130d`; the interface's in `0050df0d` |
| Field of view | 30 degrees (`0082c710`) | `0051c9fc` to `0091328c`, used in `0051ee75`. `GEViewport` takes the tangent of half of it and its own aspect ratio (`src/lle/GEViewport.cpp`) |
| Zoom | from -0.1 (`0082c6e4`) to -20.5 (`0082c700`); to -42 (`0082c708`) in the scenario editor, in camera mode 3 and with `00919452`; from 0 (`0082c6e8`) in the editor | `0051ee75`, `0051da2d` |
| Pitch | from -5 (`0082c714`) at zoom 0 to -35 degrees (`0082c718`) at 1; in mode 3 from 0 | `0051da2d` |
| Yaw | 45 degrees, `0082c6e0` | |
| Height over the ground | at least 0.4 (`0082c6d4`), 0.1 in mode 3 | |
| Draw distance | 35 (`0082c704`), or 58 (`0082c70c`) where the zoom goes to -42 | `0051ce31`, which also finds the near plane, between 0.1 and 85 |
| Fog | the last part before the far plane | `005047b2` |
| Interface | its part of the z-buffer is cleared at fixed shares of the screen: right of 82.75 % and below 71.67 %, and the left 17 % when something is selected (`0082c470` to `0082c478`) | `0050df0d` |
| Cutscenes | bars leave 2.35:1 (`0082c300`) | `0050130d` |
| Without perspective | option `00919461`: distance -40, a square rectangle whatever the aspect ratio | `0051ee75` |
| Frame rate | none, `Sleep(1)`; vsync in the registry | `0050fe16` |
| Things in view | 512 units, 1536 simple objects | the lists |
| Status bars | by the window's width and height, one after the other: wide on a wide screen | `0050bc0b` |
| What a miss with the mouse may be | 17 % of `009193fc`, the width in pixels, or of 800 in the editor | `0050ec37` |
| Ground in view | 101x101 points, 12000 triangles, 5000 of water | [ENGINE.md](ENGINE.md) |

What follows from it:

- **Wide screens.** The 30 degrees are the **width's** (`GEViewport` divides
  the height's by the aspect ratio), so on a wide screen the game shows as much
  from left to right as on 4:3, and less from top to bottom. To show more, the
  angle has to grow with the aspect ratio: `2 * atan(tan(15°) * aspect / (4/3))`.
  Then more tiles and units are in view: the lists and the ground's points have
  to grow, and the effects' and the picker's use of the rectangle be checked.
  The interface is laid out for 4:3.
- **Further out.** The far plane, the fog and the limits all go together.
- **More frames than ticks.** The place for it is the entry of a unit
  (`00502622`): keep the last tick's place, turn and frame beside this one's
  and mix them when drawing. Nothing of the simulation has to change, and
  drawing already works only from the copies.
- **New models.** An entry refers to an `EEGraphicObject` and a `GEModel`; the
  maps by texture assume one texture for each model's material.

- **A window of any size.** Nothing keeps the size but `009193fc` and `009193f8`, and what is made from them
  once: the surfaces, the bars (`0050c1a2`), the fonts of the names (three steps, at 1280 and 1600), the
  interface's layout and the picker's 17 %. The camera takes its rectangle each frame. So
  a change of the window has to make those again, between two frames, and with the graphics thread's
  lock held. Sizes in pixels should go by the window's height alone. The menus stay
  1024x768, scaled.
- **A browser** has no thread that may block on another: a frame there is a tick if it's time,
  then the drawing, in one callback. The copies in the lists make that possible, as drawing never
  waits for the world. WebGL 2 has all that is listed above, but no fixed pipeline: fog, alpha test, the
  player's colour and the tint are a shader's work, for desktops too, so one renderer will do.
  Reading back (screenshots, the picture of the map) has to go through a target of its own.

## What is left

What is written: the threads (`EEGraphics`, `RTSGraphics`, `EEMouse`, `RTSMouse`,
`RTSMousePointer`), the camera, the frame's set-up, light and states in `EERenderObject`,
its choice of what is drawn with all the lists, screenshots, the
render objects, loading of an `EEGraphicObject`, what is under the mouse, and of the effects the
bases, all classes, `EEEDamagedEffect`, the marks for orders and `EEEffectManager`. Nothing of the graphics
thread's range is left.

Not known: what reads the event that is set after each tick, whether a screenshot can be
anything but a BMP (`00919467` is never seen set), and what `00919452` is for: it sends the
camera further out and is never seen set either.
