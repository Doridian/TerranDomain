#!/usr/bin/env python3
"""The game's objects (source files): the evidence, and the checked list.

  tools/objects.py            measure the evidence for $TD_MODULE and write it
                              to build/map/<module>/, then hold
                              config/<module>/objects.tsv against it
  tools/objects.py --propose  print the file rows the evidence gives
  tools/objects.py --witness  the same evidence in the expansion's executable
                              (orig/aoc/EE-AOC.exe): do the ends agree?
  tools/objects.py --check    every module's objects.tsv well-formed (CI)

Needs orig/ and `make map`'s functions.tsv, not Ghidra. What it writes:

  calls.tsv         each call that passes a source path and a line: site,
                    function, path, line, callee, the text it passes
  objects-runs.tsv  .text cut at each run of dynamic initialisers, with the
                    paths and classes in each piece
  names.tsv         strings that name a function: proposals, not names yet

docs/OBJECTS.md explains the evidence.
"""
from __future__ import annotations

import argparse
import bisect
import os
import re
import struct
import sys
from collections import Counter, defaultdict
from collections.abc import Callable
from pathlib import Path
from typing import Any, NamedTuple

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import modules  # noqa: E402

KINDS = ("file", "part", "dir", "group")
SRC = re.compile(rb"[A-Za-z]?:?\\[\x20-\x7e]*\.(?:cpp|c|h)\0", re.I)
NAMED = re.compile(r"^\W*([A-Z]\w*(?:::~?\w+)+)")
WITNESS = modules.ROOT / "orig" / "aoc" / "EE-AOC.exe"


class Ins(NamedTuple):
    address: int
    size: int
    op: str
    text: str
    refs: tuple[int, ...]


class Call(NamedTuple):
    site: int
    function: int
    path: str
    line: int
    callee: str
    text: str


class Row(NamedTuple):
    start: int
    end: int
    kind: str
    name: str
    evidence: str


class Image:
    """A module's bytes, its functions disassembled, its RTTI, who refers to what."""

    def __init__(self, path: Path, starts: list[int] | None) -> None:
        import capstone
        import pefile
        from capstone import x86
        pe: Any = pefile.PE(str(path))  # its attributes are made at run time
        self.base: int = pe.OPTIONAL_HEADER.ImageBase
        self.data: bytes = pe.get_memory_mapped_image()
        sec = {s.Name.rstrip(b"\0").decode("latin1"): (self.base + s.VirtualAddress, s.Misc_VirtualSize, s.SizeOfRawData)
               for s in pe.sections}
        a, v, _ = sec[".text"]
        self.text = (a, a + v)
        a, v, _ = sec[".rdata"]
        self.rdata = (a, a + v)
        a, _, r = sec[".data"]
        self.init = (a, a + r)  # initialised .data
        self.imports: dict[int, str] = {}
        for d in pe.DIRECTORY_ENTRY_IMPORT:
            for i in d.imports:
                self.imports[i.address] = (i.name or b"?").decode()
        self.exports: dict[int, str] = {}
        if hasattr(pe, "DIRECTORY_ENTRY_EXPORT"):
            for e in pe.DIRECTORY_ENTRY_EXPORT.symbols:
                if e.name:
                    self.exports.setdefault(self.base + e.address, e.name.decode())

        md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
        md.detail = True

        def dis(lo: int, hi: int) -> list[Ins]:
            out: list[Ins] = []
            while lo < hi:
                for i in md.disasm(self.data[lo - self.base:hi - self.base], lo):
                    if i.address >= hi:
                        break
                    refs: list[int] = []
                    for o in i.operands:
                        if o.type == x86.X86_OP_IMM:
                            refs.append(o.imm & 0xFFFFFFFF)
                        elif o.type == x86.X86_OP_MEM:
                            m = o.mem.disp & 0xFFFFFFFF
                            # a switch's table follows its function's code
                            if starts is not None and i.id == x86.X86_INS_JMP and o.mem.index and i.address < m < hi:
                                hi = m
                            refs.append(m)
                    out.append(Ins(i.address, i.size, i.mnemonic, i.op_str, tuple(refs)))
                    lo = i.address + i.size
                if lo < hi:
                    lo += 1
            return out

        if starts is None:
            starts = self._find_starts(dis)
        ends = [*starts[1:], self.text[1]]
        self.starts = starts
        self.size = {s: e - s for s, e in zip(starts, ends)}
        self.ins = {s: dis(s, e) for s, e in zip(starts, ends)}
        self._rtti()
        self._users()

    def _find_starts(self, dis: Callable[[int, int], list[Ins]]) -> list[int]:
        """The functions of an image without a map: call targets and pointers
        into .text, where the code before has ended."""
        lo, hi = self.text
        found: set[int] = {lo}
        ends: set[int] = {lo}
        for i in dis(lo, hi):
            if i.refs and lo <= i.refs[-1] < hi and i.op in ("call", "push", "mov"):
                found.add(i.refs[-1])
            if i.op in ("ret", "jmp", "int3", "nop"):
                ends.add(i.address + i.size)
        for a, b in (self.rdata, self.init):
            for p in range(a, b - 3, 4):
                if lo <= self.dword(p) < hi:
                    found.add(self.dword(p))
        return sorted(found & ends)

    def dword(self, a: int) -> int:
        o = a - self.base
        return struct.unpack_from("<I", self.data, o)[0] if 0 <= o <= len(self.data) - 4 else 0

    def string(self, a: int) -> str:
        if not (self.rdata[0] <= a < self.rdata[1] or self.init[0] <= a < self.init[1]):
            return ""
        s = self.data[a - self.base:a - self.base + 600].split(b"\0")[0]
        return s.decode() if s and all(32 <= c < 127 or c in (9, 10, 13) for c in s) else ""

    def paths(self) -> dict[int, str]:
        lo, hi = self.init
        return {lo + m.start(): m.group()[:-1].decode() for m in SRC.finditer(self.data[lo - self.base:hi - self.base])}

    def _rtti(self) -> None:
        lo, hi = self.init
        d = self.data[lo - self.base:hi - self.base]
        found = [(lo + m.start() - 8, m.group()[:-1].decode()) for m in re.finditer(rb"\.\?A[UV][\x21-\x7e]+\0", d)]
        vt = Counter(self.dword(a) for a, _ in found).most_common(1)
        td = {a: n[4:].rstrip("@") for a, n in found if self.dword(a) == vt[0][0]}
        rlo, rhi = self.rdata
        self.vtables: dict[int, tuple[str, list[int]]] = {}
        self.bases: dict[str, set[str]] = defaultdict(set)
        cols: dict[int, str] = {}
        for a in range(rlo, rhi - 20, 4):
            h = self.dword(a + 16)
            if self.dword(a) == 0 and self.dword(a + 12) in td and rlo <= h < rhi and self.dword(h) == 0:
                cols[a] = c = td[self.dword(a + 12)]
                arr = self.dword(h + 12)
                for i in range(min(self.dword(h + 8), 64)):
                    b = td.get(self.dword(self.dword(arr + 4 * i)))
                    if b and b != c:
                        self.bases[c].add(b)
        fs = set(self.starts)
        for a in range(rlo, rhi - 4, 4):
            if self.dword(a) in cols:
                slots: list[int] = []
                p = a + 4
                while self.dword(p) in fs:
                    slots.append(self.dword(p))
                    p += 4
                if slots:
                    self.vtables[a + 4] = (cols[self.dword(a)], slots)

    def _users(self) -> None:
        self.users: dict[int, list[tuple[int, int]]] = defaultdict(list)  # target: (site, function)
        for f, code in self.ins.items():
            for i in code:
                for r in i.refs:
                    if self.base < r < self.base + len(self.data):
                        self.users[r].append((i.address, f))


def load(mod: modules.Module) -> Image:
    tsv = mod.map / "functions.tsv"
    if not tsv.exists():
        sys.exit(f"objects: no {tsv}: run make map MOD={mod.name}")
    return Image(mod.path, [int(l.split("\t")[0], 16) for l in tsv.read_text().splitlines()[1:]])


# --- the evidence ---

def calls(img: Image) -> list[Call]:
    """Calls whose arguments include a source path with a line pushed just before it."""
    paths = img.paths()
    out: list[Call] = []
    for f, code in img.ins.items():
        if not any(r in paths for i in code for r in i.refs):
            continue
        reg: dict[str, int] = {}
        stack: list[int] = []
        for i in code:
            dst, _, src = i.text.partition(", ")
            if i.op == "push":
                stack.append(i.refs[0] if i.refs and "[" not in i.text else reg.get(i.text, -1))
            elif i.op == "pop":
                reg[dst] = stack.pop() if stack else -1
            elif i.op == "mov" and re.fullmatch(r"e[a-ds][xip]", dst):
                known = i.refs and re.fullmatch(r"0x[0-9a-f]+|dword ptr \[0x[0-9a-f]+\]", src)
                reg[dst] = i.refs[0] if known else reg.get(src, -1)
            elif i.op == "call":
                known = i.refs and re.fullmatch(r"(dword ptr \[)?0x[0-9a-f]+\]?", i.text)
                t = i.refs[0] if known else reg.get(i.text, -1)
                args = stack[-1:-7:-1]
                for k, v in enumerate(args[:-1]):
                    if v in paths and 0 < args[k + 1] < 0x10000:
                        text = next((s for s in map(img.string, args[:k] + args[k + 2:k + 3]) if s), "")
                        name = img.imports.get(t) or img.exports.get(t) or (f"{t:08x}" if t > 0 else "?")
                        out.append(Call(i.address, f, paths[v], args[k + 1], name, text))
                        break
                stack.clear()
            elif i.op == "add" and dst == "esp":
                stack.clear()
    return out


def initialisers(img: Image) -> tuple[list[int], set[int]]:
    """The CRT's table of dynamic initialisers, and every function that belongs to one."""
    fs = set(img.starts)
    best: list[int] = []
    cur: list[int] = []
    for a in range(img.init[0], min(img.init[0] + 0x2000, img.init[1]), 4):
        v = img.dword(a)
        if v in fs:
            cur.append(v)
        elif v:
            best = max(best, cur, key=len)
            cur = []
    table = max(best, cur, key=len)
    own: set[int] = set(table)
    todo = list(table)
    while todo:
        code = img.ins[todo.pop()]
        size = sum(i.size for i in code)
        for k, i in enumerate(code):
            if not i.refs or i.refs[0] not in fs or i.refs[0] in own:
                continue
            # `call construct; jmp register` (or only one of them), and
            # `push destroy; call atexit`; not a constructor that others use too
            wrapper = size in (5, 10) and i.op in ("call", "jmp")
            atexit = i.op == "push" and k + 1 < len(code) and code[k + 1].op == "call" and size <= 14
            if (wrapper or atexit) and all(f in own for _, f in img.users[i.refs[0]]):
                own.add(i.refs[0])
                todo.append(i.refs[0])
    return table, own


def labels(img: Image) -> dict[int, tuple[str, str]]:
    """function: (how, class). slot: in the vtables of one class and its
    descendants only; ctor: stores its vtable (a constructor or destructor,
    not a function that also calls operator new); export: its mangled name."""
    out: dict[int, tuple[str, str]] = {}
    slots: dict[int, set[str]] = defaultdict(set)
    for c, targets in img.vtables.values():
        for t in targets:
            slots[t].add(c)
    for f, cs in slots.items():
        root = [c for c in cs if all(c == d or c in img.bases[d] for d in cs)]
        if len(root) == 1:
            out[f] = ("slot", root[0])
    stores: dict[int, set[str]] = defaultdict(set)
    for v, (c, _) in img.vtables.items():
        for _, f in img.users.get(v, []):
            stores[f].add(c)
    new = {a for a, n in img.imports.items() if n.startswith("??2@")}
    new |= {f for f, code in img.ins.items() if code and code[0].op == "jmp" and code[0].refs and code[0].refs[0] in new}
    for f, cs in stores.items():
        top = [c for c in cs if not any(c in img.bases[d] for d in cs)]
        makes = any(i.op == "call" and i.refs and i.refs[0] in new for i in img.ins[f])
        if f not in out and len(top) == 1 and not makes:
            out[f] = ("ctor", top[0])
    for f, n in img.exports.items():
        m = re.match(r"\?\?_?[0-9A-Z](\w+)@@", n) or re.match(r"\?\w+@(\w+)@@[A-Z]", n)
        if m:
            out[f] = ("export", m.group(1))
    return out


class Extent(NamedTuple):
    path: str
    core: tuple[int, int]  # the first and the last function pinned to the file
    start: int
    start_why: str
    start_exact: bool
    end: int
    end_why: str
    end_exact: bool


def short(path: str) -> str:
    return path.rsplit("\\", 1)[-1]


def extents(img: Image) -> tuple[list[Extent], list[str]]:
    lab = labels(img)
    _, stat = initialisers(img)
    at = {s: i for i, s in enumerate(img.starts)}
    uses: dict[str, set[int]] = defaultdict(set)
    for a, p in img.paths().items():
        if not p.lower().endswith(".h"):
            for _, f in img.users.get(a, []):
                uses[p].add(f)
    pinned = {f: p for p, fs in uses.items() for f in fs}
    refs: dict[int, set[int]] = defaultdict(set)  # function: who refers to it, through a vtable too
    first: dict[str, int] = {}  # class: the first function that stores its vtable
    for t, us in img.users.items():
        by = {f for _, f in us}
        if t in at:
            refs[t] |= by
        elif t in img.vtables:
            c, targets = img.vtables[t]
            first[c] = min(first.get(c, min(by)), min(by))
            for s in targets:
                refs[s] |= by

    lowest: dict[str, int] = {}  # class: its first function of its own
    for f in sorted(lab):
        if img.size.get(f, 0) >= 16:
            lowest.setdefault(lab[f][1], f)

    def opens(f: int, x: str, core: set[int]) -> bool:
        """f begins another class's own code: that class's vtable is first stored
        next to it, and more of the class's functions follow. Not so if the file
        already holds several classes derived from its own (EEMessage.cpp)."""
        how, c = lab.get(f, ("", ""))
        if not how or "?$" in c or x in c.split("@"):
            return False
        if x in img.bases[c] and len({lab[g][1] for g in core if g in lab and x in img.bases[lab[g][1]]}) > 2:
            return False
        if how == "export":
            return True
        i = at[f]
        near = img.starts[max(0, i - 2)]
        more = sum(lab.get(g, ("", ""))[1] == c and img.size[g] >= 16 for g in img.starts[i:i + 12])
        return near <= first.get(c, 0) <= img.starts[min(i + 2, len(img.starts) - 1)] and lowest.get(c, 0) >= near and more >= 2

    of: dict[str, set[int]] = defaultdict(set)  # class: its functions
    for f, (_, c) in lab.items():
        of[c].add(f)

    def solely(f: int, by: set[int]) -> str:
        """The class of f, if only by uses it: a helper that may be in the same file."""
        c = lab.get(f, ("", ""))[1]
        users = {u for g in of.get(c, ()) for u in refs[g]} - of.get(c, set())
        return c if users and users <= by else ""

    def reached(fns: list[int], by: set[int]) -> list[int]:
        """Those of fns that by refers to, directly or through the others. An
        object's code is one piece, so what lies between by and one of them is its too."""
        known, left = set(by), set(fns)
        while more := {f for f in left if refs[f] & known}:
            known |= more
            left -= more
        return [f for f in fns if f not in left]

    out: list[Extent] = []
    problems: list[str] = []
    for path, fs in uses.items():
        x = short(path).rsplit(".", 1)[0]
        a, b = at[min(fs)], at[max(fs)]
        for f in img.starts[a:b]:
            if pinned.get(f, path) != path:
                problems.append(f"{f:08x} uses {short(pinned[f])} inside {short(path)}")
        own = {f for f, (_, c) in lab.items() if c.split("@")[0] == x} | fs

        def walk(i: int, step: int) -> int:
            """The furthest function of the file's own class before another object's evidence."""
            far = i
            j = i + step
            while 0 <= j < len(img.starts):
                f = img.starts[j]
                if f in stat or pinned.get(f, path) != path or (f not in own and lab.get(f, ("",))[0] == "export"):
                    break
                if f in own:
                    far = j
                j += step
            return far

        def who(f: int) -> str:
            if f in stat:
                return "static initialisers"
            return short(pinned[f]) if f in pinned else ":".join(lab.get(f, ("", "no class")))

        a, b = walk(a, -1), walk(b, 1)
        inside = set(img.starts[a:b + 1])
        core = (img.starts[a], img.starts[b])
        # upwards: past functions that have no evidence of their own
        j = a - 1
        while j >= 0 and not (img.starts[j] in stat or img.starts[j] in pinned or img.starts[j] in lab):
            j -= 1
        gap = img.starts[j + 1:a]
        its = reached(gap, inside)
        start = its[0] if its else core[0]
        rest = [g for g in gap if g < start]
        before = img.starts[max(j, 0)]
        if j >= 0 and before in stat:
            while j >= 0 and img.starts[j] in stat:
                j -= 1
            start_ok = not rest
            why = f"static initialisers from {img.starts[j + 1]:08x}"
            if gap:
                why += f", then {len(gap)} functions " + ("up to one it uses" if start_ok else f"({len(rest)} of unknown file)")
            if start_ok:
                start = img.starts[j + 1]
        else:
            start_ok = all(refs[g] for g in rest)
            why = f"{start:08x} follows {before:08x} ({who(before)})"
            if rest:
                why += f" and {len(rest)} functions " + ("it doesn't use" if start_ok else "of unknown file")
        # downwards: to the next object's first evidence
        j = b + 1
        while j < len(img.starts) and not (img.starts[j] in stat or img.starts[j] in pinned or opens(img.starts[j], x, inside)):
            j += 1
        tail = img.starts[b + 1:j]
        its = reached(tail, inside)
        last = its[-1] if its else core[1]
        rest = [t for t in tail if t > last]
        end = last + img.size[last]
        end_ok = j < len(img.starts) and not rest
        ewhy = f"next is {img.starts[j]:08x} ({who(img.starts[j])})" if j < len(img.starts) else "nothing known follows"
        if rest:
            ewhy += f" after {len(rest)} functions of unknown file"
        elif tail:
            ewhy += f", and it uses {last:08x} just before"
        for g, nearby in ((before, True), (img.starts[min(j, len(img.starts) - 1)], False)):
            if g in stat or g in pinned:
                continue
            if c := solely(g, inside | set(tail)):
                if nearby:
                    start_ok = False
                    why += f"; {c} is used by it alone and may be its own"
                else:
                    end_ok = False
                    ewhy += f"; {c} is used by it alone and may be its own"
        # its own class's code on the far side of the initialisers: they're in the middle of the file
        for i, step in ((at[core[0]], -1), (at[core[1]], 1)):
            seen = False
            while 0 <= i + step < len(img.starts):
                i += step
                f = img.starts[i]
                if f in pinned and pinned[f] != path or f in stat and seen and img.starts[i - step] not in stat:
                    break
                seen = seen or f in stat
                if seen and f in own and img.size[f] >= 120:
                    if step < 0:
                        start_ok = False
                        why += f"; but {f:08x} before them is its class's too"
                    else:
                        end_ok = False
                        ewhy += f"; but {f:08x} after them is its class's too"
                    break
        if not any(c.split("@")[0] == x for c in of):
            start_ok = end_ok = False
            why = "no class has its name, so classes next to it may be its own; " + why
        out.append(Extent(path, core, start, why, start_ok, end, ewhy, end_ok))
    out.sort(key=lambda e: e.core)
    for k, (e, g) in enumerate(zip(out, out[1:])):
        e = out[k]
        if e.core[1] < g.start < e.end <= g.core[0]:
            # both use what lies between them: neither's
            both = f"; {g.start:08x}-{e.end:08x} is used by both files"
            out[k] = e._replace(end=g.start, end_why=e.end_why + both, end_exact=False)
            out[k + 1] = g._replace(start=e.end, start_why=g.start_why + both, start_exact=False)
        elif e.end > g.start:
            problems.append(f"{short(e.path)} {e.start:08x}-{e.end:08x} overlaps {short(g.path)} from {g.start:08x}")
    return out, problems


def rows_of(ext: list[Extent], found: list[Call]) -> list[Row]:
    lines: dict[str, list[int]] = defaultdict(list)
    for c in found:
        lines[c.path].append(c.line)
    out: list[Row] = []
    for e in ext:
        ls = lines.get(e.path, [])
        n = f"lines {min(ls)}-{max(ls)}" if len(ls) > 1 else f"line {ls[0]}" if ls else "no line"
        out.append(Row(e.start, e.end, "file" if e.start_exact and e.end_exact else "part", e.path,
                       f"its path ({n}); start: {e.start_why}; end: {e.end_why}"))
    return out


def names(img: Image, found: list[Call]) -> list[tuple[int, str, str]]:
    """Strings that begin with Class::Member, and the functions that use them.
    Not the conditions that ESVerify gets: those name what's called."""
    conditions = {c.text for c in found}
    out: list[tuple[int, str, str]] = []
    lab = labels(img)
    for a, us in img.users.items():
        m = NAMED.match(img.string(a))
        if not m or img.string(a) in conditions:
            continue
        fs = {f for _, f in us}
        for f in sorted(fs):
            how, c = lab.get(f, ("", ""))
            why = f"string {a:08x}, used by {len(fs)} function{'s' if len(fs) > 1 else ''}"
            out.append((f, m.group(1), why + (f"; {how} of {c}" if c else "")))
    return sorted(out)


# --- config/<module>/objects.tsv ---

def read(mod: modules.Module, err: list[str]) -> list[Row]:
    path = mod.config / "objects.tsv"
    out: list[Row] = []
    for i, raw in enumerate(path.read_text().splitlines() if path.exists() else [], 1):
        if not raw.strip() or raw.startswith("#"):
            continue
        c = raw.split("\t")
        where = f"{mod.name}/objects.tsv:{i}"
        if len(c) != 5:
            err.append(f"{where}: want 5 tab-separated columns")
            continue
        try:
            r = Row(int(c[0], 16), int(c[1], 16), c[2], c[3], c[4])
        except ValueError:
            err.append(f"{where}: bad address")
            continue
        if not mod.text[0] <= r.start < r.end <= mod.text[1]:
            err.append(f"{where}: empty, or outside .text")
        if r.kind not in KINDS:
            err.append(f"{where}: kind {r.kind!r} not one of {', '.join(KINDS)}")
        if not r.evidence.strip() or r.evidence.strip().upper().startswith("TODO"):
            err.append(f"{where}: no evidence")
        out.append(r)
    for a, b in zip(out, out[1:]):
        if (a.start, -a.end) > (b.start, -b.end):
            err.append(f"{mod.name}/objects.tsv: {b.start:08x} isn't sorted")
    coarse = [r for r in out if r.kind in ("dir", "group")]
    fine = [r for r in out if r.kind in ("file", "part")]
    for some in (coarse, fine):
        for a, b in zip(some, some[1:]):
            if b.start < a.end:
                err.append(f"{mod.name}/objects.tsv: {b.name} at {b.start:08x} overlaps {a.name}")
    for f in fine:
        for d in coarse:
            if d.start < f.end and f.start < d.end and (
                    f.start < d.start or f.end > d.end or (d.kind == "dir" and not f.name.startswith(d.name))):
                err.append(f"{mod.name}/objects.tsv: {short(f.name)} at {f.start:08x} doesn't fit in {d.name}")
    return out


def check() -> int:
    err: list[str] = []
    n = Counter(r.kind for m in modules.load().values() for r in read(m, err))
    for e in err:
        print(e, file=sys.stderr)
    print("objects: errors" if err else "objects: ok, " + ", ".join(f"{n[k]} {k}" for k in KINDS), file=sys.stderr)
    return 1 if err else 0


def write(path: Path, head: str, lines: list[str]) -> None:
    path.write_text(head + "\n" + "".join(l + "\n" for l in lines))


def runs(img: Image, found: list[Call]) -> list[str]:
    _, stat = initialisers(img)
    lab = labels(img)
    uses = {c.function: short(c.path) for c in found if not c.path.lower().endswith(".h")}
    cuts = [i for i, s in enumerate(img.starts) if s in stat and (i == 0 or img.starts[i - 1] not in stat)]
    lines: list[str] = []
    for i, j in zip([0, *cuts], [*cuts, len(img.starts)]):
        if i == j:
            continue
        what: list[str] = []
        for f in img.starts[i:j]:
            if f in uses:
                what.append(f"[{uses[f]}]")
            elif f in lab and "?$" not in lab[f][1] and img.size[f] >= 45:
                what.append(lab[f][1])
        end = img.starts[j] if j < len(img.starts) else img.text[1]
        lines.append(f"{img.starts[i]:08x}\t{end:08x}\t{j - i}\t{' '.join(dict.fromkeys(what))}")
    return lines


def report(mod: modules.Module, propose: bool) -> int:
    img = load(mod)
    found = calls(img)
    ext, problems = extents(img)
    proposed = rows_of(ext, found)
    if propose:
        for r in proposed:
            print(f"{r.start:08x}\t{r.end:08x}\t{r.kind}\t{r.name}\t{r.evidence}")
        for p in problems:
            print(f"objects: {p}", file=sys.stderr)
        return 0
    write(mod.map / "calls.tsv", "site\tfunction\tpath\tline\tcallee\ttext",
          [f"{c.site:08x}\t{c.function:08x}\t{c.path}\t{c.line}\t{c.callee}\t{c.text!r}" for c in found])
    write(mod.map / "names.tsv", "function\tname\tevidence", [f"{f:08x}\t{n}\t{w}" for f, n, w in names(img, found)])
    cut = runs(img, found)
    write(mod.map / "objects-runs.tsv", "start\tend\tfunctions\tpaths and classes, in order", cut)

    err: list[str] = []
    have = {r.name: r for r in read(mod, err)}
    for r in proposed:
        h = have.get(r.name)
        if h is None:
            err.append(f"{short(r.name)}: not in config/{mod.name}/objects.tsv")
        elif h[:3] != r[:3]:
            err.append(f"{short(r.name)}: config has {h.start:08x}-{h.end:08x} {h.kind}, "
                       f"the evidence says {r.start:08x}-{r.end:08x} {r.kind}")
    err += problems
    table, _ = initialisers(img)
    back = sum(b < a for a, b in zip(table, table[1:]))
    by = Counter(c.callee for c in found)
    print(f"{mod.name}: {len(found)} calls with a path and a line, {len({c.path for c in found})} paths; "
          f"to {', '.join(f'{k} ({n})' for k, n in by.most_common(3))}, {len(by)} callees in all")
    print(f"{mod.name}: {len(table)} dynamic initialisers, {back} steps back; {len(cut)} runs")
    print(f"{mod.name}: {len(ext)} files placed, {sum(r.kind == 'file' for r in proposed)} with both ends")
    for e in err:
        print(f"objects: {e}", file=sys.stderr)
    return 1 if err else 0


def witness() -> int:
    """The files' order and ends in ee against the expansion's, found the same way."""
    ours, _ = extents(load(modules.load()["ee"]))
    theirs, problems = extents(Image(WITNESS, None))
    there = {short(e.path): e for e in theirs}
    order = [short(e.path) for e in ours if short(e.path) in there]
    same = order == [short(e.path) for e in theirs if short(e.path) in set(order)]
    print(f"witness: {len(order)} of {len(ours)} files in both, in {'the same' if same else 'another'} order; "
          f"only there: {', '.join(sorted(set(there) - set(order))) or 'none'}")
    n = Counter((e.start_exact and there[short(e.path)].start_exact, e.end_exact and there[short(e.path)].end_exact)
                for e in ours if short(e.path) in there)
    print(f"witness: starts exact in both {n[True, True] + n[True, False]}, ends {n[True, True] + n[False, True]}, both {n[True, True]}")
    for e in ours:
        o = there.get(short(e.path))
        if o:
            print(f"{short(e.path)}\t{e.start:08x}-{e.end:08x}\t{o.start:08x}-{o.end:08x}\t{e.end - e.start}\t{o.end - o.start}\n"
                  f"\t{e.start_why} | {o.start_why}\n\t{e.end_why} | {o.end_why}")
    for p in problems:
        print(f"witness: {p}", file=sys.stderr)
    return 0


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--check", action="store_true")
    ap.add_argument("--propose", action="store_true")
    ap.add_argument("--witness", action="store_true")
    args = ap.parse_args()
    if args.check:
        return check()
    if args.witness:
        return witness()
    return report(modules.current(), args.propose)


if __name__ == "__main__":
    sys.exit(main())
