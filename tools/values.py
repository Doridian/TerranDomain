#!/usr/bin/env python3
"""What our variables start with, against the original's, where config/ has no address for them (make match).

  tools/values.py        the module $TD_MODULE's, from the objects that make match keeps

make match compares the variables whose address is known, and the constants in the object of the function that uses them.
Of a variable that is defined in another source and that config/ doesn't name, nothing said what it has to start with. But a
function that matches byte for byte has the variable's address where ours has a relocation to it. Fails if one starts with
something else there, or if two functions have it in different places."""
from __future__ import annotations

import os
import struct
import sys
from collections import defaultdict
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import fcompare  # noqa: E402
import modules  # noqa: E402

JOBS = int(os.environ.get("TD_JOBS") or 2)
DIR32 = 6
Seen = dict[str, dict[int, str]]            # a variable: where functions have it, and one that does
Starts = dict[str, tuple[bytes, list[int]]]  # a variable: its bytes, and where addresses are in them


def ours(symbol: fcompare.Symbol) -> bool:
    return symbol.cls == 2 and symbol.name.startswith(("?", "_")) and not symbol.name.startswith(("??_", "__real@", "__imp_"))


def look(paths: list[Path]) -> tuple[Seen, Starts]:
    exe = fcompare.Exe()
    seen: Seen = defaultdict(dict)
    starts: Starts = {}
    for path in paths:
        obj = fcompare.Coff(path)
        exe.learn(obj)
        for s in obj.symbols.values():
            if ours(s) and s.sec > 0 and not obj.sections[s.sec - 1].code:
                section = obj.sections[s.sec - 1]
                end = min([o.value for o in obj.symbols.values() if o.sec == s.sec and o.value > s.value], default=len(section.data))
                starts[s.name] = section.data[s.value:end], [at - s.value for at in section.relocs if s.value <= at < end]
            elif ours(s) and s.sec == 0 and s.value:
                starts[s.name] = bytes(s.value), []
        for fn in obj.functions():
            address = exe.place(fn.name)
            section = obj.sections[fn.sec - 1]
            relocs = {at - fn.start: r for at, r in section.relocs.items() if fn.start <= at < fn.end}
            if address is None or not relocs:
                continue
            code = bytearray(section.data[fn.start:fn.end])
            original = bytearray(exe.read(address, len(code)))
            if len(original) < len(code):
                continue
            at_original = {at: struct.unpack_from("<I", original, at)[0] for at in relocs}
            added = {at: struct.unpack_from("<I", code, at)[0] for at in relocs}
            for at in relocs:
                code[at:at + 4] = original[at:at + 4] = b"\0\0\0\0"
            if code != original:
                continue
            for at, (index, kind) in relocs.items():
                symbol = obj.symbols[index]
                if kind == DIR32 and ours(symbol) and not symbol.func:
                    seen[symbol.name].setdefault((at_original[at] - added[at]) & 0xffffffff, fn.name)
    return dict(seen), starts


def main() -> int:
    mod = modules.current()
    objects = [p for cpp in mod.sources if (p := Path(fcompare.ROOT / "build" / "obj" / mod.name / f"{cpp.stem}.obj")).exists()]
    seen: Seen = defaultdict(dict)
    starts: Starts = {}
    with ProcessPoolExecutor(JOBS) as pool:
        for some, more in pool.map(look, [objects[i::JOBS] for i in range(JOBS)]):
            starts |= more
            for name, places in some.items():
                for address, function in places.items():
                    seen[name].setdefault(address, function)
    exe = fcompare.Exe()
    bad = checked = 0
    for name, places in sorted(seen.items()):
        if name not in starts:
            continue
        checked += 1
        data, addresses = starts[name]
        if len(places) > 1:
            bad += 1
            print(f"  {fcompare.plain(name)}: in different places: "
                  + ", ".join(f"{a:08x} in {fcompare.plain(f)}" for a, f in sorted(places.items())))
            continue
        (address, function), = places.items()
        mine, original = bytearray(data), bytearray(exe.read(address, len(data)))
        for at in addresses:
            mine[at:at + 4] = original[at:at + 4] = b"\0\0\0\0"
        if mine != original:
            bad += 1
            at = next(i for i, (x, y) in enumerate(zip(mine, original)) if x != y) & ~3
            print(f"  {address:08x}  {fcompare.plain(name)} (in {fcompare.plain(function)}): at +{at:x} the original starts with "
                  f"{original[at:at + 8].hex()}, ours with {mine[at:at + 8].hex()}")
    print(f"values: {mod.name}: {checked} variables start as the original's, by the functions that use them, {bad} wrong"
          if not bad else f"values: {mod.name}: {checked} variables, {bad} wrong")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
