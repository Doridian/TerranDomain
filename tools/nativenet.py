#!/usr/bin/env python3
"""A network game of several copies of the native build on this machine, compared tick for tick (docs/NETWORK.md).

  nativenet.py [REC...] [--send] [--copies WORDS] [--ticks N] [--random SEED:EVERY] [--loss PERCENT] [--jobs N]
                    a recording's map, settings and computer players (default: all with a random map; its orders are left
                    out), played by a person for each copy, over the port's own transport. Every copy hashes its state
                    after every tick. Says whether they stayed the same, or after which tick which part differed
                    --copies: two to eight words, native, sanitize (the native one with the sanitizers), windows or web
                    (by Node, always through the server); default: native native
                    --random: every copy gives orders at random for its own player, every so many ticks
                    REC can also be a scenario or saved game (.scn, .ees), which all have or with --send only the host
                    --dump FIRST-LAST: the state of each copy on these ticks, in build/nativenet/REC/1.dump and so on
                    --fixes: $TD_FIX for each copy, if it isn't the same for all: they can't play together then
                    --server: the guests find the host by the meeting server (server/), and then play directly, where it's
                    ended as soon as the game runs, or through it
                    --rules: the rules to choose that the host's settings have (EEGameOptions.h), the sum of their bits
                    --loss: of 100 datagrams so many are lost, and as many come twice
"""
from __future__ import annotations

import argparse
import os
import re
import shutil
import socket
import subprocess
import sys
import threading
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
START, STALL = 40, 60      # seconds until the first tick, and without a new one
MOST_PLAYERS = 8


def start_of(copy: str) -> tuple[list[str], dict[str, str]]:
    variable = {"windows": "TD_WINDOWS", "web": "TD_WEB_BUILD"}.get(copy)
    if variable:
        os.environ[variable] = "1"
    try:
        return port.command("play", copy == "sanitize")
    finally:
        if variable:
            del os.environ[variable]


def play(rec: replay.Recording, copies: list[str], ticks: int, at_random: str, loss: int, file: Path | None = None, send: bool = False,
         dump: str = "", fixes: str = "", server: str = "") -> tuple[int, str, float]:
    """The ticks that were the same in all, what ended it, and the seconds it took."""
    out = OUT / rec.path.stem
    lines: list[netgame.Lines] = []
    running: list[subprocess.Popen[bytes]] = []
    began = time.time()
    (out / "go").unlink(missing_ok=True)
    number, address, met = free_port(), "127.0.0.1", ""
    try:
        if server:
            met = f"127.0.0.1:{free_port()}"
            web = f"127.0.0.1:{free_port(socket.SOCK_STREAM)}"
            running.append(start_server(met, web))
        for i, copy in enumerate(copies):
            own, path, hashes = out / str(i + 1), out / f"{i + 1}.rec", out / f"{i + 1}.hash"
            out.mkdir(parents=True, exist_ok=True)
            hashes.unlink(missing_ok=True)
            # as many ticks a second as there may be, or a communications tick of 8 ms would have none
            nativeplay.write_recording(rec, own, path, {"Max PTs per Second": "125", "Min PTs per Second": "125"})
            if file and (not i or not send):
                place = place_of(own, file)
                place.parent.mkdir(parents=True, exist_ok=True)
                shutil.copy(file, place)
            path.write_text("".join(l + "\n" for l in path.read_text(encoding="cp1252").splitlines()
                                    if l.split("\t")[0] not in ("order", "random", "triggers")), encoding="cp1252")
            start, env = start_of(copy)
            # a player's own, or they would all do the same
            more = ["--random", str(int(at_random.split(":")[0]) + i), at_random.split(":")[1]] if at_random else []
            who = ["--join", str(i), address] if i else ["--host", str(len(copies))]
            who += ["--send", str(out / "go")] if send else []
            env = {**env, "TD_PORT": str(number), "TD_FIX": fixes.split()[i % len(fixes.split())] if fixes else os.environ.get("TD_FIX", "all"), "TD_LOSS": str(loss)}
            if server:
                env = {**env, "TD_SERVER": f"ws://{web}/" if copy == "web" else met, "TD_DIRECT": "0" if server == "through" else "1"}
            with open(out / f"{i + 1}.log", "w") as log:
                running.append(subprocess.Popen(["nice", "-n", "10", *start, *who, *more, str(ROOT / "orig" / "ee"), str(own), str(path),
                                                 str(hashes), str(ticks), *([*dump.split("-"), str(out / f"{i + 1}.dump")] if dump else [])], stdout=log, stderr=log, env=env))
            lines.append(netgame.Lines(hashes))
            if not i:           # who asks before there is a host waits 10 s to ask again
                if copy != "web":
                    wait_for_host(number, running[-1], hashes, out / "1.log")
                if server:
                    address = code_of(out / "1.log")
        if file and send:
            wait_for_files(file, [place_of(out / str(i + 1), file) for i in range(len(copies))], running)
            (out / "go").touch()
        same, seen = 0, time.time()
        while True:
            time.sleep(0.1)
            if any([l.read() for l in lines]):
                seen = time.time()
            shortest = min(len(l.hashes) for l in lines)
            if server == "direct" and shortest > 100:       # they don't need it any more
                running[0].kill()
            while same < shortest and all(l.hashes[same] == lines[0].hashes[same] for l in lines):
                same += 1
            if same < shortest:
                parts = [p for p, *v in zip(replay.PARTS, *(l.hashes[same] for l in lines)) if len(set(v)) > 1]
                return same, "differs: " + ", ".join(parts), time.time() - began
            if any(l.end == "refused" for l in lines):
                return same, "refused", time.time() - began
            if all(l.end for l in lines):
                alike = len({(l.end, len(l.hashes)) for l in lines}) == 1
                return same, lines[0].end if alike else "ends differ", time.time() - began
            for i, (process, l) in enumerate(zip(running[-len(lines):], lines)):
                if process.poll() is not None and not l.end:
                    return same, f"copy {i + 1} ended with {process.returncode}", time.time() - began
            if time.time() - seen > (STALL if shortest else START):
                return same, "hung", time.time() - began
    finally:
        for process in running:
            process.kill()
            process.wait()


def start_server(address: str, web: str) -> subprocess.Popen[bytes]:
    """The meeting server (server/), by which the guests find the host."""
    program = ROOT / "build" / "server" / "terrandomain-server"
    made = program.with_name(f"{program.name}-{os.getpid()}-{threading.get_ident()}")      # others may be starting it now
    subprocess.run(["go", "build", "-o", str(made), "."], cwd=ROOT / "server", check=True)
    made.replace(program)
    return subprocess.Popen([str(program), "-listen", address, "-web", web], stderr=subprocess.DEVNULL)


def code_of(log: Path) -> str:
    until = time.time() + START
    while time.time() < until:
        if said := re.search(r"the game's code is (\w+)", log.read_text(errors="replace")):
            return said[1]
        time.sleep(0.05)
    raise replay.ReplayError("the host has no code from the server")


def free_port(kind: int = socket.SOCK_DGRAM) -> int:
    """One that no other game has, whoever started it: who finds another host there joins the wrong game."""
    with socket.socket(socket.AF_INET, kind) as s:
        s.bind(("", 0))
        return int(s.getsockname()[1])


def place_of(own: Path, file: Path) -> Path:
    return own / (nativeplay.SAVED if file.suffix.lower() == ".ees" else "data/Scenarios") / file.name


def from_file(file: Path) -> replay.Recording:
    """A recording that goes on from a scenario or saved game."""
    kind = "saved" if file.suffix.lower() == ".ees" else "scenario"
    OUT.mkdir(parents=True, exist_ok=True)
    at = OUT / f"{file.stem}.tsv"
    at.write_text(f"start\t{kind}\nfile\t{file.name}\ncomputers\t0\nseed\t1\nticks\t10000\n")
    return replay.load(at)


def wait_for_files(file: Path, places: list[Path], running: list[subprocess.Popen[bytes]]) -> None:
    """Until all have it, as it is."""
    data, began = file.read_bytes(), time.time()
    while time.time() - began < START and all(p.poll() is None for p in running):
        if all(p.exists() and p.read_bytes() == data for p in places):
            print(f"{file.name}, {len(data)} bytes, arrived as it is in {time.time() - began:.1f} s", flush=True)
            return
        time.sleep(0.05)
    raise replay.ReplayError(f"{file.name} didn't arrive: " + ", ".join(str(p.stat().st_size) if p.exists() else "none" for p in places))


def wait_for_host(number: int, host: subprocess.Popen[bytes], *says: Path) -> None:
    until = time.time() + START
    while time.time() < until and host.poll() is None:
        if any(f":{number:04X} " in Path(f"/proc/net/{name}").read_text() for name in ("udp", "udp6")):
            return
        time.sleep(0.05)
    raise replay.ReplayError("the host doesn't listen: " + " ".join(p.read_text(errors="replace").strip()[-300:] for p in says if p.exists()))


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("recordings", nargs="*", type=Path)
    parser.add_argument("--copies", default="native native")
    parser.add_argument("--ticks", type=int, default=0)
    parser.add_argument("--random", default="")
    parser.add_argument("--dump", default="")
    parser.add_argument("--fixes", default="")
    parser.add_argument("--server", default="", choices=["", "direct", "through"])
    parser.add_argument("--send", action="store_true")
    parser.add_argument("--loss", type=int, default=0)
    parser.add_argument("--jobs", type=int, default=2)
    parser.add_argument("--rules", default="")
    args = parser.parse_args()
    copies = args.copies.replace(",", " ").split()
    if not 2 <= len(copies) <= MOST_PLAYERS or set(copies) - {"native", "windows", "sanitize", "web"}:
        raise replay.ReplayError("--copies: two to eight words, native, sanitize, windows or web")
    if "web" in copies and args.server != "through":
        raise replay.ReplayError("--copies web: only with --server through")
    files = {r.stem: r for r in args.recordings if r.suffix.lower() in (".scn", ".ees")}
    if args.send and not files:
        raise replay.ReplayError("--send: a scenario or saved game")
    names = [RECORDINGS / f"{r}.tsv" if not r.suffix else r for r in args.recordings if r.stem not in files]
    recordings = [from_file(f) for f in files.values()]
    if names or not files:
        found = replay.recordings(names)
        fit = [r for r in found if r.start == "random" and computers(r) + len(copies) <= MOST_PLAYERS]
        if names and len(fit) < len(found):         # one asked for by name isn't left out in silence
            raise replay.ReplayError(f"no random map, or more than {MOST_PLAYERS} players with {len(copies)} copies: "
                                     + " ".join(r.path.stem for r in found if r not in fit))
        recordings += fit
    if args.rules:
        recordings = [rec._replace(options={**rec.options, "Rules": args.rules}) for rec in recordings]
    failed = 0
    with ThreadPoolExecutor(args.jobs) as pool:
        games = [(rec, pool.submit(play, rec, copies, args.ticks or rec.ticks, args.random, args.loss,
                              files.get(rec.path.stem), args.send, args.dump, args.fixes, args.server)) for rec in recordings]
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
