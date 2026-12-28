#!/usr/bin/env python3
"""Are the tools still as fast as they were? (make speed; docs/DECOMPILING.md "Keeping it fast")

  tools/speed.py           the small steps that everything else is made of, each
                           against its limit
  tools/speed.py --tests   and every test of make difftest on its own

Each step stands for something that was once slow for no reason. The limits leave
room for a slower or a busy machine: what is over its limit is measured twice more,
and the best time counts, so that only what is always slow fails. If a step has
become slower for a good reason, change its limit here and say why.
"""
from __future__ import annotations

import argparse
import os
import shutil
import subprocess
import sys
import tempfile
import time
from collections.abc import Callable
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
PY = [sys.executable, "-I"]
VC6 = Path(os.environ.get("VC6_DIR") or Path(os.environ.get("XDG_DATA_HOME") or Path.home() / ".local/share")
           / "terrandomain/vc6")
TRIES = 3
TEST_LIMIT = 3.0        # seconds, for one test
JOBS = max(2, (os.cpu_count() or 2) // 4)        # tests at a time; a slow one is timed again alone


def run(*command: str, module: str = "ee", **env: str) -> None:
    r = subprocess.run(command, cwd=ROOT, env={**os.environ, "TD_MODULE": module, **env}, text=True,
                       stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    if r.returncode:
        sys.exit(f"{r.stdout[-2000:]}\nspeed: {' '.join(command)} failed: exit {r.returncode}")


def cold_wine() -> float:
    """Wine from nothing, in a copy of the compiler's prefix: nobody else's Wine is touched."""
    with tempfile.TemporaryDirectory(dir=VC6.parent, prefix="speed-") as d:
        own = Path(d)
        subprocess.run(["cp", "-a", "--reflink=auto", str(VC6 / "prefix"), str(own / "prefix")], check=True)
        (own / "vc98").symlink_to(VC6 / "vc98")
        start = time.monotonic()
        run("tools/vc6.sh", "-start", VC6_DIR=d)
        took = time.monotonic() - start
        subprocess.run(["wineserver", "-k", "-w"], env={**os.environ, "WINEPREFIX": str(own / "prefix")},
                       check=False)
    return took


def timed(*command: str, module: str = "ee") -> Callable[[], float]:
    def step() -> float:
        start = time.monotonic()
        run(*command, module=module)
        return time.monotonic() - start
    return step


def unchanged_hook() -> float:
    build = timed(*PY, "tools/hook.py", "build")
    build()             # the step before this one has compiled a file anew
    return build()


def places_anew() -> float:
    objects = [str(p) for p in sorted((ROOT / "build" / "obj" / "lle").glob("*.obj"))]
    return timed(*PY, "tools/hook.py", "place", "lle", *objects, module="lle")()


# name, limit in seconds, what it does, and what a slow one has meant
STEPS: list[tuple[str, float, Callable[[], float], str]] = [
    ("Wine from nothing", 3, cold_wine, "Wine starts devices (serial ports) or a desktop: WINEDLLOVERRIDES in tools/vc6.sh"),
    ("one file compiled and compared", 2, timed(*PY, "tools/match.py", "--again", "EETown"),
     "Wine is started anew for each compiler, or something reads all of the module"),
    ("all of ee compared, nothing changed", 12, timed(*PY, "tools/match.py"),
     "sources are compiled or objects compared again that are the same (tools/compiled.py, match.py's kept())"),
    ("the hook, nothing changed", 1, unchanged_hook,
     "it is linked although what it's made from is the same (build/hook/made.json)"),
    ("the hook, linked again", 6, timed(*PY, "tools/hook.py", "build", "--again"),
     "what is kept in build/facts isn't found again, or a step looks through a list for each "
     "symbol, or the linker gets objects and not a library"),
    ("where lle's functions are, from nothing", 40, places_anew,
     "tools/learn.py goes through all names or all equivalents for each name, or compares again what hook.py has compared"),
    ("one test of lle", 2, timed(*PY, "tools/difftest.py", "--keep", "UMArcCos", module="lle"),
     "the test program looks through all names, or loads more than it needs"),
    ("every source read by clang, nothing changed", 2, timed(*PY, "tools/portcheck.py"),
     "sources are read again that are the same (tools/portcheck.py, build/port/check)"),
    ("every source linked for the port, nothing changed", 2, timed(*PY, "tools/portlink.py"),
     "sources are compiled again that are the same (tools/portlink.py, build/port/obj)"),
    ("one recorded game", 25, timed(*PY, "tools/replay.py", "check", "--jobs", "1", "config/ee/replay/learning.tsv"),
     "the game waits as it starts (Wine's devices), or the original's hashes aren't kept"),
]


def measure(step: Callable[[], float], limit: float) -> float:
    best = step()
    for _ in range(TRIES - 1):
        if best <= limit:
            break
        best = min(best, step())
    return best


# in a process of its own, as difftest.py works on one module
TIMES = """
import sys, time
from concurrent.futures import ThreadPoolExecutor
sys.path.insert(0, "tools")
import difftest
difftest.read_table()
def one(name):
    start = time.monotonic()
    for mode in difftest.MODES:
        difftest.run(mode, name)
    return time.monotonic() - start
names = difftest.run("list")[1].split("\\n")
names = [n.strip() for n in names if n.strip()]
with ThreadPoolExecutor(int(sys.argv[1])) as pool:
    times = dict(zip(names, pool.map(one, names)))
limit = float(sys.argv[2])
for name in names:      # what is over the limit again, with nothing else of ours running
    for _ in range(int(sys.argv[3])):
        if times[name] > limit:
            times[name] = min(times[name], one(name))
    print(name, times[name], sep="\\t")
"""


def slow_tests(module: str) -> bool:
    r = subprocess.run([*PY, "-c", TIMES, str(JOBS), str(TEST_LIMIT), str(TRIES)], cwd=ROOT, env={**os.environ, "TD_MODULE": module},
                       text=True, stdout=subprocess.PIPE, check=True)
    times = {name: float(t) for name, t in (line.split("\t") for line in r.stdout.splitlines())}
    over = {n: t for n, t in times.items() if t > TEST_LIMIT}
    print(f"speed: {module}: {len(times)} tests, {sum(times.values()):.0f} s in all, {len(over)} of them over {TEST_LIMIT:.0f} s")
    for name, t in sorted(over.items(), key=lambda x: -x[1]):
        print(f"  SLOW {t:5.1f} s  {name}")
    return not over


def main() -> int:
    ap = argparse.ArgumentParser(description=(__doc__ or "").splitlines()[0])
    ap.add_argument("--tests", action="store_true")
    args = ap.parse_args()
    if not shutil.which("wineserver"):
        sys.exit("speed: no Wine here")
    for module in ("ee", "lle"):        # what the steps below need, built and warm
        run(*PY, "tools/match.py", "EETown" if module == "ee" else "UMath", module=module)
    run(*PY, "tools/hook.py", "build")
    run(*PY, "tools/difftest.py", "UMArcCos", module="lle")
    good = True
    for name, limit, step, meaning in STEPS:
        t = measure(step, limit)
        print(f"  {'ok  ' if t <= limit else 'SLOW'} {t:5.1f} s of {limit:3.0f}  {name}", flush=True)
        if t > limit:
            print(f"       has meant: {meaning}")
            good = False
    if args.tests:
        run(*PY, "tools/difftest.py", "EECPUnitSelector::FUN_00496134", module="ee")      # builds the test program
        good = all([slow_tests(m) for m in ("lle", "ee")]) and good
    print("speed: as fast as it should be" if good else "speed: something has become slow")
    return 0 if good else 1


if __name__ == "__main__":
    sys.exit(main())
