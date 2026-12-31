#!/usr/bin/env python3
"""The recordings (docs/REPLAY.md) played by the native build, against the original's hashes.

  nativeplay.py [REC...] [--ticks N] [--jobs N] [--sanitize] [--draw] [--dump FIRST-LAST:FILE]
        each recording (default: all of config/ee/replay/) by build/port's `play`. The original's hashes are those that
        tools/replay.py check keeps in $XDG_DATA_HOME/terrandomain/replay; a recording without them is an error.
        Says the first tick after which the states differ, and in which part. --dump: every field hashed, of these ticks.
        --draw: with every eighth tick drawn, in a window that isn't shown, the camera going round the units.
        `british` and `future` differ then, in the clock, from about tick 2110 and 1500 on: the end of a cinematic goes by
        the real clock, in the original as well (docs/BUGS.md, ee:005a1ed2)
"""
from __future__ import annotations

import argparse
import os
import shutil
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import port  # noqa: E402
import replay  # noqa: E402
import triggers  # noqa: E402

ROOT = replay.ROOT
# a folder for each platform, so that they can be tried at the same time
OUT = ROOT / "build" / "replay" / ("web" if os.environ.get("TD_WEB_BUILD") else "windows" if os.environ.get("TD_WINDOWS") else "native")
SAVED = "data/Saved Games"            # as the game spells it
KEY = "HKEY_CURRENT_USER\\Software\\SSSI\\Empire Earth"
# as tools/run.py sets them for the original
SETTINGS = {"Installed From Volume": "C:", "Installed From Directory": "\\", "Rasterizer Name": "Direct3D",
            "Game Window Width": "1024", "Game Window Height": "768", "Game Bit Depth": "32", "Texture Bit Depth": "32",
            "Wait for VSync": "0", "Side Scroll Speed": "0", "Music Enabled": "0"}


def settings(rec: replay.Recording, more: dict[str, str]) -> str:
    lines = []
    for key, values in ((KEY, {**SETTINGS, **more}), (KEY + "\\Game Options", {**replay.OPTIONS, **rec.options})):
        lines.append(key)
        lines += [f"{key}\t{k}\t{'number' if v.isdigit() else 'text'}\t{v}" for k, v in values.items()]
    return "\n".join(lines) + "\n"


def write_recording(rec: replay.Recording, own: Path, path: Path, more: dict[str, str] | None = None) -> None:
    """A new directory for the game's own files, with its settings, and the recording as the program reads it."""
    shutil.rmtree(own, ignore_errors=True)
    own.mkdir(parents=True)
    (own / "settings.txt").write_text(settings(rec, more or {}))
    # the bytes of the triggers in place of their lines
    text = "".join(line + "\n" for line in rec.path.read_text().splitlines() if line.split("\t")[0] not in triggers.KINDS)
    path.write_text(text + rec.triggers + "\n", encoding="cp1252")


def play(rec: replay.Recording, ticks: int = 0, sanitize: bool = False, dump: str = "", saved: Path | None = None,
         draw: bool = False) -> tuple[replay.Run, str]:
    """The run, and what the program said. saved: the saved game that the recording starts with."""
    own = OUT / rec.path.stem
    path, hashes = OUT / f"{rec.path.stem}.rec", OUT / f"{rec.path.stem}.hash"
    write_recording(rec, own, path)
    if saved:
        (own / SAVED).mkdir(parents=True)
        shutil.copy(saved, own / SAVED / saved.name)
    hashes.unlink(missing_ok=True)
    start, env = port.command("play", sanitize)
    command = [*start, ROOT / "orig" / "ee", own, path, hashes, str(ticks or rec.ticks)]
    if dump:
        span, _, file = dump.partition(":")
        command += [*span.split("-"), os.path.abspath(file)]
    elif draw:
        command += [own, str(10**9)]        # no pictures of it
    log = OUT / f"{rec.path.stem}.log"
    with open(log, "w") as out:
        try:
            code = subprocess.run(command, stdout=out, stderr=out, env=env, timeout=3600 * (4 if sanitize else 1)).returncode
        except subprocess.TimeoutExpired:
            code = -1
    said = log.read_text(errors="replace").strip()
    last = replay.last_line(hashes).split("\t")
    if last[0] == "end":
        return replay.Run(hashes, last[2], int(last[1]), int(last[3]) / 1000), said
    return replay.Run(hashes, f"ended with {code}", int(last[0]) if last[0].isdigit() else 0, 0), said


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("recordings", nargs="*", type=Path)
    parser.add_argument("--ticks", type=int, default=0)
    parser.add_argument("--jobs", type=int, help="$TD_JOBS or 3; when it draws, twice that: it mostly sleeps then")
    parser.add_argument("--sanitize", action="store_true")
    parser.add_argument("--draw", action="store_true")
    parser.add_argument("--dump", default="")
    args = parser.parse_args()
    kept = replay.Kept()
    recordings = replay.recordings(args.recordings)
    failed = 0
    jobs = args.jobs or int(os.environ.get("TD_JOBS", "3")) * (2 if args.draw else 1)
    with ThreadPoolExecutor(jobs) as pool:
        runs = [(rec, pool.submit(play, rec, args.ticks, args.sanitize, args.dump, draw=args.draw)) for rec in recordings]
        for rec, future in runs:
            run, said = future.result()
            name = rec.path.stem
            original = kept.get(rec, 0)
            if original is None:
                print(f"{name}: the original's hashes aren't kept: tools/replay.py check {name}")
                failed += 1
                continue
            difference = replay.compare(run, original, args.ticks) if run.ticks else None
            if run.ticks and not difference and run.end in ("ticks", "over"):
                print(f"{name}: the same for {run.ticks} ticks, {run.seconds:.0f} s")
                continue
            failed += 1
            print(f"{name}: differs after tick {difference.tick}: {difference.what}" if difference
                  else f"{name}: {run.end} after tick {run.ticks}")
            if said:
                print("  " + "\n  ".join(said.splitlines()[-12:]))
    sys.exit(1 if failed else 0)


if __name__ == "__main__":
    try:
        main()
    except replay.ReplayError as e:
        sys.exit(f"nativeplay: {e}")
