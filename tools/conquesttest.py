#!/usr/bin/env python3
"""The Art of Conquest in the native build: games of it played headless (docs/PORT.md, "The Art of Conquest").

  conquesttest.py [NAME...] [--ticks N] [--jobs N] [--sanitize]
        random games in several epochs and every scenario of its campaigns, or those with NAME in theirs. Each has to
        run without an error, and is saved half way: the file's every byte has to be what tools/scn.py knows, and the
        game loaded from it has to go on, twice the same. With --sanitize the ordinary build plays each, too, and every
        tick has to be the same. Nothing compares them with the original. Then the menus:
        a hidden window drawn by the processor goes through them, and every step has to lead somewhere else.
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
from typing import NamedTuple

sys.path.insert(0, str(Path(__file__).resolve().parent))
import coverage  # noqa: E402
import nativeplay  # noqa: E402
import port  # noqa: E402
import replay  # noqa: E402
import scn  # noqa: E402
import ssa  # noqa: E402

CONQUEST = port.GAME.parent / "aoc"
OUT = nativeplay.OUT / "conquest"
SPACE = port.ROOT / "config" / "ee" / "conquest" / "space.tsv"
CHECKS = {"power": 37, "calamity": 25, "computer": 7}       # how many lines there are of port/PowerChecks.cpp, CalamityChecks.cpp and ComputerChecks.cpp
# the size and the type of the map, the computer players, and the first and the last epoch
RANDOM = [("Small", "Continental", 2, 0, 14), ("Medium", "Large Islands", 2, 14, 14), ("Small", "Plains", 3, 11, 14),
          ("Medium", "Mediterranean", 3, 13, 14), ("Small", "Highlands", 2, 7, 14), ("Small", "Earth", 3, 13, 14),
          ("Medium", "Mars", 3, 13, 14), ("Large", "Large Planets", 4, 14, 14), ("Medium", "Small Planets", 3, 10, 14),
          ("Small", "Tournament Planets", 2, 14, 14), ("Large", "Ocean Planets", 4, 6, 14), ("Tiny", "Ocean Planets", 7, 4, 14),
          ("Medium", "Twin Planets", 3, 10, 14)]


# the ways from the main menu, in a window of MENU_SIZE: the name of each place, and what opens it from the one before
MENU_SIZE = (1024, 768)
SINGLE, TOOLS = ("single player", "click 512 266"), ("tools", "click 512 472")
CAMPAIGNS = ("campaigns", "click 750 245")
MENUS = {
    "roman": [SINGLE, CAMPAIGNS, ("scenarios", "click 750 145"), ("briefing", "click 300 718")],
    "pacific": [SINGLE, CAMPAIGNS, ("scenarios", "click 750 245"), ("briefing", "click 300 718")],
    "asian": [SINGLE, CAMPAIGNS, ("scenarios", "click 750 350"), ("briefing", "click 300 718")],
    "custom": [SINGLE, CAMPAIGNS, ("custom", "click 750 512")],
    "learning": [SINGLE, ("scenarios", "click 750 555"), ("briefing", "click 300 718")],
    "saved": [SINGLE, ("saved games", "click 750 452")],
    "scenario": [SINGLE, ("scenarios", "click 750 350")],
    "random": [SINGLE, ("setup", "click 750 143"), ("game", "click 645 730"), ("options", "key F10"), ("question", "click 512 95"),
               ("summary", "click 430 470"), ("epochs", "click 470 47")],
    "civilization": [TOOLS, ("builder", "click 512 266")],
    # its window is 800 x 600
    "editor": [TOOLS, ("editor", "click 512 369"), ("terrain", "click 103 581"), ("units", "click 148 581"), ("triggers", "click 193 581"), ("players", "click 236 581"),
               ("options", "click 675 12"), ("story", "click 279 581")],
    "campaign editor": [TOOLS, ("editor", "click 512 472")],
    "settings": [("video", "click 512 575"), ("audio", "click 430 32"), ("interface", "click 618 32")],
    "multiplayer": [("multiplayer", "click 512 369")],
}


class Game(NamedTuple):
    name: str
    start: str                  # the lines of the recording that say what it is
    ticks: int
    isSpace: bool = False       # config/ee/conquest/space.tsv's
    checks: str = ""            # one of CHECKS, or docks


def scenarios() -> list[tuple[str, str]]:
    """Each campaign's archive, and its scenarios."""
    out = []
    for path in sorted((CONQUEST / "Data" / "Campaigns").glob("*.ssa")):
        said = subprocess.run([sys.executable, "-I", port.ROOT / "tools" / "ssa.py", "list", path], capture_output=True, text=True, check=True).stdout
        out += [(path.stem, name) for name in re.findall(r"(scenarios\\.*\.scn)$", said, re.MULTILINE)]
    return out


def games(ticks: int) -> list[Game]:
    out = []
    for size, kind, computers, first, last in RANDOM:
        options = {"Map Size": size, "Map Type": kind, "Starting Epoch": first, "Ending Epoch": last}
        lines = ["start\trandom", *(f"option\t{k}\t{v}" for k, v in options.items()), f"computers\t{computers}"]
        out.append(Game(f"{size}-{kind}-{first + 1}".replace(" ", ""), "\n".join(lines), ticks * 4))
    options = {"Map Size": "Medium", "Map Type": "Small Planets", "Starting Epoch": 14, "Ending Epoch": 14}
    lines = ["start\trandom", *(f"option\t{k}\t{v}" for k, v in options.items()), "computers\t1",
             *(line for line in SPACE.read_text().splitlines() if not line.startswith("#"))]
    out.append(Game("Space", "\n".join(lines), 3000, True))
    options = {"Map Size": "Large", "Map Type": "Plains", "Starting Epoch": 5, "Ending Epoch": 14}
    lines = ["start\trandom", *(f"option\t{k}\t{v}" for k, v in options.items()), "computers\t1"]
    out.append(Game("Powers", "\n".join(lines), 2400, False, "power"))
    options = {"Map Size": "Large", "Map Type": "Large Planets", "Starting Epoch": 14, "Ending Epoch": 14}
    lines = ["start\trandom", *(f"option\t{k}\t{v}" for k, v in options.items()), "computers\t1"]
    out.append(Game("Calamities", "\n".join(lines), 4000, False, "calamity"))
    options = {"Map Size": "Medium", "Map Type": "Small Planets", "Starting Epoch": 14, "Ending Epoch": 14, "Starting Resources": 5}
    lines = ["start\trandom", *(f"option\t{k}\t{v}" for k, v in options.items()), "computers\t2"]
    out.append(Game("Docks", "\n".join(lines), 24000, False, "docks"))
    options = {"Map Size": "Medium", "Map Type": "Plains", "Starting Epoch": 10, "Ending Epoch": 14}
    lines = ["start\trandom", *(f"option\t{k}\t{v}" for k, v in options.items()), "computers\t1"]
    out.append(Game("Attacks", "\n".join(lines), 12000, False, "computer"))
    for campaign, file in scenarios():
        name = re.sub(r"\W+", "-", file.split("_", 1)[1].removesuffix(".scn"))
        out.append(Game(name, f"start\tcampaign\ncampaign\t{campaign}\nfile\t{file}", ticks))
    return out


class Seen(NamedTuple):
    """A unit that moves, at a tick."""
    tick: int
    player: int
    unit: int
    kind: int                   # its class's type
    x: float
    y: float


def units(name: str) -> list[Seen]:
    rows = [line.split("\t") for line in (OUT / f"{name}.log").read_text().splitlines() if line.startswith("unit\t")]
    return [Seen(int(r[1]), int(r[2]), int(r[3]), int(r[4]), float(r[5]), float(r[6])) for r in rows]


def space(before: list[Seen], after: list[Seen]) -> list[str]:
    """What hasn't happened in space.tsv's battle, before the game is saved and after it's loaded."""
    MARINE, PLANE, SHIP, TRANSPORT, FIGHTER = 5, 3, 31, 33, 34

    def near(seen: list[Seen], player: int, kind: int, x: float, y: float, distance: float) -> set[int]:
        return {u.unit for u in seen if (u.player, u.kind) == (player, kind) and abs(u.x - x) <= distance and abs(u.y - y) <= distance}

    def reach(seen: list[Seen], kind: int, distance: float) -> set[int]:
        """Those of player 1 that came near an enemy's ship, wherever the computer player has sent it by then."""
        ships: dict[int, list[Seen]] = {}
        for u in seen:
            if (u.player, u.kind) == (2, SHIP):
                ships.setdefault(u.tick, []).append(u)
        return {u.unit for u in seen if (u.player, u.kind) == (1, kind)
                and any(abs(u.x - e.x) <= distance and abs(u.y - e.y) <= distance for e in ships.get(u.tick, []))}

    def last(seen: list[Seen], player: int, kind: int) -> int:
        return len({u.unit for u in seen if (u.player, u.kind) == (player, kind) and u.tick == seen[-1].tick})

    tests = {"the corvettes reach the enemy": len(reach(before, SHIP, 7)) >= 2,
             "the enemy's corvettes are destroyed": any((u.player, u.kind) == (2, SHIP) for u in before) and last(before, 2, SHIP) == 0,
             "the fighters reach the enemy": len(reach(before, FIGHTER, 7)) == 2,
             "the planes reach the other planet": len(near(before, 1, PLANE, 85, 64, 6)) == 2,
             "the marines board": last(before, 1, MARINE) == 1 and last(before, 1, TRANSPORT) == 1,
             "the tower converts": any(u.tick > 500 for u in before if (u.player, u.kind) == (1, MARINE)),
             "the marines land": len(near(after, 1, MARINE, 89, 70, 5)) >= 3,
             "the planes come back": near(after, 1, PLANE, 42, 60, 6) != set()}
    return [f"not so: {what}" for what, isSo in tests.items() if not isSo]


def docks(*names: str) -> list[str]:
    """What the computer players haven't built for space in all of the game, which goes on from its save."""
    SPACE_DOCK, TURRET, CARRIER = 728, 770, 755
    rows = [line.split("\t") for name in names for line in (OUT / f"{name}.log").read_text().splitlines() if line.startswith("unit\t")]
    has = {(int(r[2]), int(r[11])) for r in rows}
    return [f"not so: {what}" for what, isSo in {
        "each has a space dock": {(2, SPACE_DOCK), (3, SPACE_DOCK)} <= has,
        "one has turrets": any(kind == TURRET for _, kind in has),
        "one has a carrier": any(kind == CARRIER for _, kind in has)}.items() if not isSo]


def not_so(name: str, word: str, count: int) -> list[str]:
    """What isn't so of the game's checks, or that there weren't as many."""
    rows = [line.split("\t") for line in (OUT / f"{name}.log").read_text().splitlines() if line.startswith(f"{word}\t")]
    bad = [f"not so: {what}" for _, what, isSo in rows if isSo != "yes"]
    return bad if len(rows) == count else [*bad, f"{len(rows)} checks of {word}, not {count}"]


def play(name: str, text: str, sanitize: bool, saved: Path | None = None, also: str = "") -> tuple[str, str, Path]:
    """How it ended, its hashes, and its folder."""
    own = OUT / name
    path = OUT / f"{name}.tsv"
    path.write_text(text)
    rec = replay.load(path)
    nativeplay.write_recording(rec, own, OUT / f"{name}.rec")
    if also:
        with (OUT / f"{name}.rec").open("a") as out:
            out.write(also)
    if saved:
        (own / nativeplay.SAVED).mkdir(parents=True)
        shutil.copy(saved, own / nativeplay.SAVED / saved.name)
    hashes = OUT / f"{name}.hash"
    hashes.unlink(missing_ok=True)
    start, env = port.command("play", sanitize)
    done = subprocess.run([*start, CONQUEST, own, OUT / f"{name}.rec", hashes, str(rec.ticks)], capture_output=True, timeout=1200,
                          env={**(env or os.environ), "TD_BASE": str(port.GAME)})
    said = (done.stdout + done.stderr).decode("latin-1")
    (OUT / f"{name}.log").write_text(said)
    lines = hashes.read_text().splitlines() if hashes.exists() else []
    if done.returncode or not lines or not lines[-1].startswith("end"):
        return f"ended with {done.returncode} after {len(lines)} lines: {said.strip()[-400:]}", "", own
    return "", "\n".join(lines[:-1]), own


def check(game: Game, sanitize: bool) -> list[str]:
    name, text = game.name, f"{game.start}\nseed\t77\nticks\t{game.ticks}\n"
    file = f"{name}-saved"
    source = OUT / f"{name}-whole.tsv"
    source.write_text(text)
    also = "units\t50\n" if game.isSpace else {"power": "powers\t1\n", "calamity": "calamities\t1\n", "computer": "computer\t1\nunits\t200\n", "docks": "units\t2000\tbuildings\n"}.get(game.checks, "")
    bad, hashes, own = play(name, coverage.saving(replay.load(source), game.ticks // 2, file), sanitize, None,
                       also)
    if bad:
        return [bad]
    if sanitize:                    # what isn't set is something else in each build, and would part the players of a network game
        bad, ordinary, _ = play(f"{name}-ordinary", coverage.saving(replay.load(source), game.ticks // 2, file), False, None, also)
        if bad:
            return [f"ordinary: {bad}"]
        if hashes != ordinary:
            first = next((a for a, b in zip(hashes.splitlines(), ordinary.splitlines()) if a != b), "at the end")
            return [f"not as in the ordinary build: {first.split(chr(9))[0]}"]
    if game.checks in CHECKS and (lines := not_so(name, game.checks, CHECKS[game.checks])):
        return lines
    saved = own / nativeplay.SAVED / file
    if not saved.exists():
        return [] if replay.last_line(OUT / f"{name}.hash").split("\t")[2] == "over" else ["not saved"]
    data, kept = saved.read_bytes(), OUT / f"{file}.ees"
    kept.write_bytes(data)
    try:
        said = scn.parse(data, file, ssa.Dcl(), True)
    except scn.FormatError as e:
        return [str(e)]
    if said["header"]["version"] != max(scn.VERSIONS):
        return [f"saved as version {said['header']['version']}"]
    again = f"start\tsaved\nfile\t{kept.name}\nseed\t1\nticks\t{game.ticks // 2}\n"
    runs = [play(f"{name}-loaded{i}", again, sanitize, kept, also if game.checks not in ("power", "computer") else "") for i in range(2)]
    if lines := [f"loaded: {bad}" for bad, _, _ in runs if bad]:
        return lines
    if runs[0][1] != runs[1][1]:
        return ["loaded twice: not the same"]
    if game.checks == "calamity" and (lines := not_so(f"{name}-loaded0", "calamity", 1)):
        return lines
    if game.checks == "docks":
        return docks(name, f"{name}-loaded0")
    return space(units(name), units(f"{name}-loaded0")) if game.isSpace else []


def menu(name: str, sanitize: bool) -> list[str]:
    """Goes where MENUS says, with a picture of each place in OUT/menus."""
    own = OUT / "menus" / name.replace(" ", "-")
    shutil.rmtree(own, ignore_errors=True)
    own.mkdir(parents=True)
    places = ["main", *(place for place, _ in MENUS[name])]
    pictures = [own / f"{i}-{place.replace(' ', '-')}.ppm" for i, place in enumerate(places)]
    script = ["wait 7000", f"picture {pictures[0]}"]
    for (place, step), picture in zip(MENUS[name], pictures[1:]):
        script += [step, f"wait {12000 if place in ('game', 'briefing', 'editor') else 3000}", f"picture {picture}"]
    (own / "script").write_text("\n".join([*script, "quit", ""]))
    start, env = port.command("terrandomain", sanitize)
    done = subprocess.run([*start, "--game", port.GAME, "--conquest", "--own", own / "own", "--hidden", "--no-films", "--size",
                           "x".join(map(str, MENU_SIZE)), "--script", own / "script"], capture_output=True, timeout=300,
                          env={**(env or os.environ), "LIBGL_ALWAYS_SOFTWARE": "1", "LP_NUM_THREADS": "2"})
    (own / "log").write_bytes(done.stdout + done.stderr)
    if done.returncode:
        last = [p.stem for p in pictures if p.exists()]
        return [f"ended with {done.returncode} after {last[-1] if last else 'nothing'}"]
    missing = [f"no picture of {p.stem}" for p in pictures if not p.exists()]
    if missing:
        return missing
    lines = []
    seen = [p.read_bytes()[-3 * MENU_SIZE[0] * MENU_SIZE[1]::97] for p in pictures]
    for before, after, picture in zip(seen, seen[1:], pictures[1:]):
        if sum(a != b for a, b in zip(before, after)) < len(after) // 50:         # a pointer that moved is far less
            lines.append(f"{picture.stem}: nothing opened")
    return lines


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("names", nargs="*")
    parser.add_argument("--ticks", type=int, default=800, help="of a scenario; a random game has four times that")
    parser.add_argument("--jobs", type=int, default=int(os.environ.get("TD_JOBS", "4")))
    parser.add_argument("--sanitize", action="store_true")
    args = parser.parse_args()
    if not (CONQUEST / "EE-AOC.exe").exists():
        print("conquesttest: The Art of Conquest isn't in orig/aoc: nothing to do")
        return
    OUT.mkdir(parents=True, exist_ok=True)
    those = [g for g in games(args.ticks) if not args.names or any(n.lower() in g.name.lower() for n in args.names)]
    failed = 0
    with ThreadPoolExecutor(args.jobs) as pool:
        for game, lines in zip(those, pool.map(lambda g: check(g, args.sanitize), those)):
            failed += bool(lines)
            for line in lines:
                print(f"{game.name}: {line}", flush=True)
        # the sanitizers don't get along with Mesa's drawing by the processor
        menus = [] if args.sanitize else [m for m in MENUS if not args.names or any(n.lower() in f"menu {m}" for n in args.names)]
        for name, lines in zip(menus, pool.map(lambda m: menu(m, args.sanitize), menus)):
            failed += bool(lines)
            for line in lines:
                print(f"menu {name}: {line}", flush=True)
    count = len(those) + len(menus)
    print(f"conquesttest: {count - failed} of {count} fine")
    sys.exit(1 if failed else 0)


if __name__ == "__main__":
    main()
