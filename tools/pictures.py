#!/usr/bin/env python3
"""The native build's picture beside the original's: the same recording, the same tick, the same view.

  pictures.py [REC:TICK...] [--jobs N] [--ours]
        e.g. skirmish:248. Plays config/ee/replay/REC.tsv to that tick in both, drawn, without the clouds, which go by
        the clock, and leaves REC-TICK.ours.png, .original.png and .difference.png (eight times as bright as it is) in
        build/pictures/. Says how much differs: the pixels that do by more than 3%, and the mean of all differences.
        What moves by the clock and not by the ticks differs from run to run in the original, too: the pointer, water,
        effects. The original's picture is kept; --ours: draw only ours again.

Without arguments: PICTURES below. The original runs on a hidden display (tools/run.py); ours has no window at all.
"""
from __future__ import annotations

import argparse
import os
import shutil
import signal
import subprocess
import sys
import threading
import time
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import nativeplay  # noqa: E402
import replay  # noqa: E402

ROOT = replay.ROOT
OUT = ROOT / "build" / "pictures"
PICTURES = ["skirmish:248", "arsenal-land:648", "arsenal-sea:648", "calamities:848"]
WITHOUT_CLOUDS = "Display Clouds"


def wine_fonts() -> dict[str, str]:
    """For ours: those that Wine brings, as the original writes with them."""
    wine = shutil.which("wine")
    fonts = Path(wine).parent.parent / "share" / "wine" / "fonts" if wine else Path()
    return {**os.environ, "TD_FONTS": str(fonts)} if (fonts / "tahoma.ttf").exists() else dict(os.environ)


def original(rec: replay.Recording, tick: int, instance: str, to: Path, tries: int = 3) -> None:
    hashes = to.with_suffix(".hash")
    dark = False
    run = threading.Thread(target=replay.play, args=(rec, instance, hashes, tick, "*"), kwargs={"draw": True})
    to.unlink(missing_ok=True)
    run.start()
    # it's stopped right after its last tick, as its window is gone soon
    pid = 0
    while run.is_alive():
        pid = pid or replay.game_pid(instance)
        if pid and replay.last_line(hashes).startswith("end\t"):
            try:
                os.kill(pid, signal.SIGSTOP)
                subprocess.run([sys.executable, "-I", str(ROOT / "tools" / "run.py"), "shot", str(to)], check=False,
                               env={**os.environ, "TD_RUN": instance}, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
                os.kill(pid, signal.SIGCONT)
            except ProcessLookupError:
                pass
            break
        time.sleep(0.003)
    run.join()
    if to.exists():
        mean = subprocess.run(["magick", to, "-format", "%[fx:mean]", "info:"], capture_output=True, text=True).stdout
        dark = float(mean) < 0.01
    if dark and tries > 1:              # it had gone already
        original(rec, tick, instance, to, tries - 1)
    elif dark or not to.exists():
        raise replay.ReplayError(f"{to.name}: no screenshot of the original")


def ours(rec: replay.Recording, tick: int, to: Path) -> str:
    own = OUT / f"{rec.path.stem}-{tick}.own"
    nativeplay.write_recording(rec, own, own / "play.rec", {WITHOUT_CLOUDS: "0"})
    picture = own / f"{tick:06}.ppm"
    picture.unlink(missing_ok=True)
    done = subprocess.run([ROOT / "build" / "port" / "make" / "play", ROOT / "orig" / "ee", own, own / "play.rec",
                           own / "play.hash", str(tick), own, str(tick)], capture_output=True, text=True, timeout=600,
                          env=wine_fonts())
    if not picture.exists():
        raise replay.ReplayError(f"{to.name}: no picture of ours ({done.returncode})\n{done.stderr[-2000:]}")
    subprocess.run(["magick", picture, to], check=True)
    return done.stderr


def differences(a: Path, b: Path, to: Path) -> str:
    def measure(*how: str) -> str:
        said = subprocess.run(["magick", "compare", *how, a, b, "null:"], capture_output=True, text=True).stderr
        return said.split("(")[-1].rstrip(")\n")

    subprocess.run(["magick", a, b, "-compose", "difference", "-composite", "-evaluate", "multiply", "8", to], check=True)
    return f"{float(measure('-metric', 'AE', '-fuzz', '3%')):.2%} of the pixels, {float(measure('-metric', 'MAE')):.2%} on average"


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("pictures", nargs="*", default=PICTURES)
    parser.add_argument("--jobs", type=int, default=int(os.environ.get("TD_JOBS", "3")))
    parser.add_argument("--ours", action="store_true")
    args = parser.parse_args()
    OUT.mkdir(parents=True, exist_ok=True)
    start = replay.run_py

    def without_clouds(instance: str, *args: str, env: dict[str, str] | None = None, check: bool = True) -> None:
        start(instance, *args, *([f"--setting={WITHOUT_CLOUDS}=0"] if args[0] == "start" else []), env=env, check=check)

    replay.run_py = without_clouds  # ty: ignore[invalid-assignment]
    free = [f"{replay.NAME}{i + 1}" for i in range(args.jobs)]

    def compare(what: str) -> str:
        name, _, tick = what.partition(":")
        rec = replay.load(ROOT / "config" / "ee" / "replay" / f"{name}.tsv")
        at = int(tick or rec.ticks)
        base = OUT / f"{name}-{at}"
        files = [Path(f"{base}.{kind}.png") for kind in ("ours", "original", "difference")]
        instance = free.pop()
        try:
            if not (args.ours and files[1].exists()):
                original(rec, at, instance, files[1])
            ours(rec, at, files[0])
        finally:
            free.append(instance)
        return f"{name}:{at}: {differences(*files)}"

    failed = 0
    with ThreadPoolExecutor(args.jobs) as pool:
        for future in [pool.submit(compare, what) for what in args.pictures]:
            try:
                print(future.result(), flush=True)
            except replay.ReplayError as e:
                failed += 1
                print(e)
    sys.exit(1 if failed else 0)


if __name__ == "__main__":
    main()
