#!/usr/bin/env python3
"""The game's interface, played by lists of steps, with our functions and with the original's (docs/INTERFACE.md).

  drive.py check [STEPS...] [--jobs N] [--pictures] [--bisect]
                    each list (default: all of config/ee/interface/) twice, with every function of ours (make hook)
                    and with none: after each step the open forms' controls must show the same, and the
                    simulation be in the same state after each tick. Says at which step they differ.
                    --pictures: what's on the screen, too; --bisect: and the function to blame
  drive.py play STEPS [--hooks-off NAMES] [--calls FILE] [--pictures] [--out FILE]
                    once
  drive.py bisect STEPS [--jobs N]
  drive.py open [STEPS] [--hooks-off NAMES] [--calls FILE] [--instance N]
                    a game that goes through the steps and then waits for more
  drive.py do 'STEP' ... [--instance N]
                    gives it some, and prints what each has changed
  drive.py shot FILE [--instance N]
  drive.py save FILE [--instance N]     the steps it was given
  drive.py stop

The steps are in docs/INTERFACE.md. Every game is an instance of its own (tools/run.py, TD_RUN=drive-NAME-N).
"""
from __future__ import annotations

import argparse
import os
import re
import shutil
import signal
import subprocess
import sys
import time
from pathlib import Path
from typing import NamedTuple

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import orders  # noqa: E402
import replay  # noqa: E402
import scn  # noqa: E402
import ssa  # noqa: E402
import run  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
LISTS = ROOT / "config" / "ee" / "interface"
OUT = ROOT / "build" / "interface"
NAME = replay.NAME.replace("replay", "drive")
WRITTEN = ("Data/Saved Games", "Data/Scenarios", "Data/Campaigns", "Users")       # where the game puts files
STALL = 120         # seconds without a step done


DATED = re.compile(r"(QuickSave|AutoSave) \d{4}\.[\d. -]+h[\d.]+m[\d.]+s")     # a file's name with the time in it

RATE = " id 797 "           # the label for the frames a second, which comes and changes by the clock
FIXES = ("ee:00540bed", "lle:10057f9d")     # hooks.tsv's: the hook's DLL, or Wine, breaks these in the original


class Step(NamedTuple):
    number: int         # its line
    text: str
    lines: list[str]    # what was there after it


class Played(NamedTuple):
    path: Path
    steps: list[Step]
    end: str            # end, or what went wrong


def read(path: Path) -> Played:
    steps: list[Step] = []
    end = ""
    text = path.read_text(encoding="cp1252", errors="replace") if path.exists() else ""
    for line in DATED.sub(r"\1", text).splitlines():
        if line.startswith("step "):
            _, n, text = line.split(" ", 2)
            steps.append(Step(int(n), text, []))
        elif line == "end":
            end = "end"
        elif line.startswith("failed "):
            end = line
        elif line not in ("", "done") and RATE not in line and not line.startswith(("# ", "picture ")) and steps or line.startswith("# failed"):
            steps[-1].lines.append(line)
    return Played(path, steps, end)


def options(steps: Path) -> dict[str, str]:
    """The registry's Game Options: always all of them, as the menus show and keep them."""
    given = {}
    for line in steps.read_text().splitlines():
        c = line.split("\t")
        if c[0] == "option":
            given[c[1]] = c[2]
    return {**replay.OPTIONS, **given}


def clear(instance: str) -> None:
    """What the games before left where the forms show it: saved games, players, recordings of scores.
    The registry too: its prefix keeps the settings that the last game changed."""
    where = ROOT / "build" / f"run-{instance}"
    for name in WRITTEN:
        shutil.rmtree(where / name, ignore_errors=True)
    prefix = Path(replay.prefix(instance))
    if (prefix / "user.reg").exists():
        text = (prefix / "user.reg").read_text(encoding="latin-1")
        key = run.KEY.replace("\\", "\\\\")
        text = re.sub(r"\n\[" + re.escape(key) + r"[^\n]*\n(?:(?!\[).*\n)*", "\n", text)
        (prefix / "user.reg").write_text(text, encoding="latin-1")


def needs(lines: list[str]) -> list[str]:
    return [line.split("\t")[1] for line in lines if line.startswith("files\t")]


def ready(lines: list[str]) -> list[str]:
    """For the hook: `do NAME FIELDS` is an order as tools/orders.py writes them, given at once."""
    out = []
    for line in lines:
        if line.startswith("do "):
            made = next(l for l in orders.make([f"do 0 {line[3:]}"]) if l.startswith("order"))
            line = f"send {made.split(chr(9))[4]} # {line}"
        out.append(line)
    return out


def launch(steps: Path, instance: str, out: Path, hooks_off: str, calls: Path | None, follow: bool = False) -> None:
    out.parent.mkdir(parents=True, exist_ok=True)
    for p in (out, Path(f"{out}.taken"), Path(f"{out}.hash"), calls):
        if p:
            p.unlink(missing_ok=True)
    clear(instance)
    files = steps.with_suffix("")
    lines = ready(steps.read_text().splitlines())
    if not any(line.startswith("seed\t") for line in lines):
        lines.append("seed\t1")             # of a game that a step starts
    if not follow:
        steps = out.with_suffix(".list")
        steps.write_text("\n".join(lines) + "\n")
    where = ROOT / "build" / f"run-{instance}"
    if files.is_dir():                      # what the list needs in the game's folder
        shutil.copytree(files, where, dirs_exist_ok=True)
    for name in needs(lines):               # or what the game itself wrote with another list: ours reads the original's
        shutil.copytree(files_of(OUT / f"{name}.{'ours' if hooks_off == '*' else 'original'}"), where, dirs_exist_ok=True)
    env = {"TD_REPLAY": replay.winpath(steps), "TD_REPLAY_HASH": replay.winpath(Path(f"{out}.hash")),
           "TD_REPLAY_LIVE": "2", "TD_REPLAY_DRAW": "1", "TD_STEPS": replay.winpath(steps),
           "TD_STEPS_OUT": replay.winpath(out), "TD_STEPS_FOLLOW": str(int(follow))}
    if hooks_off == "*":                    # what the hook's DLL or Wine breaks in the original stays mended
        hooks_off += "".join(f" !{f}" for f in FIXES)
    args = ["start", "--hook", "--no-wait", "--hooks-off", hooks_off]
    args += [f"--option={k}={v}" for k, v in options(steps).items()]
    if calls:
        args += ["--calls", str(calls)]
    replay.run_py(instance, *args, env=env)


def shot(instance: str, file: Path) -> None:
    replay.run_py(instance, "shot", str(file))


def files_of(out: Path) -> Path:
    return out.with_name(out.name + ".files")


def play(steps: Path, instance: str, out: Path, hooks_off: str = "", calls: Path | None = None,
         pictures: bool = False) -> Played:
    try:
        launch(steps, instance, out, hooks_off, calls)
        pid, seen, size = replay.game_pid(instance), time.time(), 0
        while True:
            time.sleep(0.05)
            text = out.read_bytes() if out.exists() else b""
            if len(text) != size:
                size, seen = len(text), time.time()
            tail = text[-300:].decode("cp1252", "replace").rstrip("\n").rsplit("\n", 1)[-1]
            if tail.startswith("picture "):
                taken = Path(f"{out}.taken")
                if not taken.exists():
                    if pictures:
                        shot(instance, out.with_name(f"{out.stem}.{tail.split()[1]}.png"))
                    taken.touch()
            if tail == "end" or tail.startswith("failed "):
                until = time.time() + 15
                while replay.alive(pid) and time.time() < until:
                    time.sleep(0.05)
                break
            if not replay.alive(pid):
                break
            if time.time() - seen > STALL:
                with open(out, "a") as f:
                    f.write("\nfailed hung\n")
                break
    finally:
        replay.run_py(instance, "stop", check=False)
    kept = files_of(out)
    shutil.rmtree(kept, ignore_errors=True)
    for name in WRITTEN:                    # what the game has written
        if (where := ROOT / "build" / f"run-{instance}" / name).is_dir():
            shutil.copytree(where, kept / name)
    played = read(out)
    return played if played.end else played._replace(end="crashed")


# --- comparing ---------------------------------------------------------------------

def show(state: dict[str, str], step: Step) -> list[str]:
    """What is on the screen after it, a line for each control; returns what happened within the step."""
    within = []
    for line in step.lines:
        word, _, rest = line.partition(" ")
        if word == "gone":
            state.pop(rest, None)
        elif word == "-":
            within.append(line)
        else:
            state[word] = rest
    return within


def compare(a: Played, b: Played) -> tuple[Step | None, list[str]]:
    """The first step after which they differ, and how."""
    ours: dict[str, str] = {}
    original: dict[str, str] = {}
    for i, (x, y) in enumerate(zip(a.steps, b.steps)):
        p, q = show(ours, x), show(original, y)
        # a form that takes its time to open or close may do so in this step or in the next, which waits for it
        if i + 1 < len(a.steps) and a.steps[i + 1].text.startswith("form "):
            continue
        if ours != original or p != q:
            rows = [f"ours: {k} {v}" for k, v in ours.items() if original.get(k) != v] + \
                   [f"original: {k} {v}" for k, v in original.items() if ours.get(k) != v]
            return x, rows or ["not the same within the step"]
    if (a.end, len(a.steps)) != (b.end, len(b.steps)):
        last = min(a, b, key=lambda p: len(p.steps)).steps
        return last[-1] if last else None, [f"ours: {a.end} after {len(a.steps)} steps",
                                            f"original: {b.end} after {len(b.steps)} steps"]
    # and the simulation's, tick by tick
    ha, hb = (Path(f"{p.path}.hash") for p in (a, b))
    if ha.exists() and hb.exists():
        for la, lb in zip(ha.read_text().splitlines(), hb.read_text().splitlines()):
            if la != lb:
                return a.steps[-1], [f"the simulation, after tick {la.split()[0]}"]
    return None, files_differ(files_of(a.path), files_of(b.path))


# What a scenario or a saved game has of the clock, or of memory that nobody has written to: it isn't the same
# from one game of the original's to the next (`check --chance`)
CHANCE = {
    ".header.date", ".header.field_4ec", ".checksums.sums[].sum", ".multiplayer.field_8", ".multiplayer.field_a8",
    ".multiplayer.field_ac", ".multiplayer.value_e", ".multiplayer.value_f[]", ".environment.value_a",
    ".header.name", ".multiplayer.field_5c", ".multiplayer.field_b4[]", ".terrain.corner_colors",
    ".terrain.field_17c6dc", ".players.players[].field_af0[]",
    ".players.players[].computer.economy.field_7c",     # mBuildsHouses: the constructor (ee:0046bffc) leaves it out
}


def fields_differ(a: bytes, b: bytes) -> list[str]:
    """Of a scenario or a saved game, field by field (tools/scn.py)."""
    found: dict[str, list[str]] = {}

    def go(x: object, y: object, where: str) -> None:
        if isinstance(x, dict) and isinstance(y, dict):
            for k in [*x, *(k for k in y if k not in x)]:
                go(x.get(k), y.get(k), f"{where}.{k}")
        elif isinstance(x, (list, tuple)) and isinstance(y, (list, tuple)) and len(x) == len(y):
            for i, (p, q) in enumerate(zip(x, y)):
                if p is not q and p != q:
                    go(p, q, f"{where}[{i}]")
        elif x != y and repr(x) != repr(y):
            found.setdefault(re.sub(r"\[\d+\]", "[]", where), []).append(f"{where}: {str(x)[:60]} and {str(y)[:60]}")
    dcl = ssa.Dcl()
    go(*(scn.plain(scn.parse_any(d, "a file", dcl)) for d in (a, b)), "")
    return [f"{v[0]}" + (f", and {len(v) - 1} more of its kind" if len(v) > 1 else "")
            for k, v in found.items() if k not in CHANCE]


def written(folder: Path) -> dict[str, bytes]:
    """By name; of an archive its members and tags."""
    out: dict[str, bytes] = {}
    dcl = ssa.Dcl()
    for p in folder.rglob("*"):
        if not p.is_file():
            continue
        name, data = DATED.sub(r"\1", p.relative_to(folder).as_posix()), p.read_bytes()
        if p.suffix != ".ssa":
            out[name] = data
            continue
        archive = ssa.parse(data, name)
        out |= {f"{name}:{m.name.decode('latin-1')}": dcl.unpack(archive.stored(m), name) for m in archive.members}
        out[f"{name}: tags"] = repr(archive.tags).encode()
    return out


def files_differ(a: Path, b: Path) -> list[str]:
    """What only one of them has written, or not the same."""
    x, y = written(a), written(b)
    out = [f"file {n}: only {'ours' if n in x else 'the original'}" for n in sorted(x.keys() ^ y.keys())]
    for n in sorted(x.keys() & y.keys()):
        if x[n] != y[n] and Path(n).suffix in (".scn", ".ees"):
            out += [f"file {n}: {d}" for d in fields_differ(x[n], y[n])]
        elif x[n] != y[n]:
            at = next((i for i, (p, q) in enumerate(zip(x[n], y[n])) if p != q), min(len(x[n]), len(y[n])))
            out.append(f"file {n}: {len(x[n])} and {len(y[n])} bytes, not the same from {at:#x}")
    return out


def called(calls: Path) -> set[str]:
    return {k for k, n in replay.called(calls).items() if n}


def pictures_differ(a: Played, b: Played) -> list[str]:
    """The pictures that aren't the same, and how many pixels of them."""
    out = []
    for x in sorted(a.path.parent.glob(f"{a.path.stem}.*.png")):
        name = x.name[len(a.path.stem) + 1:-4]
        y = b.path.with_name(f"{b.path.stem}.{name}.png")
        if not y.exists():
            continue
        r = subprocess.run(["compare", "-metric", "AE", str(x), str(y), str(x.with_suffix(".diff.gif"))],
                           capture_output=True, text=True)
        count = (r.stderr.split() or ["?"])[0]
        if count != "0":
            out.append(f"picture {name}: {count} pixels")
        else:
            x.with_suffix(".diff.gif").unlink(missing_ok=True)
    return out


class Pool(replay.Pool):
    def __init__(self, jobs: int) -> None:
        super().__init__(jobs)
        self.free = [f"{NAME}{i + 1}" for i in range(jobs)]

    def play(self, steps: Path, out: Path, **how):  # noqa: ANN003, ANN201
        def work() -> Played:
            with self.lock:
                instance = self.free.pop()
            try:
                return play(steps, instance, out, **how)
            finally:
                with self.lock:
                    self.free.append(instance)
        return self.threads.submit(work)


def both(pool: Pool, steps: Path, pictures: bool, off: str = ""):  # noqa: ANN201
    calls = None if off else OUT / f"{steps.stem}.calls"
    return (pool.play(steps, OUT / f"{steps.stem}.ours", calls=calls, hooks_off=off, pictures=pictures),
            pool.play(steps, OUT / f"{steps.stem}.original", hooks_off="*", pictures=pictures))


def cmd_check(args: argparse.Namespace) -> None:
    replay.need_hook()
    pool, bad, ran = Pool(args.jobs), [], set()
    lists = [p.resolve() for p in args.steps] or sorted(LISTS.glob("*.steps"))
    second = [p for p in lists if needs(p.read_text().splitlines())]

    def runs():  # noqa: ANN202
        for some in ([p for p in lists if p not in second], second):
            yield from [(p, *both(pool, p, args.pictures, "*" if args.chance else "")) for p in some]
    for p, x, y in runs():
        a, b = x.result(), y.result()
        step, how = compare(a, b)
        ran |= set() if args.chance else called(OUT / f"{p.stem}.calls")
        if step or how:
            bad.append(p)
            print(f"{p.stem}: DIFFERS after step {step.number if step else 0}: {step.text if step else ''}")
            print("".join(f"  {h[:300]}\n" for h in how[:16]), end="", flush=True)
        else:
            print(f"{p.stem}: {len(a.steps)} steps the same ({a.end}), "
                  f"{len(called(OUT / f'{p.stem}.calls'))} of our functions called", flush=True)
            if a.end != "end":
                bad.append(p)
        for line in pictures_differ(a, b) if args.pictures else []:
            print(f"  {line}")
    print(f"drive: {len(lists) - len(bad)} of {len(lists)} lists the same; {len(ran)} of our functions called in all")
    if args.bisect:
        for p in bad:
            blame(pool, p)
    if bad:
        raise SystemExit(1)


def differ(a: Played, b: Played, last: Step | None) -> bool:
    """Up to this step, or in what is left at the end."""
    if last:
        a, b = (p._replace(steps=[s for s in p.steps if s.number <= last.number], end="") for p in (a, b))
        return compare(a, b)[0] is not None
    return any(compare(a, b))


def blame(pool: Pool, steps: Path) -> None:
    calls = OUT / f"{steps.stem}.calls"
    x, y = both(pool, steps, False)
    a, b = x.result(), y.result()
    step, how = compare(a, b)
    if not step and not how:
        print(f"{steps.stem}: no difference")
        return
    whole = steps
    if step:                                # only as far as the difference, and the wait for a form after it
        steps = OUT / f"{whole.stem}.upto"
        steps.write_text("\n".join(ready(whole.read_text().splitlines())[:step.number + 1]) + "\n")
    names, suspects = replay.names(calls), sorted(called(calls)) or list(replay.called(calls))
    n = 0
    while len(suspects) > 1:
        k = max(2, min(pool.jobs, len(suspects)))
        parts = [suspects[i::k] for i in range(k)]
        n += 1
        print(f"  round {n}: {len(suspects)} functions in {k} parts", flush=True)
        runs = [pool.play(steps, OUT / f"{whole.stem}.part{i}", hooks_off=" ".join(["*", *(f"!{s}" for s in p)]))
                for i, p in enumerate(parts)]
        guilty = [p for p, r in zip(parts, runs) if differ(r.result(), b, step)]
        if not guilty:
            print("  no part of them does it alone: it takes several together")
            break
        suspects = guilty[0]
    for s in suspects[:20]:
        print(f"{whole.stem}: to blame: {s} {names[s]}")


# the steps, and how many words each takes at least
WORDS = {"form": 1, "wait": 1, "ticks": 1, "loaded": 0, "click": 1, "over": 1, "at": 2, "move": 2, "drag": 4, "wheel": 1,
         "pick": 2, "key": 1, "hold": 1, "release": 1, "type": 1, "sweep": 1, "look": 2, "send": 1, "units": 1, "unit": 2,
         "buttons": 2, "picture": 1, "end": 0}


def cmd_files(_: argparse.Namespace) -> None:
    lists = sorted(LISTS.glob("*.steps"))
    for p in lists:
        for n, line in enumerate(ready(p.read_text().splitlines()), 1):
            words = line.split("#")[0].split()
            if words and "\t" not in line and len(words) <= WORDS.get(words[0], 1000):
                raise SystemExit(f"{p}:{n}: no such step: {line}")
    print(f"drive: {len(lists)} lists of steps can be read")


def cmd_bisect(args: argparse.Namespace) -> None:
    replay.need_hook()
    blame(Pool(args.jobs), args.steps.resolve())


def cmd_play(args: argparse.Namespace) -> None:
    replay.need_hook()
    out = args.out or OUT / f"{args.steps.stem}.played"
    p = play(args.steps.resolve(), f"{NAME}1", out.resolve(), args.hooks_off, args.calls, args.pictures)
    print(f"{args.steps.stem}: {p.end} after {len(p.steps)} steps; {out}")


# --- by hand -----------------------------------------------------------------------

def live(args: argparse.Namespace) -> tuple[str, Path, Path]:
    return f"{NAME}live{args.instance}", OUT / f"live{args.instance}.steps", OUT / f"live{args.instance}.out"


def wait(out: Path, instance: str, count: int) -> Played:
    """Until so many steps are done."""
    pid, begun = replay.game_pid(instance), time.time()
    while time.time() - begun < STALL:
        text = out.read_text(encoding="cp1252") if out.exists() else ""
        if text.count("\ndone\n") >= count:
            break
        if text.rstrip("\n").rsplit("\n", 1)[-1].startswith(("failed", "end")) or not replay.alive(pid):
            print("drive: the game has ended", text[-300:] if "failed" in text[-300:] else "")
            break
        if text.rstrip("\n").rsplit("\n", 1)[-1].startswith("picture "):
            Path(f"{out}.taken").touch()
        time.sleep(0.05)
    return read(out)


def count_steps(steps: Path) -> int:
    return sum(1 for l in steps.read_text().splitlines() if l and not l.startswith("#"))


def cmd_open(args: argparse.Namespace) -> None:
    instance, steps, out = live(args)
    OUT.mkdir(parents=True, exist_ok=True)
    steps.write_text("\n".join(ready(args.steps.read_text().splitlines())) + "\n" if args.steps else "seed\t1\n")
    launch(steps, instance, out, args.hooks_off, args.calls, follow=True)
    p = wait(out, instance, count_steps(steps))
    print("\n".join(p.steps[-1].lines) if p.steps else "nothing")


def cmd_do(args: argparse.Namespace) -> None:
    instance, steps, out = live(args)
    before = len(read(out).steps)
    with open(steps, "a") as f:
        f.writelines(s + "\n" for s in ready(args.what))
    p = wait(out, instance, count_steps(steps))
    for step in p.steps[before:]:
        print(f"= {step.text}")
        print("\n".join(step.lines) or "nothing changed")


def cmd_shot(args: argparse.Namespace) -> None:
    shot(live(args)[0], args.file.resolve())


def cmd_save(args: argparse.Namespace) -> None:
    shutil.copy(live(args)[1], args.file)


def cmd_stop(args: argparse.Namespace) -> None:
    replay.run_py(live(args)[0], "stop", check=False)


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    s = sub.add_parser("check")
    s.add_argument("steps", nargs="*", type=Path)
    s.add_argument("--jobs", type=int, default=2)
    s.add_argument("--pictures", action="store_true")
    s.add_argument("--bisect", action="store_true")
    s.add_argument("--chance", action="store_true", help="the original against itself")
    s.set_defaults(run=cmd_check)
    sub.add_parser("check-files").set_defaults(run=cmd_files)
    s = sub.add_parser("bisect")
    s.add_argument("steps", type=Path)
    s.add_argument("--jobs", type=int, default=2)
    s.set_defaults(run=cmd_bisect)
    s = sub.add_parser("play")
    s.add_argument("steps", type=Path)
    s.add_argument("--hooks-off", default="", metavar="NAMES")
    s.add_argument("--calls", type=Path)
    s.add_argument("--out", type=Path)
    s.add_argument("--pictures", action="store_true")
    s.set_defaults(run=cmd_play)
    s = sub.add_parser("open")
    s.add_argument("steps", nargs="?", type=Path)
    s.add_argument("--hooks-off", default="", metavar="NAMES")
    s.add_argument("--calls", type=Path)
    s.set_defaults(run=cmd_open)
    s = sub.add_parser("do")
    s.add_argument("what", nargs="+")
    s.set_defaults(run=cmd_do)
    for name, what in (("shot", cmd_shot), ("save", cmd_save)):
        s = sub.add_parser(name)
        s.add_argument("file", type=Path)
        s.set_defaults(run=what)
    sub.add_parser("stop").set_defaults(run=cmd_stop)
    for name in ("open", "do", "shot", "save", "stop"):
        sub.choices[name].add_argument("--instance", type=int, default=1, metavar="N")
    args = ap.parse_args()
    signal.signal(signal.SIGTERM, lambda *_: sys.exit(143))
    try:
        args.run(args)
    except replay.ReplayError as e:
        raise SystemExit(f"drive: {e}")


if __name__ == "__main__":
    main()
