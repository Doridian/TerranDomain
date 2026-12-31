#!/usr/bin/env python3
"""A network game of several copies of the native build on this machine, compared tick for tick (docs/NETWORK.md).

  nativenet.py [REC...] [--copies WORDS] [--ticks N] [--random SEED:EVERY] [--loss PERCENT] [--jobs N]
                    a recording's map, settings and computer players (default: all with a random map; its orders are left
                    out), played by a person for each copy, over the port's own transport. Every copy hashes its state
                    after every tick. Says whether they stayed the same, or after which tick which part differed
                    --copies: two to eight words, native or windows; default: native native
                    --random: every copy gives orders at random for its own player, every so many ticks
                    --loss: of 100 datagrams so many are lost, and as many come twice
"""
from __future__ import annotations

import argparse
import os
import subprocess
import sys
import time
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import nativeplay  # noqa: E402
import netgame  # noqa: E402
import port  # noqa: E402
import replay  # noqa: E402

ROOT, RECORDINGS = replay.ROOT, replay.RECORDINGS
OUT = ROOT / "build" / "nativenet"
FIRST_PORT = 33400          # one for each game at the same time; not the game's own
START, STALL = 40, 60      # seconds until the first tick, and without a new one
MOST_PLAYERS = 8


def start_of(copy: str) -> tuple[list[str], dict[str, str]]:
    os.environ.pop("TD_WINDOWS", None)
    if copy == "windows":
        os.environ["TD_WINDOWS"] = "1"
    try:
        return port.command("play")
    finally:
        os.environ.pop("TD_WINDOWS", None)


def play(rec: replay.Recording, copies: list[str], ticks: int, at_random: str, loss: int, number: int) -> tuple[int, str, float]:
    """The ticks that were the same in all, what ended it, and the seconds it took."""
    out = OUT / rec.path.stem
    lines: list[netgame.Lines] = []
    running: list[subprocess.Popen[bytes]] = []
    began = time.time()
    try:
        for i, copy in enumerate(copies):
            own, path, hashes = out / str(i + 1), out / f"{i + 1}.rec", out / f"{i + 1}.hash"
            out.mkdir(parents=True, exist_ok=True)
            hashes.unlink(missing_ok=True)
            # as many ticks a second as there may be, or a communications tick of 8 ms would have none
            nativeplay.write_recording(rec, own, path, {"Max PTs per Second": "125", "Min PTs per Second": "125"})
            path.write_text("".join(l + "\n" for l in path.read_text(encoding="cp1252").splitlines()
                                    if l.split("\t")[0] not in ("order", "random", "triggers")), encoding="cp1252")
            start, env = start_of(copy)
            # a player's own, or they would all do the same
            more = ["--random", str(int(at_random.split(":")[0]) + i), at_random.split(":")[1]] if at_random else []
            who = ["--join", str(i), "127.0.0.1"] if i else ["--host", str(len(copies))]
            env = {**env, "TD_PORT": str(FIRST_PORT + number), "TD_FIX": os.environ.get("TD_FIX", "all"), "TD_LOSS": str(loss)}
            with open(out / f"{i + 1}.log", "w") as log:
                running.append(subprocess.Popen(["nice", "-n", "10", *start, *who, *more, str(ROOT / "orig" / "ee"), str(own), str(path),
                                                 str(hashes), str(ticks)], stdout=log, stderr=log, env=env))
            lines.append(netgame.Lines(hashes))
            if not i:           # who asks before there is a host waits 10 s to ask again
                wait_for_host(FIRST_PORT + number, running[0])
        same, seen = 0, time.time()
        while True:
            time.sleep(0.1)
            if any([l.read() for l in lines]):
                seen = time.time()
            shortest = min(len(l.hashes) for l in lines)
            while same < shortest and all(l.hashes[same] == lines[0].hashes[same] for l in lines):
                same += 1
            if same < shortest:
                parts = [p for p, *v in zip(replay.PARTS, *(l.hashes[same] for l in lines)) if len(set(v)) > 1]
                return same, "differs: " + ", ".join(parts), time.time() - began
            if all(l.end for l in lines):
                alike = len({(l.end, len(l.hashes)) for l in lines}) == 1
                return same, lines[0].end if alike else "ends differ", time.time() - began
            for i, (process, l) in enumerate(zip(running, lines)):
                if process.poll() is not None and not l.end:
                    return same, f"copy {i + 1} ended with {process.returncode}", time.time() - began
            if time.time() - seen > (STALL if shortest else START):
                return same, "hung", time.time() - began
    finally:
        for process in running:
            process.kill()
            process.wait()


def wait_for_host(number: int, host: subprocess.Popen[bytes]) -> None:
    until = time.time() + START
    while time.time() < until and host.poll() is None:
        if any(f":{number:04X} " in Path(f"/proc/net/{name}").read_text() for name in ("udp", "udp6")):
            return
        time.sleep(0.05)
    raise replay.ReplayError("the host doesn't listen")


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("recordings", nargs="*", type=Path)
    parser.add_argument("--copies", default="native native")
    parser.add_argument("--ticks", type=int, default=0)
    parser.add_argument("--random", default="")
    parser.add_argument("--loss", type=int, default=0)
    parser.add_argument("--jobs", type=int, default=2)
    args = parser.parse_args()
    copies = args.copies.replace(",", " ").split()
    if not 2 <= len(copies) <= MOST_PLAYERS or set(copies) - {"native", "windows"}:
        raise replay.ReplayError("--copies: two to eight words, native or windows")
    recordings = [r for r in replay.recordings([RECORDINGS / f"{r}.tsv" if not r.suffix else r for r in args.recordings]) if r.start == "random"
                  and computers(r) + len(copies) <= MOST_PLAYERS]
    failed = 0
    with ThreadPoolExecutor(args.jobs) as pool:
        games = [(rec, pool.submit(play, rec, copies, args.ticks or rec.ticks, args.random, args.loss, i)) for i, rec in enumerate(recordings)]
        for rec, game in games:
            same, end, seconds = game.result()
            print(f"{rec.path.stem}: {same} ticks the same, {end} ({seconds:.0f} s)", flush=True)
            if end not in ("ticks", "over"):
                failed += 1
                for log in sorted((OUT / rec.path.stem).glob("*.log")):
                    if said := log.read_text(errors="replace").strip():
                        print(f"  {log.stem}: " + "\n  ".join(said.splitlines()[-6:]))
    sys.exit(1 if failed else 0)


def computers(rec: replay.Recording) -> int:
    return next((int(l.split("\t")[1]) for l in rec.head if l.startswith("computers\t")), 1)


if __name__ == "__main__":
    try:
        main()
    except replay.ReplayError as e:
        sys.exit(f"nativenet: {e}")
