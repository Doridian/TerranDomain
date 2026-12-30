#!/usr/bin/env python3
"""The native build and its tests (make port, make porttest; docs/PORT.md).

  tools/port.py build [--sanitize] [TARGET...]   port/ and src/ by clang, into build/port/make/
                                                 (--sanitize: build/port/sanitize/)
  tools/port.py test [--sanitize] [NAME...]      what the programs in port/programs/ do with the player's
                                                 files against what our tools read; default all, at once

Without cmake or the libraries, the environment is flake.nix's, if there is Nix; it's asked for once and kept in
build/port/. TD_JOBS: how many compilers at a time (6).
"""
from __future__ import annotations

import argparse
import hashlib
import os
import shutil
import subprocess
import sys
import zlib
from collections.abc import Callable
from concurrent.futures import ProcessPoolExecutor, ThreadPoolExecutor
from pathlib import Path

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import ssa  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
BUILD = ROOT / "build" / "port"
GAME = ROOT / "orig" / "ee"


def environment() -> dict[str, str]:
    """This one, if it has what the build needs, else flake.nix's."""
    env = dict(os.environ)
    if shutil.which("cmake") and shutil.which("pkg-config") and shutil.which("clang++") \
            and subprocess.run(["pkg-config", "--exists", "libjpeg"]).returncode == 0:
        return env
    if not shutil.which("nix"):
        raise SystemExit("port: needs cmake, clang and libjpeg-turbo with its headers (or Nix, for flake.nix)")
    wanted = hashlib.sha256((ROOT / "flake.nix").read_bytes() + (ROOT / "flake.lock").read_bytes()).hexdigest()[:16]
    kept = BUILD / f"environment-{wanted}.sh"
    if not kept.exists():
        BUILD.mkdir(parents=True, exist_ok=True)
        done = subprocess.run(["nix", "--extra-experimental-features", "nix-command flakes", "print-dev-env"], cwd=ROOT,
                              capture_output=True, text=True)
        if done.returncode:
            raise SystemExit(f"port: nix print-dev-env:\n{done.stderr}")
        kept.write_text(done.stdout)
    out = subprocess.run(["bash", "-c", '. "$1" >/dev/null 2>&1; env -0', "bash", str(kept)], capture_output=True, check=True)
    return dict(e.split("=", 1) for e in out.stdout.decode(errors="surrogateescape").split("\0") if "=" in e)


def folder(sanitize: bool) -> Path:
    return BUILD / ("sanitize" if sanitize else "make")


def build(sanitize: bool, targets: list[str]) -> None:
    env = environment()
    at = folder(sanitize)
    if not (at / "build.ninja").exists():
        done = subprocess.run(["cmake", "-S", str(ROOT / "port"), "-B", str(at), "-G", "Ninja", "-DCMAKE_CXX_COMPILER=clang++",
                               "-DCMAKE_C_COMPILER=clang", f"-DTD_SANITIZE={'ON' if sanitize else 'OFF'}"], env=env,
                              capture_output=True, text=True)
        if done.returncode:
            raise SystemExit(f"port: cmake:\n{done.stdout}{done.stderr}")
    done = subprocess.run(["nice", "-n", "10", "ninja", "-C", str(at), "-j", os.environ.get("TD_JOBS", "6"), *targets],
                          env=env, capture_output=True, text=True)
    if done.returncode:
        raise SystemExit(f"port: {done.stdout[-6000:]}{done.stderr[-2000:]}")
    print(f"port: built in {at.relative_to(ROOT)}: {done.stdout.strip().splitlines()[-1]}")


def run(sanitize: bool, program: str, *arguments: str, timeout: int = 300) -> list[str]:
    """What a program says, by lines; it has to end well."""
    done = subprocess.run([str(folder(sanitize) / program), *arguments], cwd=ROOT, capture_output=True, timeout=timeout,
                          env={**os.environ, "UBSAN_OPTIONS": "print_stacktrace=1"})
    said = done.stderr.decode("latin-1")
    if done.returncode or said.strip():
        raise AssertionError(f"{program} ended with {done.returncode}: {said[-3000:]}")
    return done.stdout.decode("latin-1").splitlines()


# --- the tests: each says what it saw, or raises

def _members(path: Path) -> dict[str, tuple[int, str]]:
    dcl = ssa.Dcl()
    archive = ssa.parse(path.read_bytes(), path.name)
    out = {}
    for m in archive.members:
        data = dcl.unpack(archive.stored(m), path.name)
        out[m.name.decode("latin-1")] = len(data), f"{zlib.crc32(data):08x}"
    return out


def test_archives(sanitize: bool) -> str:
    """Every member of every archive, by the engine's FSArchive and by tools/ssa.py."""
    paths = sorted(p for p in GAME.rglob("*") if p.suffix.lower() == ".ssa")
    ours: dict[str, dict[str, tuple[int, str]]] = {}
    for line in run(sanitize, "archives", str(GAME)):
        archive, name, size, checksum = line.split("\t")
        ours.setdefault(archive.lower(), {})[name] = int(size), checksum
    with ProcessPoolExecutor(4) as pool:
        theirs = dict(zip([f"c:\\{p.relative_to(GAME)}".replace("/", "\\").lower() for p in paths], pool.map(_members, paths)))
    assert ours.keys() == theirs.keys(), f"archives: {sorted(ours.keys() ^ theirs.keys())}"
    for archive, members in theirs.items():
        wrong = [n for n in members.keys() | ours[archive].keys() if members.get(n) != ours[archive].get(n)]
        assert not wrong, f"{archive}: {len(wrong)} of {len(members)} members differ: {sorted(wrong)[:5]}"
    return f"{sum(map(len, theirs.values()))} members of {len(theirs)} archives are the same"


TESTS: dict[str, Callable[[bool], str]] = {name[5:]: f for name, f in list(globals().items()) if name.startswith("test_")}


def test(sanitize: bool, names: list[str]) -> int:
    if unknown := set(names) - TESTS.keys():
        raise SystemExit(f"port: no test {', '.join(sorted(unknown))}: there are {', '.join(TESTS)}")
    good = True

    def one(name: str) -> tuple[bool, str]:
        try:
            return True, TESTS[name](sanitize)
        except (AssertionError, subprocess.TimeoutExpired) as e:
            return False, str(e)

    wanted = names or list(TESTS)
    with ThreadPoolExecutor(4) as pool:
        for name, (passed, said) in zip(wanted, pool.map(one, wanted)):
            print(f"porttest: {name}: {'' if passed else 'FAILS: '}{said}")
            good = good and passed
    return 0 if good else 1


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("what", choices=["build", "test"])
    ap.add_argument("names", nargs="*")
    ap.add_argument("--sanitize", action="store_true")
    args = ap.parse_args()
    if args.what == "build":
        build(args.sanitize, args.names)
        return 0
    return test(args.sanitize, args.names)


if __name__ == "__main__":
    sys.exit(main())
