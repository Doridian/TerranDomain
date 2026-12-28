#!/usr/bin/env python3
"""src/<module>/ compiled with the game's flags and every function compared (make match).

  tools/match.py [NAME...]    the module's sources ($TD_MODULE), or only NAME.cpp's
  -v                          the comparer's differences
  --again                     all of it compiled and compared, whatever is kept

Fails unless every variable starts with the original's value, where its address
is known, and every function matches byte for byte or is in
config/<module>/equiv.tsv: equivalent code that VC6 lays out differently, with
how sure that is and the reason. One listed there that matches after all fails
too: take it out. What such functions call without a name in the original (functors,
template instances) is compared, too: tools/audit.py.

A source is compiled if it, what it includes or the compiler isn't what it was
(tools/compiled.py). Its object is compared if the object, the names in config/ and
build/map/, the original or the tools aren't; what was said is said again otherwise.

An inline function is compiled into every object that uses it, so the counts
are of distinct functions of the original: by address, a folded one is one.
"""
from __future__ import annotations

import argparse
import contextlib
import functools
import hashlib
import io
import json
import multiprocessing
import os
import re
import sys
import traceback
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from typing import NamedTuple

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import audit  # noqa: E402
import compiled  # noqa: E402
import fcompare  # noqa: E402
import modules  # noqa: E402
import symbols  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
FLAGS = ["/nologo", "/c", "/W3", "/O1", "/G6", "/MD", "/GR", "/D_MBCS", r"/I..\dinkum"]     # docs/DECOMPILING.md
JOBS = int(os.environ.get("TD_JOBS") or 2)          # compilers at a time
DEFINES = {"lle": ["/DLLE_BUILD"], "rmap": ["/DDINKUM_INLINE_DEEPER"], "dx7": ["/DDINKUM_INLINE_DEEPER"],
           "dx7tnl": ["/DDINKUM_INLINE_DEEPER", "/DDX7_TNL"],
           "tcp": ["/DDINKUM_MADE_IN_PLACE"], "mss": ["/DDINKUM_MADE_IN_PLACE"]}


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


def flags(mod: modules.Module, cpp: Path) -> list[str]:
    """The game's, for a source in src/ or tests/."""
    out = ["/I" + os.path.relpath(ROOT / "src" / "dinkum", cpp.parent) if f.startswith("/I") else f for f in FLAGS]
    if (ROOT / "tests") in cpp.parents:
        out.append("/Zm300")        # more memory for its templates than it takes by itself
    return out + DEFINES.get(mod.name, [])


def compile_source(mod: modules.Module, cpp: Path, out: Path, again: bool = False) -> str | None:
    """cpp compiled as the game was, if out isn't that already; the compiler's words if it fails."""
    good, words = compiled.source(cpp, out, flags(mod, cpp), again)
    return None if good else words or f"{cpp.name}: no object"


# --- comparing: a process for each object, with the original's tables from this one

NOT_READ = ("equiv.tsv", "helpers.tsv", "hooks.tsv", "jumps.tsv", "probes.tsv")     # in config/<module>/, by the comparer


def world(mod: modules.Module) -> str:
    """What a comparison depends on besides the object: the original, the names, and the tools."""
    h = hashlib.sha256()
    for p in [mod.path, ROOT / "config" / "modules.tsv", *sorted((ROOT / "tools").glob("*.py")),
              *sorted(p for p in mod.config.glob("*.tsv") if p.name not in NOT_READ),
              *sorted(mod.config.glob("instances/*.tsv")),
              *sorted((ROOT / "build" / "map" / mod.name).glob("*.tsv"))]:
        h.update(f"{p.name}\0".encode() + p.read_bytes() + b"\0")
    return h.hexdigest()


def compared(verbose: bool, job: tuple[Path, str]) -> tuple[str, str]:
    """What the comparer says of an object, and what goes wrong; both kept, with what audit.py needs."""
    obj, k = job
    said = io.StringIO()
    kept = obj.with_suffix(".said")
    kept.unlink(missing_ok=True)
    try:
        with contextlib.redirect_stdout(said):
            fcompare.whole(obj, audit.exe(), verbose, True)
    except Exception:
        return said.getvalue(), traceback.format_exc()
    kept.write_text(json.dumps([k, hashlib.sha256(audit.facts_path(obj).read_bytes()).hexdigest(), said.getvalue()]))
    return said.getvalue(), ""


def kept(obj: Path, k: str) -> str | None:
    """What the comparer said of the same object, with everything else the same."""
    try:
        was, facts, said = json.loads(obj.with_suffix(".said").read_text())
        good = was == k and facts == hashlib.sha256(audit.facts_path(obj).read_bytes()).hexdigest()
    except (FileNotFoundError, ValueError):
        return None
    return said if good else None


def compare(mod: modules.Module, objs: list[Path], verbose: bool, again: bool) -> dict[Path, tuple[str, str]]:
    if not mod.path.exists():
        raise SystemExit("match: no original module ($TD_MODULE): run make import")
    base = f"{world(mod)} {verbose}"
    keys = {o: f"{base} {compiled.digest_now(o)}" for o in objs}
    out = {o: (said, "") for o in objs if not again and (said := kept(o, keys[o])) is not None}
    todo = [o for o in objs if o not in out]
    if todo:
        audit.exe()
        # each in a new process: the tables learn an object's classes, and the next one's have to start without
        with multiprocessing.get_context("fork").Pool(min(JOBS, len(todo)), maxtasksperchild=1) as pool:
            out.update(zip(todo, pool.map(functools.partial(compared, verbose), [(o, keys[o]) for o in todo], chunksize=1)))
    return out


def ends_unoptimised(cpp: Path) -> bool:
    """Whether optimisation is off at a source's end, where the compiler makes what the file needs of templates.
    Another object may have an optimised copy as well, and the linker takes one of the two."""
    last = re.findall(r'^#pragma optimize\("\w*", (\w+)\)', cpp.read_text(), re.M)[-1:]
    return last == ["off"]


def bare(name: str) -> str:
    """Without its parameters, which are only said where an object has two of the name."""
    depth = 0
    for i, c in enumerate(name):
        if c == "(" and depth == 0 and i and not name.startswith("operator", i - 8):
            return name[:i]
        depth += (c == "<") - (c == ">")
    return name


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("names", nargs="*")
    ap.add_argument("-v", "--verbose", action="store_true")
    ap.add_argument("--again", action="store_true")
    args = ap.parse_args()
    mod = modules.current()
    known = equivalents(mod.config / "equiv.tsv")
    matched: set[int] = set()
    equivalent: set[int] = set()
    scalar: dict[int, str] = {}
    rows = audit.Table(audit.table(mod.config / "helpers.tsv"))
    matching: set[tuple[int, str]] = set()      # with their names: a type's own instance, not one that is folded with it
    dropped: list[tuple[int, str, str, bool]] = []      # copies that don't match
    unoptimised_kept: set[int] = set()
    copies = 0
    bad = 0

    everything = mod.sources
    sources = [cpp for cpp in everything if not args.names or cpp.stem in args.names]
    with ThreadPoolExecutor(JOBS) as pool:
        errors = dict(zip(sources, pool.map(lambda cpp: compile_source(mod, cpp, object_path(mod, cpp), args.again), sources)))
    said = compare(mod, [object_path(mod, cpp) for cpp in sources if errors[cpp] is None], args.verbose, args.again)
    good: list[Path] = []
    for cpp, error in errors.items():
        if error is not None:
            print(error)
            print(f"match: {cpp.name} doesn't compile")
            bad += 1
            continue
        text, failed = said[object_path(mod, cpp)]
        if failed:
            print(failed)
            bad += 1
        else:
            good.append(object_path(mod, cpp))
        unoptimised = ends_unoptimised(cpp)
        for line in text.splitlines():
            m = re.match(r"^ *(match|reloc|cases|casts|data|\d+%)  ([0-9a-f]{8})  (.*)", line)
            if not m:
                print(line)
                continue
            status, addr = m.group(1), int(m.group(2), 16)
            if status == "match" and (addr not in known or SOMETIMES in known[addr].reason):
                matched.add(addr)
                matching.add((addr, bare(m.group(3))))
                if unoptimised:
                    unoptimised_kept.add(addr)
                copies += 1
            elif status not in ("match", "reloc", "cases", "casts", "data") and addr in known:
                equivalent.add(addr)
                print(f"{line}   (equivalent, {known[addr].sure}: equiv.tsv)")
            elif status.endswith("%") and m.group(3).endswith("`scalar deleting dtor'"):
                scalar[addr] = line
            elif status.endswith("%"):
                dropped.append((addr, m.group(3), line, unoptimised))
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
    # The library's templates are in every object that uses them, and what is inline in them depends on the
    # object (another's budget). The linker takes one object's copy, and if one of ours is that, the source is right.
    # So it is with an unoptimised copy and an optimised one, whatever the type.
    for addr, name, line, unoptimised in dropped:
        if (addr, bare(name)) not in matching and addr not in (matched if unoptimised else unoptimised_kept):
            bad += 1
            print(f"{line}   <- should match")
        elif args.verbose:
            print(f"{line}   (matches in another object)")
    wrong, helpers = audit.check(mod, good, JOBS, len(good) == len(everything), args.verbose, rows)
    bad += len(wrong)
    for text in wrong:
        line, *listing = text.split("\n")
        print("\n".join([f"  helper          {line}", *listing]))
    sure = ", ".join(f"{sum(known[a].sure == s for a in equivalent)} {s}" for s in SURE)
    print(f"match: {mod.name}: {len(matched)} functions match byte for byte ({copies} with every object's copies), "
          f"{len(equivalent)} equivalent ({sure}), {helpers}, {bad} wrong")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
