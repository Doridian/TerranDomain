#!/usr/bin/env python3
"""Saved games of the native build and of the original, compared (docs/REPLAY.md, "Natively").

  nativesaves.py [REC...] [--at TICK] [--ticks N] [--jobs N] [--lines N]
        each recording (default: all of config/ee/replay/) is saved on one tick, natively and by the original, and the
        files are compared field by field, as tools/scn.py reads them. Then each file is loaded natively, and the original
        loads its own: all three have the same hashes for N more ticks. The original's side is kept in
        build/replay/saves/ and only made again when the recording has changed.
"""
from __future__ import annotations

import argparse
import fcntl
import re
import shutil
import sys
from collections.abc import Iterator
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from typing import Any

sys.path.insert(0, str(Path(__file__).resolve().parent))
import coverage  # noqa: E402
import nativeplay  # noqa: E402
import replay  # noqa: E402
import scn  # noqa: E402
import ssa  # noqa: E402

SAVES = coverage.SAVES
# What may differ, a reason each (docs/REPLAY.md, "Saving and loading" and "Natively")
KNOWN = {
    "the clock, or another in two runs of the original": r"/multiplayer\b|/header/|/view\b|/world/.*(?:slot|time|clock)|/terrain/(?:.*color|field_17c6dc)",
    "effects' times, which drawing sets": r"/effects/bytes/\d+|/effects/.*value_a",
    "the form for one's own civilization, which the interface closes": r"/players/players/\d+/field_b44/[12]|/world/field_5e3",
    "never set by the original (EEEnvironmentManager::mUnknown50)": r"/environment/value_a",
}
MAY_DIFFER = re.compile("|".join(KNOWN.values()))
# saved games whose hashes differ after loading: the original then uses memory that it never set
UNSET = {"greeks": "EECPResourceCenter::mIsOwn, which isn't loaded with these areas"}


def differences(a: Any, b: Any, path: str = "") -> Iterator[tuple[str, Any, Any]]:
    if isinstance(a, dict) and isinstance(b, dict):
        for key in dict.fromkeys([*a, *b]):
            yield from differences(a.get(key), b.get(key), f"{path}/{key}")
    elif isinstance(a, (list, tuple)) and isinstance(b, (list, tuple)) and len(a) == len(b):
        for i, (one, other) in enumerate(zip(a, b)):
            yield from differences(one, other, f"{path}/{i}")
    elif a != b and not (a != a and b != b):
        yield path, a, b


def without_unset(value: Any) -> Any:
    """Without the places to go back to (mUnknown118) of units that have none, which mUnknown214 says: a new unit
    has the one of the unit that had its memory before, and which that is depends on the threads."""
    if isinstance(value, dict):
        gone = value.get("field_214") == -10000.0
        return {k: None if gone and k == "value_f" else without_unset(v) for k, v in value.items()}
    if isinstance(value, (list, tuple)):
        return [without_unset(v) for v in value]
    return value


def short(value: Any) -> str:
    text = f"{len(value)} of them" if isinstance(value, (list, tuple, dict)) else str(value)
    return text if len(text) < 60 else text[:57] + "..."


def original(rec: replay.Recording, pool: replay.Pool, instances: list[str], saved: Path | None = None) -> tuple[replay.Run, Path | None]:
    """The original's run of a recording and the game it saved, both kept while the recording is the same."""
    hashes, made = rec.path.with_suffix(".hash"), rec.path.with_suffix(".ees")
    key, kept = rec.path.read_text() + (str(saved.stat().st_mtime_ns) if saved else ""), rec.path.with_suffix(".of")
    if kept.exists() and kept.read_text() == key:
        end = replay.last_line(hashes).split("\t")
        return replay.Run(hashes, end[2], int(end[1]), 0), made if made.exists() else None
    kept.unlink(missing_ok=True)
    made.unlink(missing_ok=True)
    folders = [replay.ROOT / "build" / f"run-{i}" / "Data" / "Saved Games" for i in instances]
    for folder in folders if saved else []:
        folder.mkdir(parents=True, exist_ok=True)
        shutil.copy(saved or "", folder)
    run = pool.submit(rec, hashes, hooks_off="*").result()
    found = [p for folder in folders if (p := folder / rec.path.stem).exists()]
    if found and not saved:
        shutil.copy(max(found, key=lambda p: p.stat().st_mtime), made)
        for p in found:
            p.unlink()
    if run.fine and replay.last_line(hashes).startswith("end"):
        kept.write_text(key)
    return run, made if made.exists() else None


def check(rec: replay.Recording, args: argparse.Namespace, pool: replay.Pool, instances: list[str]) -> tuple[bool, list[str]]:
    name, at = rec.path.stem, args.at or rec.ticks // 16 * 8
    SAVES.mkdir(parents=True, exist_ok=True)
    path = SAVES / f"{name}_native.tsv"
    path.write_text(coverage.saving(rec, at, path.stem))
    saving = replay.load(path)
    first, theirs = original(saving, pool, instances)
    if theirs is None:
        return first.end == "over", [f"{name}: not saved: the game was {first.end} at tick {first.ticks}"]
    run, said = nativeplay.play(saving)
    if d := replay.compare(run, first):
        return False, [f"{name}: differs after tick {d.tick}, before it's loaded: {d.what}", said[-600:]]
    found = nativeplay.OUT / path.stem / nativeplay.SAVED / path.stem
    if not found.exists():
        return False, [f"{name}: not saved natively", said[-600:]]
    ours = SAVES / f"{name}_natively.ees"
    shutil.copy(found, ours)
    dcl = ssa.Dcl()
    lines: list[str] = []
    all_of = list(differences(*(without_unset(scn.parse(f.read_bytes(), f.name, dcl, True)) for f in (theirs, ours))))
    those = [d for d in all_of if not MAY_DIFFER.search(d[0])]
    lines += [f"  {where}: original {short(a)}, native {short(b)}" for where, a, b in those[:args.lines]]
    runs = {}
    for who, file in (("original", theirs), ("native", ours)):
        start = SAVES / f"{name}_native_{who}.tsv"
        start.write_text(f"start\tsaved\nfile\t{file.name}\nseed\t1\nticks\t{args.ticks}\n")
        loading = replay.load(start)
        if who == "original":
            reference = original(loading, pool, instances, file)[0]
        runs[who] = nativeplay.play(loading, saved=file)
    for who, (run, said) in runs.items():
        if (d := replay.compare(run, reference)) and not (name in UNSET and d.what == "players"):
            lines.append(f"  the {who}'s, loaded natively: differs after tick {d.tick}: {d.what} {said[-600:]}")
    title = f"{name}: saved at {at}, {len(those)} fields differ ({len(all_of) - len(those)} that may), "
    title += f"{reference.ticks} ticks after loading ({reference.end})"
    return not lines, [title, *lines]


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("recordings", nargs="*", type=Path)
    parser.add_argument("--at", type=int, default=0)
    parser.add_argument("--ticks", type=int, default=1000)
    parser.add_argument("--jobs", type=int, default=3)
    parser.add_argument("--lines", type=int, default=12)
    args = parser.parse_args()
    # one at a time: another platform's would use the same folders of the original and its saved games
    SAVES.mkdir(parents=True, exist_ok=True)
    turn = open(SAVES / "lock", "w")
    fcntl.flock(turn, fcntl.LOCK_EX)
    pool, bad = replay.Pool(args.jobs), 0
    instances = list(pool.free)
    recordings = replay.recordings(args.recordings)
    with ThreadPoolExecutor(args.jobs) as threads:
        for fine, lines in threads.map(lambda rec: check(rec, args, pool, instances), recordings):
            print("\n".join(line for line in lines if line), flush=True)
            bad += not fine
    print(f"nativesaves: {len(recordings) - bad} of {len(recordings)} the same")
    sys.exit(1 if bad else 0)


if __name__ == "__main__":
    try:
        main()
    except replay.ReplayError as e:
        sys.exit(f"nativesaves: {e}")
