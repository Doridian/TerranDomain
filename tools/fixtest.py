#!/usr/bin/env python3
"""The port's fixes (src/common/Fixes.def, docs/PORT.md), each by the bug it is for.

  fixtest.py [NAME...] [--jobs N]
        tests/fixes/NAME.tsv or NAME-WHAT.tsv is a recording (docs/REPLAY.md) that meets the bug of the fix NAME. The native
        `play` has to crash in it as the original does with no fix, and to play all its ticks with only this one, and with
        all. A fix without a recording is an error. The recordings are written with tools/orders.py.

        With $TD_WINDOWS and $TD_WEB_BUILD it's the other platforms' `play` (docs/PORT.md). WebAssembly can read address 0,
        so what the original's bugs do there is chance, and only the plays with the fix are made.
"""
from __future__ import annotations

import argparse
import os
import re
import shutil
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import nativeplay  # noqa: E402
import port  # noqa: E402
import replay  # noqa: E402

TESTS = replay.ROOT / "tests" / "fixes"
OUT = nativeplay.OUT / "fixes"
FIXES = re.findall(r"^FIX\((\w+),", (replay.ROOT / "src" / "common" / "Fixes.def").read_text(), re.M)


def play(path: Path, fixes: str) -> str:
    """How the recording ends: `ticks` if all are played, else what the program ended with."""
    rec = replay.load(path)
    own = OUT / f"{path.stem} {fixes}"
    nativeplay.write_recording(rec, own, own / "recording")     # makes the directory, then the file in it
    start, env = port.command("play")
    with open(own / "log", "w") as log:
        code = subprocess.run([*start, replay.ROOT / "orig" / "ee", own, own / "recording", own / "hashes", str(rec.ticks)],
                              env={**env, "TD_FIX": fixes}, stdout=log, stderr=log, timeout=300).returncode
    last = replay.last_line(own / "hashes").split("\t")
    if last[0] == "end":
        end = last[2]
    else:       # by a signal, or on Windows with an access violation, 0xc0000005, of which Wine hands on the last byte
        crashed = code & 0xff == 5 if os.environ.get("TD_WINDOWS") else code < 0
        end = "crash" if crashed else f"ended with {code}"
    if end in ("ticks", "crash"):
        shutil.rmtree(own)
    return end


def check(path: Path) -> list[str]:
    name = path.stem.split("-")[0]
    wanted = {"none": "crash", f"none,+{name}": "ticks", "all": "ticks"}
    if os.environ.get("TD_WEB_BUILD"):
        del wanted["none"]
    return [f"{path.stem}: with {fixes}: {end}, not {want}" for fixes, want in wanted.items() if (end := play(path, fixes)) != want]


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("names", nargs="*")
    parser.add_argument("--jobs", type=int, default=3)
    args = parser.parse_args()
    paths = [p for p in sorted(TESTS.glob("*.tsv")) if not args.names or p.stem.split("-")[0] in args.names]
    tested = {p.stem.split("-")[0] for p in paths}
    wrong = [f"{n}: no recording in tests/fixes" for n in args.names or FIXES if n not in tested]
    wrong += [f"{n}: not in Fixes.def" for n in sorted(tested - set(FIXES))]
    if not wrong:
        with ThreadPoolExecutor(args.jobs) as pool:
            wrong = [line for lines in pool.map(check, paths) for line in lines]
    print("\n".join(wrong) or f"fixtest: {len(tested)} fixes do what they are for, in {len(paths)} recordings")
    sys.exit(1 if wrong else 0)


if __name__ == "__main__":
    main()
