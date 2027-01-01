#!/usr/bin/env python3
"""How well units get to where they are sent (docs/PATHFINDING.md, "The port's ways"), by the native build.

  ways.py [KIND...] [--unit tank|man|ship] [--fixes LIST]... [--seeds N] [--ticks N] [--jobs N] [--verbose]
        puts units and houses into the largest clearing of random maps, orders them about and watches them:
          trips     each alone to a place by chance, houses between, a new order every 1000 ticks
          streams   twelve against twelve through a gap in a wall of houses, of 1, 2 or 3 tiles by the seed
          group     two dozen with one order through such a gap
          cross     twelve eastwards through twelve northwards, on open ground
          parked    twelve past two rows that stand there
        Says for each LIST of fixes ($TD_FIX; default: all) how many arrived, after how many ticks on average, and how far
        they went compared with the straight line.
"""
from __future__ import annotations

import argparse
import math
import os
import random
import re
import subprocess
import sys
from collections import defaultdict
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from statistics import mean
from typing import Callable, NamedTuple

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import nativeplay  # noqa: E402
import orders  # noqa: E402
import port  # noqa: E402
import replay  # noqa: E402

OUT = replay.ROOT / "build" / "ways"
HOUSE = 0x2f
# the row of dbobjects, and the map with room for it in its middle
UNITS = {"tank": (0x188, "Plains"), "man": (0x1f, "Plains"), "ship": (0xc1, "Mediterranean")}
SEAS = [0, 3, 5, 7, 9, 11, 10, 14]       # the seeds whose middle is open water
KINDS = ["trips", "streams", "group", "cross", "parked"]
BEGIN, EVERY = 24, 10
Place = tuple[float, float]
Seen = tuple[float, float, int, float, float]     # where a unit is, how many waypoints it has, and its goal


class Order(NamedTuple):
    tick: int
    units: list[int]        # by their number in the plan
    to: Place


class Plan(NamedTuple):
    places: list[Place]     # of the units
    houses: list[Place]
    orders: list[Order]


class Result(NamedTuple):
    sent: int
    times: list[float]
    ways: list[float]       # by the straight line


def rows(x: float, y: float, columns: int, count: int, apart: float) -> list[Place]:
    return [(x + apart * (i % columns), y + apart * (i // columns)) for i in range(count)]


def taken_tiles(map_type: str, seed: int) -> set[tuple[int, int]]:
    """Where trees and everything else stand on a map before anybody does anything."""
    kept = OUT / f"{map_type} {seed}.tiles"
    if not kept.exists():
        name = f"tiles {map_type} {seed}"
        run(name, seed, map_type, [], 2, "all", kept)
    return {(int(x, 16), int(y, 16)) for x, y in re.findall(r"\tunit\t.*?\tmTileX=(\w+)\tmTileY=(\w+)", kept.read_text(errors="replace"))}


def clearing(taken: set[tuple[int, int]], map_type: str) -> tuple[int, int]:
    """The middle of the square of 40 by 40 tiles with the least in it; on water maps that of the sea."""
    size = max(x for x, _ in taken), max(y for _, y in taken)
    if map_type != "Plains":
        return size[0] // 2, size[1] // 2
    count: dict[tuple[int, int], int] = defaultdict(int)        # in the rectangle from 0, 0 on
    for x in range(size[0] + 1):
        for y in range(size[1] + 1):
            count[x, y] = ((x, y) in taken) + count[x - 1, y] + count[x, y - 1] - count[x - 1, y - 1]
    return min((count[x + 20, y + 20] - count[x - 20, y + 20] - count[x + 20, y - 20] + count[x - 20, y - 20], x, y)
               for x in range(24, size[0] - 24) for y in range(24, size[1] - 24)
               if abs(2 * x - size[0]) + abs(2 * y - size[1]) < size[0] - 84)[1:]       # the map is a square on its corner


def plan(kind: str, seed: int, ticks: int, middle: int, apart: float, is_free: Callable[[Place], bool]) -> Plan:
    chance = random.Random(f"{kind} {seed}")
    gap = 1 + seed % 3
    wall = [(middle - 16 + i * 1.0 + 0.5, middle + 0.5) for i in range(32) if not 0 <= i - 16 < gap]
    if kind == "trips":
        def anywhere() -> Place:
            return middle + chance.randint(-14, 14) + 0.5, middle + chance.randint(-14, 14) + 0.5
        taken = {p for p in (anywhere() for _ in range(70)) if is_free(p)}
        houses = sorted(taken)[::2]
        free = [p for p in sorted(taken)[1::2]][:24]
        chance.shuffle(free)
        goals = [p for p in (anywhere() for _ in range(400)) if p not in taken and is_free(p)]
        sent = [Order(t + i, [i], goals.pop()) for t in range(BEGIN, ticks - 900, 1000) for i in range(len(free))]
        return Plan(free, houses, sent)
    west = middle - 2.5 * apart
    if kind in ("streams", "group"):
        below = rows(west, middle - 6 - 3 * apart, 6, 12, apart)
        above = rows(west, middle + 6, 6, 12, apart)
        if kind == "group":
            below += rows(west, middle - 6 - 5 * apart, 6, 12, apart)
            return Plan(below, wall, [Order(BEGIN, list(range(24)), (middle + 0.5, middle + 10.5))])
        return Plan(below + above, wall, [Order(BEGIN, list(range(12)), (middle + 0.5, middle + 10.5)),
                                          Order(BEGIN + 8, list(range(12, 24)), (middle + 0.5, middle - 10.5))])
    if kind == "cross":
        north = rows(west, middle - 12, 6, 12, apart)
        east = [(y, x) for x, y in north]
        return Plan(north + east, [], [Order(BEGIN, list(range(12)), (middle + 0.5, middle + 10.5)),
                                       Order(BEGIN + 8, list(range(12, 24)), (middle + 10.5, middle + 0.5))])
    standing = rows(middle - 7.5 * apart, middle, 15, 30, apart)
    return Plan(rows(west, middle - 10, 6, 12, apart) + standing, [], [Order(BEGIN, list(range(12)), (middle + 0.5, middle + 10.5))])


def run(name: str, seed: int, map_type: str, lines: list[str], ticks: int, fixes: str,
        dump: Path | None = None) -> dict[int, dict[int, Seen]]:
    """What is seen of each of the first player's units, every few ticks."""
    source = OUT / f"{name}.tsv"
    options = {"Map Type": map_type, "Map Size": "3", "Starting Epoch": "11", "Starting Resources": "2", "Reveal Map": "1"}
    source.write_text("\n".join(["start\trandom", *(f"option\t{k}\t{v}" for k, v in options.items()), f"seed\t{600 + seed}",
                                 "computers\t1", f"ticks\t{ticks}", *orders.make(lines)]) + "\n")
    path = OUT / f"{name}.rec"
    nativeplay.write_recording(replay.load(source), OUT / name, path)
    with open(path, "a") as out:
        out.write(f"units\t{EVERY}\n")
    start, env = port.command("play", False)
    done = subprocess.run([*start, replay.ROOT / "orig" / "ee", OUT / name, path, OUT / f"{name}.hash", str(ticks), *(["1", "1", dump] if dump else [])],
                          capture_output=True, text=True, errors="replace", env={**env, "TD_FIX": fixes}, timeout=300)
    seen: dict[int, dict[int, Seen]] = defaultdict(dict)
    for line in done.stdout.splitlines():
        w = line.split("\t")
        if w[0] == "unit" and w[2] == "1":
            seen[int(w[1])][int(w[3])] = float(w[5]), float(w[6]), int(w[8]), float(w[9]), float(w[10])
    if not seen and dump is None:
        raise SystemExit(f"ways: {name}: {done.returncode}: {done.stderr[-500:]}")
    return seen


def measure(kind: str, seed: int, fixes: str, args: argparse.Namespace) -> Result:
    row, map_type = UNITS[args.unit]
    world = SEAS[seed] if args.unit == "ship" else seed
    row = args.row or row
    apart = args.apart or (1.0 if args.unit == "man" else 2.0)
    name = f"{kind} {args.unit} {row} {seed} {fixes}".replace(",", " ")
    taken = taken_tiles(map_type, world)
    x, y = clearing(taken, map_type)
    # the plans are around (100, 100)
    p = plan(kind, seed, args.ticks, 100, apart, lambda p: (int(p[0]) + x - 100, int(p[1]) + y - 100) not in taken)
    p = Plan([(a + x - 100, b + y - 100) for a, b in p.places], [(a + x - 100, b + y - 100) for a, b in p.houses],
             [Order(o.tick, o.units, (o.to[0] + x - 100, o.to[1] + y - 100)) for o in p.orders])
    made = ["do 8 CheatCode 11 1"] + [f"do 8 HackANewUnit {HOUSE} {x} {y} 1" for x, y in p.houses] * (args.unit != "ship")
    before = run(name, world, map_type, made, EVERY, fixes)[EVERY]
    made += [f"do 8 HackANewUnit {row} {x} {y} 1" for x, y in p.places]
    after = run(name, world, map_type, made, EVERY, fixes)[EVERY]
    ids = sorted(set(after) - set(before))
    if len(ids) != len(p.places):
        raise SystemExit(f"ways: {name}: {len(ids)} units of {len(p.places)}")
    lines = list(made)
    for o in p.orders:
        lines.append(f"do {o.tick} SelectTheseUnits {len(o.units)} {' '.join(str(ids[i]) for i in o.units)} 1")
        lines.append(f"do {o.tick} PathTo 0 {o.to[0]} {o.to[1]} 0 0 0 1")
    seen = run(name, world, map_type, lines, args.ticks, fixes)
    sent, times, ways = 0, list[float](), list[float]()
    for n, o in enumerate(p.orders):
        end = min((q.tick for q in p.orders[n + 1:] if set(q.units) & set(o.units)), default=args.ticks)
        near = 3.5                  # who comes to where others stand already stops behind them
        for i in o.units:
            track = [(t, seen[t][ids[i]]) for t in sorted(seen) if o.tick <= t <= end and ids[i] in seen[t]]
            sent += 1
            # in a group each has a place of its own
            goals = [at[3:] for _, at in track if at[3] >= 0]
            goal = goals[-1] if goals else o.to

            def left(at: Seen) -> float:
                return math.dist(at[:2], goal)
            there = next((k for k, (t, at) in enumerate(track) if left(at) <= near), None)
            if there is None:
                if args.verbose and track:
                    print(f"  {name}: {ids[i]} {track[0][1]} to {goal}: {track[-1][1]}")
                continue
            straight = left(track[0][1]) - near
            if straight < 2:
                sent -= 1
                continue
            times.append(track[there][0] - o.tick)
            ways.append(sum(math.dist(a[1][:2], b[1][:2]) for a, b in zip(track[:there], track[1:there + 1])) / straight)
    return Result(sent, times, ways)


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("kinds", nargs="*", metavar="KIND")
    parser.add_argument("--unit", default="tank", choices=list(UNITS))
    parser.add_argument("--row", type=lambda v: int(v, 0), default=0, help="another row of dbobjects")
    parser.add_argument("--apart", type=float, default=0, help="how far apart they begin, in tiles; default: 1 for men, else 2")
    parser.add_argument("--fixes", action="append")
    parser.add_argument("--seeds", type=int, default=6)
    parser.add_argument("--ticks", type=int, default=3000)
    parser.add_argument("--jobs", type=int, default=6)
    parser.add_argument("--verbose", action="store_true")
    args = parser.parse_args()
    if unknown := set(args.kinds) - set(KINDS):
        parser.error(f"no such kind: {', '.join(unknown)}")
    if args.unit == "ship":
        args.seeds = min(args.seeds, len(SEAS))
    OUT.mkdir(parents=True, exist_ok=True)
    with ThreadPoolExecutor(args.jobs) as pool:
        for fixes in args.fixes or ["all"]:
            runs = {k: [pool.submit(measure, k, s, fixes, args) for s in range(args.seeds)] for k in args.kinds or KINDS}
            for kind, futures in runs.items():
                done = [f.result() for f in futures]
                times = [t for r in done for t in r.times]
                ways = [w for r in done for w in r.ways]
                print(f"{fixes:30} {args.unit} {kind:8} {len(times):4} of {sum(r.sent for r in done):4} arrive"
                      + (f", after {mean(times):5.0f} ticks, ways {mean(ways):.3f}" if times else ""), flush=True)


if __name__ == "__main__":
    main()
