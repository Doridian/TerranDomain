#!/usr/bin/env python3
"""Names for the original's copies of our helpers, for config/<module>/instances/ (make instances).

  tools/instances.py            after a whole make match: what it would add
  tools/instances.py --write    adds it
  tools/instances.py --guessed  also what is only paired by likeness, because an equivalent calls it

tools/audit.py finds where the original has the template instances and other helpers that our functions
call, by comparing them there. Without a name they aren't hooked, and a call to them says nothing about
which one it is. This writes the names down, with every type of ours that the linker folded into one.

Then make match again: a name lets more callers be told apart, and what they call. A row that it says
differs there now was paired wrongly (more often one of --guessed): take it out. A few rounds name them all.

Left without a row are functions with more than MOST types (vector::begin), which every new file would have to
add to, and those that the original has twice. A comment there that starts with an address keeps
that one without a row, for the reason it gives.
"""
from __future__ import annotations

import argparse
import bisect
import os
import re
import struct
import sys
from collections import defaultdict
from pathlib import Path

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import audit  # noqa: E402
import fcompare  # noqa: E402
import match  # noqa: E402
import modules  # noqa: E402
import symbols  # noqa: E402

MOST = 12           # types in one function

HEAD = """\
# Instances of the standard library's templates, and other helpers, whose evidence is only that a function of
# ours that matches the original's (or is its equivalent) calls them where that calls these.
# Columns as in symbols.tsv, with which these are read (tools/symbols.py): address	kind	name	evidence
"""


def first_callers() -> dict[int, int]:
    """The first of the original's functions that calls each: what our function calls may be inline there, or
    called by one of its helpers."""
    exe = fcompare.Exe()
    starts = sorted(exe.sizes)
    low, high = starts[0], starts[-1] + exe.sizes[starts[-1]]
    code = exe.read(low, high - low)
    found: dict[int, int] = {}
    for m in re.finditer(rb"[\xe8\xe9]", code):
        if m.start() + 5 > len(code):
            break
        target = low + m.end() + 4 + struct.unpack_from("<i", code, m.end())[0]
        if target in exe.sizes and target not in found:
            i = bisect.bisect_right(starts, low + m.start()) - 1
            if low + m.start() < starts[i] + exe.sizes[starts[i]]:
                found[target] = starts[i]
    return found


def named(name: str) -> bool:
    """Whether a row could have it: a mangled name that isn't an address or the compiler's own."""
    return name.startswith("?") and "$E" not in name and "FUN_" not in fcompare.plain(name).rsplit("::", 1)[-1]


def folded(line: str, names: list[str]) -> str:
    """A row with more types."""
    more = ", ".join(names)
    end = ", which the linker folds"
    return line.replace(end, f", {more}{end}") if end in line else f"{line}; the same code as {more}{end}"


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--write", action="store_true")
    ap.add_argument("--guessed", action="store_true")
    args = ap.parse_args()
    mod = modules.current()
    sources = sorted((match.ROOT / "src" / mod.name).glob("*.cpp"))
    objects = [match.object_path(mod, cpp) for cpp in sources]
    if missing := [cpp.name for cpp, o in zip(sources, objects) if not audit.facts_path(o).exists()]:
        sys.exit(f"instances: make match first ({', '.join(missing[:5])} isn't compared)")
    found = audit.Audit(mod, objects, match.JOBS)
    found.run()
    rows = {s.address: s for s in symbols.load()}
    taken = {s.name for s in rows.values()}
    left = {int(a, 16) for path in symbols.tables() if path != symbols.SYMBOLS
            for a in re.findall(r"^# ([0-9a-f]{8}) ", path.read_text(), re.M)}
    at: dict[int, dict[str, tuple[bool, str]]] = defaultdict(dict)
    for name, callers in found.called.items():
        if not named(name) or name in taken or name in found.placed:
            continue
        places = [a for a in callers if found.verdict.get((name, a)) == "match"]
        if len(places) > 1:
            print(f"instances: {' '.join(f'{a:08x}' for a in places)} are all {name}: none is named")
            left.update(places)
        elif places and (args.guessed or (name, places[0]) not in found.guessed):
            at[places[0]][name] = (name, places[0]) in found.guessed, callers[places[0]]
    calls = first_callers()
    new: list[str] = []
    more: dict[tuple[str, int], list[str]] = {}         # by the file and its line
    for a, names in sorted((a, names) for a, names in at.items() if a not in left):
        if row := rows.get(a):
            more[row.file, row.line] = list(names)
            print(f"{a:08x} also {' '.join(names)}")
            continue
        if len(names) > MOST:
            print(f"instances: {a:08x} is {len(names)} types' {next(iter(names))}: not named")
            continue
        first, *others = sorted(names, key=lambda n: (names[n][0], len(n)))
        by = f"{calls[a]:08x} calls" if a in calls else "the original's data points to"
        line = f"{a:08x}\tfunc\t{first}\tthe instance that {by}"
        new.append(folded(line, others) if others else line)
        print(new[-1])
    print(f"instances: {len(new)} new, {sum(map(len, more.values()))} types for {len(more)} others")
    if args.write and (new or more):
        into: dict[Path, list[str]] = defaultdict(list)
        for line in new:
            into[symbols.INSTANCES / f"{symbols.container(line.split('\t')[2])}.tsv"].append(line)
        symbols.INSTANCES.mkdir(exist_ok=True)
        for path in {*symbols.tables(), *into}:
            lines = path.read_text().splitlines() if path.exists() else HEAD.splitlines()
            lines = [folded(line, more[path.name, i]) if (path.name, i) in more else line for i, line in enumerate(lines, 1)]
            path.write_text("\n".join(lines + into[path]) + "\n")
        symbols.sort()
        symbols.check(fatal=True)


if __name__ == "__main__":
    main()
