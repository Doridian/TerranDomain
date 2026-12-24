#!/usr/bin/env python3
"""src/<module>/ compiled with the game's flags and every function compared (make match).

  tools/match.py [NAME...]    the module's sources ($TD_MODULE), or only NAME.cpp's
  -v                          the comparer's differences

Fails unless every function matches byte for byte or is in
config/<module>/equiv.tsv: equivalent code that VC6 lays out differently, with
the reason. One listed there that matches after all fails too: take it out.
"""
from __future__ import annotations

import argparse
import os
import re
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import modules  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
FLAGS = ["/nologo", "/c", "/W3", "/O1", "/G6", "/MD", "/GR", "/D_MBCS", r"/I..\dinkum"]     # docs/DECOMPILING.md
DEFINES = {"lle": ["/DLLE_BUILD"]}


def equivalents(path: Path) -> dict[int, str]:
    out: dict[int, str] = {}
    if path.exists():
        for i, line in enumerate(path.read_text().splitlines(), 1):
            if not line.strip() or line.startswith("#"):
                continue
            c = line.split("\t")
            if len(c) != 3 or not c[2].strip():
                raise SystemExit(f"match: {path.name}:{i}: want address, name, reason")
            out[int(c[0], 16)] = c[1]
    return out


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("names", nargs="*")
    ap.add_argument("-v", "--verbose", action="store_true")
    args = ap.parse_args()
    mod = modules.current()
    src = ROOT / "src" / mod.name
    obj = ROOT / "build" / "obj" / mod.name
    obj.mkdir(parents=True, exist_ok=True)
    known = equivalents(mod.config / "equiv.tsv")
    counts = {"match": 0, "equiv": 0}
    bad = 0
    for cpp in sorted(src.glob("*.cpp")):
        if args.names and cpp.stem not in args.names:
            continue
        out = obj / f"{cpp.stem}.obj"
        out.unlink(missing_ok=True)
        r = subprocess.run(["nice", "-n", "10", str(ROOT / "tools" / "vc6.sh"), *FLAGS, *DEFINES.get(mod.name, []),
                            f"/Fo{os.path.relpath(out, src)}", cpp.name], cwd=src, capture_output=True, text=True)
        if r.returncode or not out.exists():
            print(r.stdout + r.stderr)
            print(f"match: {cpp.name} doesn't compile")
            bad += 1
            continue
        r = subprocess.run([sys.executable, "-I", str(ROOT / "tools" / "fcompare.py"), str(out),
                            *(["-v"] if args.verbose else [])], capture_output=True, text=True)
        if r.stderr.strip():
            print(r.stderr)
            bad += 1
        for line in r.stdout.splitlines():
            m = re.match(r"^ *(match|reloc|\d+%)  ([0-9a-f]{8})  (.*)", line)
            if not m:
                print(line)
                continue
            status, addr = m.group(1), int(m.group(2), 16)
            if status == "match" and addr not in known:
                counts["match"] += 1
            elif status not in ("match", "reloc") and addr in known:
                counts["equiv"] += 1
                print(f"{line}   (equivalent: equiv.tsv)")
            else:
                bad += 1
                print(f"{line}   <- " + ("matches: take it out of equiv.tsv" if status == "match" else "should match"))
    print(f"match: {mod.name}: {counts['match']} match byte for byte, {counts['equiv']} equivalent, {bad} wrong")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
