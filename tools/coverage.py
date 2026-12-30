#!/usr/bin/env python3
"""Which of our functions no game ran, and games for them (docs/REPLAY.md, "What never ran").

  coverage.py never [--all] [--matches] [--module MOD] [--file NAME...]
                    our functions that no recording of config/ee/replay/ called, and none of the interface's
                    lists of steps, going by the build/replay/*.calls and build/interface/*.calls that
                    `replay.py check` and `drive.py check` leave: the equivalents by source file,
                    with how each was checked (equiv.tsv's `sure`); of the matches, only how many a file has.
                    --all: the calls of every game played here count, the scenarios' below too;
                    --matches: their names as well; --file: only these sources
  coverage.py scenarios [NAME...] [--ticks N] [--seed N] [--jobs N] [--bisect] [--fresh] [--list]
                    every scenario of the player's campaigns in orig/ee played with our functions and
                    with the original's, as `replay.py check` does. NAME: part of one's name, as --list
                    gives them: the campaign's archive and the scenario's place in it.
                    The recordings that this takes name the player's files, so they stay in build/replay/scenarios/

  coverage.py skirmishes N [--first SEED] [--ticks N] [--jobs N] [--bisect] [--fresh]
                    the same with N random maps: each seed has its own settings, computer players, their stances
                    to each other, and units given to them now and then. In build/replay/skirmishes/, named by
                    the seed: one that reaches something new, or that differs, can go into config/ee/replay/

  coverage.py saves [REC...] [--at TICK] [--ticks N] [--jobs N]
                    each recording (default: all of config/ee/replay/) up to a tick, halfway if not given, and saved
                    there, with our functions and with the original's; then each of the two saved games
                    loaded and played on for N ticks by both: all four must go the same way

  coverage.py drawn [REC...] [--ticks N] [--jobs N]
                    each recording (default: all of config/ee/replay/) with our functions and with frames, one every
                    8 ticks, the camera going round the units that do something: does it go through, and as
                    the original's does undrawn (or drawn: a scenario's film waits for frames)? What's in the pictures isn't compared. 200 ticks a second

A function that is the same code as another shares its count. A match needs no run to be
right; what a match calls, and the tables it reads, may.
"""
from __future__ import annotations

import argparse
import os
import random
import sys
from collections import defaultdict
from pathlib import Path
from typing import NamedTuple

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import fcompare  # noqa: E402
import hook  # noqa: E402
import match  # noqa: E402
import modules  # noqa: E402
import orders  # noqa: E402
import replay  # noqa: E402
import ssa  # noqa: E402

CAMPAIGNS = modules.ROOT / "orig" / "ee" / "Data" / "Campaigns"
SCENARIOS = replay.OUT / "scenarios"
SKIRMISHES = replay.OUT / "skirmishes"
SAVES = replay.OUT / "saves"
INTERFACE = modules.ROOT / "build" / "interface"
SHARED = "(headers, templates)"


# --- what never ran -----------------------------------------------------------------

def counts(everything: bool) -> dict[str, int]:
    """Calls by module:address, of all games together."""
    if everything:
        files = sorted(replay.OUT.glob("*.calls"))
    else:
        files = [replay.OUT / f"{p.stem}.calls" for p in sorted(replay.RECORDINGS.glob("*.tsv"))]
        for f in files:
            if not f.exists():
                print(f"coverage: {f.stem} wasn't played here (tools/replay.py check)")
    files += [INTERFACE / f"{p.stem}.calls" for p in sorted(replay.RECORDINGS.parent.glob("interface/*.steps"))]
    total: dict[str, int] = {}
    for f in files:
        for k, n in replay.called(f).items():
            total[k] = total.get(k, 0) + n
    if not total:
        raise SystemExit("coverage: no games played here (tools/replay.py check)")
    return total


class Ours(NamedTuple):
    source: str
    name: str


def written(mod: modules.Module) -> dict[int, Ours]:
    """The source that each function of ours is written in, and its name. One that several objects have is an
    inline function or a template's: its class's source, if there is one."""
    objs = [p for cpp in mod.sources if (p := match.object_path(mod, cpp)).exists()]
    fixed = hook.OUT / "fixed" / mod.name       # as the hook has them: what is known of these is kept
    objs = [f if (f := fixed / p.name).exists() else p for p in objs]
    address = {f["symbol"]: (f["address"], f["name"]) for f in hook.facts(mod.name, objs)["functions"]}
    stems = {p.stem for p in objs}
    out: dict[int, Ours] = {}
    for path in objs:
        obj = fcompare.Coff(path)
        for fn in obj.functions():
            at = address.get(hook.static_scope(path) * obj.is_static(fn) + fn.name)
            if at is None:
                continue
            cls = at[1].split("::")[0]
            if fn.sec not in obj.inline:
                out[at[0]] = Ours(path.stem, at[1])
            elif at[0] not in out:
                out[at[0]] = Ours(cls if cls in stems else SHARED, at[1])
    return out


NOWHERE = Ours(SHARED, "")


def cmd_never(args: argparse.Namespace) -> None:
    total = counts(args.all)
    for mod in modules.load().values():
        if args.module and mod.name != args.module:
            continue
        table = hook.load_table(mod.name)
        calls = {r.address: total.get(f"{mod.name}:{r.address:08x}") for r in table}
        never = [r for r in table if not calls[r.address]]
        by_status = {s: (sum(r.status == s for r in never), sum(r.status == s for r in table)) for s in hook.STATUS}
        print(f"{mod.name}: never ran: " + ", ".join(f"{n} of {of} {s}" for s, (n, of) in by_status.items() if of)
              + (f" ({n} of them stay the original's)" if (n := sum(c is None for c in calls.values())) else ""))
        known, ours = hook.equivalents(mod.name), written(mod)
        files: dict[str, list[hook.Row]] = defaultdict(list)
        for r in never:
            files[ours.get(r.address, NOWHERE).source].append(r)
        if args.file:
            files = {k: v for k, v in files.items() if k in args.file}
        # the files with the most equivalents first
        for file, rows in sorted(files.items(), key=lambda f: (-sum(r.status != "match" for r in f[1]), f[0])):
            same = sum(r.status == "match" for r in rows)
            if same == len(rows) and not (args.matches or args.file):
                continue
            print(f"  {file}: {len(rows) - same} equivalent, {same} match")
            for r in sorted(rows, key=lambda r: (r.status == "match", r.address)):
                if r.status != "match" or args.matches:
                    sure = known[r.address].sure if r.address in known else r.status
                    print(f"    {r.address:08x}  {sure:9} {ours.get(r.address, NOWHERE).name}")


# --- the campaigns' scenarios -------------------------------------------------------

def scenarios() -> dict[str, tuple[str, str]]:
    """The archive and the member of each, by a name of ours."""
    out: dict[str, tuple[str, str]] = {}
    for path in sorted(CAMPAIGNS.glob("*.ssa")):
        members = [m.name.decode("latin-1") for m in ssa.parse(path.read_bytes(), str(path)).members]
        for n, name in enumerate((m for m in members if m.lower().endswith(".scn")), 1):
            out[f"{path.stem}-{n}"] = (path.stem, name)
    return out


def cmd_scenarios(args: argparse.Namespace) -> None:
    found = {k: v for k, v in scenarios().items() if not args.names or any(n in k for n in args.names)}
    if not found:
        raise SystemExit("coverage: no such scenario (make import first)")
    SCENARIOS.mkdir(parents=True, exist_ok=True)
    recordings: list[Path] = []
    for name, (campaign, file) in found.items():
        if args.list:
            print(f"{name}\t{file}")
            continue
        recordings.append(SCENARIOS / f"{name}.tsv")
        recordings[-1].write_text(f"start\tcampaign\ncampaign\t{campaign}\nfile\t{file}\nseed\t{args.seed}\nticks\t{args.ticks}\n")
    if recordings:
        compare(args, recordings)


# --- games by chance ----------------------------------------------------------------

MAPS = ("Continental", "Highlands", "Large Islands", "Mediterranean", "Plains", "Small Islands", "Tournament Islands")
SETTINGS = {"Difficulty Level": 3, "Game Variant": 3, "Map Size": 3, "Starting Epoch": 14, "Starting Resources": 5,
            "Wonders For Victory": 6}
RESOURCES = 5
STANCES = 3


def order(tick: int, name: str, *fields: object, slot: int = orders.OWN, force: int = 0, serial: int = 0) -> str:
    kind = next(k for k in orders.kinds() if k.name == name)
    data = orders.encode(kind, [str(f) for f in fields], slot, serial)
    return f"order\t{tick}\t{force}\t{kind.label}\t{data.hex()}"


def skirmish(seed: int, ticks: int) -> str:
    """A recording: the same for a seed, whatever else is asked for."""
    chance = random.Random(seed)
    computers = chance.randint(1, 5)
    lines = ["start\trandom", f"option\tMap Type\t{chance.choice(MAPS)}", "option\tReveal Map\t1"]
    lines += [f"option\t{name}\t{chance.randrange(n)}" for name, n in SETTINGS.items()]
    lines += [f"seed\t{seed}", f"computers\t{computers}", f"ticks\t{ticks}"]
    given: list[tuple[int, str]] = []
    for player in range(1, computers + 1):
        for other in range(1, computers + 1):
            if other != player and chance.random() < 0.3:
                at = chance.randrange(8, ticks, 8)
                given.append((at, order(at, "SetDiplomaticStance", other, chance.randrange(STANCES), slot=player)))
        for resource in range(RESOURCES):
            at = chance.randrange(8, ticks // 2, 8)
            given.append((at, order(at, "AddRemoveResources", chance.randrange(500, 20000), player, resource, 1)))
        for at in range(chance.randrange(1000, 6000, 8), ticks, 4000):
            if chance.random() < 0.6:
                given.append((at, order(at, "IncrementEpic", slot=player)))
    return "\n".join(lines + [o for _, o in sorted(given)]) + "\n"


def cmd_skirmishes(args: argparse.Namespace) -> None:
    SKIRMISHES.mkdir(parents=True, exist_ok=True)
    recordings = [SKIRMISHES / f"skirmish-{seed}.tsv" for seed in range(args.first, args.first + args.count)]
    for seed, path in enumerate(recordings, args.first):
        path.write_text(skirmish(seed, args.ticks))
    compare(args, recordings)


# --- saved games --------------------------------------------------------------------

BOTH = {"ours": "", "original": "*"}        # who plays, and what is off for it


def saving(rec: replay.Recording, at: int, file: str) -> str:
    """The recording up to a tick, on which the game is saved."""
    # an order comes before a tick, and the game saves before the next: a few more, so that it's written
    before = [l for l in rec.path.read_text().splitlines()
              if l.split("\t")[0] != "ticks" and not (l.startswith("order\t") and int(l.split("\t")[1]) >= at)]
    # what doesn't have the serial of the player's last selection is dropped
    serial = next((o.data[4] for o in reversed(rec.orders) if o.tick < at and o.data[3] == orders.OWN), 0)
    save = order(at, "LoadOrSaveGame", 0, 1, 0, 0, 0, 0, file, force=1, serial=serial)
    return "\n".join([*before, f"ticks\t{at + 16}", save]) + "\n"


def cmd_saves(args: argparse.Namespace) -> None:
    SAVES.mkdir(parents=True, exist_ok=True)
    pool, bad = replay.Pool(args.jobs), 0
    instances = list(pool.free)
    recordings = replay.recordings(args.recordings)
    for rec in recordings:
        at = args.at or rec.ticks // 16 * 8
        name = rec.path.stem
        saves, saved = {}, {}
        for who, off in BOTH.items():
            file = f"{name}_{who}"
            path = SAVES / f"{file}.tsv"
            path.write_text(saving(rec, at, file))
            saves[who] = pool.submit(replay.load(path), path.with_suffix(".hash"), hooks_off=off)
        ends = {who: run.result() for who, run in saves.items()}
        if d := replay.compare(ends["ours"], ends["original"]):
            print(f"{name}: differs after tick {d.tick}, before it's loaded: {d.what}")
            bad += 1
            continue
        for who in BOTH:
            found = [p for i in instances for p in (modules.ROOT / "build" / f"run-{i}" / "Data" / "Saved Games").glob(f"{name}_{who}*")]
            if found:
                saved[who] = max(found, key=lambda p: p.stat().st_mtime)
        if len(saved) < len(BOTH):
            print(f"{name}: not saved: the game was {ends['ours'].end} at tick {ends['ours'].ticks}")
            bad += ends["ours"].end != "over"
            continue
        runs = {}
        for who, source in saved.items():
            data = source.read_bytes()
            for i in instances:
                (modules.ROOT / "build" / f"run-{i}" / "Data" / "Saved Games" / source.name).write_bytes(data)
            for loader, off in BOTH.items():
                path = SAVES / f"{name}_{who}_by_{loader}.tsv"
                path.write_text(f"start\tsaved\nfile\t{source.name}\nseed\t1\nticks\t{args.ticks}\n")
                runs[who, loader] = pool.submit(replay.load(path), path.with_suffix(".hash"), hooks_off=off,
                                                calls=replay.OUT / f"{path.stem}.calls" if not off else None)
        first = runs["original", "original"].result()
        differ = [f"saved by {who}, loaded by {loader}: after tick {d.tick}: {d.what}" for (who, loader), run in runs.items()
                  if (d := replay.compare(run.result(), first))]
        if not first.fine or not first.ticks:
            differ.append(f"the original {first.end}")
        print(f"{name}: saved at {at}, " + (f"DIFFERS: {'; '.join(differ)}" if differ else f"{first.ticks} ticks the same, all four ({first.end})"),
              flush=True)
        bad += bool(differ)
    print(f"saves: {len(recordings) - bad} of {len(recordings)} the same")
    if bad:
        raise SystemExit(1)


# --- drawn -------------------------------------------------------------------------

def cmd_drawn(args: argparse.Namespace) -> None:
    pool, kept, bad = replay.Pool(args.jobs), replay.Kept(), 0
    recordings = replay.recordings(args.recordings)
    runs = []
    for rec in recordings:
        original = kept.get(rec, args.ticks)
        name = f"{rec.path.stem}.drawn"
        runs.append((rec, original, None if original else replay.reference_run(rec, pool, args.ticks),
                     pool.submit(rec, replay.OUT / f"{name}.hash", ticks=args.ticks, draw=True, calls=replay.OUT / f"{name}.calls")))
    for rec, original, playing, drawing in runs:
        if playing:
            original = playing.result()
            kept.put(rec, args.ticks, original)
        assert original is not None
        drawn = drawing.result()
        d = replay.compare(drawn, original)
        said = f"{drawn.ticks} ticks the same ({drawn.end})"
        if d:       # a scenario's film waits for frames, and time stands still or not meanwhile: so does the original's
            its = replay.compare(pool.submit(rec, replay.OUT / f"{rec.path.stem}.original.drawn.hash", ticks=args.ticks, hooks_off="*",
                                             draw=True).result(), original)
            said = f"after tick {d.tick} another way than undrawn: {d.what}; " + \
                (f"the original drawn, too, after tick {its.tick}: {its.what}" if its else "DIFFERS: the original drawn doesn't")
            bad += not its or not drawn.fine
        print(f"{rec.path.stem}: drawn, {said}", flush=True)
    print(f"drawn: {len(recordings) - bad} of {len(recordings)} the same")
    if bad:
        raise SystemExit(1)


def compare(args: argparse.Namespace, recordings: list[Path]) -> None:
    replay.cmd_check(argparse.Namespace(recordings=recordings, jobs=args.jobs, ticks=0, fresh=args.fresh, bisect=args.bisect))


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    s = sub.add_parser("never")
    s.add_argument("--all", action="store_true")
    s.add_argument("--matches", action="store_true")
    s.add_argument("--module", choices=list(modules.load()))
    s.add_argument("--file", nargs="+", default=[], metavar="NAME")
    s.set_defaults(run=cmd_never)
    s = sub.add_parser("scenarios")
    s.add_argument("names", nargs="*", metavar="NAME")
    s.add_argument("--ticks", type=int, default=10000)
    s.add_argument("--seed", type=int, default=21)
    s.add_argument("--jobs", type=int, default=replay.JOBS)
    s.add_argument("--bisect", action="store_true")
    s.add_argument("--fresh", action="store_true")
    s.add_argument("--list", action="store_true")
    s.set_defaults(run=cmd_scenarios)
    s = sub.add_parser("skirmishes")
    s.add_argument("count", type=int, metavar="N")
    s.add_argument("--first", type=int, default=1, metavar="SEED")
    s.add_argument("--ticks", type=int, default=20000)
    s.add_argument("--jobs", type=int, default=replay.JOBS)
    s.add_argument("--bisect", action="store_true")
    s.add_argument("--fresh", action="store_true")
    s.set_defaults(run=cmd_skirmishes)
    s = sub.add_parser("saves")
    s.add_argument("recordings", nargs="*", type=Path)
    s.add_argument("--at", type=int, default=0, metavar="TICK")
    s.add_argument("--ticks", type=int, default=3000)
    s.add_argument("--jobs", type=int, default=replay.JOBS)
    s.set_defaults(run=cmd_saves)
    s = sub.add_parser("drawn")
    s.add_argument("recordings", nargs="*", type=Path)
    s.add_argument("--ticks", type=int, default=0)
    s.add_argument("--jobs", type=int, default=replay.JOBS)
    s.set_defaults(run=cmd_drawn)
    args = ap.parse_args()
    try:
        args.run(args)
    except (replay.ReplayError, hook.HookError) as e:
        raise SystemExit(f"coverage: {e}")


if __name__ == "__main__":
    main()
