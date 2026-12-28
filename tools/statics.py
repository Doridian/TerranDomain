#!/usr/bin/env python3
"""What the compiler makes of our variables with a constructor, against the original's (make statics).

  tools/statics.py            compares, and says what config/<module>/statics.tsv lacks or has too much
  tools/statics.py --write    writes that file
  tools/statics.py [-v] NAME...    only these sources; -v: the initialisers of the original beside them

VC6 writes a few small functions for each such variable (`_$E12`): one that calls its constructor,
one that registers with atexit what destroys it, that one, and one that calls the first two. The last one's
address is in a table that the CRT goes through before WinMain (.CRT$XCU). The linker keeps the
order in it: object after object, and in each as they are in the source. Nobody can write these
functions, and no hook can replace them. They're the original's if the variable is declared as it was:

  - a class's static member has a flag that says whether it's destroyed already, a variable of the file hasn't;
  - a template's static member (UList<T>::sPool) is made in every object that uses the template, and
    what makes it is one function for all that follow each other. The linker keeps one object's copy of the parts,
    optimised or not, so a part may be as any object of ours has it.

Each of ours is compared with the original's that make the same variable, byte for byte, the strings
and names as in tools/fcompare.py. Which variable it is, is known by its address, or by what comes before
and after it.
"""
from __future__ import annotations

import argparse
import functools
import os
import re
import struct
import sys
from bisect import bisect_right
from pathlib import Path
from typing import NamedTuple

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import fcompare  # noqa: E402
import modules  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
HEAD = """\
# The functions that VC6 makes for variables with a constructor (_$E...), where ours are the original's byte
# for byte (docs/DECOMPILING.md, "Variables with a constructor"). Written by make statics WRITE=1.
# Columns: the first one's address (in the CRT's table)	the others'	the source in src/	the variables
"""
OWN = re.compile(r"_?\$E\d+$|.*\$[DE]$")            # what the compiler makes, in a variable's or a template's name
FLAG = re.compile(r"_?\$S\d+$|\?\?_B")              # whether a variable is destroyed, or made


class Made(NamedTuple):
    """One of our initialisers, and what was found for it."""
    source: str
    variables: list[str]
    root: int | None            # the original's
    functions: list[int]        # with the ones it calls
    wrong: str                  # what differs, if anything


class Differs(Exception):
    pass


class Initialiser:
    """A function of ours in .CRT$XCU, with those that are only its own."""

    def __init__(self, obj: fcompare.Coff, symbol: fcompare.Symbol) -> None:
        self.obj, self.symbol = obj, symbol
        self.parts: dict[str, fcompare.Function] = {}
        self.uses: list[fcompare.Symbol] = []
        where = {(f.name, f.sec): f for f in obj.functions()}
        todo = [symbol]
        while todo:
            s = todo.pop(0)
            f = where.get((s.name, s.sec))
            if f is None or s.name in self.parts:
                continue
            self.parts[s.name] = f
            for _, t, _ in self.relocations(f):
                (todo if OWN.match(t.name) else self.uses).append(t)
        self.variables = list(dict.fromkeys(
            fcompare.plain(s.name) for s in self.uses
            if not s.name.startswith(("__imp_", "??_7", "??_C", "??_B", "__real@", "$", "_$")) and not self.is_function(s)))

    def is_function(self, s: fcompare.Symbol) -> bool:
        return s.func or s.sec > 0 and self.obj.sections[s.sec - 1].code or bool(re.match(r"\?\?[0-9_]|_?atexit$|__ftol$", s.name))

    def relocations(self, f: fcompare.Function) -> list[tuple[int, fcompare.Symbol, bool]]:
        """(offset, symbol, whether it's relative) in f."""
        relocs = self.obj.sections[f.sec - 1].relocs
        return [(o - f.start, self.obj.symbols[i], kind == 0x14) for o, (i, kind) in sorted(relocs.items()) if f.start <= o < f.end]


def constant(obj: fcompare.Coff, s: fcompare.Symbol) -> bytes | None:
    """A string's or a float's bytes."""
    if s.sec <= 0:
        return None
    data = obj.sections[s.sec - 1].data[s.value:]
    if s.name.startswith("??_C@"):
        return data
    return data[:int(s.name[7]) if s.name[7] == "4" else 8] if s.name.startswith("__real@") else None


class Original:
    def __init__(self, mod: modules.Module) -> None:
        self.exe = fcompare.Exe()
        image = self.exe.pe.get_memory_mapped_image()
        self.base, self.image = fcompare.IMAGE[0], image
        names = {s.name: s.address for s in fcompare.symbols.load() if s.name in ("__xc_a", "__xc_z")}
        self.table: list[int] = []
        if len(names) == 2:
            data = self.read(names["__xc_a"], names["__xc_z"] - names["__xc_a"])
            self.table = [a for a in struct.unpack(f"<{len(data) // 4}I", data) if a]
        self.of: dict[int, list[int]] = {}          # a variable's address: the initialisers that have it
        self.having: dict[bytes, list[int]] = {}    # a string: the same
        self.functions: dict[int, list[int]] = {}   # an initialiser's own functions
        for root in self.table:
            seen, found, todo = [], set[int](), [root]
            while todo:
                a = todo.pop(0)
                if a in seen:
                    continue
                seen.append(a)
                for op, value in self.operands(a):
                    if op in ("call", "jmp", "push") and value in self.exe.sizes:
                        if self.exe.sizes[value] < 64 and all(fcompare.unnamed(n) for n in self.exe.all_names(value)):
                            todo.append(value)
                    elif op == "push":
                        text = self.read(value, 64).split(b"\0")[0]
                        if len(text) > 3:
                            self.having.setdefault(text, []).append(root)
                    found.add(value)
            self.functions[root] = seen
            for a in found:
                self.of.setdefault(a, []).append(root)

    def read(self, a: int, n: int) -> bytes:
        return bytes(self.image[a - self.base:a - self.base + n]).ljust(n, b"\0")

    def operands(self, a: int) -> list[tuple[str, int]]:
        import capstone
        md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
        lo, hi = fcompare.IMAGE
        return [(op, int(v, 16)) for _, _, op, text in md.disasm_lite(self.read(a, self.exe.sizes.get(a, 0)), a)
                for v in re.findall(r"0x[0-9a-f]+", text) if lo <= int(v, 16) < hi]

    def folded(self, obj: fcompare.Coff, s: fcompare.Symbol, value: int) -> bool:
        """Whether a function of ours without a place has the code that is at value: the linker keeps one of
        several that are the same, such as a member of vector<A *> and vector<B *>."""
        if not s.name.startswith("?"):
            return False
        if s.sec <= 0:
            obj, s = next(((o, f) for o in self.others() for f in o.symbols.values() if f.name == s.name and f.sec > 0), (obj, s))
        f = next((f for f in obj.functions() if f.name == s.name), None)
        if f is None:       # only declared (src/dinkum): the same member of the same template
            member = re.sub(r"<.*>", "<>", fcompare.plain(s.name))
            return "<>" in member and any(re.sub(r"<.*>", "<>", fcompare.plain(n)) == member for n in self.exe.all_names(value))
        x = bytearray(obj.sections[f.sec - 1].data[f.start:f.end])
        y = bytearray(self.read(value, len(x)))
        for o in obj.sections[f.sec - 1].relocs:
            if f.start <= o < f.end:
                x[o - f.start:o - f.start + 4] = y[o - f.start:o - f.start + 4] = b"\0\0\0\0"
        return x == y

    @functools.cache
    def copies(self, name: str) -> list["Initialiser"]:
        """The initialisers of ours that have this function of a template's variable, each object its own copy."""
        return [i for p in sorted((ROOT / "build" / "obj" / modules.current().name).glob("*.obj")) if name.encode() in p.read_bytes()
                for i in object_initialisers(p) if name in i.parts]

    @functools.cache
    def others(self) -> list[fcompare.Coff]:
        """The objects that have the containers' members (src/dinkum: DINKUM_BODIES)."""
        return [fcompare.Coff(p) for p in sorted((ROOT / "build" / "obj" / modules.current().name).glob("*Instances.obj"))]

    def address(self, symbol: str) -> int | None:
        """Where a variable of ours is, by config/ or by its own name."""
        m = re.search(r"(?:DAT|FUN)_([0-9a-f]{8})$", fcompare.plain(symbol))
        if m:
            return int(m[1], 16)
        for n in (fcompare.key(symbol), fcompare.plain(symbol)):
            if n in self.exe.addresses:
                return self.exe.addresses[n]
        return None


def pair(ours: Initialiser, name: str, original: Original, a: int) -> tuple[bytes, bytes, bytearray, bytearray]:
    """The code of a function of ours and the original's at a, and both without what the linker fills in."""
    f = ours.parts[name]
    code = ours.obj.sections[f.sec - 1].data[f.start:f.end]
    theirs = original.read(a, len(code))
    x, y = bytearray(code), bytearray(theirs)
    for o, _, _ in ours.relocations(f):
        x[o:o + 4] = y[o:o + 4] = b"\0\0\0\0"
    return code, theirs, x, y


def compare(ours: Initialiser, original: Original, root: int) -> tuple[list[int], int]:
    """The original's functions, and how many names and constants say that it's the same variable. Raises Differs."""
    exe, sure = original.exe, 0
    at: dict[str, int] = {ours.symbol.name: root}
    todo = [ours.symbol.name]
    done: list[int] = []
    while todo:
        name = todo.pop(0)
        a = at[name]
        done.append(a)
        mine, code, theirs, x, y = ours, *pair(ours, name, original, a)
        if x != y and name.startswith("?"):     # a template's: the linker keeps one object's copy, which may be another's
            mine, code, theirs, x, y = next(((i, *p) for i in original.copies(name) if (p := pair(i, name, original, a))[2] == p[3]),
                                            (mine, code, theirs, x, y))
        relocs = mine.relocations(mine.parts[name])
        if x != y:
            size = exe.sizes.get(a, 0)
            if x[:1] == b"\xf6" and y[:1] == b"\xf6" and x[7:9] == y[7:9]:
                raise Differs(f"the flag is bit {code[6]:#x} here, {theirs[6]:#x} there: other members of classes come before it")
            if x[:1] == b"\xf6" != y[:1]:
                raise Differs("a class's member here, not there")
            if y[:1] == b"\xf6" != x[:1]:
                raise Differs("a class's member there, not here")
            raise Differs(f"other code in {name} ({len(code)} bytes) than at {a:08x} ({size})")
        for o, s, relative in relocs:
            value, add = struct.unpack_from("<I", theirs, o)[0], struct.unpack_from("<I", code, o)[0]
            value = (value + a + o + 4 if relative else value) - add & 0xFFFFFFFF
            if at.setdefault(s.name, value) != value:
                raise Differs(f"{fcompare.plain(s.name)} is {at[s.name]:08x} and {value:08x}")
            if s.name in ours.parts:
                if value not in done and s.name not in todo:
                    todo.append(s.name)
                continue
            if FLAG.match(s.name):
                continue
            c = constant(mine.obj, s)
            if c is not None:
                if original.read(value, len(c)) != c:
                    raise Differs(f"another constant at {value:08x}")
                sure += 1
                continue
            names = exe.all_names(value)
            key = fcompare.key(s.name)
            if fcompare.same(key, names, value):
                sure += 0 if re.match(r"_?atexit|_imp_", key) else 2
                continue
            known = original.address(s.name) or exe.place(s.name)
            if known not in (None, value):
                raise Differs(f"{fcompare.plain(s.name)} is {known:08x}, not {value:08x}")
            if known == value and exe.folded_into(s.name) or original.folded(mine.obj, s, value):   # (the first: symbols.tsv says so, make match proves it)
                sure += 1
                continue
            if any(not fcompare.unnamed(n) for n in names):
                raise Differs(f"{fcompare.plain(s.name)} here, {', '.join(sorted(names))} there")
    return done, sure


def object_initialisers(path: Path) -> list[Initialiser]:
    obj = fcompare.Coff(path)
    out: list[Initialiser] = []
    for s in obj.sections:
        if s.name.startswith(".CRT$XC"):
            out += [Initialiser(obj, obj.symbols[s.relocs[o][0]]) for o in sorted(s.relocs)]
    return out


def made(source: str, ours: list[Initialiser], original: Original) -> list[Made]:
    """For each of an object's, the original's: first those whose variable is known, then
    what lies between two of these."""
    index = {a: i for i, a in enumerate(original.table)}
    where: list[int | None] = []
    alike: dict[int, list[int]] = {}        # by number of ours: several of the original's that are the same, as each object makes a template's
    for k, i in enumerate(ours):
        found = None
        by_address = [r for s in i.uses if (a := original.address(s.name)) is not None and not i.is_function(s) for r in original.of.get(a, [])]
        candidates = list(by_address)
        for s in i.uses:
            if s.name.startswith("??_C@") and (text := constant(i.obj, s)):
                candidates += original.having.get(text.split(b"\0")[0][:64], [])
        best = 0
        known = set(by_address)
        for r in dict.fromkeys(candidates):
            try:
                n = 10 + compare(i, original, r)[1]
            except Differs:
                n = 2 if r in known else 1
            if n > best:
                found, best = r, n
                alike[k] = []
            if n == best:
                alike[k].append(r)
        where.append(found)
    for k, rs in alike.items():
        beside = [index[w] for j in (k - 1, k + 1) if 0 <= j < len(ours) and (w := where[j]) is not None]
        if beside and len(rs) > 1:
            where[k] = min(rs, key=lambda r: min(abs(index[r] - x) for x in beside))
    for k, i in enumerate(ours):
        if where[k] is not None:
            continue
        before = max((index[w] for w in where[:k] if w is not None), default=None)
        after = min((index[w] for w in where[k + 1:] if w is not None), default=None)
        near = range(before + 1 if before is not None else 0, after if after is not None else len(original.table))
        good: list[tuple[int, int]] = []
        for n in near:
            r = original.table[n]
            if r in where:
                continue
            try:
                good.append((compare(i, original, r)[1], r))
            except Differs:
                continue
        top = [r for n, r in good if n == max(good)[0]]
        # the constants say which; or it's right behind the one before, or before the one after
        if len(top) == 1 and max(good)[0] > 0:
            where[k] = top[0]
        elif before is not None and original.table[min(before + 1, len(original.table) - 1)] in top:
            where[k] = original.table[before + 1]
        elif after is not None and original.table[after - 1] in top:
            where[k] = original.table[after - 1]
    out: list[Made] = []
    for i, w in zip(ours, where):
        if w is None:
            out.append(Made(source, i.variables, None, [], "the original makes none"))
            continue
        try:
            out.append(Made(source, i.variables, w, compare(i, original, w)[0], ""))
        except Differs as e:
            out.append(Made(source, i.variables, w, [], str(e)))
    return out


def read(mod: modules.Module) -> dict[int, list[str]]:
    """statics.tsv: a first one's address, and the line's columns."""
    path = mod.config / "statics.tsv"
    lines = path.read_text().splitlines() if path.exists() else []
    return {int(c[0], 16): c for c in (l.split("\t") for l in lines if l and not l.startswith("#"))}


def main() -> int:
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("names", nargs="*")
    p.add_argument("-v", action="store_true")
    p.add_argument("--write", action="store_true")
    args = p.parse_args()
    mod = modules.current()
    original = Original(mod)
    if not original.table:
        raise SystemExit(f"statics: config/{mod.name}/symbols.tsv has no __xc_a and __xc_z")
    sources = mod.sources
    found: list[Made] = []
    for s in sources:
        if s.stem.endswith("Instances"):
            continue            # their variables only ask for functions (docs/DECOMPILING.md)
        obj = ROOT / "build" / "obj" / mod.name / f"{s.stem}.obj"
        if args.names and s.stem not in args.names:
            continue
        if not obj.exists():
            raise SystemExit(f"statics: no {obj.relative_to(ROOT)}: make match MOD={mod.name} first")
        found += made(s.stem, object_initialisers(obj), original)
    good: dict[int, Made] = {}
    for m in found:
        if m.root is not None and not m.wrong:
            good.setdefault(m.root, m)
    wrong = [m for m in found if m.wrong]
    for m in found if args.v else wrong:
        print(f"  {m.source:28} {f'{m.root:08x}' if m.root is not None else '-':8}  {', '.join(m.variables)}: {m.wrong or 'the same'}")
    print(f"statics: {mod.name}: {len(good)} of {len(original.table)} initialisers the same, with {len({a for m in good.values() for a in m.functions})} "
          f"functions; {len(wrong)} of ours differ")
    if args.names:
        return 0
    rows = [f"{r:08x}\t{' '.join(f'{a:08x}' for a in m.functions if a != r)}\t{m.source}\t{', '.join(m.variables)}"
            for r, m in sorted(good.items())]
    path = mod.config / "statics.tsv"
    if args.write:
        path.write_text(HEAD + "".join(r + "\n" for r in rows))
        return 0
    lost = sorted(set(read(mod)) - set(good))
    for a in lost:
        print(f"statics: {a:08x} is in statics.tsv, and isn't the same any more")
    if new := len(set(good) - set(read(mod))):
        print(f"statics: {new} aren't in statics.tsv: make statics WRITE=1")
    return 1 if lost else 0


if __name__ == "__main__":
    sys.exit(main())
