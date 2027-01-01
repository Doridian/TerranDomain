#!/usr/bin/env python3
"""Computer players against each other, by the native build, to see what a change to them is worth.

  computers.py [--fair LIST] [--players N] [--ticks N] [--games N] [--seed N] [--jobs N] [--map TYPE] [--option NAME=VALUE]... [--every N]
        plays games on random maps, a seed each, with nobody at the keyboard. --fair: the players (numbers, from 2: the first
        is the person who stands still) who have the rules of people (docs/COMPUTERPLAYER.md, "Fair"); default: every second.
        Says for both kinds what they had at each --every ticks, on average, and who was left at the end.
"""
from __future__ import annotations

import argparse
import os
import subprocess
import sys
from collections import defaultdict
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from statistics import mean

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import nativeplay  # noqa: E402
import port  # noqa: E402
import replay  # noqa: E402

OUT = replay.ROOT / "build" / "computers"
# the columns of the report that Replay.cpp writes, after the tick: the statistics are EEPlayerStatistics.h's
COLUMNS = ["player", "fair", "alive", "population"] + [f"s{i}" for i in range(31)] + ["food", "wood", "stone", "gold", "iron"] + [
    f"{what}{i}" for i in range(7) for what in ("at", "wanted", "needed")]
SHOWN = {"alive": "alive", "population": "people", "s12": "epoch", "s13": "soldiers", "s14": "citizens", "s19": "techs",
         "food": "food", "wood": "wood", "stone": "stone", "gold": "gold", "iron": "iron"}


def play(seed: int, args: argparse.Namespace, fair: int) -> tuple[int, list[dict[str, int]], str]:
    name = f"{args.name}-{seed}"
    options = {"Map Type": args.map, "Map Size": "1", "Reveal Map": "0", "Difficulty Level": "2"}
    options.update(o.split("=", 1) for o in args.option)
    lines = ["start\trandom", *(f"option\t{k}\t{v}" for k, v in options.items()), f"seed\t{seed}", f"computers\t{args.players}",
             f"ticks\t{args.ticks}"]
    OUT.mkdir(parents=True, exist_ok=True)
    source = OUT / f"{name}.tsv"
    source.write_text("\n".join(lines) + "\n")
    path, hashes = OUT / f"{name}.rec", OUT / f"{name}.hash"
    nativeplay.write_recording(replay.load(source), OUT / name, path)
    with open(path, "a") as out:
        out.write(f"fair\t{fair}\nreport\t{args.every}\n" if fair else f"report\t{args.every}\n")
    start, env = port.command("play", False)
    done = subprocess.run([*start, replay.ROOT / "orig" / "ee", OUT / name, path, hashes, str(args.ticks)], capture_output=True,
                          text=True, errors="replace", env=env)
    rows = []
    for line in done.stdout.splitlines():
        words = line.split("\t")
        if words[0] == "report":
            rows.append({"tick": int(words[1]), **dict(zip(COLUMNS, map(int, words[2:2 + len(COLUMNS)])))})
            if args.verbose:
                row = rows[-1]
                if row["player"] > 1:
                    print(f"{seed} {row['tick']:6} {row['player']}{'f' if row['fair'] else 'o'} e{row['s12']} people {row['population']}"
                          + "  ".join(f" {n} {row[n]} ({row[f'at{i}']}/{row[f'wanted{i}']} {row[f'needed{i}']})" for i, n in
                                      ((2, "food"), (3, "wood"), (4, "stone"), (5, "gold"), (6, "iron")))
                          + f"  idle {row['at0']}  {words[-1]}")
    return seed, rows, replay.last_line(hashes) if hashes.exists() else f"ended with {done.returncode}"


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--fair", default="")
    parser.add_argument("--players", type=int, default=2)
    parser.add_argument("--ticks", type=int, default=45000)
    parser.add_argument("--every", type=int, default=7500)
    parser.add_argument("--games", type=int, default=6)
    parser.add_argument("--seed", type=int, default=1)
    parser.add_argument("--jobs", type=int, default=6)
    parser.add_argument("--map", default="Plains")
    parser.add_argument("--option", action="append", default=[])
    parser.add_argument("--verbose", action="store_true")
    parser.add_argument("--name", default="game")
    args = parser.parse_args()
    numbers = range(3, args.players + 2, 2) if not args.fair else [int(n) for n in args.fair.split(",") if n != "none"]
    fair = sum(1 << n for n in numbers)
    table: dict[tuple[int, int], list[dict[str, int]]] = defaultdict(list)
    with ThreadPoolExecutor(args.jobs) as pool:
        for seed, rows, end in pool.map(lambda s: play(s, args, fair), range(args.seed, args.seed + args.games)):
            for row in rows:
                if row["player"] > 1:
                    table[row["tick"], row["fair"]].append(row)
            last = [r for r in rows if r["player"] > 1 and r["tick"] == rows[-1]["tick"]] if rows else []
            print(f"seed {seed}: {end}  " + "  ".join(f"{r['player']}{'f' if r['fair'] else 'o'}:{r['population']}" for r in last))
    print("minutes kind  " + " ".join(f"{t:>8}" for t in SHOWN.values()))
    for (tick, kind), rows in sorted(table.items()):
        print(f"{tick / 25 / 60:7.1f} {'fair' if kind else 'orig'}  " + " ".join(f"{mean(r[c] for r in rows):8.1f}" for c in SHOWN))


if __name__ == "__main__":
    main()
