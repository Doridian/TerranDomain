#!/usr/bin/env python3
"""src/<module>/ compiled with the game's flags and every function compared (make match).

  tools/match.py [NAME...]    the module's sources ($TD_MODULE), or only NAME.cpp's
  -v                          the comparer's differences

Fails unless every variable starts with the original's value, where its address
is known, and every function matches byte for byte or is in
config/<module>/equiv.tsv: equivalent code that VC6 lays out differently, with
how sure that is and the reason. One listed there that matches after all fails
too: take it out. What such functions call without a name in the original (functors,
template instances) is compared, too: tools/audit.py.

An inline function is compiled into every object that uses it, so the counts
are of distinct functions of the original: by address, a folded one is one.
"""
from __future__ import annotations

import argparse
import os
import re
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from typing import NamedTuple

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import audit  # noqa: E402
import modules  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
FLAGS = ["/nologo", "/c", "/W3", "/O1", "/G6", "/MD", "/GR", "/D_MBCS", r"/I..\dinkum"]     # docs/DECOMPILING.md
JOBS = int(os.environ.get("TD_JOBS") or 2)          # compilers at a time
DEFINES = {"lle": ["/DLLE_BUILD"], "rmap": ["/DDINKUM_INLINE_DEEPER"], "dx7": ["/DDINKUM_INLINE_DEEPER"]}


# how sure an equivalent is: only by reading the two; or both were run with the
# same inputs (make difftest) and agree, or differ in a float's last bits, but
# only with the graphics thread's 24-bit FPU; or both were run in an emulator, on
# memory that is made up (make emutest), and agree
SURE = ("read", "tested", "differs", "emulated")
# in a reason: matches or not by what the headers happen to declare, so its row always stays
SOMETIMES = "comes and goes with what the headers declare"


class Equivalent(NamedTuple):
    name: str
    sure: str
    reason: str


def equivalents(path: Path) -> dict[int, Equivalent]:
    out: dict[int, Equivalent] = {}
    if path.exists():
        for i, line in enumerate(path.read_text().splitlines(), 1):
            if not line.strip() or line.startswith("#"):
                continue
            c = line.split("\t")
            if len(c) != 4 or c[2] not in SURE or not c[3].strip():
                raise SystemExit(f"match: {path.name}:{i}: want address, name, {' or '.join(SURE)}, reason")
            out[int(c[0], 16)] = Equivalent(*c[1:])
    return out


def object_path(mod: modules.Module, cpp: Path) -> Path:
    return ROOT / "build" / "obj" / mod.name / f"{cpp.stem}.obj"


def compile_source(mod: modules.Module, cpp: Path, out: Path) -> str | None:
    """cpp compiled as the game was; the compiler's words if it fails."""
    out.parent.mkdir(parents=True, exist_ok=True)
    out.unlink(missing_ok=True)
    # cpp may be in tests/, too
    flags = ["/I" + os.path.relpath(ROOT / "src" / "dinkum", cpp.parent) if f.startswith("/I") else f for f in FLAGS]
    if (ROOT / "tests") in cpp.parents:
        flags.append("/Zm300")      # more memory for its templates than it takes by itself
    r = subprocess.run(["nice", "-n", "10", str(ROOT / "tools" / "vc6.sh"), *flags, *DEFINES.get(mod.name, []),
                        f"/Fo{os.path.relpath(out, cpp.parent)}", cpp.name], cwd=cpp.parent, capture_output=True, text=True)
    return r.stdout + r.stderr if r.returncode or not out.exists() else None


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("names", nargs="*")
    ap.add_argument("-v", "--verbose", action="store_true")
    args = ap.parse_args()
    mod = modules.current()
    src = ROOT / "src" / mod.name
    known = equivalents(mod.config / "equiv.tsv")
    matched: set[int] = set()
    equivalent: set[int] = set()
    scalar: dict[int, str] = {}
    copies = 0
    bad = 0

    def one(cpp: Path) -> tuple[str | None, subprocess.CompletedProcess[str] | None]:
        out = object_path(mod, cpp)
        error = compile_source(mod, cpp, out)
        return error, None if error is not None else subprocess.run(
            [sys.executable, "-I", str(ROOT / "tools" / "fcompare.py"), str(out), "--facts", *(["-v"] if args.verbose else [])],
            capture_output=True, text=True)

    everything = sorted(src.glob("*.cpp"))
    sources = [cpp for cpp in everything if not args.names or cpp.stem in args.names]
    pool = ThreadPoolExecutor(JOBS)
    compared: list[Path] = []
    for cpp, (error, r) in zip(sources, pool.map(one, sources)):
        if r is None:
            print(error)
            print(f"match: {cpp.name} doesn't compile")
            bad += 1
            continue
        if r.stderr.strip():
            print(r.stderr)
            bad += 1
        else:
            compared.append(object_path(mod, cpp))
        for line in r.stdout.splitlines():
            m = re.match(r"^ *(match|reloc|cases|casts|data|\d+%)  ([0-9a-f]{8})  (.*)", line)
            if not m:
                print(line)
                continue
            status, addr = m.group(1), int(m.group(2), 16)
            if status == "match" and (addr not in known or SOMETIMES in known[addr].reason):
                matched.add(addr)
                copies += 1
            elif status not in ("match", "reloc", "cases", "casts", "data") and addr in known:
                equivalent.add(addr)
                print(f"{line}   (equivalent, {known[addr].sure}: equiv.tsv)")
            elif status.endswith("%") and m.group(3).endswith("`scalar deleting dtor'"):
                scalar[addr] = line
            else:
                bad += 1
                print(f"{line}   <- " + ("matches: take it out of equiv.tsv" if status == "match" else "should match"))
    # An object without a new[] or delete[] of a class has only its scalar
    # deleting destructor; the linker takes another object's vector one for the
    # vtable (a weak symbol), so it's that one that has to match.
    for addr, line in scalar.items():
        if addr not in matched:
            bad += 1
            print(f"{line}   <- should match")
    wrong, helpers = audit.check(mod, compared, JOBS, len(compared) == len(everything), args.verbose)
    bad += len(wrong)
    for text in wrong:
        line, *listing = text.split("\n")
        print("\n".join([f"  helper          {line}   <- should match, or have a row in helpers.tsv", *listing]))
    sure = ", ".join(f"{sum(known[a].sure == s for a in equivalent)} {s}" for s in SURE)
    print(f"match: {mod.name}: {len(matched)} functions match byte for byte ({copies} with every object's copies), "
          f"{len(equivalent)} equivalent ({sure}), {helpers}, {bad} wrong")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
