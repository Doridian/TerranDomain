#!/usr/bin/env python3
"""Mistakes with memory: what is read without having been set, after it was freed, or behind its end
(docs/REPLAY.md, "Memory that isn't set"). A game is played twice by the same functions, with such
memory filled with another byte in each; its state has to be the same after every tick.

  memory.py check [REC...] [--random FIRST-LAST] [--ours] [--fills A/B] [--ticks N] [--jobs N]
                    each recording (default: all of config/ee/replay/), or games made up from their numbers,
                    played by the original, or by ours. A fill is three bytes in hex, for new memory,
                    for freed memory, for the stack; - leaves it as it is. Default: "00 00 00/cd cd cd"
  memory.py places REC --ticks N [--ours] [--fills A/B]
                    which places in the code allocate or free what makes the difference
"""
from __future__ import annotations

import argparse
import signal
import sys
import os
from pathlib import Path

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import replay  # noqa: E402

FILLS = "00 00 00/cd cd cd"
EVERY = 24          # ticks between orders at random


def fault(instance: str) -> str:
    """Where the instance's last run crashed, by its hook.log."""
    log = replay.ROOT / "build" / f"run-{instance}" / "hook.log"
    lines = [l for l in log.read_text(errors="replace").splitlines() if l.startswith("fault: ")] if log.exists() else []
    return lines[-1][len("fault: "):][:150] if lines else "no fault logged"


class Pool(replay.Pool):
    """replay.py's, whose runs say where they crashed, too."""

    def submit(self, rec: replay.Recording, hashes: Path, **how):  # noqa: ANN003, ANN201
        def work() -> tuple[replay.Run, str]:
            with self.lock:
                instance = self.free.pop()
            try:
                run = replay.play(rec, instance, hashes, **how)
                return run, "" if run.fine else fault(instance)
            finally:
                with self.lock:
                    self.free.append(instance)
        return self.threads.submit(work)


def cmd_check(args: argparse.Namespace) -> None:
    replay.need_hook()
    recs = replay.recordings(args.recordings) if args.recordings or not args.random else []
    if args.random:
        first, _, last = args.random.partition("-")
        recs += [replay.load(replay.made_up(n, args.ticks or 20000, EVERY, "")) for n in range(int(first), int(last or first) + 1)]
    pool, fills, off = Pool(args.jobs), args.fills.split("/"), "" if args.ours else "*"
    runs = [(rec, [pool.submit(rec, replay.OUT / f"{rec.path.stem}.fill{i}.hash", ticks=args.ticks, hooks_off=off,
                               more={"TD_HOOK_FILL": f}) for i, f in enumerate(fills)]) for rec in recs]
    bad = 0
    for rec, both in runs:
        (a, where_a), (b, where_b) = (r.result() for r in both)
        d = replay.compare(a, b)
        crash = f"; crashed at {where_a or 'nothing'} / {where_b or 'nothing'}" if where_a or where_b else ""
        if d:
            bad += 1
            print(f"{rec.path.stem}: DIFFERS after tick {d.tick}: {d.what}{crash}", flush=True)
        else:
            print(f"{rec.path.stem}: {a.ticks} ticks the same ({a.end}){crash}", flush=True)
    print(f"memory: {len(recs) - bad} of {len(recs)} games the same")
    if bad:
        raise SystemExit(1)


def cmd_places(args: argparse.Namespace) -> None:
    """Halves the places that get the second fill, as long as one half alone still makes the difference."""
    replay.need_hook()
    rec, pool, off = replay.load(args.recording), Pool(args.jobs), "" if args.ours else "*"
    fills, stem = args.fills.split("/"), replay.OUT / f"{rec.path.stem}.places"
    seen = Path(f"{stem}.seen")

    def start(name: str, fill: str, more: dict[str, str]):  # noqa: ANN202
        return pool.submit(rec, Path(f"{stem}.{name}.hash"), ticks=args.ticks, hooks_off=off, more={"TD_HOOK_FILL": fill, **more})

    first = start("first", fills[0], {})
    whole = start("whole", fills[1], {"TD_HOOK_FILL_SEEN": replay.winpath(seen)}).result()[0]
    reference = first.result()[0]
    d = replay.compare(whole, reference)
    print(f"{rec.path.stem}: " + (f"differs after tick {d.tick}: {d.what}" if d else "no difference"), flush=True)
    if not d:
        return
    suspects = sorted(set(seen.read_text().split()))
    while len(suspects) > 1:
        k = max(2, min(args.jobs, len(suspects)))
        parts = [suspects[i::k] for i in range(k)]
        runs = []
        for i, part in enumerate(parts):
            only = Path(f"{stem}.{i}.only")
            only.write_text("\n".join(part) + "\n")
            runs.append(start(str(i), fills[1], {"TD_HOOK_FILL_ONLY": replay.winpath(only)}))
        guilty = [(p, e) for p, r in zip(parts, runs) if (e := replay.compare(r.result()[0], reference))]
        print(f"  {len(suspects)} places: {len(guilty)} of {k} parts differ"
              + "".join(f"; tick {e.tick}: {e.what[:40]}" for _, e in guilty), flush=True)
        if not guilty:
            print("  no part of them does it alone")
            break
        suspects = min(guilty, key=lambda g: g[1].tick)[0]      # the earliest is nearest to the cause
    print("  to look at: " + ", ".join(suspects[:20]))


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    s = sub.add_parser("check")
    s.add_argument("recordings", nargs="*", type=Path)
    s.add_argument("--random", default="", metavar="FIRST-LAST")
    s.set_defaults(run=cmd_check)
    p = sub.add_parser("places")
    p.add_argument("recording", type=Path)
    p.set_defaults(run=cmd_places)
    for x in (s, p):
        x.add_argument("--ours", action="store_true")
        x.add_argument("--fills", default=FILLS, metavar="A/B")
        x.add_argument("--ticks", type=int, default=0)
        x.add_argument("--jobs", type=int, default=replay.JOBS)
    args = ap.parse_args()
    signal.signal(signal.SIGTERM, lambda *_: sys.exit(143))     # play's finally stops the games
    try:
        args.run(args)
    except replay.ReplayError as e:
        raise SystemExit(f"memory: {e}")


if __name__ == "__main__":
    main()
