#!/usr/bin/env python3
"""Names for the original's copies of our helpers, for config/<module>/instances.tsv (make instances).

  tools/instances.py            after a whole make match: what it would add
  tools/instances.py --write    adds it
  tools/instances.py --guessed  also what is only paired by likeness, because an equivalent calls it

tools/audit.py finds where the original has the template instances and other helpers that our functions
call, by comparing them there. Without a name they aren't hooked, and a call to them says nothing about
which one it is. This writes the names down, with every type of ours that the linker folded into one.

Then make match again: a name lets more callers be told apart, and what they call. A row that it says
differs there now was paired wrongly (more often one of --guessed): take it out. A few rounds name them all.

Left without a row are functions with more than MOST types (vector::begin), which every new file would have to
add to, and those that the original has twice. A comment in instances.tsv that starts with an address keeps
that one without a row, for the reason it gives.
"""
from __future__ import annotations

import argparse
import os
import re
import sys
from collections import defaultdict

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import audit  # noqa: E402
import fcompare  # noqa: E402
import match  # noqa: E402
import modules  # noqa: E402
import symbols  # noqa: E402

MOST = 12           # types in one function
LONGEST = 90        # characters of a caller's name in the evidence

HEAD = """\
# Instances of the standard library's templates, and other helpers, whose evidence is only that a function of
# ours that matches the original's (or is its equivalent) calls them where that calls these.
# Columns as in symbols.tsv, with which these are read (tools/symbols.py): address	kind	name	evidence
"""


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
    left = {int(a, 16) for a in re.findall(r"^# ([0-9a-f]{8}) ", symbols.INSTANCES.read_text(), re.M)} \
        if symbols.INSTANCES.exists() else set()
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
        by = fcompare.plain(names[first][1])
        by = by if len(by) <= LONGEST else re.sub(r"<.*", "", by)
        line = f"{a:08x}\tfunc\t{first}\tthe instance that {by} calls"
        new.append(folded(line, others) if others else line)
        print(new[-1])
    print(f"instances: {len(new)} new, {sum(map(len, more.values()))} types for {len(more)} others")
    if args.write and (new or more):
        for path in (symbols.SYMBOLS, symbols.INSTANCES):
            lines = path.read_text().splitlines() if path.exists() else HEAD.splitlines()
            lines = [folded(line, more[path.name, i]) if (path.name, i) in more else line for i, line in enumerate(lines, 1)]
            path.write_text("\n".join(lines + (new if path == symbols.INSTANCES else [])) + "\n")
        symbols.sort()
        symbols.check(fatal=True)


if __name__ == "__main__":
    main()
