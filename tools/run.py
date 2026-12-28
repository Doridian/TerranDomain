#!/usr/bin/env python3
"""The original game, run under Wine on a hidden X display (docs/RUNNING.md).

  run.py play [--original] [--size WxH] [--movies] [--silent] [--tnl]
                                to play it yourself: in a window on your desktop,
                                heard, with our functions in it (make play;
                                --original: without them); returns when you quit.
                                --size: the window's, and so the largest
                                resolution the game offers (1024x768). Settings
                                and saved games are kept, in build/run-play/ and
                                its prefix
  run.py setup                  the Wine prefix, build/run/ and the registry
  run.py start [--visible] [--movies] [--sound] [--tnl] [--gog-ddraw]
               [--debug CHANNELS] [--timeout S]
               [--hook [--hooks-off NAMES] [--calls FILE] [--trace FILE]]
               [--option NAME=VALUE]... [--setting NAME=NUMBER]... [--no-wait] [SWITCH...]
                                setup, then the game in a Wine desktop on a fresh
                                Xvfb display (--visible: on $DISPLAY instead);
                                returns once its main menu, or a loaded game, is
                                on the screen. --movies: with the intro movies;
                                --sound: heard, not swallowed; --tnl: the other
                                renderer, DX7HRTnLDisplay.dll; --gog-ddraw: GOG's
                                ddraw.dll (doesn't work under Wine). SWITCHes are
                                the game's own, e.g. 'loadgame "name.ees"'
                                --hook: with our functions in it (make hook;
                                docs/HOOK.md), logged in the run directory's
                                hook.log. --hooks-off: these left the original's,
                                e.g. 'GEVector::Normalize lle:10001000-10002000',
                                or '* !ee'; --calls: counts of the calls to each
                                of ours; --trace: the probes' output
                                --option: a value of the registry's Game Options, a
                                number or a text ('Map Size=2'), for the next random
                                map; --setting: a number beside them (docs/RUNNING.md,
                                "The registry"); --no-wait: return once it's launched
  run.py shot [FILE]            a screenshot (default build/run/shot.png, or the
                                instance's run directory)
  run.py key KEY...             keys, by X keysym names (Return, Escape, s, ...)
  run.py type TEXT              text, typed (click the field first)
  run.py move X Y [--sync]      the game's cursor, to a pixel of the screenshot
  run.py click [X Y] [--sync] [--button N] [--hold S]
                                a mouse click (button 3 is the right one). --sync:
                                find the cursor again, needed once after a game
                                starts or loads, which puts it in the middle
  run.py drag X Y X2 Y2 [--button N]
                                the button held from one place to the other
  run.py stop                   the game, the prefix's Wine processes and our Xvfb

The prefix is $TD_WINEPREFIX, or ~/.local/share/terrandomain/wine-game. It
holds nothing but this game, so stop's `wineserver -k` touches nothing else.
build/run/ holds copies of the player's files from orig/ (clones where the
file system can), so nothing the game writes can reach orig/.

Several games run side by side as instances: with $TD_RUN=NAME, every command
works on its own run directory, build/run-NAME/, and its own prefix, the
default one's path with -NAME after it (made the first time). One prefix
serves one game at a time, so each instance has one.
"""
from __future__ import annotations

import argparse
import json
import os
import shutil
import signal
import subprocess
import sys
import time
from pathlib import Path
from typing import TypedDict

ROOT = Path(__file__).resolve().parent.parent
ORIG = ROOT / "orig" / "ee"
PLAY = sys.argv[1:2] == ["play"]
INSTANCE = os.environ.get("TD_RUN", "play" if PLAY else "")
if INSTANCE and not INSTANCE.replace("-", "").replace("_", "").isalnum():
    raise SystemExit(f"run: TD_RUN={INSTANCE!r}: letters, digits, - and _ only")
SUFFIX = f"-{INSTANCE}" if INSTANCE else ""
RUN = ROOT / "build" / f"run{SUFFIX}"
STATE = RUN / "state.json"
PREFIX = Path(str(Path(os.environ.get("TD_WINEPREFIX")
                       or Path.home() / ".local" / "share" / "terrandomain" / "wine-game")) + SUFFIX)
PROGRAM = "Empire Earth.exe"
HOOK = ROOT / "build" / "hook"
LOADER = "tdload.exe"
WIDTH, HEIGHT = 1024, 768
# The game moves its cursor by the mouse's motion times (width / 640 *
# sensitivity + 1/16) * 4 (ee:00510e5d), over the smallest motion seen so far.
# 15 makes that 1 at the scenario editor's 800x600 and 1.21 at 1024x768. It
# mustn't be less than 1: Wine keeps the pointer in the game's window, so the
# cursor wouldn't get to the right and lower edges
SENSITIVITY = 15
KEY = r"Software\SSSI\Empire Earth"
# by keycode: by name, xdotool holds Alt with them, and then Wine sometimes keeps the key from DirectInput
KEYCODES = {**{f"F{n}": str(66 + n) for n in range(1, 11)}, "F11": "95", "F12": "96",
            "KP_Add": "86", "KP_Subtract": "82", "KP_Multiply": "63", "KP_Divide": "106"}


class State(TypedDict, total=False):
    """state.json: a started game's display, and our Xvfb's pid (None: --visible)."""
    display: str
    xvfb: int | None
    network: int        # the process that holds the private network
    game: int           # the game's Wine process
    synced: list[int] | None    # the game's resolution when the cursor was last found


# an ALSA with one device, which swallows everything
SILENT = """pcm.!default { type null }
ctl.!default { type null }
"""


def env(display: str | None = None, gog_ddraw: bool = False, debug: str | None = None,
        sound: bool = False) -> dict[str, str]:
    e = dict(os.environ)
    e["WINEPREFIX"] = str(PREFIX)
    e["WINEDEBUG"] = debug or "-all"
    # no Mono/Gecko prompts; Wine's own DirectDraw unless asked
    # and no devices: Wine opens every serial port as it starts them, and closing one can take
    # Linux half a minute. The game uses none
    e["WINEDLLOVERRIDES"] = "mscoree,mshtml,winedevice.exe=;ddraw=" + ("n,b" if gog_ddraw else "b")
    # llvmpipe's threads each take 8 MB of stack, one per core by default: on a
    # 32-core machine the 2 GB address space runs out as the menu comes up
    e.setdefault("LP_NUM_THREADS", "4")
    if not sound:
        e["ALSA_CONFIG_PATH"] = str(RUN / "silent.conf")
    e.pop("WAYLAND_DISPLAY", None)
    e.pop("DISPLAY", None)
    if display:
        e["DISPLAY"] = display
    return e


def winpath(path: str | Path) -> str:
    # Wine maps / to Z:
    return "Z:" + str(path).replace("/", "\\")


def private_network() -> tuple[list[str], int]:
    """A network with nothing but a loopback device, as a game that finds
    another's port (UDP 33334) taken crashes (docs/BUGS.md): what goes in front
    of a command to run it in there, and the pid of the process that holds it.
    All of a prefix's Wine commands go into the same one: the sockets are
    wineserver's, which the first of them starts, and it can't control a process
    of another user namespace. Never Xvfb: from in there it can't see which
    displays are taken, and puts its socket in the place of the desktop's."""
    given = os.environ.get("TD_NETWORK")
    if given:       # tools/netgame.py's, for this instance among others; it ends it
        return ["nsenter", "-t", given, "-U", "-n", "-u", "--preserve-credentials"], 0
    need("unshare", "nsenter", "ip", "sleep")
    holder = subprocess.Popen(["unshare", "--map-current-user", "--net", "--keep-caps", "sh", "-c",
                               "ip link set lo up && echo up && exec sleep infinity >&-"],
                              stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL,
                              text=True, start_new_session=True)
    assert holder.stdout
    if holder.stdout.readline().strip() != "up":
        holder.kill()
        raise SystemExit("run: no private network (unshare, ip)")
    return ["nsenter", "-t", str(holder.pid), "-U", "-n", "--preserve-credentials"], holder.pid


def need(*tools: str) -> None:
    missing = [t for t in tools if not shutil.which(t)]
    if missing:
        raise SystemExit(f"run: missing {', '.join(missing)} (docs/RUNNING.md)")


def registry(sound: bool = False, rasterizer: str = "Direct3D", options: dict[str, str] | None = None,
             play: bool = False, settings: dict[str, str] | None = None) -> str:
    """REGEDIT4 text for the values we set. The game creates every value it
    misses with its default (ee:00527b5a), so these are only ours. A player's
    (play) stay as the game last saved them."""
    def esc(s: str) -> str:
        return s.replace("\\", "\\\\").replace('"', '\\"')

    def dword(v: int) -> str:
        return f"dword:{v:08x}"

    volume, directory = winpath(RUN).split(":", 1)
    ours = {"Game Window Width": dword(WIDTH), "Game Window Height": dword(HEIGHT),
            "Game Bit Depth": dword(32), "Texture Bit Depth": dword(32)}
    if not play:
        ours |= {"Wait for VSync": dword(0), "Mouse Sensitivity": dword(SENSITIVITY), "Side Scroll Speed": dword(0)}
    elif played_before():
        ours = {}
    ours |= {k: dword(int(v)) for k, v in (settings or {}).items()}
    keys: list[tuple[str, dict[str, str]]] = [
        (f"HKEY_CURRENT_USER\\{KEY}",
         {"Installed From Volume": f'"{volume}:"',
          "Installed From Directory": f'"{esc(directory)}\\\\"',
          "Rasterizer Name": f'"{rasterizer}"', **ours}),
        (r"HKEY_CURRENT_USER\Software\Wine\Drivers", {"Audio": "-" if sound else '"alsa"'}),
        # a crash's report goes to wine.log, not to a dialog
        (r"HKEY_CURRENT_USER\Software\Wine\WineDbg", {"ShowCrashDialog": dword(0)}),
        (f"HKEY_CURRENT_USER\\{KEY}\\Game Options",
         {k: dword(int(v)) if v.isdigit() else f'"{esc(v)}"' for k, v in (options or {}).items()}),
    ]
    lines = ["REGEDIT4", ""]
    for key, values in keys:
        lines.append(f"[{key}]")
        lines += [f'"{name}"={value}' for name, value in values.items()]
        lines.append("")
    return "\r\n".join(lines) + "\r\n"


def played_before() -> bool:
    try:
        return KEY.replace("\\", "\\\\") in (PREFIX / "user.reg").read_text(errors="replace")
    except OSError:
        return False


def copy_game() -> None:
    """orig/ee into the run directory: only what isn't there yet, so the
    game's own files (saves, players, logs) stay."""
    RUN.mkdir(parents=True, exist_ok=True)
    subprocess.run(["cp", "-r", "--update=none", "--reflink=auto", "--no-preserve=mode",
                    f"{ORIG}/.", str(RUN)], check=True)


def cmd_setup(args: argparse.Namespace, display: str | None = None, network: list[str] | None = None) -> None:
    """On DISPLAY, the game's Wine session goes on from this one (starting one
    can take half a minute). With none, waits for it to end: a session started
    on another display, or none, keeps that one's size."""
    need("wine", "wineboot", "wineserver")
    if not (ORIG / PROGRAM).exists():
        raise SystemExit("run: no orig/ (make import)")
    copy_game()
    (RUN / "silent.conf").write_text(SILENT)
    if not args.movies:
        # a movie the game doesn't find is skipped (ee:00538867)
        shutil.rmtree(RUN / "Data" / "Movies", ignore_errors=True)
    e = env(display)
    if not (PREFIX / "system.reg").exists():
        PREFIX.parent.mkdir(parents=True, exist_ok=True)
        print(f"run: new Wine prefix {PREFIX}")
        subprocess.run([*(network or []), "wineboot", "-i"], env=e, check=True,
                       stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    reg = RUN / "td.reg"
    reg.write_text(registry(args.sound, "Direct3D Hardware TnL" if args.tnl else "Direct3D",
                            dict(o.split("=", 1) for o in args.option), PLAY,
                            dict(o.split("=", 1) for o in args.setting)), newline="")
    regedit = "C:\\windows\\syswow64\\regedit.exe"
    if not (PREFIX / "drive_c" / "windows" / "syswow64").exists():
        regedit = "regedit"   # a 32-bit prefix
    subprocess.run([*(network or []), "wine", regedit, "/S", winpath(reg)], env=e, check=True,
                   stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    if not display:
        subprocess.run(["wineserver", "-w"], env=e, check=False)


def prefix_busy() -> int | None:
    """The pid of a wineserver already serving our prefix (another checkout's
    run, say): a second game would open its window on that one's display."""
    for proc in Path("/proc").iterdir():
        if not proc.name.isdigit():
            continue
        try:
            if (proc / "comm").read_text().strip() != "wineserver":
                continue
            environ = (proc / "environ").read_bytes().split(b"\0")
        except OSError:
            continue
        if f"WINEPREFIX={PREFIX}".encode() in environ:
            return int(proc.name)
    return None


def load_state() -> State:
    try:
        return json.loads(STATE.read_text())
    except (OSError, ValueError):
        return {}


def display_env() -> dict[str, str]:
    st = load_state()
    if "display" not in st:
        raise SystemExit("run: not started (run.py start)")
    return {**os.environ, "DISPLAY": st["display"]}


def xdotool(*args: str, check: bool = True) -> str:
    return subprocess.run(["xdotool", *args], env=display_env(),
                          check=check, capture_output=True, text=True).stdout


def start_xvfb() -> tuple[str, int]:
    need("Xvfb")
    r, w = os.pipe()
    proc = subprocess.Popen(["Xvfb", "-displayfd", str(w), "-screen", "0",
                             f"{WIDTH}x{HEIGHT}x24", "-nolisten", "tcp"],
                            pass_fds=(w,), stdout=subprocess.DEVNULL,
                            stderr=subprocess.DEVNULL, start_new_session=True)
    os.close(w)
    with os.fdopen(r) as f:
        number = f.readline().strip()
    if not number:
        proc.kill()
        raise SystemExit("run: Xvfb didn't start")
    # with -displayfd Xvfb writes no lock file, so one that's there is another server's
    lock = Path(f"/tmp/.X{number}-lock")
    if lock.exists() and lock.read_text().strip() != str(proc.pid):
        proc.kill()
        raise SystemExit(f"run: Xvfb took display :{number}, which is another server's")
    return f":{number}", proc.pid


def cmd_start(args: argparse.Namespace) -> None:
    if not PLAY:
        need("xdotool", "import")
    if not args.hook and (args.hooks_off or args.calls or args.trace):
        raise SystemExit("run: --hooks-off, --calls and --trace need --hook")
    if args.hook and not (HOOK / LOADER).exists():
        raise SystemExit("run: no build/hook/ (make hook)")
    if load_state().get("display"):
        raise SystemExit("run: already started (run.py stop)")
    busy = prefix_busy()
    if busy:
        raise SystemExit(f"run: {PREFIX} is in use (wineserver {busy}): stop that run first")
    display: str | None
    xvfb: int | None
    if args.visible:
        display, xvfb = os.environ.get("DISPLAY"), None
        if not display:
            raise SystemExit("run: --visible needs $DISPLAY")
    else:
        display, xvfb = start_xvfb()
    RUN.mkdir(parents=True, exist_ok=True)
    network, holder = private_network()
    STATE.write_text(json.dumps({"display": display, "xvfb": xvfb, "network": holder}))
    cmd_setup(args, display, network)
    name = PROGRAM
    e = env(display, args.gog_ddraw, args.debug, args.sound)
    if args.hook:
        name = LOADER
        for f in (LOADER, "tdhook.dll"):
            shutil.copy(HOOK / f, RUN / f)
        e["TD_HOOKS_OFF"] = args.hooks_off
        for variable, file in (("TD_HOOK_CALLS", args.calls), ("TD_HOOK_TRACE", args.trace)):
            if file:
                e[variable] = winpath(Path(file).resolve())
    else:       # the game loads every DLL beside it, to see if it's a plug-in: the last run's hook, too
        for f in (LOADER, "tdhook.dll"):
            (RUN / f).unlink(missing_ok=True)
    log = open(RUN / "wine.log", "w")
    program = [winpath(RUN / name)]
    if args.switches:
        # the game splits its command line at the quotes, and Wine would escape
        # them in an argument: a batch file passes the line as it is
        (RUN / "td.bat").write_text(f'@"{name}" {" ".join(args.switches)}\r\n', newline="")
        program = ["cmd", "/c", "td.bat"]
    game = subprocess.Popen([*network, "wine", "explorer", f"/desktop=TD,{args.size or f'{WIDTH}x{HEIGHT}'}", *program],
                     cwd=RUN, env=e,
                     stdout=log, stderr=subprocess.STDOUT, start_new_session=True)
    STATE.write_text(json.dumps({**load_state(), "game": game.pid}))
    if args.no_wait:
        return
    deadline = time.time() + args.timeout
    while time.time() < deadline:
        if in_menu():
            print(f"run: up on {display}")
            return
        if game.poll() is not None:
            cmd_stop(args)
            raise SystemExit(f"run: the game quit at once ({RUN / 'wine.log'})")
        time.sleep(1)
    cmd_stop(args)
    raise SystemExit(f"run: no main menu after {args.timeout}s ({RUN / 'wine.log'})")


def game_runs() -> bool:
    """The game itself, of our prefix: its loader and Wine's desktop end at other times."""
    for proc in Path("/proc").iterdir():
        if proc.name.isdigit():
            try:
                if (PROGRAM.encode() in (proc / "cmdline").read_bytes()
                        and f"WINEPREFIX={PREFIX}".encode() in (proc / "environ").read_bytes().split(b"\0")
                        and b"explorer" not in (proc / "cmdline").read_bytes()):
                    return True
            except OSError:
                pass
    return False


def cmd_play(args: argparse.Namespace) -> None:
    args.visible = args.no_wait = True
    args.hook, args.sound = not args.original, not args.silent
    signal.signal(signal.SIGTERM, lambda *_: sys.exit("run: stopped"))
    if load_state().get("display") and not prefix_busy():
        cmd_stop(args)      # left by one that was killed
    cmd_start(args)
    print("run: starting; this returns when you quit the game", flush=True)
    try:
        deadline = time.time() + args.timeout
        while not game_runs():
            if time.time() > deadline:
                raise SystemExit(f"run: the game didn't start ({RUN / 'wine.log'})")
            time.sleep(1)
        while game_runs():
            time.sleep(1)
    except KeyboardInterrupt:
        pass
    finally:
        cmd_stop(args)
    if "Unhandled" in (RUN / "wine.log").read_text(errors="replace"):
        print(f"run: the game crashed: {RUN / 'wine.log'}, {RUN / 'hook.log'}")


def in_menu() -> bool:
    """The main menu is up: it fills the screen, which the splash window and
    the movies (640x480) leave plain in the lower right corner."""
    out = subprocess.run(["import", "-window", "root", "-crop", "100x100+900+660", "-format", "%k", "info:"],
                         env=display_env(), capture_output=True, text=True).stdout
    return out.strip().isdigit() and int(out) > 500


def game_size() -> tuple[int, int]:
    """The game's resolution now: 1024x768 in the menus and most games, 800x600 in the scenario editor."""
    for window in xdotool("search", "--name", "^Empire Earth$", check=False).split():
        size = dict(line.split("=", 1) for line in xdotool("getwindowgeometry", "--shell", window, check=False).splitlines())
        if int(size.get("WIDTH", 0)) >= 640:
            return int(size["WIDTH"]), int(size["HEIGHT"])
    return WIDTH, HEIGHT


def sync(width: int, height: int) -> None:
    """The game's cursor and the pointer both into the top left corner. The
    1-pixel steps set the smallest motion; then right across and back, since
    the cursor stops at the edges and moves a little further than the pointer."""
    for x, y in ((500, 500), (501, 501), (0, 0), (width - 1, height - 1), (0, 0)):
        xdotool("mousemove", str(x), str(y))
        time.sleep(0.04)


def move(x: int, y: int, again: bool = False) -> None:
    st = load_state()
    width, height = game_size()
    if again or st.get("synced") != [width, height]:
        sync(width, height)
        STATE.write_text(json.dumps({**st, "synced": [width, height]}))
    # the same for both: all of the game's resolutions here are 4:3
    scale = (width / 640 * SENSITIVITY / 100 + 1 / 16) * 4
    xdotool("mousemove", str(round(x / scale)), str(round(y / scale)))


def cmd_move(args: argparse.Namespace) -> None:
    move(args.x, args.y, args.sync)


def cmd_shot(args: argparse.Namespace) -> None:
    need("import")
    path = Path(args.file or RUN / "shot.png")
    subprocess.run(["import", "-window", "root", str(path)], env=display_env(), check=True)
    print(path)


def cmd_click(args: argparse.Namespace) -> None:
    if args.at:
        if len(args.at) != 2:
            raise SystemExit("run: click X Y")
        move(*args.at, args.sync)
        time.sleep(0.2)
    xdotool("mousedown", args.button)
    time.sleep(args.hold)
    xdotool("mouseup", args.button)


def cmd_drag(args: argparse.Namespace) -> None:
    x, y, x2, y2 = args.at
    move(x, y)
    time.sleep(0.2)
    xdotool("mousedown", args.button)
    time.sleep(0.2)
    steps = 10
    for i in range(1, steps + 1):
        move(x + (x2 - x) * i // steps, y + (y2 - y) * i // steps)
        time.sleep(0.05)
    time.sleep(0.2)
    xdotool("mouseup", args.button)
    # with the left button the game keeps its cursor in the view and lets it lag behind (ee:00510e5d)
    STATE.write_text(json.dumps({**load_state(), "synced": None}))


def cmd_stop(args: argparse.Namespace) -> None:
    st = load_state()
    if not st:
        print("run: not started")   # the prefix may be another checkout's
        return
    subprocess.run(["wineserver", "-k"], env=env(), check=False,
                   stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    for pid in (st.get("xvfb"), st.get("network")):
        if pid:
            try:
                os.kill(pid, signal.SIGTERM)
            except ProcessLookupError:
                pass
    STATE.unlink(missing_ok=True)


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    s = sub.add_parser("setup")
    s.set_defaults(movies=False, sound=False, tnl=False, option=[], setting=[])
    s = sub.add_parser("play")
    s.add_argument("--original", action="store_true")
    s.add_argument("--size", metavar="WxH")
    s.add_argument("--movies", action="store_true")
    s.add_argument("--silent", action="store_true")
    s.add_argument("--tnl", action="store_true")
    s.set_defaults(gog_ddraw=False, debug=None, timeout=60, hooks_off="", calls=None, trace=None, option=[], setting=[], switches=[])
    s = sub.add_parser("start")
    s.add_argument("--visible", action="store_true")
    s.add_argument("--movies", action="store_true")
    s.add_argument("--sound", action="store_true")
    s.add_argument("--tnl", action="store_true")
    s.add_argument("--gog-ddraw", action="store_true")
    s.add_argument("--debug", metavar="CHANNELS", help="WINEDEBUG, e.g. +relay,-heap")
    s.add_argument("--timeout", type=int, default=240)
    s.add_argument("--hook", action="store_true")
    s.add_argument("--hooks-off", metavar="NAMES", default="")
    s.add_argument("--calls", metavar="FILE")
    s.add_argument("--trace", metavar="FILE")
    s.add_argument("--option", metavar="NAME=VALUE", action="append", default=[])
    s.add_argument("--setting", metavar="NAME=NUMBER", action="append", default=[])
    s.add_argument("--no-wait", action="store_true")
    s.set_defaults(size=None)
    s.add_argument("switches", nargs="*")
    s = sub.add_parser("shot")
    s.add_argument("file", nargs="?")
    s = sub.add_parser("key")
    s.add_argument("keys", nargs="+")
    s = sub.add_parser("type")
    s.add_argument("text")
    s = sub.add_parser("move")
    s.add_argument("x", type=int)
    s.add_argument("y", type=int)
    s.add_argument("--sync", action="store_true")
    s = sub.add_parser("click")
    s.add_argument("at", nargs="*", type=int, metavar="X Y")
    s.add_argument("--button", default="1")
    s.add_argument("--sync", action="store_true")
    s.add_argument("--hold", type=float, default=0.15, metavar="S")
    s = sub.add_parser("drag")
    s.add_argument("at", nargs=4, type=int, metavar="X")
    s.add_argument("--button", default="1")
    sub.add_parser("stop")
    args = ap.parse_args()
    if args.cmd == "key":
        xdotool("key", "--delay", "100", *("+".join(KEYCODES.get(k, k) for k in keys.split("+")) for keys in args.keys))
    elif args.cmd == "type":
        xdotool("type", "--delay", "120", args.text)
    else:
        {"setup": cmd_setup, "start": cmd_start, "shot": cmd_shot, "move": cmd_move, "click": cmd_click, "drag": cmd_drag,
         "stop": cmd_stop, "play": cmd_play}[args.cmd](args)


if __name__ == "__main__":
    main()
