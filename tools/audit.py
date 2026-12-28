"""The functions of ours that no name places in the original: functors, comparators,
constructors, template instances (make match runs it; docs/DECOMPILING.md,
"Helpers without a name").

tools/fcompare.py compares a function that calls such a helper, and says "match"
whatever the helper does: the original's callee has no name either. Here the
helper is compared with what is at the address that the original calls.

1. What a matching function calls, place for place: ours has to match there, and
   then what it calls in turn.
2. An equivalent's callees aren't in the same places. A helper that 1 didn't find has
   to match one of the functions that the original calls there.
3. A virtual function is where another object's vtable of its class has it.
4. What is left of ours that isn't inline has no address at all: nobody compares
   it, and the hook leaves the original's in. It needs a name in symbols.tsv.

One that doesn't match gets a name in symbols.tsv and a row in equiv.tsv, with a test, as any
other function. One that the original has only inline, or doesn't have at all, has a row in
config/<module>/helpers.tsv: symbol (* stands for anything), and what is inline where. An address
name in a template's member is checked, too: the hook takes every instance of it for the function
at that address.
"""
from __future__ import annotations

import difflib
import functools
import json
import multiprocessing
import re
import struct
from collections import defaultdict
from collections.abc import Iterable
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path
from typing import NamedTuple

import fcompare
import learn
import modules

NOWHERE = 0         # the address of a helper that the original has only inline
THUNK = 32          # the most bytes of a function that only hands its parameters on
UNLIKE = 0.4        # how much of the only function it can be has to be like ours

# forked, so that each has the tables that are loaded here
Pool = functools.partial(ProcessPoolExecutor, mp_context=multiprocessing.get_context("fork"))


class Ref(NamedTuple):
    offset: int     # of the address, in the function
    name: str       # as COFF has it; a static one's with its file (learn.static_scope)
    relative: bool  # a call, not a pointer


class Fact(NamedTuple):
    """One of our functions, as tools/fcompare.py found it."""
    name: str
    address: int    # by a name; 0: no name places it
    verdict: str
    refs: list[Ref]
    own: bool = False           # in a .cpp, not inline or a template's


class Facts(NamedTuple):
    """One object's."""
    functions: list[Fact]
    virtuals: dict[str, int]    # where its classes' vtables have what may be in another object


class Row(NamedTuple):
    symbol: str
    reason: str


class Finding(NamedTuple):
    name: str
    address: int    # or NOWHERE
    verdict: str
    by: str         # who calls it


def facts(obj: fcompare.Coff, path: Path, placed: dict[fcompare.Function, tuple[int, str]],
          virtuals: dict[str, int]) -> Facts:
    scope = learn.static_scope(path)
    out: list[Fact] = []
    for fn in obj.functions():
        address, verdict = placed.get(fn, (0, ""))
        refs: list[Ref] = []
        for at, (i, typ) in sorted(obj.sections[fn.sec - 1].relocs.items()):
            s = obj.symbols.get(i)
            if s is None or not fn.start <= at < fn.end or typ not in (learn.REL32, learn.DIR32) \
                    or re.match(r"[.$]|\?\?_[C7R]|__real@|__imp_", s.name):
                continue
            refs.append(Ref(at - fn.start, scope * (s.cls == 3) + s.name, typ == learn.REL32))
        own = fn.sec not in obj.inline and not re.match(r"_?\$[EFSD]\d*", fn.name)     # nor a variable's initialiser
        out.append(Fact(scope * obj.is_static(fn) + fn.name, address, verdict, refs, own))
    here = {f.name for f in obj.functions()}
    return Facts(out, {name: at for name, at in virtuals.items() if name not in here})


def facts_path(obj: Path) -> Path:
    return obj.with_suffix(".json")


def save(path: Path, found: Facts) -> None:
    facts_path(path).write_text(json.dumps(found))


def load(path: Path) -> Facts:
    functions, virtuals = json.loads(facts_path(path).read_text())
    return Facts([Fact(n, a, v, [Ref(*r) for r in refs], own) for n, a, v, refs, own in functions], virtuals)


def table(path: Path) -> list[Row]:
    """helpers.tsv."""
    out: list[Row] = []
    for n, line in enumerate(path.read_text().splitlines() if path.exists() else [], 1):
        if not line.strip() or line.startswith("#"):
            continue
        c = line.split("\t")
        if len(c) != 2 or not c[1].strip():
            raise SystemExit(f"{path.name}:{n}: want symbol, reason. A function that the original has goes in symbols.tsv and equiv.tsv")
        if out and c[0] <= out[-1].symbol:
            raise SystemExit(f"{path.name}:{n}: not sorted by symbol, or twice")
        out.append(Row(*c))
    return out


class Table:
    """Which row a helper has that the original has only inline, and which rows are used."""

    def __init__(self, rows: list[Row]) -> None:
        self.exact = {r.symbol: r for r in rows if "*" not in r.symbol}
        self.patterns = [(re.compile(".*".join(map(re.escape, r.symbol.split("*")))), r) for r in rows if "*" in r.symbol]
        self.unused = dict.fromkeys(rows)

    def find(self, name: str) -> Row | None:
        row = self.exact.get(name) or next((r for p, r in self.patterns if p.fullmatch(name)), None)
        if row is not None:
            self.unused.pop(row, None)
        return row


# --- in a process of its own: one Exe, and the objects it was asked about -----------

@functools.cache
def exe() -> fcompare.Exe:
    return fcompare.Exe()


@functools.cache
def coff(path: str) -> tuple[fcompare.Coff, dict[str, fcompare.Function]]:
    obj = fcompare.Coff(path)
    exe().learn(obj)
    return obj, {learn.static_scope(path) * obj.is_static(f) + f.name: f for f in obj.functions()}


def shapes(code: bytes) -> list[bytes]:
    return [i.shape for i in learn.instructions(code, 0)]


def compare(obj: fcompare.Coff, fn: fcompare.Function, address: int) -> str:
    """As fcompare's, but a call by another name is a match: what it calls is compared there."""
    verdict = fcompare.compare(obj, fn, exe(), address, True)
    return "match" if fcompare.only_names(verdict) else verdict[0]


def verdicts(job: tuple[str, list[tuple[str, int]]]) -> list[tuple[str, int, str]]:
    """Ours, of one object, against the original's at an address."""
    path, pairs = job
    obj, functions = coff(path)
    return [(name, at, compare(obj, functions[name], at)) for name, at in pairs]


def agree(path: str, name: str, address: int, depth: int = 3) -> bool:
    """Whether a helper matches at an address, and so do those of the same object that it calls, place for place."""
    obj, functions = coff(path)
    if (path, name, address) not in _seen:
        _seen[path, name, address] = compare(obj, functions[name], address) == "match"
    if not _seen[path, name, address] or not depth:
        return _seen[path, name, address]
    fn = functions[name]
    for at, (i, typ) in obj.sections[fn.sec - 1].relocs.items():
        s = obj.symbols.get(i)
        if fn.start <= at < fn.end and typ == learn.REL32 and s is not None and s.name in functions and s.name != name:
            place = address + at - fn.start
            target = (place + 4 + struct.unpack("<I", exe().read(place, 4))[0]) & 0xFFFFFFFF
            if target in exe().sizes and not agree(path, s.name, target, depth - 1):
                return False
    return True


_seen: dict[tuple[str, str, int], bool] = {}


def nearest(job: tuple[str, list[tuple[str, dict[int, float]]]]) -> list[tuple[str, list[int], str]]:
    """Which of some of the original's functions is ours: those that match, else the likeliest, else NOWHERE.
    With each of them, how much of it has to be alike."""
    path, asked = job
    obj, functions = coff(path)
    out: list[tuple[str, list[int], str]] = []
    for name, limits in asked:
        fn = functions[name]
        ours = shapes(obj.sections[fn.sec - 1].data[fn.start:fn.end])
        best = (0.0, NOWHERE, "inline")
        same: list[int] = []
        for at, limit in limits.items():
            limit = max(best[0], limit)
            theirs = shapes(exe().read(at, exe().size(at) or 0))
            m = difflib.SequenceMatcher(None, ours, theirs, autojunk=False)
            if m.real_quick_ratio() > limit and m.quick_ratio() > limit and (alike := m.ratio()) > limit:
                best = alike, at, compare(obj, fn, at)
                if best[2] == "match":
                    same.append(at)
                    best = limit, *best[1:]         # another one, too
        if len(same) > 1:           # what they call can tell them apart
            same = [at for at in same if agree(path, name, at)] or same
        out.append((name, same or [best[1]], best[2]))
    return out


def claimed(path: Path) -> list[int]:
    """unwritten.tsv's rows that say that another type's instance is the same code: that has to be one of ours."""
    lines = path.read_text().splitlines() if path.exists() else []
    return [int(c[0], 16) for c in (x.split("\t") for x in lines if x[:1] != "#") if "the same code" in c[2]]


def unlike(addresses: Iterable[int], objs: Iterable[Path]) -> list[int]:
    """Those of the original's functions that no function of ours in any object is like."""
    left = {at: exe().read(at, exe().size(at) or 0).rstrip(b"\x90\xcc") for at in addresses}
    lengths = {len(code) for code in left.values()}
    for path in objs:
        obj, functions = coff(str(path))
        for fn in functions.values():
            code = obj.sections[fn.sec - 1].data[fn.start:fn.end].rstrip(b"\x90\xcc")
            if len(code) not in lengths:
                continue
            filled = {at - fn.start + i for at in obj.sections[fn.sec - 1].relocs if fn.start <= at < fn.end for i in range(4)}
            for at in [a for a, theirs in left.items() if len(theirs) == len(code)
                       and all(x == y or i in filled for i, (x, y) in enumerate(zip(code, theirs)))]:
                if compare(obj, fn, at) == "match":
                    del left[at]
    return sorted(left)


# --- all of a module's objects --------------------------------------------------------

class Audit:
    def __init__(self, mod: modules.Module, objs: Iterable[Path], jobs: int) -> None:
        self.mod = mod
        self.jobs = jobs
        self.exe = exe()
        self.home: dict[str, str] = {}              # the object that has a function's body
        self.homes: dict[str, dict[str, list[Ref]]] = defaultdict(dict)     # all that have it, with what it calls there
        self.refs: dict[str, list[Ref]] = {}
        self.placed: dict[str, int] = {}
        self.called: dict[str, dict[int, str]] = defaultdict(dict)      # by the matching ones: where, and by whom
        self.loose: list[tuple[str, int]] = []      # not the same bytes: whose calls are paired by likeness
        self.verdict: dict[tuple[str, int], str] = {}
        self.guessed: set[tuple[str, int]] = set()  # what was paired by likeness
        self.own: set[str] = set()
        matching: list[tuple[str, int]] = []
        virtuals: dict[str, int] = {}
        for path in objs:
            found = load(path)
            virtuals.update(found.virtuals)
            for f in found.functions:
                if f.own:
                    self.own.add(f.name)
                self.homes[f.name][str(path)] = f.refs
                if f.name not in self.home or f.verdict == "match":
                    self.home[f.name], self.refs[f.name] = str(path), f.refs
                if not f.address:
                    continue
                self.placed[f.name] = f.address
                (matching if f.verdict == "match" else self.loose).append((f.name, f.address))
        for name, at in matching:
            self.follow(name, at)
        for name in virtuals.keys() & self.home.keys() - self.placed.keys():
            self.called[name].setdefault(virtuals[name], "its class's vtable")

    def follow(self, name: str, address: int) -> None:
        """What a function calls that matches at address."""
        for offset, callee, relative in self.refs[name]:
            at = struct.unpack("<I", self.exe.read(address + offset, 4))[0]
            at = (at + address + offset + 4) & 0xFFFFFFFF if relative else at
            if at in self.exe.sizes:
                self.called[callee].setdefault(at, name)

    def targets(self, address: int) -> tuple[int, ...]:
        """The functions that the original's function calls or points at."""
        code = self.exe.read(address, self.exe.size(address) or 0)
        out: dict[int, None] = {}
        for i in learn.instructions(code, address):
            for a in i.addresses:
                for at in (a, (a + address + i.offset + i.size) & 0xFFFFFFFF):
                    if at in self.exe.sizes:
                        out[at] = None
        return tuple(out)

    def by_object(self, items: Iterable[tuple]) -> list[tuple[str, list]]:
        out: dict[str, list] = defaultdict(list)
        for item in items:
            out[self.home[item[0]]].append(item)
        return sorted(out.items(), key=lambda i: -len(i[1]))

    def run(self) -> list[Finding]:
        with Pool(self.jobs) as pool:
            self.spread(pool)
            asked: set[tuple[str, int]] = set()
            by: dict[str, str] = {}
            nowhere: dict[str, str] = {}
            while todo := [x for x in dict.fromkeys(self.loose) if x not in asked]:
                asked.update(todo)
                want: dict[str, dict[int, float]] = defaultdict(dict)
                taken = set(self.placed.values()).union(*self.called.values())
                for name, address in todo:
                    # an address that nothing else of ours has, may look rather different
                    targets = {at: learn.ALIKE if at in taken or not fcompare.unnamed(self.exe.name(at)) else UNLIKE
                               for at in self.targets(address)}
                    for callee in dict.fromkeys(r.name for r in self.refs[name]):
                        if callee in self.home and callee not in self.placed and callee not in self.called:
                            want[callee].update(targets)
                            by.setdefault(callee, name)
                alike: dict[tuple[str, tuple[int, ...]], list[str]] = defaultdict(list)
                found = {n: ats for part in pool.map(nearest, self.by_object(want.items())) for n, ats, _ in part}
                for name in want:                   # in the order of the calls
                    if found[name] == [NOWHERE]:
                        nowhere[name] = by[name]
                    else:
                        alike[by[name], tuple(found[name])].append(name)
                for (who, ats), names in alike.items():
                    # as many instances that look the same as there are of ours: the first is the first
                    for i, name in enumerate(names):
                        at = ats[i if len(names) == len(ats) else 0]
                        self.called[name].setdefault(at, who)
                        self.guessed.add((name, at))
                self.spread(pool)
        proven = {at: n for (n, at), v in self.verdict.items() if v == "match"} | {at: n for n, at in self.placed.items()}
        out = []
        for (name, at), verdict in self.verdict.items():
            if verdict == "match" or any(self.leads(at, to) for n, to in self.verdict if n == name and to != at
                                         and self.verdict[n, to] == "match"):
                continue
            # by likeness only, and another one of ours is that function: then the original has this one inline
            other = (name, at) in self.guessed and proven.get(at, name) != name
            out.append(Finding(name, NOWHERE if other else at, "inline" if other else verdict, self.called[name][at]))
        out += [Finding(n, NOWHERE, "inline", who) for n, who in nowhere.items() if n not in self.called]
        return sorted(out)

    def spread(self, pool: ProcessPoolExecutor) -> None:
        """Every helper that was found somewhere, compared there, and what it calls."""
        while todo := [(n, at) for n, ats in self.called.items() if n in self.home for at in ats
                       if (n, at) not in self.verdict and self.placed.get(n) != at and not self.leads(at, self.placed.get(n))]:
            found = {(n, at): v for part in pool.map(verdicts, self.by_object(todo)) for n, at, v in part}
            # A template's or an inline function's copies differ from object to object, by what is inline in them and
            # whether they're optimised. The linker keeps one, and if one of ours is that, the source is right.
            again: dict[str, list[tuple[str, int]]] = defaultdict(list)
            for (name, at), verdict in found.items():
                for path in self.homes[name] if verdict != "match" else ():
                    if path != self.home[name]:
                        again[path].append((name, at))
            for path, part in zip(again, pool.map(verdicts, again.items())):
                for name, at, verdict in part:
                    if verdict == "match" and found[name, at] != "match":
                        found[name, at] = verdict
                        self.home[name], self.refs[name] = path, self.homes[name][path]
            for (name, at), verdict in found.items():
                self.verdict[name, at] = verdict
                if verdict == "match":
                    self.follow(name, at)
                else:
                    self.loose.append((name, at))

    def leads(self, address: int, to: int | None) -> bool:
        """Whether there's only a call or a jump to another one, which ours calls itself."""
        return to is not None and (self.exe.size(address) or 0) <= THUNK and self.targets(address) == (to,)

    def lost(self) -> list[str]:
        """Our own functions that nothing gives an address (after run(), with all of the module's objects)."""
        return sorted(n for n in self.own if n not in self.placed and n not in self.called)

    def misplaced(self) -> list[tuple[str, int, int]]:
        """Names whose number isn't the address that a matching function calls: (name, number, address)."""
        out: list[tuple[str, int, int]] = []
        for name, ats in self.called.items():
            m = re.search(r"FUN_([0-9a-f]{8})$", fcompare.plain(name))
            if m is None or name in self.exe.exported or not {name, fcompare.plain(name)}.isdisjoint(self.exe.functions) \
                    or self.exe.folded_into(name):
                continue
            number = self.placed.get(name, int(m[1], 16))
            out += [(name, number, at) for at in ats
                    if at != number and number in self.exe.sizes and not self.leads(at, number)]
        return sorted(out)


def check(mod: modules.Module, objs: list[Path], jobs: int, whole: bool, verbose: bool, rows: Table) -> tuple[list[str], str]:
    """What is wrong with the helpers of these objects, and how many were compared; whole: they're all of the module's;
    verbose: with the listings; rows: helpers.tsv, some of which may have been used."""
    audit = Audit(mod, objs, jobs)
    wrong: list[str] = []
    listed = 0
    for f in audit.run():
        if f.address == NOWHERE and rows.find(f.name):
            listed += 1
        elif not whole and (f.address == NOWHERE or (f.name, f.address) in audit.guessed):
            # another object may have a function that matches and calls it, which is sure
            print(f"     -            {f.name}: called by {fcompare.plain(f.by)}, has no match there; make match without SRC is sure")
        elif f.address == NOWHERE:
            wrong.append(f"{f.name}: called by {fcompare.plain(f.by)}, but nothing that the original calls there is like it. "
                         "If it's inline there: a row in helpers.tsv")
        else:
            wrong.append(f"{f.name}: {f.verdict} of {f.address:08x}, which the original's {fcompare.plain(f.by)} calls   "
                         f"({audit.home[f.name]})   <- should match, or have its name in symbols.tsv and a row in equiv.tsv")
            if verbose:
                obj, functions = coff(audit.home[f.name])
                wrong[-1] = "\n".join([wrong[-1], *fcompare.compare(obj, functions[f.name], audit.exe, f.address, True)[1][1:]])
    wrong += [f"{name}: the number in its name isn't {at:08x}, where the original has it: the hook would bind it to "
              f"{number:08x}. Name it in symbols.tsv" for name, number, at in audit.misplaced()]
    if whole:
        wrong += [f"{name}: nothing says where the original has it. Name it in symbols.tsv" for name in audit.lost()
                  if not rows.find(name)]
        wrong += [f"unwritten.tsv: {at:08x} is said to be the same code as another type's, and no function of ours is"
                  for at in unlike(claimed(mod.config / "unwritten.tsv"), objs)]
        for row in rows.unused:
            print(f"     -            helpers.tsv: {row.symbol} isn't needed now")
    same = sum(v == "match" for v in audit.verdict.values())
    return wrong, f"{same} helpers match, {listed} are inline in the original (helpers.tsv)"
