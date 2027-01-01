#!/usr/bin/env python3
"""The port's fixes (src/common/Fixes.def, docs/PORT.md), each by the bug it is for.

  fixtest.py [NAME...] [--jobs N]
        tests/fixes/NAME.tsv or NAME-WHAT.tsv is a recording (docs/REPLAY.md) that meets the bug of the fix NAME. The native
        `play` has to crash in it as the original does with no fix, and to play all its ticks with only this one, and with
        all. A fix without a recording is an error. The recordings are written with tools/orders.py.

        What isn't a crash is looked for in a dump of the game's state on one tick (SEEN). The fixes of what computer players
        decide are tried with recordings of the original (CHANGED), which have to go another way with them: that the bug is
        met there, not that what comes of it is better.

        A recording that saves a game over an older one (SAVES) is played as on a full disk, too: with a limit for the size of
        a file. Without the fix the older one is lost, with it it stays. Only natively, as Wine and Node have files of their
        own to write; on every platform the new game has to take the old one's place when nothing is wrong.

        What a test of a function shows (FUNCTIONS) has to differ from the original there.

        What only a network game meets (TOGETHER) is tried with one of several copies (tools/nativenet.py), of a campaign's
        scenario made one for several people as the editor would. Only natively.

        The rules that a game's settings can have (EEGameOptions.h, RULES) are tried, too: each does something, and without any
        the game is the one it was.

        So are the sizes of maps that the original doesn't have, and what the generator reads in a script (SCRIPTS).

        With $TD_WINDOWS and $TD_WEB_BUILD it's the other platforms' `play` (docs/PORT.md). WebAssembly can read address 0,
        so what the original's bugs do there is chance, and only the plays with the fix are made.
"""
from __future__ import annotations

import argparse
import hashlib
import os
import re
import resource
import shutil
import signal
import struct
import subprocess
import sys
from collections.abc import Callable
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import nativenet  # noqa: E402
import nativeplay  # noqa: E402
import port  # noqa: E402
import replay  # noqa: E402
import rmap_test  # noqa: E402
import scn  # noqa: E402
import ssa  # noqa: E402
import sst  # noqa: E402

TESTS = replay.ROOT / "tests" / "fixes"
OUT = nativeplay.OUT / "fixes"
FIXES = re.findall(r"^FIX\((\w+),", (replay.ROOT / "src" / "common" / "Fixes.def").read_text(), re.M)


def units(dump: str, unit_class: int) -> list[tuple[float, float]]:
    """Where the units of a class are, in tiles."""
    found = []
    for line in dump.splitlines():
        if f"\tclass={unit_class:x}\t" in line and "\tplayer=1\t" in line:
            location = [struct.unpack("f", struct.pack("I", int(v, 16)))[0] for v in re.findall(r"mModel\.mLocation=(\w+)", line)]
            found.append((location[3], location[7]))
    return found


def resource_of(dump: str, player: int, resource: int) -> int:
    """How much a player has of one: 0 is the food."""
    line = next(l for l in dump.splitlines() if re.match(rf"\d+\tplayer\t{player}\t", l))
    return int(re.findall(r"mResources=(\w+)", line)[resource], 16)


# on which tick, and what is seen there without the fix and isn't with it
SEEN: dict[str, tuple[int, Callable[[str], bool]]] = {
    # the citizen beside the farther granary, which has been found first
    "CitizensUseTheNearestGranary": (2010, lambda dump: any(23 < x < 25 and 43 < y < 45 for x, y in units(dump, 32))),
    # tanks (dbobjects' row 392) in and before the gap
    "LargeUnitsWaitInAJam": (3000, lambda dump: any(35 < y < 45 for _, y in units(dump, 392))),
    # the same, in and before a gap of two tiles
    "OrdersAreTakenUpAgain": (3000, lambda dump: any(92 < y < 102 for _, y in units(dump, 392))),
    "LargeUnitsPassTheirOwn": (3000, lambda dump: any(92 < y < 102 for _, y in units(dump, 392))),
    # what the sender gives is still his, and the other's unit is gone
    "OrdersAreChecked-pays": (50, lambda dump: resource_of(dump, 1, 0) == 500),
    "OrdersAreChecked-others": (50, lambda dump: "\tmUnitID=2000001\t" in dump
                                and bool(re.search(r"\tmUnitID=2000001\t.*\tmHitPoints=0\t", dump))),
    # 2^31 ms and more
    "ComputersAdvanceInTheirOwnTime": (200, lambda dump: bool(re.search(r"mNextEpochAdvanceTime=[89a-f]\w{7}\b", dump))),
}
CHANGED = {         # the recording in config/ee/replay, and its ticks
    "RingResourcesAreInTheirRing": ("carry", 10),
    "WaysAreFoundAtOnce": ("orders-fire", 100),
    "WaysAreStraight": ("orders-fire", 100),
    "WaysAreEstimatedWithDiagonals": ("orders-fire", 400),
    "WaysKnowNewBuildings": ("orders-fire", 100),
    "SinkingShipsTipAsTheyTurn": ("cheats", 600),
    "BirdsStayOnShips": ("cheats", 100),
    "YoungAnimalsHaveTheirOwnTime": ("effects", 2300),
    "ScenariosAircraftFaceTheMiddle": ("effects", 200),
    "ScenariosSetBothNumbers": ("effects", 3943),
    "ScenariosMinutesAreMinutes": ("ScenariosMinutesAreMinutes", 20),
    "ScenariosCostsArePercentages": ("ScenariosCostsArePercentages", 3000),
    "DepositsAreCountedByKind": ("DepositsAreCountedByKind", 5000),
    "RandomMapsAreOfTheirEpoch": ("RandomMapsAreOfTheirEpoch", 3),
    "ShotsAimAheadOnSlopes": ("arsenal-land", 600),
    "TownsThreatsAreWeighed": ("arsenal-land", 1500),
    "DefendersAreAsManyAsNeeded": ("deathmatch", 10500),
    "ComputersChooseWhomToAttack": ("deathmatch", 15100),
    "TownsAreMeasuredFromThePlace": ("arsenal-land", 1200),
    "TownsCountWhatTheyLose": ("orders-fire", 600),
    "TheNearestVictoryIsStopped": ("wonders", 200),
    "ProphetsAndHeroesFleeInTime": ("effects", 1200),
    "GroupsShootWhileTheyWait": ("deathmatch", 6100),
    "UnitsChooseWhomTheyHurt": ("calamities", 900),
    "AircraftAndShipsAreWeighedAsNamed": ("effects", 700),
    "FarmsAreCounted": ("wonders", 8000),
    "OrdersTakenBackWereToTrain": ("deathmatch", 4300),
    "QueuesAreSharedWithoutPaying": ("orders-sea", 1500),
    "FavoritesAreAskedForOnce": ("orders-fire", 700),
    "FlaresAreAnsweredByEnough": ("deathmatch", 9500),
    "SoldiersJoinTheNearestGroup": ("calamities", 1800),
    "ArmiesAreComparedByPower": ("effects", 1200),
    "CalamitiesHitTheMost": ("arsenal-land", 7200),
    "GroupsAttackNearby": ("orders-sea", 6100),
    "LandingsTryOtherTiles": ("wonders", 2800),
    "TransportsEndureScratches": ("deathmatch", 14700),
    "CirclesAreAroundEachOther": ("orders-fire", 300),
    "FavoriteShipsAreRemembered": ("orders-fire", 200),
    "StartsAreLoaded": ("orders-air", 300),
    "ListsAreShuffled": ("deathmatch", 8200),
    "BetterUnitsAreListedOnce": ("orders-land", 1000),
    "HurtUnitsAreProtected": ("powers", 1500),
    "PushingIsDecidedForEach": ("carry", 2700),
    "CornersOfTheGoalAreTested": ("carry", 900),
    "NewWaysBeginWhereTheUnitIs": ("cheats", 200),
    "UnitsStopNearestToTheirGoal": ("orders-fire", 200),
    "FormationsAreSortedStraight": ("orders-land", 3400),
    "NextTargetsAreTheNearest": ("powers", 500),
    "ShipsSeeAllPlaces": ("deathmatch", 7000),
    "WallsHeightsAreAddedOnce": ("arsenal-land", 5400),
    "UnitsFleeThroughTheWidestGap": ("calamities", 2700),
    "ShipsWaysBeginAtTheShip": ("cheats", 2400),
    "TilesJoinAllTheirNeighbours": ("effects", 1900),
    "GatesAreOpenForPathsAtOnce": ("orders-fire", 1200),
    "BigUnitsLookAroundThem": ("germans", 6200),
    "UnitsMakeWayToTheNearestTile": ("orders-fire", 200),
    "HerdsRestAfterAHunt": ("animals", 3000),
    "OpenGatesAreFound": ("orders-air", 2300),
    "TerrainIsNotTakenForAUnit": ("deathmatch", 3800),
    "SavingChangesNothing": ("SavingChangesNothing", 600),      # one of tests/fixes
}
# The test of a function (tests/lle, tools/nativetest.py) that has to do as the original without the fix, and not with it
FUNCTIONS = {"MessagesPassTheThrottle": "NESynchronousClient::ProcessUserInputMessage",
             "TabsAreOneCharacter": "UIGetStringCutOffIndex", "TilesAreDividedAlike": "GETerrainMesh::DoesLineIntersectTile"}
SCRIPTS = ["MapScriptsAreRead"]
SAVES = "FailedSaveKeepsTheOldOne"      # the recording, and the game it saves
OLD = b"an older game"
FULL = 50_000                           # bytes: more than the hashes and the log, less than a saved game


# The scenario, whether it keeps its cinematic, people and ticks. The copies stay the same only with the fix. Or, as freed
# memory makes them differ only by chance, units of a player who is gone are seen on the first tick
TOGETHER = {
    "CinematicsEndByTicks": ("trojan war", True, 2, 3500),
    "PlayersLeaveWithTheirUnits": ("trojan war", False, 4, 300),
}
OF_NOBODY = "PlayersLeaveWithTheirUnits"


def full_disk() -> None:
    signal.signal(signal.SIGXFSZ, signal.SIG_IGN)       # so that writing fails
    resource.setrlimit(resource.RLIMIT_FSIZE, (FULL, FULL))


def play(path: Path, fixes: str, is_full: bool = False, ticks: int = 0, what: str = "") -> str:
    """How the recording ends: `ticks` if all are played, else what the program ended with. For one that saves, what's there."""
    rec = replay.load(path)
    own = OUT / f"{what or path.stem} {fixes}"
    nativeplay.write_recording(rec, own, own / "recording")     # makes the directory, then the file in it
    saved = own / nativeplay.SAVED / SAVES
    if path.stem == SAVES:
        saved.parent.mkdir(parents=True)
        saved.write_bytes(OLD)
    start, env = port.command("play")
    command = [*start, replay.ROOT / "orig" / "ee", own, own / "recording", own / "hashes", str(ticks or rec.ticks)]
    if path.stem in SEEN:
        tick = str(SEEN[path.stem][0])
        command += [tick, tick, own / "dump"]
    with open(own / "log", "w") as log:
        code = subprocess.run(command,
                              env={**env, "TD_FIX": fixes}, stdout=log, stderr=log, timeout=300,
                              preexec_fn=full_disk if is_full else None).returncode
    last = replay.last_line(own / "hashes").split("\t")
    if last[0] == "end":
        end = last[2]
    else:       # by a signal, or on Windows with an access violation, 0xc0000005, of which Wine hands on the last byte
        crashed = code & 0xff == 5 if os.environ.get("TD_WINDOWS") else code < 0
        end = "crash" if crashed else f"ended with {code}"
    if end == "ticks" and path.stem == SAVES:
        there = sorted(p.name for p in saved.parent.iterdir())
        end = "lost" if not saved.exists() or not saved.read_bytes() else "the old game" if saved.read_bytes() == OLD \
            else "the new game" if saved.stat().st_size > FULL else "a part of the new game"
        if there != [SAVES] and end != "lost":
            end += f", and {there}"
    if end == "ticks" and path.stem in SEEN:
        end = "seen" if SEEN[path.stem][1]((own / "dump").read_text()) else "not seen"
    if end == "ticks" and ticks:
        end = hashlib.sha1((own / "hashes").read_bytes().rpartition(b"\nend")[0]).hexdigest()
    if len(end) == 40 or end in ("ticks", "crash", "seen", "not seen", "lost", "the old game", "the new game", "a part of the new game"):
        shutil.rmtree(own)
    return end


def check(path: Path) -> list[str]:
    name = path.stem.split("-")[0]
    if name == SAVES:
        lines = [f"{name}: with {fixes}: {end}" for fixes in ("none", "all") if (end := play(path, fixes)) != "the new game"]
        if not os.environ.get("TD_WINDOWS") and not os.environ.get("TD_WEB_BUILD"):
            if (end := play(path, "none", is_full=True)) == "the old game":
                lines.append(f"{name}: with none, on a full disk: {end}")
            if (end := play(path, f"none,+{name}", is_full=True)) != "the old game":
                lines.append(f"{name}: with it, on a full disk: {end}")
        return lines
    if path.stem in SEEN:
        wanted = {"none": "seen", f"none,+{name}": "not seen", "all": "not seen"}
        return [f"{path.stem}: with {fixes}: {end}, not {want}" for fixes, want in wanted.items() if (end := play(path, fixes)) != want]
    wanted = {"none": "crash", f"none,+{name}": "ticks", "all": "ticks"}
    if os.environ.get("TD_WEB_BUILD"):
        del wanted["none"]
    return [f"{path.stem}: with {fixes}: {end}, not {want}" for fixes, want in wanted.items() if (end := play(path, fixes)) != want]


def check_changed(name: str) -> list[str]:
    recording, ticks = CHANGED[name]
    path = TESTS / f"{recording}.tsv"
    if not path.exists():
        path = replay.RECORDINGS / f"{recording}.tsv"
    ends = [play(path, fixes, ticks=ticks, what=name) for fixes in ("none", f"none,+{name}")]
    if any(len(end) != 40 for end in ends):
        return [f"{name}: {recording} ends with {ends[0]}, and with the fix {ends[1]}"]
    return [f"{name}: {recording} is the same with it"] if ends[0] == ends[1] else []


def check_function(name: str) -> list[str]:
    agrees = [subprocess.run([sys.executable, "-I", replay.ROOT / "tools" / "nativetest.py", FUNCTIONS[name]],
                             env={**os.environ, "TD_FIX": fixes}, capture_output=True).returncode == 0 for fixes in ("none", f"none,+{name}")]
    return [] if agrees == [True, False] else [f"{name}: {FUNCTIONS[name]} does as the original's without it: {agrees[0]}, with it: {agrees[1]}"]


def for_several(scenario: str, has_cinematic: bool, path: Path) -> None:
    dcl = ssa.Dcl()
    data = next(data for what, data in sst.members(".scn") if what.startswith("ee/") and scenario in what.lower())
    s = scn.parse(data, scenario, dcl)
    for part in ("header", "world"):
        for i, slot in enumerate(s[part]["slots"]):
            slot["field_36"], slot["field_0"] = int(i > 3), int(i == 0)        # four places for people, the first the host's
    for effect in s["manager"]["effects"]:
        if effect["kind"] == 5 and effect["world_action"] in (4, 5) and not has_cinematic:     # its start and its end
            effect["world_action"] = 1
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(scn.pack(s, dcl))


def check_together(name: str) -> list[str]:
    scenario, has_cinematic, people, ticks = TOGETHER[name]
    path = OUT / f"{name}.scn"
    for_several(scenario, has_cinematic, path)
    lines = []
    for fixes, wanted in (("none", False), (f"none,+{name}", True), ("all", True)):
        same, end, _ = nativenet.play(nativenet.from_file(path), ["native"] * people, ticks, "", 0, path, fixes=fixes,
                                       dump="1-1" if name == OF_NOBODY else "")
        is_right = (same, end) == (ticks, "ticks")
        if name == OF_NOBODY:
            dump = (nativenet.OUT / name / "1.dump").read_text()
            is_right = is_right and "\tplayer=ff\t" not in dump
            end += f", {dump.count(chr(9) + 'player=ff' + chr(9))} units of nobody"
        if is_right != wanted:
            lines.append(f"{name}: with {fixes}: {same} ticks the same in {people} copies, {end}")
    return lines


# The bits of EEGameOptions.h, and Irrigation (dbtechtree) in the two buildings that research it: food and wood
TICKS_RULE, PRICES_RULE, WEATHER_RULE = 8, 16, 32
IRRIGATION, GRANARY, IMPROVED_GRANARY = 3052, 52, 698


def play_rules(rules: int) -> tuple[str, list[tuple[int, ...]], int]:
    """A random map's hashes, the two prices and how many storms were seen."""
    OUT.mkdir(parents=True, exist_ok=True)
    source, own = OUT / f"rules {rules}.tsv", OUT / f"rules {rules}"
    source.write_text("start\trandom\noption\tMap Size\t1\nseed\t1\ncomputers\t2\nticks\t12000\n")
    nativeplay.write_recording(replay.load(source), own, own / "recording")
    with open(own / "recording", "a") as out:
        out.write(f"rules\t{rules}\nreport\t500\n")
        out.writelines(f"price\t{IRRIGATION}\t{place}\n" for place in (GRANARY, IMPROVED_GRANARY))
    start, env = port.command("play")
    done = subprocess.run([*start, replay.ROOT / "orig" / "ee", own, own / "recording", own / "hashes", "12000"],
                          env={**env, "TD_FIX": "all"}, capture_output=True, text=True, errors="replace", timeout=300)
    lines = [line.split("\t") for line in done.stdout.splitlines()]
    hashes = (own / "hashes").read_text().partition("\nend")[0]
    shutil.rmtree(own)
    return hashes, [(int(x[3]), int(x[4])) for x in lines if x[0] == "price"], sum(x[0] == "storm" for x in lines)


def check_rules() -> list[str]:
    with ThreadPoolExecutor(2) as pool:
        none, prices, weather = pool.map(play_rules, (0, TICKS_RULE | PRICES_RULE, WEATHER_RULE))
    lines = []
    if none[1] != [(75, 75), (75, 75)] or none[2]:
        lines.append(f"without rules: prices {none[1]}, {none[2]} storms")
    if prices[1] != [(75, 75), (0, 0)]:
        lines.append(f"prices by building: {prices[1]}")
    if not weather[2] or weather[0] == none[0]:
        lines.append(f"weather: {weather[2]} storms")
    return lines


def check_scripts(name: str) -> list[str]:
    """The tests' script with every keyword (tools/rmap_test.py) is read otherwise with the fix. The program is the other
    maps test's, which compares it with the original, without fixes."""
    rmap_test.prepare()
    read = []
    for fixes in ("none", f"none,+{name}"):
        done = subprocess.run([*port.command("maps")[0], rmap_test.OUT, "1", "1"], env={**os.environ, "TD_FIX": fixes},
                              capture_output=True, text=True, check=True)
        read.append(next(line for line in done.stdout.splitlines() if line.startswith("1 keywords read")))
    return [f"{name}: the script is read the same"] if read[0] == read[1] else []


def play_size(size: int) -> str:
    OUT.mkdir(parents=True, exist_ok=True)
    source = OUT / f"size {size}.tsv"
    source.write_text(f"start\trandom\noption\tMap Size\t{size}\noption\tMap Type\tSmall Islands\nseed\t1\ncomputers\t3\nticks\t300\n")
    return play(source, "all", ticks=300)


def check_sizes() -> list[str]:
    """The sizes of maps that the original doesn't have are played, and each is another."""
    with ThreadPoolExecutor(2) as pool:
        ends = list(pool.map(play_size, (5, 6, 7, 8)))
    return [] if len(set(ends)) == 4 and all(len(end) == 40 for end in ends) else [f"maps greater than the original's: {ends}"]


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("names", nargs="*")
    parser.add_argument("--jobs", type=int, default=3)
    args = parser.parse_args()
    paths = [p for p in sorted(TESTS.glob("*.tsv")) if p.stem not in CHANGED and (not args.names or p.stem.split("-")[0] in args.names)]
    tested = {p.stem.split("-")[0] for p in paths}
    changed = [n for n in CHANGED if not args.names or n in args.names]
    together = [n for n in TOGETHER if not args.names or n in args.names]
    functions = [n for n in FUNCTIONS if not args.names or n in args.names]
    scripts = [n for n in SCRIPTS if not args.names or n in args.names]
    tested |= {*changed, *together, *functions, *scripts}
    if os.environ.get("TD_WINDOWS") or os.environ.get("TD_WEB_BUILD"):
        together, functions, scripts = [], [], []
    wrong = [f"{n}: no recording in tests/fixes" for n in args.names or FIXES if n not in tested]
    wrong += [f"{n}: not in Fixes.def" for n in sorted(tested - set(FIXES))]
    if not wrong:
        with ThreadPoolExecutor(args.jobs) as pool:
            wrong = [line for lines in [*pool.map(check, paths), *pool.map(check_changed, changed),
                                       *pool.map(check_together, together), *pool.map(check_function, functions),
                                       *pool.map(check_scripts, scripts)] for line in lines]
    if not args.names and not os.environ.get("TD_WINDOWS") and not os.environ.get("TD_WEB_BUILD"):
        rec = replay.load(nativenet.RECORDINGS / "skirmish.tsv")
        end = nativenet.play(rec, ["native"] * 2, 100, "", 0, fixes="all all,-CinematicsEndByTicks")[1]
        if end != "refused":
            wrong.append(f"two copies with other fixes in a network game: {end}, not refused")
    if not args.names:
        wrong += check_rules() + check_sizes()
    print("\n".join(wrong) or f"fixtest: {len(tested)} fixes do what they are for, in {len(paths) + len(changed)} recordings and {len(together)} network games")
    sys.exit(1 if wrong else 0)


if __name__ == "__main__":
    main()
