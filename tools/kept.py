#!/usr/bin/env python3
"""Which floats VC6 kept in a register of the FPU, unrounded (docs/PORT.md, "Floating point").

  tools/kept.py [--apply] SOURCE...               sources of the module $TD_MODULE
  tools/kept.py [--apply] --by SOURCE HEADER...    headers' inline functions, as that source has them

VC6's own listing of a source that matches the original says so: a local variable with a place in memory has a name
there, and is rounded when it's stored; one without never is. The port's has to be a double then: KEPT (Types.h).
Reports, and with --apply writes into the source:

  a local float that no function's listing has a place for     float x = ...;       KEPT x = ...;
  what a function returns, which is always in the register     float Name(...)      KEPT Name(...)
  a cast, which doesn't round what is in the register          (float)(a / b)       (KEPT)(a / b)
  a parameter that is changed and never stored                 float x              PASSED x

(the headers' declarations are changed by hand), and only reports what needs a look: a name declared more than once in a function, of which some have a place; a
variable that is stored and used on from the register (fst). An inline function's parameters are looked at by hand,
in the listing (build/kept/): a $T with a number is the place of one.
"""
from __future__ import annotations

import argparse
import os
import re
import subprocess
import sys
from collections import Counter
from pathlib import Path

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import match  # noqa: E402
import modules  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
DECLARED = re.compile(r"^(\s*(?:for \()?(?:const )?)float (\w+(?: = [^;]*)?(?:, \w+(?: = [^;,]*)?)*;)")
RETURNS = re.compile(r"^((?:static |inline |virtual |    )*)float ((?:\w+::)?\w+\([^;]*)$")


def listing(mod: modules.Module, cpp: Path) -> str:
    out = ROOT / "build" / "kept" / mod.name
    out.mkdir(parents=True, exist_ok=True)
    to = os.path.relpath(out / cpp.stem, cpp.parent).replace("/", "\\")
    done = subprocess.run([str(ROOT / "tools" / "vc6.sh"), *match.flags(mod, cpp), "/FAs", f"/Fa{to}.asm", f"/Fo{to}.obj", cpp.name],
                          cwd=cpp.parent, capture_output=True, text=True, errors="replace")
    if done.returncode:
        raise SystemExit(f"kept: {cpp.name}: {done.stdout}{done.stderr}")
    return (out / f"{cpp.stem}.asm").read_text("latin-1")


def end_of(lines: list[str], start: int) -> int:
    """Where the braces opened from a line (0-based) on are closed."""
    depth = 0
    for i in range(start, len(lines)):
        code = re.sub(r"//.*|\"(?:\\.|[^\"\\])*\"|'(?:\\.|[^'\\])*'", "", lines[i])
        depth += code.count("{") - code.count("}")
        if depth <= 0 and i > start:
            return i
    return len(lines) - 1


def look(mod: modules.Module, cpp: Path, apply: bool, by: Path | None = None) -> int:
    lines = cpp.read_text().split("\n")
    kept: set[int] = set()
    seen: set[int] = set()
    for segment in re.split(r"^_TEXT\tSEGMENT|^;\tCOMDAT", listing(mod, by or cpp), flags=re.M):
        proc = re.search(r"^(\S+)\s+PROC NEAR", segment, re.M)
        first = re.search(r"^; (\d+) +: (.*)", segment, re.M)
        if proc is None or first is None:
            continue
        start = int(first.group(1)) - 1
        # a template's or another file's function has other lines
        if start >= len(lines) or lines[start].strip() != first.group(2).strip():
            continue
        places = Counter(re.findall(r"^_(\w+)\$\d* = ", segment[:proc.start()], re.M))
        both = set(re.findall(r"\tfst\tDWORD PTR _(\w+)\$\d*\[", segment))
        stop = end_of(lines, start)
        stored = set(re.findall(r"\tfstp?\tDWORD PTR _(\w+)\$\d*\[", segment))
        head = next((i for i in range(start, -1, -1) if re.match(r"\S.*\(", lines[i])), start)
        body = "\n".join(lines[start:stop + 1])
        for i in range(head, start + 1):
            for name in re.findall(r"\bfloat (\w+)(?=[,)])", lines[i]):
                if re.search(rf"(?<![\w.>]){name} ?(?:[-+*/]?=[^=]|\+\+|--)", body):
                    if name in stored:
                        print(f"{cpp.relative_to(ROOT)}:{i + 1}: {name}: a parameter that is changed and stored: look")
                    else:
                        print(f"{cpp.relative_to(ROOT)}:{i + 1}: {name}: a parameter that is changed in the register")
                        lines[i] = re.sub(rf"\bfloat {name}(?=[,)])", f"PASSED {name}", lines[i])
        found: dict[str, list[int]] = {}
        for i in range(start, stop + 1):
            if declared := DECLARED.match(lines[i]):
                for name in re.findall(r"(?:^|, )(\w+)", re.sub(r"\([^()]*\)", "", declared.group(2))):
                    found.setdefault(name, []).append(i)
        for name, where in found.items():
            label = f"{cpp.relative_to(ROOT)}:{where[0] + 1}: {name}"
            if places[name] == 0:
                kept.update(where)
            elif places[name] < len(where):
                print(f"{label}: declared {len(where)} times, {places[name]} have a place: look")
            if name in both and places[name]:
                print(f"{label}: stored and used on unrounded: look")
            seen.update(w for w in where if places[name])
    kept_returns = [i for i, line in enumerate(lines) if RETURNS.match(line)]
    for i in sorted(kept & seen):
        print(f"{cpp.relative_to(ROOT)}:{i + 1}: several in a line, not all have a place: look")
    kept -= seen
    for i in sorted(kept):
        print(f"{cpp.relative_to(ROOT)}:{i + 1}: kept: {lines[i].strip()}")
        lines[i] = DECLARED.sub(r"\1KEPT \2", lines[i])
    for i in kept_returns:
        lines[i] = RETURNS.sub(r"\1KEPT \2", lines[i])
    lines = [re.sub(r"(?<!sizeof)\(float\)", "(KEPT)", line) for line in lines]
    if apply:
        cpp.write_text("\n".join(lines))
    return len(kept) + len(kept_returns)


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("sources", nargs="+", type=Path)
    ap.add_argument("--apply", action="store_true")
    ap.add_argument("--by", type=Path)
    args = ap.parse_args()
    mod = modules.current()
    print(f"kept: {sum(look(mod, p.resolve(), args.apply, args.by and args.by.resolve()) for p in args.sources)} to be doubles in the port")
    return 0


if __name__ == "__main__":
    sys.exit(main())
