# The interface, played by lists of steps

The recordings ([REPLAY.md](REPLAY.md)) give the simulation orders and compare its state. They never open a form. This does:
the game's menus, its panels and the scenario editor are used with the mouse and the keyboard, by a
list of steps, once with our functions and once with the original's. After each step both have to show the same,
and at the end the simulation's ticks and the files that were written have to be the same.

```
make interface                                # every list; JOBS=4, STEPS="config/ee/interface/setup.steps"
tools/drive.py check LIST --bisect            # and which of our functions is to blame
tools/drive.py check LIST --chance            # the original against itself: what differs then is chance
tools/drive.py check LIST --pictures          # the pictures as well, where the list takes any
tools/drive.py open LIST; tools/drive.py do 'click 3' 'form 8'; tools/drive.py shot x.png; tools/drive.py stop
```

`open` and `do` are for writing a list: the game stays, takes each step as it's given and says what has changed.
`save` writes the steps so far into a file. The lists are in `config/ee/interface/`; what comes out is in
`build/interface/NAME.ours` and `.original`, which can be compared with `diff`. No window of the desktop is used.

## Steps

One a line; a control is given by its number in the form (`UIForm::GetControl`, and [GAMECODE.md](GAMECODE.md)
has many). `#` begins a comment.

| step | |
| --- | --- |
| `form N [SECONDS]` | waits until this form is on top; -1 is the scenario editor, or a message in front of any form |
| `click C [.X .Y] [right\|middle] [double]` | in its middle, or at these parts of its width and height |
| `over C` | the mouse goes there, and the help text shows |
| `at X Y`, `move X Y`, `drag X Y X2 Y2` | the same at a place of the screen; with a button as for `click` |
| `pick C LINE [double]` | a line of a list, which is scrolled to it, or of a combo box |
| `wheel N` | |
| `key a+b [double]`, `hold K`, `release K`, `type TEXT` | |
| `sweep FIRST [LAST [LINES]]` | goes through the controls: the help text of each, every setting of check boxes and sliders, each line of a list up to LINES. Buttons aren't pressed |
| `unit PLAYER CLASS [WHICH]` | the camera goes to such a unit, and it's clicked where it can be hit |
| `buttons FIRST LAST` | presses each button of that unit's panel, lets two ticks pass and ends the mode it is in; the unit is chosen again whenever the panel has changed |
| `do ORDER FIELDS` | an order as `tools/orders.py` writes them, without a tick: `do HackANewUnit 34 40.0 10.0 1` |
| `ticks N` | the simulation goes on for N ticks. It stands still otherwise |
| `look X Y` | the camera goes to a tile |
| `loaded` | the editor has read what it reads by itself |
| `units PLAYER` | writes his units down |
| `picture NAME`, `wait MS` | |

Lines of a recording (`seed`, `start random`, `option`, `computers`; with tabs) start a game without the menus.
`files LIST` (with a tab) puts there what the game wrote with another list: ours gets the original's files, the original
ours, and both have to go on alike.

## How it works

`hook/ee/drive.cpp`. The main thread's loop calls `00661889` to read the mouse and the keyboard and to tell the
forms; a probe puts the steps in front of it, on a fiber of their own, so that a step is written as one function
though the loop goes round many times. The devices are ours: DirectInput's, with nothing but the steps' motions and
buttons in them. So everything after that is the game's own way, from `ISMouse` on.

After a step it waits until the forms haven't changed for 160 ms, until an order has gone to the server and back,
and until frames were drawn. Then it writes what the form on top has: for each control its class, place, texts, picture,
colors, state, lines, selection. Only lines that changed are written.

What had to be taken out for two runs to be the same:

- **Help texts and panels go by the clock.** They come at once here, and the panels look for changes 100 times a second.
- **A click's order, and those of the computer players, come back from the server** a communications tick or several
  later. Time stands until they have. With less than that, 14 units of `game-resign` came a tick earlier or later,
  with the original as with ours.
- **The server's interval is 12 ms**, not 8 as in a network game's harness. Its tuning takes 10 off now and then
  (lle:100551b1), and of 8 that leaves 4,294,967,294: the next pause waited that long to be answered, and no order went out.
- **The end of a scenario's test catches up** with every tick the server has sent. Here the server slows down then: at
  the harness's pace the simulation never caught up, and the game hung.
- **Two clicks are double by the clock**: here if the step says so.
- **The game goes on by itself**: here for `ticks`. While it stands still, orders are still carried out.
- **The editor seeds its chance with `TMGetTime`**: plants, random maps without a number. That stands still for
  the forms' thread while the editor is open.
- **A frame empties the list of what the mouse can hit** (`EEUnitPicker`) and fills it again. A click or a rectangle
  in between misses some units, in the original as well: the forms' thread doesn't wait. Here the frames wait for a click.
- **The editor puts down what the last frames have shown under the mouse**, so a click there waits for four frames.
- Lines of chat, the label for the frames a second, and the editor's line about what it is loading, aren't compared.
- In scenarios and saved games, the fields of `CHANCE` in `tools/drive.py`: dates, times, checksums over them, and what was
  never written to. `check --chance` found them.
- The hook's two `fix`es ([HOOK.md](HOOK.md)) stay on for the original: without them it crashes on the way out of the editor.
- A form that takes its time to open or close may do so in the step or in the `form N` after it.

- `sweep` in a game leaves out controls 28 and 29, `EEUICSelectUnits` and `EEUICCommandUnits`. They are rectangles without a size
  in the corner of the view, which change when they are pointed at, so which of them the mouse is over goes by the moment.
  `game-resign` differed there once in some 70 games of ours; the original alone shows both answers, by the steps before.

If it says that a list differs, play it with `--chance` first.

`campaigns` often ends with `crashed`, with ours as with the original's functions alone (2026-12-28: 11 of 20 runs, at the step
that starts the learning scenario or, once, after the last). That's Wine's: its drawing thread (`wined3d_cs`) asks for another
64 MB of the graphics' memory, which the processor's own OpenGL keeps in the game's 32 bits of address space, gets
`GL_OUT_OF_MEMORY`, and writes to address 0. `check` fails then, also if both crashed at the same step: play the list again. The
nine runs that got through were all the same.

A function broken on purpose (`EEUIELEDecChangeColor::ProcessEvent`, which takes the player's color before his in the set-up
of a game; status `fix` in `hooks.tsv`) was found at the step that clicks it, and named out of 2,325. It took a line more
first: nothing said what color a control has behind it. What the screen shows beyond the forms' controls, the map with its
units, isn't compared either, except by `--pictures`.

## The state of it

December 2026: 27 lists, all the same with our functions as with the original's. 10,289 of ours were called, 2,667 of them
by no recording.

| lists | what they go through |
| --- | --- |
| `settings`, `setup`, `campaigns`, `civilization`, `multiplayer` | the main menu's forms; of a network game only the first |
| `game-forms`, `game-keys`, `game-saves`, `game-end`, `game-resign` | a game's menu, diplomacy, tributes, chat, hot keys, saving and loading, the statistics after it |
| `panels-early` to `panels-future`, `panels-sea` | the panels of units and buildings, epoch by epoch, each button pressed |
| `editor-map`, `-paint`, `-units`, `-players`, `-objects`, `-texts` | the editor's pages and tools |
| `editor-conditions`, `editor-effects-*` | triggers: conditions and effects of every kind, and a test of the scenario |
| `editor-campaign`, `editor-load` | the campaign editor; both load what the other saved |

Not covered: a network game's lobby (hosting from the form `multiplayer` opens doesn't bring it up here), WON's forms, a gate in
a wall that citizens built, and the map as it is drawn.
