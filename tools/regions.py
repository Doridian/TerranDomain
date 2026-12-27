#!/usr/bin/env python3
"""Check config/<module>/regions.tsv against the call graph (make regions-check).

Libraries don't call the game. So no function in a library region (zlib,
imports, crt) may call or jump to a function in the game region, but for the
targets listed in ALLOWED (the CRT's entry point calls WinMain). libjpeg and
libpng do call back, through pointers only (error handlers, sources), which
the call graph doesn't show.

WON's region is counted, not checked: the game's lobby code includes WON's
headers, and of an inline function both have the linker keeps the first copy,
which is the game's. So WON's code calls those in the game region.

"init" is no library: what VC6 makes for static objects (_$E in our objects), which
runs from the CRT's table. It calls the game's constructors, and nothing of the
game's calls it.
"""
from __future__ import annotations

import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import genv  # noqa: E402
import symbols  # noqa: E402

ALLOWED: dict[str, set[int]] = {
    "ee": {
        0x00535CA7,     # WinMain
        0x005248D4,     # _setargv, empty: folded with the game's empty functions
        0x0053BA92,     # _ftol, ee's own in place of the CRT's
    },
    "lle": {
        0x10046B2C,     # jpeg_mem_init, a `return 0`: folded with the game's
        0x1006207C,     # _ftol, lle's own likewise
    },
    "rmap": {
        0x10006F91,     # DllMain, a `return 1`: the entry point calls it
    },
    "tcp": {
        0x10001231,     # DllMain, likewise
    },
    "dx7": {
        0x10001C95,     # DllMain
    },
    "dx7tnl": {
        0x10001D05,     # DllMain
    },
    "mss": {
        0x100011C8,     # DllMain
    },
}
SHARED = {"won"}


def main() -> int:
    regions = symbols.load_regions()
    allowed = ALLOWED.get(genv.MODULE.name, set())
    bad = shared = 0
    with genv.Program() as prog:
        fm = prog.getFunctionManager()
        lst = prog.getListing()
        for f in fm.getFunctions(True):
            if f.isExternal():
                continue
            e = f.getEntryPoint().getOffset()
            reg = symbols.region_of(regions, e)
            if reg == "init":
                continue
            for ins in lst.getInstructions(f.getBody(), True):
                for r in ins.getReferencesFrom():
                    rt = r.getReferenceType()
                    if not (rt.isCall() or rt.isJump()):
                        continue
                    t = r.getToAddress().getOffset()
                    to = symbols.region_of(regions, t)
                    if reg in ("game", ""):
                        if to == "init" and symbols.region_of(regions, ins.getAddress().getOffset()) != "init":
                            print(f"regions: {e:08x} ({reg}) calls {t:08x} (init)", file=sys.stderr)
                            bad += 1
                        continue
                    if t in allowed or to != "game":
                        continue
                    if reg in SHARED:
                        shared += 1
                    elif fm.getFunctionAt(r.getToAddress()):
                        print(f"regions: {e:08x} ({reg}) calls {t:08x} (game)", file=sys.stderr)
                        bad += 1
    if shared:
        print(f"regions: {shared} calls to inline functions shared with {', '.join(sorted(SHARED))}")
    print("regions: ok" if not bad else f"regions: {bad} calls that contradict regions.tsv")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
