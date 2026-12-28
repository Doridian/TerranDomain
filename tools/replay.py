#!/usr/bin/env python3
"""The replay harness (docs/REPLAY.md): one game played with our functions and
without, compared tick for tick.

  replay.py check [REC...] [--jobs N] [--ticks N] [--fresh]
                    each recording (default: all of config/ee/replay/) twice, with
                    every function of ours (make hook) and with none: the state's
                    hashes must agree after every tick. Says how many of ours ran.
                    The original's hashes are kept for the next time, in $XDG_DATA_HOME/terrandomain/replay
                    by all that they depend on, and are made again if ours differ, or with --fresh.
                    Where they differ, says the first tick, which part of the
                    state, and, with --bisect, the function to blame
  replay.py random FIRST[-LAST] [--ticks N] [--every N] [--without TYPES] [check's options]
                    check on games made up from their numbers: a map, settings and computer players, and
                    orders at random every so many ticks (0: none), but none of these types (0x5c ...).
                    To crash where the original does is the same. They're left in build/replay/random/
  replay.py bisect REC [--jobs N] [--ticks N] [--off NAMES]
                    the same search by itself; --off: known to be broken, off throughout
  replay.py play REC [--ticks N] [--hooks-off NAMES] [--hash FILE] [--calls FILE]
                     [--dump FIRST-LAST:FILE] [--draw] [--comma]
                    once. --dump: every field hashed, and the raw objects, of these ticks;
                    --comma: numbers in text read with a decimal comma, as the original does on
                    Windows with such a number format (docs/BUGS.md)
  replay.py record REC OUT [--ticks N] [--fast] [--instance N]
                    plays REC live, drawn and in real time, with the interface's
                    orders taken too (tools/run.py click, with TD_RUN=replay-N), until
                    --ticks or `replay.py stop`; then writes OUT: REC's game with the
                    orders as they were executed. --fast: not in real time, undrawn: for a game with
                    no orders but REC's and those the computer players send
  replay.py diff A B            two hash files
  replay.py check-files         the recordings are well-formed (in selftest)
  replay.py stop                every instance of ours; clean: and their prefixes and copies

NAMES are run.py's --hooks-off. Every run is an instance of its own (TD_RUN=replay-N;
replay-NAME-N in a git worktree, NAME being the last six letters of its directory).
"""
from __future__ import annotations

import argparse
import hashlib
import json
import os
import random
import shutil
import signal
import subprocess
import sys
import threading
import time
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from typing import NamedTuple

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import modules  # noqa: E402
import triggers  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
RECORDINGS = ROOT / "config" / "ee" / "replay"
OUT = ROOT / "build" / "replay"
RUN_PY = ROOT / "tools" / "run.py"
STALL = 90          # seconds without a new hash: the game hangs
START = 240         # until the first one
LEAVE = 15          # and to go, after its last tick
JOBS = 3
# in a git worktree with its name, as the Wine prefixes are the user's, not the checkout's
NAME = f"replay-{ROOT.name[-6:]}-" if (ROOT / ".git").is_file() else "replay-"
# the registry's Game Options, as the game first writes them; a recording's `option` lines change them
OPTIONS = {
    "Allow Custom Civs": "1", "Cheat Codes": "1", "Difficulty Level": "1", "Ending Epoch": "13", "Game Speed": "1",
    "Game Unit Limit": "500", "Game Variant": "2", "Lock Speed": "0", "Lock Teams": "0", "Map Size": "1",
    "Map Type": "Continental", "Record Game": "0", "Reveal Map": "0", "Starting Epoch": "0",
    "Starting Resources": "0", "Wonders For Victory": "3",
}
# the columns of a hash line after the tick
PARTS = ("random generator", "clock", "units", "order of the units", "players", "world (map, area effects, "
         "calamities, continents, air traffic, selections)", "number of units")


class ReplayError(Exception):
    pass


# --- recordings --------------------------------------------------------------------

class Order(NamedTuple):
    tick: int
    force: bool
    name: str
    data: bytes


class Recording(NamedTuple):
    path: Path
    head: list[str]             # the lines before the orders, comments too
    start: str                  # random, scenario, campaign or saved
    options: dict[str, str]
    ticks: int
    orders: list[Order]
    triggers: str               # the line that the game's side reads, or empty
    random: bool                # the hook makes orders up, too, which may crash the original


def load(path: Path) -> Recording:
    head: list[str] = []
    options: dict[str, str] = {}
    fields: dict[str, str] = {}
    orders: list[Order] = []
    effects: list[list[str]] = []
    for n, line in enumerate(path.read_text().splitlines(), 1):
        c = line.split("\t")
        try:
            if not line.strip() or line.startswith("#"):
                head += [] if orders else [line]
            elif c[0] == "order":
                _, tick, force, name, data = c
                orders.append(Order(int(tick), bool(int(force)), name, bytes.fromhex(data)))
                if len(orders) > 1 and orders[-2].tick > orders[-1].tick:
                    raise ValueError("orders not sorted by tick")
                if not 4 < len(orders[-1].data) <= 0x240 or not 0x41 <= orders[-1].data[1] <= 0xaa:
                    raise ValueError("not one of the game's messages")
            elif c[0] == "option":
                if c[1] not in OPTIONS:
                    raise ValueError(f"unknown option {c[1]}")
                options[c[1]] = c[2]
                head.append(line)
            elif c[0] in ("start", "seed", "ticks", "computers", "file", "campaign", "storm", "random"):
                fields[c[0]] = c[1]
                head.append(line)
            elif c[0] in triggers.KINDS:
                effects.append(c)
                head.append(line)
                if (c[0] == "triggers") != (len(effects) == 1):
                    raise ValueError("triggers comes once, before what belongs to it")
            else:
                raise ValueError(f"unknown line {c[0]}")
        except (ValueError, IndexError) as e:
            raise ReplayError(f"{path}:{n}: {e}")
    start = fields.get("start", "")
    if start not in ("random", "scenario", "campaign", "saved") or (start == "random") == ("file" in fields) \
            or (start == "campaign") != ("campaign" in fields) \
            or not fields.get("seed", "").isdigit() or not fields.get("ticks", "").isdigit():
        raise ReplayError(f"{path}: wants start (random; scenario or saved, with file; campaign, with campaign and file), seed and ticks")
    try:
        packed = f"triggers\t{int(effects[0][1])}\t{triggers.pack(effects[1:]).hex()}" if effects else ""
    except (ValueError, KeyError, IndexError) as e:
        raise ReplayError(f"{path}: triggers: {e}")
    return Recording(path, head, start, options, int(fields["ticks"]), orders, packed, "random" in fields)


def recordings(names: list[Path]) -> list[Recording]:
    return [load(p) for p in names or sorted(RECORDINGS.glob("*.tsv"))]


# --- one run -----------------------------------------------------------------------

class Run(NamedTuple):
    hashes: Path
    end: str            # ticks, over, or what went wrong: crashed, hung
    ticks: int
    seconds: float      # from the first tick to the last

    @property
    def fine(self) -> bool:
        return self.end in ("ticks", "over")


def winpath(p: Path) -> str:
    return "Z:" + str(p.resolve())


def run_py(instance: str, *args: str, env: dict[str, str] | None = None, check: bool = True) -> None:
    # to a file: what start leaves running would keep a pipe open
    log = OUT / f"{instance}.run.log"
    log.parent.mkdir(parents=True, exist_ok=True)
    with open(log, "w") as f:
        r = subprocess.run([sys.executable, "-I", str(RUN_PY), *args], stdin=subprocess.DEVNULL, stdout=f, stderr=f,
                           env={**os.environ, "TD_RUN": instance, **(env or {})})
    if check and r.returncode:
        raise ReplayError(log.read_text().strip())


def game_pid(instance: str) -> int:
    try:
        return json.loads((ROOT / "build" / f"run-{instance}" / "state.json").read_text()).get("game", 0)
    except (OSError, ValueError):
        return 0


def alive(pid: int) -> bool:
    """Running: not gone, nor waiting for its parent to notice that it is."""
    try:
        return Path(f"/proc/{pid}/stat").read_text().rsplit(")", 1)[1].split()[0] != "Z"
    except OSError:
        return False


def last_line(path: Path) -> str:
    try:
        with open(path, "rb") as f:
            f.seek(max(0, path.stat().st_size - 200))
            return f.read().decode().rstrip("\n").rsplit("\n", 1)[-1]
    except OSError:
        return ""


def play(rec: Recording, instance: str, hashes: Path, ticks: int = 0, hooks_off: str = "", calls: Path | None = None,
         dump: str = "", draw: bool = False, live: int = 0, comma: bool = False, orders: Path | None = None,
         more: dict[str, str] | None = None) -> Run:
    hashes.parent.mkdir(parents=True, exist_ok=True)
    hashes.unlink(missing_ok=True)
    if calls:
        calls.unlink(missing_ok=True)
    path = rec.path
    text = "".join(l + "\n" for l in rec.path.read_text().splitlines() if l.split("\t")[0] not in triggers.KINDS)
    if rec.triggers or not text.isascii():      # the bytes of its triggers in place of the lines, and names in the game's codepage
        path = hashes.with_suffix(".rec")
        path.write_text(text + rec.triggers + "\n", encoding="cp1252")
    env = {"TD_REPLAY": winpath(path), "TD_REPLAY_HASH": winpath(hashes),
           "TD_REPLAY_TICKS": str(ticks or rec.ticks), "TD_REPLAY_LIVE": str(live),
           "TD_REPLAY_DRAW": str(int(draw or live == 1)), "TD_REPLAY_COMMA": str(int(comma)), **(more or {})}
    if orders:
        env["TD_REPLAY_OUT"] = winpath(orders)
    if dump:
        span, _, file = dump.partition(":")
        env["TD_REPLAY_DUMP"] = f"{span}:{winpath(Path(file))}"
    args = ["start", "--hook", "--no-wait", "--hooks-off", hooks_off]
    args += [f"--option={k}={v}" for k, v in {**OPTIONS, **rec.options}.items()]
    if calls:
        args += ["--calls", str(calls)]
    end = ""
    try:
        run_py(instance, *args, env=env)
        pid, seen, size = game_pid(instance), time.time(), 0
        while not end:
            time.sleep(0.25)
            now = hashes.stat().st_size if hashes.exists() else 0
            gone = not alive(pid)
            if last_line(hashes).startswith("end\t"):
                end = "end"
            elif gone:
                end = "crashed"
            elif now != size:
                seen, size = time.time(), now
            elif live != 1 and time.time() - seen > (STALL if size else START):
                end = "hung"
        # it goes by itself, once the hook has written the counts of the calls for the last time
        until = time.time() + LEAVE
        while end == "end" and alive(pid) and time.time() < until:
            time.sleep(0.05)
    finally:
        run_py(instance, "stop", check=False)
    last = last_line(hashes).split("\t")
    if end == "end":
        return Run(hashes, last[2], int(last[1]), int(last[3]) / 1000)
    return Run(hashes, end, int(last[0]) if last[0].isdigit() else 0, 0)


class Pool:
    """Runs side by side, each on a free instance."""

    def __init__(self, jobs: int) -> None:
        self.free = [f"{NAME}{i + 1}" for i in range(jobs)]
        self.lock = threading.Lock()
        self.threads = ThreadPoolExecutor(jobs)
        self.jobs = jobs

    def submit(self, rec: Recording, hashes: Path, **how):  # noqa: ANN003, ANN201
        def work() -> Run:
            with self.lock:
                instance = self.free.pop()
            try:
                return play(rec, instance, hashes, **how)
            finally:
                with self.lock:
                    self.free.append(instance)
        return self.threads.submit(work)


# --- comparing ----------------------------------------------------------------------

class Difference(NamedTuple):
    tick: int
    what: str


def compare(a: Run, b: Run, ticks: int = 0) -> Difference | None:
    """The first tick after which two runs' states differ, or None. ticks: a was
    only to go so far, b may have gone on."""
    if not a.ticks or not b.ticks:
        return None if (a.end, a.ticks) == (b.end, b.ticks) else Difference(0, f"one {a.end}, the other {b.end}")
    with open(a.hashes) as fa, open(b.hashes) as fb:
        for la, lb in zip(fa, fb):
            ca, cb = la.rstrip("\n").split("\t"), lb.rstrip("\n").split("\t")
            if ca[0] == "end" or cb[0] == "end":
                break
            if ca != cb:
                parts = [p for p, x, y in zip(PARTS, ca[1:], cb[1:]) if x != y]
                return Difference(int(ca[0]), ", ".join(parts))
    if ticks and a.end == "ticks" and a.ticks == ticks <= b.ticks:
        return None
    if (a.end, a.ticks) != (b.end, b.ticks):
        return Difference(min(a.ticks, b.ticks), f"one {a.end} at {a.ticks}, the other {b.end} at {b.ticks}")
    return None


def read_dump(path: Path) -> dict[str, list[str]]:
    """Each hashed object's fields, by kind and id."""
    rows = [l.split("\t") for l in path.read_text().splitlines()] if path.exists() else []
    return {f"{r[1]} {r[2]}": r[3:] for r in rows if "raw" not in r[1] and r[1] != "settings"}


def fields(rec: Recording, pool: Pool, tick: int, off: str = "") -> None:
    """Both once more up to the tick that differs, and which fields those are."""
    if not tick:
        return
    dumps = [OUT / f"{rec.path.stem}.{kind}.dump" for kind in ("ours", "original")]
    runs = [pool.submit(rec, d.with_suffix(".dump.hash"), ticks=tick, hooks_off=o, dump=f"{tick}-{tick}:{d}")
            for d, o in zip(dumps, (off, "*"))]
    if not compare(*(r.result() for r in runs)):
        print("  the same when played again: the difference doesn't come every time")
        return
    a, b = map(read_dump, dumps)
    differ = [k for k in {**a, **b} if a.get(k) != b.get(k)]
    for k in differ[:12]:
        if k not in a or k not in b:
            print(f"  {k}: only with {'ours' if k in a else 'the original'}")
            continue
        both = [(x, y.partition("=")[2]) for x, y in zip(a[k], b[k]) if x != y]
        print(f"  {k}: " + ", ".join(f"{x} not {y}" for x, y in both[:8]) + (" ..." if len(both) > 8 else ""))
    if len(differ) > 12:
        print(f"  and {len(differ) - 12} more")


def called(path: Path) -> dict[str, int]:
    """Of ours, by module:address, how often each was called (a --calls file).
    Nothing if the game crashed before it wrote the file."""
    if not path.exists():
        return {}
    rows = [l.split("\t") for l in path.read_text().splitlines()]
    return {r[0]: int(r[1]) for r in rows}


def names(path: Path) -> dict[str, str]:
    return {r[0]: r[2] for r in (l.split("\t") for l in path.read_text().splitlines())}


def bisect(rec: Recording, pool: Pool, reference: Run, suspects: list[str], ticks: int, off: str) -> list[str]:
    """The function that alone makes the game differ from the reference (all off).
    Each round the suspects are split among the instances, a part of them ours in each."""
    def words(ours: list[str]) -> str:
        return " ".join(["*", *(f"!{s}" for s in ours)])

    n = 0
    while len(suspects) > 1:
        k = max(2, min(pool.jobs, len(suspects)))
        parts = [suspects[i::k] for i in range(k)]
        n += 1
        print(f"  round {n}: {len(suspects)} functions in {k} parts", flush=True)
        runs = [pool.submit(rec, OUT / f"{rec.path.stem}.part{i}.hash", ticks=ticks, hooks_off=words(p))
                for i, p in enumerate(parts)]
        guilty = [p for p, r in zip(parts, runs) if compare(r.result(), reference, ticks)]
        if not guilty:
            print("  no part of them does it alone: it takes several together")
            return suspects
        if len(guilty) > 1:
            print(f"  {len(guilty)} parts do it: following one")
        suspects = guilty[0]
    return suspects


def reference_run(rec: Recording, pool: Pool, ticks: int):  # noqa: ANN201
    return pool.submit(rec, OUT / f"{rec.path.stem}.original.hash", ticks=ticks, hooks_off="*")


class Kept:
    """What the original's runs gave, for every checkout of this user: none of
    our functions is in them, only what of the hook starts the game and hashes."""

    def __init__(self) -> None:
        data = Path(os.environ.get("XDG_DATA_HOME") or Path.home() / ".local/share")
        self.dir = data / "terrandomain" / "replay"
        self.common = hashlib.sha256(subprocess.run(["wine", "--version"], capture_output=True, check=True).stdout)
        files = [p for p in sorted((ROOT / "hook").rglob("*")) if p.is_file()]
        files += [*sorted((ROOT / "port").glob("StateHash.*")), ROOT / "src" / "lle" / "LLEApi.h", ROOT / "config" / "ee" / "probes.tsv", RUN_PY, Path(__file__), ROOT / "game.sha1"]
        files += [m.path for _, m in sorted(modules.load().items()) if m.path.exists()]
        for p in files:
            self.add(self.common, p)

    @staticmethod
    def add(h: hashlib._Hash, p: Path) -> None:
        data = p.read_bytes()
        h.update(f"{p.name}\0{len(data)}\0".encode())
        h.update(data)

    def path(self, rec: Recording, ticks: int) -> Path:
        h = self.common.copy()
        self.add(h, rec.path)
        h.update(rec.triggers.encode())
        return self.dir / f"{rec.path.stem}-{ticks or rec.ticks}-{h.hexdigest()[:24]}.hash"

    def get(self, rec: Recording, ticks: int) -> Run | None:
        path = self.path(rec, ticks)
        try:
            end, count, seconds = path.with_suffix(".run").read_text().split()
            hashes = OUT / f"{rec.path.stem}.original.hash"
            OUT.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(path, hashes)
            path.touch()
            path.with_suffix(".run").touch()
        except (OSError, ValueError):
            return None
        return Run(hashes, end, int(count), float(seconds))

    def put(self, rec: Recording, ticks: int, run: Run) -> None:
        if not run.fine:
            return
        self.dir.mkdir(parents=True, exist_ok=True)
        for old in self.dir.iterdir():
            if time.time() - old.stat().st_mtime > 14 * 86400:
                old.unlink(missing_ok=True)
        path = self.path(rec, ticks)
        path.with_suffix(".run").unlink(missing_ok=True)
        # each at once, and the one that says it's there last: others may be at it
        for to, write in ((path, lambda p: shutil.copyfile(run.hashes, p)),
                          (path.with_suffix(".run"), lambda p: p.write_text(f"{run.end} {run.ticks} {run.seconds}\n"))):
            new = to.with_name(f"{to.name}.{os.getpid()}")
            write(new)
            new.replace(to)


def as_ours(rec: Recording, pool: Pool, ticks: int, ours: Run) -> bool:
    """Whether the original does what ours did if it's started the same way, to the names of the
    files: some of its mistakes read memory that isn't theirs, and what is there depends on that."""
    kept = ours.hashes.with_suffix(".kept")
    shutil.copy(ours.hashes, kept)
    calls = OUT / f"{rec.path.stem}.calls"
    again = pool.submit(rec, ours.hashes, ticks=ticks, hooks_off="*", calls=calls).result()
    same = compare(again, ours._replace(hashes=kept)) is None
    kept.replace(ours.hashes)
    return same


def blame(rec: Recording, pool: Pool, ticks: int, off: str = "") -> None:
    calls = OUT / f"{rec.path.stem}.calls"
    ours = pool.submit(rec, OUT / f"{rec.path.stem}.ours.hash", ticks=ticks, hooks_off=off, calls=calls)
    original, mine = reference_run(rec, pool, ticks).result(), ours.result()
    d = compare(mine, original)
    if not d:
        print(f"{rec.path.stem}: no difference in {mine.ticks} ticks")
        return
    print(f"{rec.path.stem}: differs after tick {d.tick}: {d.what}")
    fields(rec, pool, d.tick, off)
    name = names(calls)
    # a crash may come before a last count: then all of them
    suspects = [a for a, n in called(calls).items() if (n or not mine.fine) and a not in off.split()]
    # a little further than the difference: alone, a function may take longer to show
    guilty = bisect(rec, pool, original, suspects, min(ticks or rec.ticks, d.tick * 2 + 500), off)
    for a in guilty:
        print(f"{rec.path.stem}: to blame: {a} {name[a]}")


# --- commands -----------------------------------------------------------------------

def need_hook() -> None:
    if not (ROOT / "build" / "hook" / "tdhook.dll").exists():
        raise ReplayError("no build/hook/ (make hook)")


def cmd_check(args: argparse.Namespace) -> None:
    need_hook()
    recs, pool, kept = recordings(args.recordings), Pool(args.jobs), Kept()
    # the longest first, or it would be running alone at the end
    before = {rec.path: None if args.fresh else kept.get(rec, args.ticks) for rec in recs}
    recs.sort(key=lambda r: -(args.ticks or r.ticks))
    runs = [(rec, pool.submit(rec, OUT / f"{rec.path.stem}.ours.hash", ticks=args.ticks,
                              calls=OUT / f"{rec.path.stem}.calls"),
             None if before[rec.path] else reference_run(rec, pool, args.ticks)) for rec in recs]
    total: dict[str, int] = {}
    bad: list[Recording] = []
    for rec, a, b in runs:
        ours, original = a.result(), b.result() if b else before[rec.path]
        assert original is not None
        d = compare(ours, original)
        if d and b is None:
            print(f"{rec.path.stem}: differs from what is kept of the original: once more", flush=True)
            b = reference_run(rec, pool, args.ticks)
            original = b.result()
            d = compare(ours, original)
        if b is not None:
            kept.put(rec, args.ticks, original)
        if not original.fine and not rec.random:
            d = d or Difference(original.ticks, f"the original {original.end}")
        counts = called(OUT / f"{rec.path.stem}.calls")
        for k, v in counts.items():
            total[k] = total.get(k, 0) + v
        ran = sum(1 for v in counts.values() if v)
        if d and as_ours(rec, pool, args.ticks, ours):
            print(f"{rec.path.stem}: the original differs from itself after tick {d.tick}: {d.what}. "
                  "Started as ours was, it's the same as ours", flush=True)
            d = None
        if d:
            bad.append(rec)
            for run in (ours, original):        # what comes next plays it again, over these
                if run.hashes.exists():
                    shutil.copy(run.hashes, run.hashes.with_suffix(".differs"))
            print(f"{rec.path.stem}: DIFFERS after tick {d.tick}: {d.what}")
            fields(rec, pool, d.tick)
        else:
            print(f"{rec.path.stem}: {ours.ticks} ticks the same ({ours.end}; {ours.seconds:.1f} s), "
                  f"{ran} of our {len(counts)} functions called", flush=True)
    ran = sum(1 for v in total.values() if v)
    print(f"replay: {len(recs) - len(bad)} of {len(recs)} recordings the same; "
          f"{ran} of our {len(total)} functions called in all")
    if args.bisect:
        for rec in bad:
            blame(rec, pool, args.ticks)
    if bad:
        raise SystemExit(1)


def made_up(number: int, ticks: int, every: int, without: str) -> Path:
    """A recording of settings by its number, with orders at random."""
    r = random.Random(number)
    maps = ["Continental", "Highlands", "Large Islands", "Mediterranean", "Plains", "Small Islands", "Tournament Islands"]
    start = r.randrange(14)
    options = {"Map Type": maps[number % len(maps)], "Map Size": r.choice([0, 0, 1, 1, 2, 3]), "Starting Epoch": start,
               "Ending Epoch": r.choice([13, 13, r.randint(start, 13)]), "Starting Resources": r.randrange(4),
               "Game Variant": r.randrange(3), "Difficulty Level": r.randrange(3), "Game Speed": r.randrange(4),
               "Game Unit Limit": r.choice([200, 500, 1200]), "Reveal Map": r.randrange(2),
               "Wonders For Victory": r.choice([0, 3, 6])}
    lines = ["start\trandom", *(f"option\t{k}\t{v}" for k, v in options.items()), f"seed\t{number * 7919 + 13}",
             f"computers\t{r.randint(1, 7)}", f"ticks\t{ticks}"]
    if every:
        lines.append(f"random\t{number} {every} {without}".rstrip())
    out = OUT / "random" / f"r{number}.tsv"
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text("\n".join(lines) + "\n")
    return out


def cmd_random(args: argparse.Namespace) -> None:
    first, _, last = args.numbers.partition("-")
    without = " ".join(f"{int(t, 16):x}" for t in args.without.replace(",", " ").split())
    args.recordings = [made_up(n, args.ticks, args.every, without) for n in range(int(first), int(last or first) + 1)]
    cmd_check(args)


def cmd_bisect(args: argparse.Namespace) -> None:
    need_hook()
    blame(load(args.recording), Pool(args.jobs), args.ticks, args.off)


def cmd_play(args: argparse.Namespace) -> None:
    need_hook()
    rec = load(args.recording)
    r = play(rec, f"{NAME}1", args.hash or OUT / f"{rec.path.stem}.hash", args.ticks, args.hooks_off, args.calls,
             args.dump, args.draw, comma=args.comma)
    print(f"{rec.path.stem}: {r.end} at tick {r.ticks}, {r.seconds:.1f} s; {r.hashes}")


def cmd_record(args: argparse.Namespace) -> None:
    need_hook()
    rec = load(args.recording)
    raw = OUT / f"record-{args.instance}.orders"
    raw.parent.mkdir(parents=True, exist_ok=True)
    raw.unlink(missing_ok=True)
    r = play(rec, f"{NAME}{args.instance}", raw.with_suffix(".hash"), args.ticks or (rec.ticks if args.fast else 10**9),
             live=2 if args.fast else 1, orders=raw)
    if not r.ticks:
        raise ReplayError(f"the game {r.end} before its first tick")
    head = [f"ticks\t{r.ticks}" if l.startswith("ticks\t") else l for l in rec.head]
    args.out.write_text("\n".join(head) + "\n" + (raw.read_text() if raw.exists() else ""))
    print(f"{args.out}: {r.ticks} ticks, {len(load(args.out).orders)} orders")


def cmd_diff(args: argparse.Namespace) -> None:
    def run(p: Path) -> Run:
        last = last_line(p).split("\t")
        return Run(p, *((last[2], int(last[1])) if last[0] == "end" else ("cut off", int(last[0]))), 0)

    d = compare(run(args.a), run(args.b))
    print(f"the first difference is after tick {d.tick}: {d.what}" if d else "the same")
    raise SystemExit(1 if d else 0)


def cmd_check_files(args: argparse.Namespace) -> None:
    recs = recordings([])
    print(f"replay: {len(recs)} recordings, {sum(len(r.orders) for r in recs)} orders, ok")


def instances() -> list[str]:
    return [p.name.removeprefix("run-") for p in (ROOT / "build").glob("run-replay-*")]


def cmd_stop(args: argparse.Namespace) -> None:
    for i in instances():
        run_py(i, "stop", check=False)


def cmd_clean(args: argparse.Namespace) -> None:
    cmd_stop(args)
    remove(instances())


def prefix(instance: str) -> str:
    """run.py's Wine prefix for it."""
    home = os.environ.get("TD_WINEPREFIX") or Path.home() / ".local" / "share" / "terrandomain" / "wine-game"
    return f"{home}-{instance}"


def remove(names: list[str]) -> None:
    """Instances' copies and prefixes."""
    for i in names:
        shutil.rmtree(ROOT / "build" / f"run-{i}", ignore_errors=True)
        shutil.rmtree(prefix(i), ignore_errors=True)


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    check, made = sub.add_parser("check"), sub.add_parser("random")
    check.add_argument("recordings", nargs="*", type=Path)
    made.add_argument("numbers", metavar="FIRST[-LAST]")
    made.add_argument("--every", type=int, default=24)
    made.add_argument("--without", default="", metavar="TYPES")
    for s, ticks, what in ((check, 0, cmd_check), (made, 20000, cmd_random)):
        s.add_argument("--jobs", type=int, default=JOBS)
        s.add_argument("--ticks", type=int, default=ticks)
        s.add_argument("--fresh", action="store_true")
        s.add_argument("--bisect", action="store_true")
        s.set_defaults(run=what)
    s = sub.add_parser("bisect")
    s.add_argument("recording", type=Path)
    s.add_argument("--jobs", type=int, default=JOBS)
    s.add_argument("--ticks", type=int, default=0)
    s.add_argument("--off", default="", metavar="NAMES")
    s.set_defaults(run=cmd_bisect)
    s = sub.add_parser("play")
    s.add_argument("recording", type=Path)
    s.add_argument("--ticks", type=int, default=0)
    s.add_argument("--hooks-off", default="", metavar="NAMES")
    s.add_argument("--hash", type=Path)
    s.add_argument("--calls", type=Path)
    s.add_argument("--dump", default="", metavar="FIRST-LAST:FILE")
    s.add_argument("--draw", action="store_true")
    s.add_argument("--comma", action="store_true")
    s.set_defaults(run=cmd_play)
    s = sub.add_parser("record")
    s.add_argument("recording", type=Path)
    s.add_argument("out", type=Path)
    s.add_argument("--ticks", type=int, default=0)
    s.add_argument("--fast", action="store_true")
    s.add_argument("--instance", type=int, default=1, metavar="N")
    s.set_defaults(run=cmd_record)
    s = sub.add_parser("diff")
    s.add_argument("a", type=Path)
    s.add_argument("b", type=Path)
    s.set_defaults(run=cmd_diff)
    sub.add_parser("check-files").set_defaults(run=cmd_check_files)
    sub.add_parser("stop").set_defaults(run=cmd_stop)
    sub.add_parser("clean").set_defaults(run=cmd_clean)
    args = ap.parse_args()
    signal.signal(signal.SIGTERM, lambda *_: sys.exit(143))     # play's finally stops the game
    try:
        args.run(args)
    except ReplayError as e:
        raise SystemExit(f"replay: {e}")


if __name__ == "__main__":
    main()
