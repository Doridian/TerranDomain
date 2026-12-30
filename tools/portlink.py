#!/usr/bin/env python3
"""Whether src/ is a whole program for a native build (make portlink, docs/PORT.md): every function, variable and
vtable that a source uses is defined by one source of src/ or port/platform/, or by the compiler's own library, or
port/unlinked.tsv says what the port will have in its place. Nothing of the game is needed, nor VC6.

Every source is compiled by clang for x86-64 Linux as tools/portcheck.py reads it; what the objects
define and use is compared, which is what a linker does. The renderers (src/dx7) are left out: the port has its own.
A source is only compiled again when it, a file it includes, the flags or clang have changed.

  tools/portlink.py [--again] [-v]      -v: what the list accounts for, too, with the sources that use it

It fails for a name that nobody has, for one that two sources have (a linker takes neither), and for a row of the
list that is of no use any more. build/port/missing.tsv has all names that aren't in src/, by who has them.
"""
from __future__ import annotations

import argparse
import fnmatch
import hashlib
import json
import os
import re
import subprocess
import sys
from collections import Counter, defaultdict
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from typing import NamedTuple

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from portcheck import EXTRA, PORT, ROOT, Checker, Unit, areas, blocked, digest, run, sources  # noqa: E402

OBJECTS = ROOT / "build" / "port" / "obj"
MISSING = ROOT / "build" / "port" / "missing.tsv"
LIST = PORT / "unlinked.tsv"
LIBRARIES = ["libstdc++.so", "libc.so.6", "libm.so.6", "libgcc_s.so.1"]
LINKER = {"__dso_handle", "_GLOBAL_OFFSET_TABLE_"}      # what the linker or the program's start has
OURS = {"dcl_explode_up_to", "dcl_implode"}             # tools/dcl.c's, which is C and in the build, too


class Names(NamedTuple):
    has: list[str]          # defined, and nobody else may
    may: list[str]          # defined, as others may: inline functions, templates, vtables
    needs: list[str]


def names(at: Path) -> Names:
    """What an object defines for others and what it needs, by the compiler's names."""
    done = run(["nm", "-P", str(at)])
    if done.returncode:
        raise SystemExit(f"portlink: nm: {done.stderr.strip()}")
    out = Names([], [], [])
    for line in done.stdout.splitlines():
        name, letter = line.split()[:2]
        if letter == "U":
            out.needs.append(name)
        elif letter in "VWvwu":
            out.may.append(name)
        elif letter.isupper():
            out.has.append(name)
    return out


def made(checker: Checker, unit: Unit) -> Names | None:
    """The source compiled, unless its object is of the same files; None if clang doesn't take it."""
    at = OBJECTS / f"{unit.module}.{unit.source.stem}.o"
    kept = at.with_suffix(".json")
    base = hashlib.sha256(f"{checker.base}\n{digest(str(PORT / 'include' / 'msvc.h'))}\n{unit.name}".encode()).hexdigest()
    if not checker.again and at.exists() and kept.exists():
        old = json.loads(kept.read_text())
        if old["base"] == base and all(digest(str(ROOT / f)) == d for f, d in old["files"].items()):
            return Names(*old["names"])
    kept.unlink(missing_ok=True)
    rule = at.with_suffix(".d")
    done = run([checker.clang, *checker.flags, *EXTRA.get(unit.module, []), "-O0", "-c", "-include-pch", str(checker.header),
                "-MMD", "-MF", str(rule), "-o", str(at), unit.name])
    if done.returncode:
        return None
    files = {os.path.relpath(os.path.join(ROOT, f), ROOT) for f in rule.read_text().replace("\\\n", " ").split()[1:]
             if not f.endswith(".pch")} | {unit.name}
    rule.unlink()
    found = names(at)
    kept.write_text(json.dumps({"base": base, "files": {f: digest(str(ROOT / f)) for f in sorted(files)}, "names": found}))
    return found


def library(clang: str) -> set[str]:
    """What the compiler's own library has: its C++ library, C's, the mathematics."""
    out = LINKER | OURS
    for name in LIBRARIES:
        path = run([clang, f"-print-file-name={name}"]).stdout.strip()
        done = run(["nm", "-D", "--defined-only", "-P", path])
        if done.returncode or not done.stdout:
            raise SystemExit(f"portlink: no {name} for {clang}: {done.stderr.strip() or path}")
        out |= {line.split()[0].split("@")[0] for line in done.stdout.splitlines()}
    return out


def demangled(mangled: list[str]) -> dict[str, str]:
    done = subprocess.run(["c++filt"], input="\n".join(mangled), capture_output=True, text=True, check=True)
    return dict(zip(mangled, done.stdout.splitlines()))


def listed() -> dict[str, str]:
    """port/unlinked.tsv: a name, one with * in it, a [part of Windows] or "twice NAME", and what the port has in its place."""
    out: dict[str, str] = {}
    for line in LIST.read_text().splitlines():
        if line.strip() and not line.startswith("#"):
            name, _, reason = line.partition("\t")
            if not reason.strip() or name in out:
                raise SystemExit(f"portlink: {LIST.relative_to(ROOT)}: {name}: {'twice' if reason else 'no reason'}")
            out[name] = reason
    return out


def main() -> int:
    ap = argparse.ArgumentParser(description="Whether src/ is a whole program for a native build.")
    ap.add_argument("-v", action="store_true", dest="verbose")
    ap.add_argument("--again", action="store_true")
    args = ap.parse_args()
    skipped = blocked()
    units = [u for u in sources() if not u.module.startswith("dx7") and u.name not in skipped]
    checker = Checker(False, args.again)
    OBJECTS.mkdir(parents=True, exist_ok=True)
    with ThreadPoolExecutor(int(os.environ.get("TD_JOBS") or os.cpu_count() or 1)) as pool:
        found = list(pool.map(lambda u: made(checker, u), units))
    good = True
    has: dict[str, list[str]] = defaultdict(list)
    may: set[str] = set()
    needs: dict[str, list[str]] = defaultdict(list)
    for unit, one in zip(units, found):
        if one is None:
            print(f"portlink: {unit.name} doesn't compile: make portcheck NAME={unit.source.stem} V=1")
            good = False
            continue
        for name in one.has:
            has[name].append(unit.name)
        may.update(one.may)
        for name in one.needs:
            needs[name].append(unit.name)
    theirs = library(checker.clang)
    twice = [n for n, where in has.items() if len(where) > 1 or n in may]
    left = [n for n in needs if n not in has and n not in may and n not in theirs]
    said = demangled(sorted({*twice, *left}))
    rows, windows = listed(), areas()
    used: Counter[str] = Counter()
    for name in sorted(twice, key=said.__getitem__):
        row = "twice " + said[name].partition("(")[0]
        if row in rows:
            used[row] += 1
            continue
        print(f"portlink: {said[name]} is defined {'twice' if len(has[name]) > 1 else 'inline, too'}: {', '.join(has[name])}")
        good = False
    lines = []
    for name in sorted(left, key=said.__getitem__):
        plain = re.sub(r"^(?:vtable|typeinfo) for |\(.*| const$", "", said[name])
        # the longest pattern that fits: a name before one with *
        fits = [r for r in rows if fnmatch.fnmatchcase(plain, r)] or [r for r in [f"[{windows.get(plain)}]"] if r in rows]
        if fits:
            row = max(fits, key=lambda r: (len(r), r))
            used[row] += 1
            lines.append(f"{said[name]}\t{row}\t{len(needs[name])}")
            if args.verbose:
                print(f"  {said[name]}: {rows[row]} ({', '.join(needs[name][:4])}{', ...' if len(needs[name]) > 4 else ''})")
        else:
            print(f"portlink: nobody has {said[name]}: {', '.join(needs[name][:4])}")
            lines.append(f"{said[name]}\t-\t{len(needs[name])}")
            good = False
    MISSING.write_text("\n".join(["# name\tits row in port/unlinked.tsv\tsources that use it", *lines]) + "\n")
    for row in sorted(rows.keys() - used.keys()):
        print(f"portlink: {LIST.relative_to(ROOT)}: nothing needs {row}")
        good = False
    listed_names = len(lines) - sum(line.split("\t")[1] == "-" for line in lines)
    mine = [n for n in needs if n in has or n in may]
    print(f"portlink: {len(units) - found.count(None)} of {len(units)} sources use {len(needs)} names of others: {len(mine)} are "
          f"src/'s, {len(needs) - len(mine) - len(left)} the compiler's library's, {listed_names} the port's to come "
          f"({LIST.relative_to(ROOT)}), {len(left) - listed_names} nobody's")
    return 0 if good else 1


if __name__ == "__main__":
    sys.exit(main())
