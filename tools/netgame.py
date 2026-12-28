#!/usr/bin/env python3
"""A network game of several copies on this machine (docs/REPLAY.md, "Several copies"): with our
functions and without, compared tick for tick.

  netgame.py play REC [--copies WORDS] [--ticks N] [--hooks-off NAMES] [--calls FILE] [--dump FIRST-LAST]
                  [--end-host TICK] [--orders] [--fills A/B] [--set N] [--save TICK:FILE] [--send] [--random SEED:EVERY]
                    a recording's game (its settings and seed; its orders are left out), played by a
                    human for each copy, who does nothing, and the recording's computer players. The first
                    copy hosts it. Every copy hashes its state after every tick, as in a replay.
                    Says whether they stayed the same, or after which tick what differed, with the fields
                    WORDS: a copy each, `ours` or `original` (default: ours original)
                    The orders as each copy executed them are in build/netgame/N.orders
                    --hooks-off: our copies without these; --calls: how often each of ours was called, in the first of them
                    --end-host: the first copy's process is killed after this tick. After 75 s of silence
                    the others look for a new host among them, and have to go on alike
                    --orders: the host's player gives the recording's orders after all; one to save or to load
                    has every copy do it (its file is in the copy's own Data/Saved Games)
                    --dump: every field hashed after these ticks, in build/netgame/N.dump; of more than a hundred
                    the last ones only, and that's done by itself for a recording with orders at random
                    --fills: tools/memory.py's, a copy each in turn: what is read without having been set differs then for sure
                    --save: every copy saves the game after this tick; the host's file is copied to FILE
                    REC can also be such a FILE (.ees), or a scenario (.scn): everybody loads it, as a game that the
                    lobby starts from it. Of a saved game as many people as it had
                    --send: only the host has it, and sends it to the others as they join. It has to arrive as it was
                    --random: every copy gives orders at random for its player, as a recording's `random` line has it
                    --set: one of several games at once, 1 to 9, in build/netgame-N. stop and clean take it, too
  netgame.py stop   every copy of ours and its network; clean: and their prefixes and copies

Each copy has a network namespace of its own, joined to the others' by a bridge that leads nowhere else.
Needs no root, and changes nothing of the system's network.
"""
from __future__ import annotations

import argparse
import contextlib
import fcntl
import json
import os
import shutil
import signal
import subprocess
import sys
import time
from pathlib import Path
from typing import TextIO

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import coverage  # noqa: E402
import replay  # noqa: E402

# --set 2 to 9 has others: use_set()
OUT = replay.ROOT / "build" / "netgame"
NETWORK = OUT / "network.json"          # the processes that hold the namespaces: pid, identity()
LOCK = OUT / "lock"
NAME = replay.NAME.replace("replay-", "net-")
START = 240         # seconds until the first tick
STALL = 100         # without a new one: longer than the 75 s after which a lost host is noticed


def use_set(number: int) -> None:
    global OUT, NETWORK, LOCK, NAME
    if number:
        OUT = replay.ROOT / "build" / f"netgame-{number}"
        NETWORK, LOCK = OUT / "network.json", OUT / "lock"
        NAME = replay.NAME.replace("replay-", "net-") + f"{number}-"


# --- the network -------------------------------------------------------------------

def hold(prefix: list[str], *flags: str) -> int:
    """A process that keeps new namespaces, until it's killed."""
    p = subprocess.Popen([*prefix, "unshare", *flags, "sh", "-c", "ip link set lo up && echo up && exec sleep infinity >&-"],
                         stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, text=True, start_new_session=True)
    assert p.stdout
    if p.stdout.readline().strip() != "up":
        p.kill()
        raise replay.ReplayError("no network of our own (unshare, nsenter, ip)")
    return p.pid


def address(copy: int) -> str:
    return f"10.77.0.{copy + 1}"


def connect(copies: int) -> list[int]:
    """A namespace for each copy, on a bridge in one more. Their pids, the bridge's last."""
    def do(pid: int, *command: str) -> None:
        r = subprocess.run([*inside(pid), *command], capture_output=True, text=True)
        if r.returncode:
            raise replay.ReplayError(f"{' '.join(command)}: {r.stderr.strip()}")

    def inside(pid: int) -> list[str]:
        return ["nsenter", "-t", str(pid), "-U", "-n", "-u", "--preserve-credentials"]

    pids: list[int] = []
    holders: list[tuple[int, str]] = []

    def held(pid: int) -> int:
        pids.append(pid)
        holders.append((pid, identity(pid)))
        NETWORK.write_text(json.dumps(holders))
        return pid

    middle = held(hold([], "--map-root-user", "--net", "--uts", "--keep-caps"))
    do(middle, "ip", "link", "add", "bridge", "type", "bridge")
    do(middle, "ip", "addr", "add", "10.77.0.254/24", "dev", "bridge")
    do(middle, "ip", "link", "set", "bridge", "up")
    for i in range(copies):
        pid = held(hold(inside(middle), "--net", "--uts"))
        do(middle, "ip", "link", "add", f"copy{i}", "type", "veth", "peer", "name", "eth", "netns", str(pid))
        do(middle, "ip", "link", "set", f"copy{i}", "master", "bridge", "up")
        do(pid, "ip", "addr", "add", f"{address(i)}/24", "broadcast", "+", "dev", "eth")
        do(pid, "ip", "link", "set", "eth", "up")
        # Wine names no address without a way out. This one ends at the bridge
        do(pid, "ip", "route", "add", "default", "via", "10.77.0.254")
        # the game asks for the address of the machine's name
        do(pid, "hostname", address(i))
    return pids[1:]


def identity(pid: int) -> str:
    """The boot and the time a process started at: a pid alone can be somebody else's later."""
    boot = Path("/proc/sys/kernel/random/boot_id").read_text().strip()
    # field 22, counted behind the name, which can have spaces and brackets
    return f"{boot} {Path(f'/proc/{pid}/stat').read_text().rpartition(')')[2].split()[19]}"


def disconnect() -> None:
    try:
        holders = json.loads(NETWORK.read_text())
    except (OSError, ValueError):
        return
    for holder in holders:
        if not isinstance(holder, list):    # a file from before the identities: nothing says whose it is now
            continue
        pid, who = holder
        with contextlib.suppress(OSError):
            if identity(pid) == who:
                os.kill(pid, signal.SIGTERM)
    NETWORK.unlink()


# --- a game ------------------------------------------------------------------------

class Lines:
    """The hashes a copy has written so far, by tick."""

    def __init__(self, path: Path) -> None:
        self.path, self.at, self.rest, self.end = path, 0, "", ""
        self.hashes: list[list[str]] = []

    def read(self) -> bool:
        if not self.path.exists():
            return False
        with open(self.path) as f:
            f.seek(self.at)
            new = f.read()
        self.at += len(new)
        *lines, self.rest = (self.rest + new).split("\n")
        for line in lines:
            c = line.split("\t")
            if c[0] == "end":
                self.end = c[2]
            else:
                self.hashes.append(c[1:])
        return bool(new)


def play(rec: replay.Recording, copies: list[str], ticks: int, hooks_off: str = "", calls: Path | None = None,
         dump: str = "", end_host: int = 0,
         orders: bool = False, fills: str = "", file: Path | None = None, send: bool = False) -> tuple[int, str]:
    """The ticks that were the same in all, and what ended it: ticks, over; or what went wrong."""
    OUT.mkdir(parents=True, exist_ok=True)
    stop()
    instances = [f"{NAME}{i + 1}" for i in range(len(copies))]
    lines = [Lines(OUT / f"{i + 1}.hash") for i in range(len(copies))]
    arrived = OUT / "arrived"
    arrived.unlink(missing_ok=True)
    for i, instance in enumerate(instances):
        for name in ("netgame.ees", *([file.name] if file else [])):
            place(instance, name).unlink(missing_ok=True)
        if file and not (send and i):
            place(instance, file.name).parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(file, place(instance, file.name))
    try:
        for i, (pid, instance) in enumerate(zip(connect(len(copies)), instances)):
            for name in (f"{i + 1}.hash", f"{i + 1}.dump", f"{i + 1}.dump.old", f"{i + 1}.orders"):
                (OUT / name).unlink(missing_ok=True)
            env = {"TD_NETWORK": str(pid), "TD_REPLAY": replay.winpath(rec.path), "TD_REPLAY_TICKS": str(ticks),
                   "TD_REPLAY_HASH": replay.winpath(lines[i].path), "TD_REPLAY_OUT": replay.winpath(OUT / f"{i + 1}.orders")}
            if i:
                env["TD_REPLAY_JOIN"] = f"{i} {address(0)}"
            else:
                env |= {"TD_REPLAY_HOST": str(len(copies)), "TD_REPLAY_ORDERS": str(int(orders))}
            if send:
                env["TD_REPLAY_SEND"] = replay.winpath(arrived)
            if fills:
                env["TD_HOOK_FILL"] = fills.split("/")[i % len(fills.split("/"))]
            if dump:
                env["TD_REPLAY_DUMP"] = f"{dump}:{replay.winpath(OUT / f'{i + 1}.dump')}"
            args = ["start", "--hook", "--no-wait", "--hooks-off", "*" if copies[i] == "original" else hooks_off]
            # the ticks' length is the harness's; as many as there may be, or a CT of 8 ms would have none
            args += [f"--option={k}={v}" for k, v in {**replay.OPTIONS, **rec.options}.items()]
            args += ["--setting=Max PTs per Second=125", "--setting=Min PTs per Second=125"]
            if calls and i == copies.index("ours"):
                args += ["--calls", str(calls)]
            replay.run_py(instance, *args, env=env)
            if not i:       # who asks before there is a host waits 10 s to ask again
                wait_for_host(pid, replay.game_pid(instance))
        pids = [replay.game_pid(i) for i in instances]
        if send and file:
            if problem := wait_for_file(file, instances[1:], pids):
                return 0, problem
            arrived.touch()
        same, seen, first = 0, time.time(), 0       # first: of those that are compared
        while True:
            time.sleep(0.2)
            if any([l.read() for l in lines]):
                seen = time.time()
            left = lines[first:]
            shortest = min(len(l.hashes) for l in left)
            while same < shortest and all(l.hashes[same] == left[0].hashes[same] for l in left):
                same += 1
            if same < shortest:
                parts = [p for p, *v in zip(replay.PARTS, *(l.hashes[same] for l in left)) if len(set(v)) > 1]
                return same, "differs: " + ", ".join(parts)
            if all(l.end for l in left):
                return same, left[0].end if len({(l.end, len(l.hashes)) for l in left}) == 1 else "ends differ"
            if end_host and not first and len(lines[0].hashes) >= end_host:
                os.kill(pids[0], signal.SIGKILL)
                first = 1
                print(f"the host is gone at tick {len(lines[0].hashes)}, the others are at "
                      + ", ".join(str(len(l.hashes)) for l in lines[1:]), flush=True)
            for i, (pid, l) in enumerate(zip(pids, lines)):
                if i >= first and not replay.alive(pid) and not l.end:
                    return same, f"copy {i + 1} crashed"
            if time.time() - seen > (STALL if shortest else START):
                return same, "hung"
    finally:
        stop()


def place(instance: str, name: str) -> Path:
    """Where a copy has the file of a saved game or scenario."""
    folder = "Saved Games" if name.endswith(".ees") else "Scenarios"
    return replay.ROOT / "build" / f"run-{instance}" / "Data" / folder / name


def wait_for_file(file: Path, instances: list[str], pids: list[int]) -> str:
    """Until all have it as it is; or what went wrong."""
    data, until = file.read_bytes(), time.time() + START
    while time.time() < until:
        files = [place(i, file.name) for i in instances]
        if all(p.exists() and p.stat().st_size >= len(data) for p in files):
            time.sleep(1)           # and the last message
            if wrong := [p for p in files if p.read_bytes() != data]:
                return f"arrived wrong: {wrong[0]}"
            print(f"{file.name}, {len(data)} bytes, arrived as it was in {len(files)} copies", flush=True)
            return ""
        for i, pid in enumerate(pids):
            if not replay.alive(pid):
                return f"copy {i + 1} crashed"
        time.sleep(0.2)
    return "the file didn't arrive"


def wait_for_host(namespace: int, game: int) -> None:
    until = time.time() + START
    while time.time() < until and replay.alive(game):
        # UDP 33334, as the kernel lists it
        if ":8236 " in Path(f"/proc/{namespace}/net/udp").read_text():
            return
        time.sleep(0.2)
    raise replay.ReplayError(f"the host doesn't answer (build/run-{NAME}1/wine.log)")


def dumped(copy: int, tick: int) -> dict[str, list[str]]:
    """Each object's fields after a tick."""
    rows: dict[str, list[str]] = {}
    for name in (f"{copy + 1}.dump.old", f"{copy + 1}.dump"):
        if (OUT / name).exists():
            with open(OUT / name) as f:
                for line in f:
                    if line.startswith(f"{tick}\t"):
                        c = line.rstrip("\n").split("\t")
                        if "raw" not in c[1] and c[1] != "settings":
                            rows[f"{c[1]} {c[2]}"] = c[3:]
    return rows


def differences(copies: int, tick: int) -> None:
    """Which fields differ after a tick, by the copies' dumps."""
    dumps = [dumped(i, tick) for i in range(copies)]
    keys = [k for k in dict.fromkeys(k for d in dumps for k in d) if len({tuple(d.get(k, ())) for d in dumps}) > 1]
    for k in keys[:12]:
        missing = [str(i + 1) for i, d in enumerate(dumps) if k not in d]
        if missing:
            print(f"  {k}: not in copy {', '.join(missing)}")
            continue
        both = [v for v in zip(*(d[k] for d in dumps)) if len(set(v)) > 1]
        print(f"  {k}: " + ", ".join(v[0].partition("=")[0] + " " + "/".join(x.partition("=")[2] for x in v) for v in both[:8])
              + (" ..." if len(both) > 8 else ""))
    if len(keys) > 12:
        print(f"  and {len(keys) - 12} more")


# --- commands ----------------------------------------------------------------------

def only_one() -> TextIO:
    """Held as long as the file is open: one game at a time in a checkout."""
    OUT.mkdir(parents=True, exist_ok=True)
    lock = open(LOCK, "a+")
    try:
        fcntl.flock(lock, fcntl.LOCK_EX | fcntl.LOCK_NB)
    except OSError:
        raise replay.ReplayError("another game is on in this checkout; `stop` ends it")
    lock.truncate(0)
    lock.write(str(os.getpid()))
    lock.flush()
    return lock


def cmd_play(args: argparse.Namespace) -> None:
    replay.need_hook()
    lock = only_one()  # noqa: F841
    copies = args.copies.replace(",", " ").split()
    if not 2 <= len(copies) <= 8 or set(copies) - {"ours", "original"}:
        raise replay.ReplayError("--copies: two to eight words, ours or original")
    file = args.recording if args.recording.suffix.lower() in (".ees", ".scn") else None
    if args.send and not file:
        raise replay.ReplayError("--send: a saved game or scenario")
    lines = args.recording.read_text().splitlines() if not file else [
        f"start\t{'saved' if file.suffix.lower() == '.ees' else 'scenario'}", f"file\t{file.name}", "computers\t0", "seed\t1", "ticks\t10000"]
    name = args.recording.name
    if args.random:
        lines = [l for l in lines if l.split("\t")[0] != "random"]
        lines.insert(0, "random\t" + args.random.replace(":", "\t"))
    if args.save:
        tick = int(args.save.partition(":")[0])
        lines = [l for l in lines if l.split("\t")[0] != "order"]
        lines.append(coverage.order(tick, "LoadOrSaveGame", 0, 1, 0, 0, 0, 0, "netgame.ees", force=1))
        args.orders = True
    if file or args.save or args.random:
        name = f"{args.recording.stem}.tsv"
        (OUT / name).write_text("\n".join(lines) + "\n")
    rec = replay.load(OUT / name if file or args.save or args.random else args.recording)
    if (rec.start != "random" and not file) or rec.triggers:
        raise replay.ReplayError("only a random map without triggers, a saved game or a scenario can be played together")
    computers = next((int(l.split("\t")[1]) for l in rec.head if l.startswith("computers\t")), 1)
    if len(copies) + computers > 8:         # with nine the game hung as it started, or was over at once
        raise replay.ReplayError(f"{len(copies)} people and {computers} computer players: more than eight")
    ticks = args.ticks or rec.ticks
    began = time.time()
    # with orders at random another game goes another way: every tick, of which the hook keeps the last
    dump = args.dump or (f"1-{ticks}" if rec.random else "")
    same, end = play(rec, copies, ticks, args.hooks_off, args.calls, dump, args.end_host, args.orders, args.fills, file, args.send)
    if args.save:
        saved = place(f"{NAME}1", "netgame.ees")
        if saved.exists():
            shutil.copyfile(saved, args.save.partition(":")[2])
        else:
            end += ", not saved"
    good = end in ("ticks", "over")
    print(f"{rec.path.stem}: {' '.join(copies)}: {same} ticks the same, {end} ({time.time() - began:.0f} s)", flush=True)
    for i in range(1, 0 if args.end_host else len(copies)):
        if "Migration Slot Info" in (OUT / f"{i + 1}.orders").read_text(errors="replace"):
            print(f"  copy {i + 1} was thrown out by the host and played on alone: docs/BUGS.md, lle:10054652", flush=True)
    if end.startswith("differs") and dump:
        differences(len(copies), same + 1)
    elif end.startswith("differs"):
        again, what = play(rec, copies, same + 1, args.hooks_off, dump=f"{same + 1}-{same + 1}", fills=args.fills, file=file, send=args.send)
        if (again, what) == (same, end):
            differences(len(copies), same + 1)
        else:
            print(f"  played again: {again} ticks the same, {what}")
    if not good:
        raise SystemExit(1)


def instances() -> list[str]:
    return [p.name.removeprefix("run-") for p in (replay.ROOT / "build").glob(f"run-{NAME}[1-9]")]


def stop() -> None:
    running = [i for i in instances() if (replay.ROOT / "build" / f"run-{i}" / "state.json").exists()]
    for i in running:
        replay.run_py(i, "stop", check=False)
    began = time.time()         # its Wine takes a few seconds to go, and the next game wants the prefix
    while (left := started_for(instances())) and time.time() < began + 30:
        if not running or time.time() > began + 8:      # a start that was cut short left no state to stop it by
            for pid in left:
                with contextlib.suppress(OSError):
                    os.kill(pid, signal.SIGTERM if time.time() < began + 15 else signal.SIGKILL)
        time.sleep(0.3)
    disconnect()


def started_for(names: list[str]) -> list[int]:
    """The processes that run.py has started for instances of ours, by their environment."""
    marks = {f"TD_RUN={i}".encode() for i in names}
    pids = []
    for proc in Path("/proc").iterdir():
        if proc.name.isdigit() and int(proc.name) != os.getpid():
            with contextlib.suppress(OSError):
                if marks & set((proc / "environ").read_bytes().split(b"\0")):
                    pids.append(int(proc.name))
    return pids


def cmd_stop(args: argparse.Namespace) -> None:
    OUT.mkdir(parents=True, exist_ok=True)
    with open(LOCK, "a+") as lock:
        try:
            fcntl.flock(lock, fcntl.LOCK_EX | fcntl.LOCK_NB)
        except OSError:         # its play is still running, and cleans up behind it
            lock.seek(0)
            os.kill(int(lock.read()), signal.SIGTERM)
            fcntl.flock(lock, fcntl.LOCK_EX)
    stop()


def cmd_clean(args: argparse.Namespace) -> None:
    cmd_stop(args)
    replay.remove(instances())


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    s = sub.add_parser("play")
    s.add_argument("recording", type=Path)
    s.add_argument("--copies", default="ours original", metavar="WORDS")
    s.add_argument("--ticks", type=int, default=0)
    s.add_argument("--hooks-off", default="", metavar="NAMES")
    s.add_argument("--calls", type=Path)
    s.add_argument("--dump", default="", metavar="FIRST-LAST")
    s.add_argument("--end-host", type=int, default=0, metavar="TICK")
    s.add_argument("--orders", action="store_true")
    s.add_argument("--fills", default="", metavar="A/B")
    s.add_argument("--save", default="", metavar="TICK:FILE")
    s.add_argument("--send", action="store_true")
    s.add_argument("--random", default="", metavar="SEED:EVERY")
    s.set_defaults(run=cmd_play)
    others = (sub.add_parser("stop"), sub.add_parser("clean"))
    for x, what in zip(others, (cmd_stop, cmd_clean)):
        x.set_defaults(run=what)
    for x in (s, *others):
        x.add_argument("--set", type=int, default=0, metavar="N", choices=range(1, 10))
    args = ap.parse_args()
    use_set(args.set)
    signal.signal(signal.SIGTERM, lambda *_: sys.exit(143))     # play's finally ends the copies
    try:
        args.run(args)
    except replay.ReplayError as e:
        raise SystemExit(f"netgame: {e}")


if __name__ == "__main__":
    main()
