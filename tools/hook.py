#!/usr/bin/env python3
"""The hook DLL and its loader, built with VC6 (docs/HOOK.md).

  hook.py build [-v]   src/<module>/ compiled with the game's flags and compared
                       with the original; config/<module>/hooks.tsv brought up to
                       date; then hook/, the tables and the objects linked:
                       build/hook/tdhook.dll and build/hook/tdload.exe.
                       -v: also which name shares which address, and what ours
                       calls that the original has no function for
  hook.py check        every hooks.tsv well-formed, and agreeing with equiv.tsv
                       (CI runs it; no game needed)
  hook.py place MOD    (build's own) a module's functions, verdicts and names, as JSON

One DLL serves every module. Our functions use the original's functions, data
and imports by name, and the original's modules move, so the DLL holds for each
module a shadow: an uninitialised section as large as the module's image. A name
of the original's is linked to its place in the shadow, so the linker leaves a
base relocation at each use, and hook.cpp points each of them at the module once
that is loaded. place() finds a name's address; bind() applies it.
"""
from __future__ import annotations

import argparse
import bisect
import contextlib
import functools
import hashlib
import io
import json
import os
import re
import struct
import subprocess
import sys
from collections.abc import Callable
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from typing import NamedTuple, TextIO, TypedDict

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import compiled  # noqa: E402
import fcompare  # noqa: E402    ($TD_MODULE decides whose: only cmd_place uses that)
import learn  # noqa: E402
import match  # noqa: E402
import modules  # noqa: E402
import overrides  # noqa: E402
import symbols  # noqa: E402
from learn import DIR32, REL32, static_scope  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
HOOK = ROOT / "hook"
OUT = ROOT / "build" / "hook"
VC6 = ROOT / "tools" / "vc6.sh"
OUR_FLAGS = ["/nologo", "/c", "/W3", "/O1", "/G6", "/MD"]
LIBS = ["msvcrt.lib", "kernel32.lib", "user32.lib"]
STATUS = ("match", "equiv", "fix")
JUMP = 5            # jmp rel32
FIXES = b"TD_FIXES"     # defined for the hook only, so make match compares the original's


class HookError(Exception):
    pass


# --- config/<module>/hooks.tsv --------------------------------------------------

class Row(NamedTuple):
    address: int
    name: str
    status: str
    note: str


HEADER = """\
# The functions the hook DLL replaces with ours (docs/HOOK.md), sorted by address.
# make hook writes this file from what src/{mod}/ defines and make match finds. By hand:
# only the status fix, and its note.
# Columns: address	name	status	note
# name: - if symbols.tsv or instances/ have one for the address, or if it's in the name, FUN_ and the
# address, which src/{mod}/ has once.
# status: match (byte for byte), equiv (equiv.tsv has the reason) or fix (deliberately
# not the original: a bug in it, which the port fixes too; the note says which).
"""


def table_path(mod: str) -> Path:
    return modules.CONFIG / mod / "hooks.tsv"


def load_table(mod: str) -> list[Row]:
    path = table_path(mod)
    rows: list[Row] = []
    if not path.exists():
        return rows
    last = -1
    for n, line in enumerate(path.read_text().splitlines(), 1):
        if not line.strip() or line.startswith("#"):
            continue
        where = f"{mod}/hooks.tsv:{n}"
        c = line.split("\t")
        if len(c) != 4:
            raise HookError(f"{where}: want address, name, status, note")
        try:
            addr = int(c[0], 16)
        except ValueError:
            raise HookError(f"{where}: bad address {c[0]!r}")
        if addr <= last:
            raise HookError(f"{where}: not sorted, or twice (make hook writes it anew)")
        if c[2] not in STATUS:
            raise HookError(f"{where}: status is one of {', '.join(STATUS)}")
        if c[2] == "fix" and not c[3].strip():
            raise HookError(f"{where}: fix needs its reason in the note")
        last = addr
        rows.append(Row(addr, c[1], c[2], c[3]))
    return rows


def named(mod: str) -> set[int]:
    """The addresses that the module's own tables have a name for."""
    config = modules.CONFIG / mod
    return {int(line[:8], 16) for path in (config / "symbols.tsv", *config.glob("instances/*.tsv")) if path.exists()
            for line in path.read_text().splitlines() if re.match(r"[0-9a-f]{8}\t", line)}


def save_table(mod: str, rows: list[Row]) -> None:
    """With the names that nothing else gives by the address: the file has a limit (tools/guard.py)."""
    elsewhere = named(mod)
    lines = [f"{r.address:08x}\t{'-' if r.address in elsewhere or f'{r.address:08x}' in r.name else r.name}\t"
             f"{r.status}\t{r.note}\n" for r in rows]
    text = HEADER.format(mod=mod) + "".join(lines)
    path = table_path(mod)
    if not path.exists() or path.read_text() != text:
        path.write_text(text)
        print(f"hook: {path.relative_to(ROOT)} written, {len(rows)} functions")


def equivalents(mod: str) -> dict[int, match.Equivalent]:
    return match.equivalents(modules.CONFIG / mod / "equiv.tsv")


class Probe(NamedTuple):
    site: int
    callee: str
    name: str


def load_probes(mod: str) -> list[Probe]:
    """config/<module>/probes.tsv: a call or a vtable's slot in the original, what it calls, ours in hook/<module>/."""
    path = modules.CONFIG / mod / "probes.tsv"
    rows: list[Probe] = []
    if not path.exists():
        return rows
    for n, line in enumerate(path.read_text().splitlines(), 1):
        if not line.strip() or line.startswith("#"):
            continue
        c = line.split("\t")
        if len(c) != 4 or not c[3].strip() or not re.fullmatch("[0-9a-f]{8}", c[0]):
            raise HookError(f"{mod}/probes.tsv:{n}: want address, callee, probe, note")
        if rows and int(c[0], 16) <= rows[-1].site:
            raise HookError(f"{mod}/probes.tsv:{n}: not sorted")
        rows.append(Probe(int(c[0], 16), c[1], c[2]))
    return rows


def cmd_check(args: argparse.Namespace) -> None:
    total = 0
    for mod in modules.load():
        rows, known = load_table(mod), equivalents(mod)
        load_probes(mod)
        for r in rows:
            if (r.status == "equiv") != (r.address in known) and r.status != "fix":
                raise HookError(f"{mod}/hooks.tsv: {r.address:08x} {r.name} is {r.status}, "
                                f"{'and' if r.address in known else 'but not'} in equiv.tsv (make hook)")
        total += len(rows)
        unwritten = modules.CONFIG / mod / "unwritten.tsv"
        lines = [x for x in unwritten.read_text().splitlines() if x[:1] != "#"] if unwritten.exists() else []
        nobodys = [int(x.split("\t")[0], 16) for x in lines]
        if nobodys != sorted(set(nobodys)):
            raise HookError(f"{mod}/unwritten.tsv isn't sorted, or has an address twice")
        for a in set(nobodys) & {r.address for r in rows}:
            raise HookError(f"{mod}/unwritten.tsv: we have {a:08x} (hooks.tsv)")
    print(f"hooks: {total} functions, ok")


# --- compiling ------------------------------------------------------------------

def compile_sources(sources: list[Path], flags: Callable[[Path], list[str]], outdir: Path) -> list[Path]:
    """Each source to outdir/NAME.obj, unless that is what it is (tools/compiled.py)."""
    def one(cpp: Path) -> Path:
        obj = outdir / f"{cpp.stem}.obj"
        good, words = compiled.source(cpp, obj, flags(cpp))
        if words:
            print(words)
        if not good:
            raise HookError(f"{cpp.relative_to(ROOT)} doesn't compile")
        return obj

    with ThreadPoolExecutor(match.JOBS) as pool:
        return list(pool.map(one, sources))


# --- what a module's names are (its own process: fcompare works on one module) ----

class Placed(TypedDict):
    symbol: str
    name: str
    address: int
    verdict: str


class Facts(TypedDict):
    stamp: int
    imports: dict[str, int]         # "?f@C@@..." or "malloc": the slot
    exports: dict[str, int]         # by mangled name
    names: dict[str, int]           # config/symbols.tsv, names folded into those, and what the vtables place
    vtables: dict[str, int]         # by mangled name, from config/<module>/classes.tsv
    sizes: dict[str, int]           # of functions, by address (JSON's keys are strings)
    probes: dict[str, int]          # a call, or a vtable's slot: what it calls or holds (0: neither)
    learned: dict[str, int]         # see tools/learn.py
    conflicts: list[str]
    checked: int                    # names that the equivalents gave right (tools/learn.py)
    functions: list[Placed]


def cmd_place(args: argparse.Namespace) -> None:
    if modules.current().name != args.module:
        raise HookError(f"place {args.module} needs TD_MODULE={args.module}")
    exe = fcompare.Exe()
    if not exe.sizes:
        raise HookError(f"no build/map/{args.module}/functions.tsv: make map MOD={args.module}")
    import pefile
    exe.pe.parse_data_directories(directories=[pefile.DIRECTORY_ENTRY["IMAGE_DIRECTORY_ENTRY_IMPORT"]])
    functions: list[Placed] = []
    found: dict[int, int] = {}          # the size of what matches, for the functions that Ghidra hasn't found
    learner = learn.Learner(exe, match.JOBS)
    known = equivalents(args.module)
    for path in args.objects:
        exe.learn(fcompare.Coff(path))

    def compared(path: Path) -> list[tuple[int, str]]:
        """Where each function of an object is in the original, and the verdict; (0, "") for the others."""
        obj, out = fcompare.Coff(path), []
        for fn in obj.functions():
            addr = exe.exported.get(fn.name) or exe.exported.get(fcompare.plain(fn.name)) or exe.place(fn.name)
            out.append((0, "") if addr is None else (addr, fcompare.compare(obj, fn, exe, addr)[0]))
        return out

    for path, verdicts in zip(args.objects, learn.forked(compared, args.objects, match.JOBS)):
        obj = fcompare.Coff(path)
        learner.add_object(obj, path)
        for fn, (addr, verdict) in zip(obj.functions(), verdicts):
            plain = fcompare.plain(fn.name)
            if addr:
                static = obj.is_static(fn)
                functions.append(Placed(symbol=static_scope(path) * static + fn.name, name=plain, address=addr, verdict=verdict))
                body = learn.Body(obj, fn, static_scope(path))
                learner.known[functions[-1]["symbol"]] = addr
                learner.verdicts.setdefault((functions[-1]["symbol"], addr), verdict)       # bodies has the first, too
                if verdict == "match":
                    learner.matching(body, addr)
                    found.setdefault(addr, fn.end - fn.start)
                elif addr in known and verdict not in ("reloc", "cases", "casts"):
                    learner.equivalents.append((body, addr))
    names = {s.name: s.address for s in symbols.load()}
    names.update({n: names[to] for n, to in exe.folded.items() if to in names})
    for path in args.objects:           # overrides and destructors, by the vtables
        for s in fcompare.Coff(path).symbols.values():
            plain = fcompare.plain(s.name) if s.name.startswith("?") else ""
            if plain and s.name not in names and plain not in names \
                    and (at := exe.overrides.address(plain, s.name)) is not None:
                names[s.name] = at
    learner.known.update(exe.exported)
    learner.suggest()
    probes: dict[str, int] = {}
    for p in load_probes(args.module):
        code = exe.read(p.site, JUMP)
        pointer = struct.unpack_from("<I", code)[0]
        inside = modules.current().base <= pointer < modules.current().end
        probes[str(p.site)] = pointer if inside else \
            p.site + JUMP + struct.unpack("<i", code[1:])[0] if code[0] == 0xE8 else 0
    print(json.dumps(Facts(
        stamp=exe.pe.FILE_HEADER.TimeDateStamp,
        imports={i.name.decode(): i.address for d in getattr(exe.pe, "DIRECTORY_ENTRY_IMPORT", [])
                 for i in d.imports if i.name},
        exports=exe.exported, names=names, vtables=vtables(args.module),
        sizes={str(a): s for a, s in (found | exe.sizes).items()}, probes=probes, functions=functions,
        learned=learner.learned, conflicts=learner.conflicts, checked=learner.right)))


def vtables(mod: str) -> dict[str, int]:
    """??_7Class@@6B@, and ??_7Class@@6BBase@@@ for a class with several, to their addresses. A template's
    is under its plain name, Class<T>::vftable, if it has one."""
    rows = [l.split("\t") for l in (modules.CONFIG / mod / "classes.tsv").read_text().splitlines()
            if l and not l.startswith(("#", "vtable\t"))]
    count: dict[str, int] = {}
    for r in rows:
        count[r[1]] = count.get(r[1], 0) + 1
    out: dict[str, int] = {}
    for addr, cls, offset, *rest in rows:
        if not re.fullmatch(r"\w+", cls):
            if count[cls] == 1:     # a template's mangled name isn't its RTTI's
                out[f"{overrides.spelled(cls)}::vftable"] = int(addr, 16)
            continue
        if count[cls] == 1:
            out[f"??_7{cls}@@6B@"] = int(addr, 16)
            continue
        for base in rest[3].split(","):
            name, _, at = base.partition("@")
            if int(at or "0", 16) == int(offset, 16) and re.fullmatch(r"\w+", name):
                out[f"??_7{cls}@@6B{name}@@@"] = int(addr, 16)
    return out


def facts_key(objs: list[Path]) -> str:
    """The contents of all that facts() depends on, as one hash."""
    h = hashlib.sha256(sys.version.encode())
    files = [p for d in (modules.CONFIG, ROOT / "build" / "map") for p in d.rglob("*.tsv")]
    files += [m.path for m in modules.load().values() if m.path.exists()]
    for p in [*sorted(files), *sorted((ROOT / "tools").glob("*.py")), *objs]:
        data = p.read_bytes()
        if p.suffix == ".obj":
            data = data[:4] + data[8:]      # without the time it was compiled
        h.update(f"{p.absolute()}\0{len(data)}\0".encode())
        h.update(data)
    return h.hexdigest()[:32]


def facts(mod: str, objs: list[Path]) -> Facts:
    """What `place` says, or said when everything was the same: it takes a while,
    and both the hook and the tests need it."""
    store = ROOT / "build" / "facts" / mod
    kept = store / f"{facts_key(objs)}.json"
    if kept.exists():
        return json.loads(kept.read_text())
    out = place(mod, objs)
    store.mkdir(parents=True, exist_ok=True)
    for old in sorted(store.glob("*.json"), key=lambda p: p.stat().st_mtime)[:-3]:
        old.unlink(missing_ok=True)
    new = kept.with_suffix(f".{os.getpid()}")
    new.write_text(json.dumps(out))
    new.replace(kept)       # at once: another may be reading
    return out


def place(mod: str, objs: list[Path]) -> Facts:
    r = subprocess.run([sys.executable, "-I", __file__, "place", mod, *map(str, objs)],
                       capture_output=True, text=True, env={**os.environ, "TD_MODULE": mod})
    if r.returncode:
        raise HookError(f"{mod}: {(r.stderr or r.stdout).strip()}")
    return json.loads(r.stdout)


class Module:
    """One of the game's modules that has code of ours: its facts, and where a name is."""

    def __init__(self, info: modules.Module, objs: list[Path]) -> None:
        self.info = info
        self.name = info.name
        self.objs = objs
        self.facts = facts(info.name, objs)
        self.places: dict[str, int | None] = {}         # what place() has found: each is asked for in every object

    def inside(self, addr: int) -> bool:
        return self.info.base <= addr < self.info.end

    def place(self, symbol: str) -> int | None:
        """The original's address of a symbol of ours or one ours uses, or None."""
        if symbol not in self.places:
            self.places[symbol] = self.find(symbol)
        return self.places[symbol]

    def find(self, symbol: str) -> int | None:
        f = self.facts
        if symbol in f["exports"]:
            return f["exports"][symbol]
        if symbol.startswith("??_7"):
            for name in (symbol, fcompare.plain(symbol)):
                if name in f["vtables"]:
                    return f["vtables"][name]
            m = re.match(r"\?\?_7Class_([0-9a-f]{8})@@6B", symbol)
            return int(m.group(1), 16) if m else None
        if symbol.startswith(("??_C@", "??_R", "__imp_", "__real@")):
            return None
        # VC6's guard of a function's static variables: symbols.tsv has it without its number, which any header changes
        symbol = re.sub(r"^_?\?\$S\d+@", "?$S@", symbol)
        plain = fcompare.plain(symbol)
        for name in (symbol, plain):        # symbols.tsv may have the mangled one, for an overload
            if name in f["names"]:
                return f["names"][name]
        m = re.search(r"(?:^|::)(?:FUN|DAT)_([0-9a-f]{8})$", plain)
        if m and self.inside(int(m.group(1), 16)):
            return int(m.group(1), 16)
        return None

    def learned(self, symbol: str) -> int | None:
        scope, bar, static = symbol.partition("|")
        a = self.facts["names"].get(f"{static.removeprefix('_')}@{scope}") if bar else None    # symbols.tsv's x@File
        if a is None:
            a = self.facts["learned"].get(symbol)
        return a if a is not None and self.inside(a) else None

    def slot(self, symbol: str) -> int | None:
        """The module's import slot for __imp_X, or for the C function _x."""
        imports = self.facts["imports"]
        n = symbol.removeprefix("__imp_")
        if n.startswith("?") or n in imports:      # Miles exports its names as they are in C
            return imports.get(n)
        n = re.sub(r"@\d+$", "", n)
        return imports.get(n[1:] if n.startswith("_") else n)


# --- COFF objects: ours rewritten, and new ones -----------------------------------

class Sym(NamedTuple):
    name: str
    value: int
    sec: int
    cls: int
    aux: bytes


class Object:
    """An i386 COFF object of VC6's whose symbols can be renamed, added and rebound."""

    def __init__(self, path: Path) -> None:
        self.path = path
        self.d = d = bytearray(path.read_bytes())
        machine, self.nsec, _, self.symoff, self.nsym, opt, _ = struct.unpack_from("<HHIIIHH", d, 0)
        if machine != 0x14C or opt:
            raise HookError(f"{path.name}: not an i386 COFF object")
        self.strings = bytearray(d[self.symoff + 18 * self.nsym:])
        if struct.unpack_from("<I", self.strings, 0)[0] != len(self.strings):
            raise HookError(f"{path.name}: something follows the string table")
        self.symbols: dict[int, Sym] = {}
        i = 0
        while i < self.nsym:
            o = self.symoff + 18 * i
            zero, at = struct.unpack_from("<II", d, o)
            raw = bytes(d[o:o + 8]) if zero else bytes(self.strings[at:self.strings.index(0, at)])
            value, sec, _, cls, aux = struct.unpack_from("<IhHBB", d, o + 8)
            self.symbols[i] = Sym(raw.rstrip(b"\0").decode("latin-1"), value, sec, cls,
                                  bytes(d[o + 18:o + 18 * (1 + aux)]))
            i += 1 + aux
        self.added: dict[str, int] = {}
        self.extra = bytearray()

    def section(self, sec: int) -> tuple[str, int, int, int]:
        """(name, relocations' offset, their number, characteristics) of a section, from 1."""
        o = 20 + 40 * (sec - 1)
        reloff, _, nrel, _, chars = struct.unpack_from("<IIHHI", self.d, o + 24)
        return bytes(self.d[o:o + 8]).rstrip(b"\0").decode("latin-1"), reloff, nrel, chars

    def relocs(self, sec: int) -> list[tuple[int, int, int]]:
        """(where the relocation itself is, its symbol, its type) for each of a section's."""
        _, off, n, _ = self.section(sec)
        return [(off + 10 * k, *struct.unpack_from("<IH", self.d, off + 10 * k + 4)) for k in range(n)]

    def drop(self, sec: int) -> None:
        """A section the linker leaves out: not in the image, without relocations."""
        o = 20 + 40 * (sec - 1)
        chars = struct.unpack_from("<I", self.d, o + 36)[0]
        struct.pack_into("<H", self.d, o + 32, 0)
        struct.pack_into("<I", self.d, o + 36, chars | 0x800)       # IMAGE_SCN_LNK_REMOVE
        if self.d[o:o + 8] == b".drectve":
            self.d[o:o + 8] = b".tddrop\0"      # its /EXPORT: and -defaultlib: aren't for us

    def _string(self, name: str) -> bytes:
        at = len(self.strings)
        self.strings += name.encode("latin-1") + b"\0"
        return struct.pack("<II", 0, at)

    def rename(self, i: int, name: str) -> None:
        """A new name for a symbol defined here, and for everybody (a static's too)."""
        o = self.symoff + 18 * i
        self.d[o:o + 8] = self._string(name)
        self.d[o + 16] = 2

    def undefined(self, name: str) -> int:
        """The index of a new undefined symbol by that name (made once)."""
        if name not in self.added:
            self.added[name] = self.nsym + len(self.extra) // 18
            self.extra += self._string(name) + struct.pack("<IhHBB", 0, 0, 0, 2, 0)
        return self.added[name]

    def forget(self, i: int) -> None:
        """An undefined symbol nothing uses any more: the linker would look for it all the same."""
        o = self.symoff + 18 * i
        struct.pack_into("<IhHB", self.d, o + 8, 0, -1, 0, 3)     # absolute, static

    def rebind(self, reloc: int, symbol: int) -> None:
        struct.pack_into("<I", self.d, reloc + 4, symbol)

    def write(self, path: Path) -> None:
        struct.pack_into("<I", self.d, 12, self.nsym + len(self.extra) // 18)
        struct.pack_into("<I", self.strings, 0, len(self.strings))
        path.write_bytes(self.d[:self.symoff + 18 * self.nsym] + self.extra + self.strings)


class NewObject:
    """A COFF object written from scratch."""
    CODE, DATA, BSS = 0x60500020, 0xC0300040, 0xC0300080

    def __init__(self) -> None:
        self.sections: list[tuple[str, int, bytearray, int, list[tuple[int, str]]]] = []
        self.symbols: list[tuple[str, int, int, int]] = []

    def add(self, name: str, chars: int, size: int = 0) -> int:
        """A section; size for one without data (BSS). Its number."""
        self.sections.append((name, chars, bytearray(), size, []))
        return len(self.sections)

    def put(self, sec: int, data: bytes, name: str = "", refs: dict[int, str] | None = None) -> int:
        """Data at a section's end, by a name, with addresses of others (offset: name) in it."""
        body, relocs = self.sections[sec - 1][2], self.sections[sec - 1][4]
        at = len(body)
        body += data
        relocs += [(at + o, n) for o, n in (refs or {}).items()]
        if name:
            self.define(name, sec, at)
        return at

    def define(self, name: str, sec: int, value: int) -> None:
        self.symbols.append((name, sec, value, 0x20 if self.sections[sec - 1][1] == self.CODE else 0))

    def write(self, path: Path) -> None:
        index = {n: i for i, (n, _, _, _) in enumerate(self.symbols)}
        for *_, relocs in self.sections:
            for _, n in relocs:
                if n not in index:
                    index[n] = len(self.symbols)
                    self.symbols.append((n, 0, 0, 0))
        offset = 20 + 40 * len(self.sections)
        head = body = b""
        for name, chars, data, size, relocs in self.sections:
            raw = offset + len(body)
            if len(relocs) >= 0xFFFF:
                raise HookError(f"{path.name}: too many relocations in {name}")
            head += struct.pack("<8sIIIIIIHHI", name.encode(), 0, 0, size or len(data), 0 if size else raw,
                                raw + len(data) if relocs else 0, 0, len(relocs), 0, chars)
            body += bytes(data) + b"".join(struct.pack("<IIH", o, index[n], DIR32) for o, n in relocs)
        strings, syms = bytearray(4), bytearray()       # not bytes, which would be copied for each of 50,000
        for name, sec, value, typ in self.symbols:
            syms += struct.pack("<IIIhHBB", 0, len(strings), value, sec, typ, 2, 0)
            strings += name.encode("latin-1") + b"\0"
        struct.pack_into("<I", strings, 0, len(strings))
        path.write_bytes(struct.pack("<HHIIIHH", 0x14C, len(self.sections), 0, offset + len(body),
                                     len(self.symbols), 0, 0) + head + body + syms + strings)


# --- which of ours go in --------------------------------------------------------

class Hook(NamedTuple):
    row: Row
    symbol: str
    via: int        # a function under five bytes: where the room for its jump is, else 0


def choose(mod: Module, verbose: bool, objection: Callable[[str], str | None]) -> list[Hook]:
    """The functions of a module to replace, and hooks.tsv brought up to date with them."""
    f, known = mod.facts, equivalents(mod.name)
    fixes = {r.address: r for r in load_table(mod.name) if r.status == "fix"}
    names: dict[int, set[str]] = {}         # an address's exported names: more than one is folding
    for n, a in f["exports"].items():
        names.setdefault(a, set()).add(n)
    rows: dict[int, tuple[Row, str]] = {}
    unlike: list[tuple[int, str]] = []
    for fn in f["functions"]:
        a = fn["address"]
        if a in fixes:
            status, note = "fix", fixes[a].note
        elif fn["verdict"] == "match" and a not in known:
            status, note = "match", ""
        elif a in known and fn["verdict"] not in ("reloc", "cases", "casts"):
            status, note = "equiv", ""
        else:
            unlike.append((a, f"{a:08x} {fn['name']}: {fn['verdict']}, not a match"))
            continue
        if a in rows:       # folded, and ours has more than one of its names: the first that matches
            if verbose and rows[a][1] != fn["symbol"]:
                print(f"hook: {mod.name}:{a:08x} is both {rows[a][0].name} and {fn['name']}")
            if (rows[a][0].status, status) != ("equiv", "match"):
                continue
        rows[a] = (Row(a, fn["name"], status, note), fn["symbol"])
    # a template's member can match in one object and not in another (tools/match.py)
    left = [text for a, text in unlike if a not in rows]
    for a, r in fixes.items():
        if a not in rows:
            raise HookError(f"{mod.name}/hooks.tsv: {a:08x} {r.name} is a fix, but src/{mod.name}/ doesn't define it")
    table = [rows[a][0] for a in sorted(rows)]
    save_table(mod.name, table)

    # Ours replaces every function that shares the address. The same bytes do
    # the same for all of them, an equivalent or a fix perhaps not
    hooked = {r.address: r for r in table}
    for r in table:
        if r.status != "match" and len(names.get(r.address, ())) > 1:
            left.append(f"{r.address:08x} {r.name}: {r.status}, and the linker folded other functions into it")
            del hooked[r.address]
        elif r.status == "equiv" and known[r.address].sure == "differs":
            left.append(f"{r.address:08x} {r.name}: a test shows that ours differs (equiv.tsv)")
            del hooked[r.address]
    for a in list(hooked):
        why = objection(rows[a][1])
        if why:
            left.append(f"{a:08x} {hooked[a].name}: {why}")
            del hooked[a]
    # A function under five bytes jumps (two bytes) into what is left of a
    # replaced one nearby, behind the jump there, and from there to ours
    sizes = {int(a): s for a, s in f["sizes"].items()}
    starts = sorted(sizes)
    ends = dict(zip(starts, starts[1:]))
    room: list[int] = []
    for a in hooked:
        end = min(a + sizes.get(a, 0), ends.get(a, mod.info.end))
        room += range(a + JUMP, end - JUMP + 1, JUMP)
    room.sort()
    via: dict[int, int] = {}
    for a in sorted(hooked):
        size = min(sizes.get(a, 0), ends.get(a, mod.info.end) - a)
        if size >= JUMP:
            continue
        near = room[bisect.bisect_left(room, a + 2 - 128):bisect.bisect_right(room, a + 2 + 127)] if size >= 2 else []
        if near:
            via[a] = min(near, key=lambda r: abs(r - a))
            room.remove(via[a])
        else:
            left.append(f"{a:08x} {hooked[a].name}: {size} bytes, with no room for a jump")
            del hooked[a]
    if verbose:
        print(f"hook: {mod.name}: the equivalents name {f['checked']} functions and variables that are known otherwise, "
              "and agree but for what is said next")
    for line in f["conflicts"]:
        print(f"hook: {mod.name}: a name for two things of the original's: {line}")
    for line in dict.fromkeys(left):
        print(f"hook: left the original's: {mod.name}:{line}")
    return [Hook(r, rows[a][1], via.get(a, 0)) for a, r in sorted(hooked.items())]


# --- binding ----------------------------------------------------------------------

class Code:
    """A module's objects: src/'s and hook/'s."""

    def __init__(self, objs: list[Path]) -> None:
        self.objects = [Object(p) for p in objs]
        self.defined: dict[str, tuple[int, int, int]] = {}      # object, section, symbol, by name (a
        # static function's with its static_scope)
        for k, o in enumerate(self.objects):
            for i, s in o.symbols.items():
                if s.cls == 2 and s.sec > 0:
                    self.defined.setdefault(s.name, (k, s.sec, i))
                elif s.cls == 3 and s.sec > 0 and o.section(s.sec)[3] & 0x20 and not s.name.startswith((".", "$")):
                    self.defined[static_scope(o.path) + s.name] = (k, s.sec, i)


class Binder:
    """Rewrites the modules' objects so that every name of the original's is the
    original's, and gathers what new.obj has to define for that."""

    def __init__(self, mods: dict[str, Module]) -> None:
        self.mods = mods
        self.new = NewObject()
        self.code = self.new.add(".text", NewObject.CODE)
        self.data = self.new.add(".data", NewObject.DATA)
        self.shadow = {m: self.new.add(f".td{i}", NewObject.BSS, mod.info.end - mod.info.base + 0x1000)
                       for i, (m, mod) in enumerate(mods.items())}
        for m, sec in self.shadow.items():
            self.new.define(f"{m}!shadow", sec, 0)
        self.made: set[str] = set()
        self.kept: set[str] = set()     # functions of ours the original has no address for
        # our functions that have a probe's call in them: (module, object, section) to its site by the callee
        self.probed: dict[tuple[str, int, int], dict[int, int]] = {}

    def original(self, mod: str, addr: int) -> str:
        """The name of an address of a module: a place in its shadow."""
        name = f"{mod}!{addr:08x}"
        if name not in self.made:
            self.made.add(name)
            self.new.define(name, self.shadow[mod], addr - self.mods[mod].info.base)
        return name

    def pointer(self, target: str) -> str:
        """The name of four bytes of ours holding target's address."""
        name = f"{target}!pointer"
        if name not in self.made:
            self.made.add(name)
            self.new.put(self.data, bytes(4), name, {0: target})
        return name

    def jump(self, slot: str) -> str:
        """The name of a `jmp [slot]`. A call's relative address can't be fixed up
        by a base relocation; this one's absolute address can."""
        name = f"{slot}!jump"
        if name not in self.made:
            self.made.add(name)
            self.new.put(self.code, b"\xFF\x25" + bytes(4), name, {2: slot})
        return name

    def probe_slot(self, mod: str, site: int, callee: int) -> str:
        """The name of four bytes that a call of ours goes by, where the original's
        is a probe's: what it calls, until hook.cpp puts the probe there."""
        name = f"{mod}!{site:08x}!probe"
        if name not in self.made:
            self.made.add(name)
            self.new.put(self.data, bytes(4), name, {0: self.original(mod, callee)})
        return name

    def target(self, mod: Module, symbol: str, relative: bool, ours: bool, scope: str) -> str | None:
        """What a use of symbol in mod's code is bound to, or None if it isn't
        the original's. ours: our code defines it; scope: a static's (static_scope)."""
        at = mod.place(symbol)
        if at is None:
            at = mod.learned(scope + symbol)
        if at is not None:
            name = self.original(mod.name, at)
            return self.jump(self.pointer(name)) if relative else name
        if ours:
            return None
        slot = mod.slot(symbol)
        if symbol.startswith("__imp_"):
            if slot is not None:
                return self.original(mod.name, slot)
            for other in self.mods.values():     # an export of one of the game's that this one doesn't import
                a = other.facts["exports"].get(symbol[6:])
                if a is not None:
                    return self.pointer(self.original(other.name, a))
            return None
        if slot is not None and symbol.startswith("_"):
            return self.jump(self.original(mod.name, slot))
        return None

    def objection(self, mod: Module, code: Code, symbol: str) -> str | None:
        """Why a function of ours can't be bound to the original, if it can't."""
        try:
            self.gather(mod, code, [symbol], strict=True)
        except HookError as e:
            return str(e)
        return None

    def gather(self, mod: Module, code: Code, roots: list[str], strict: bool = False
               ) -> tuple[set[tuple[int, int]], list[tuple[int, int, str]]]:
        """The sections (object, number) that roots reach, and what relocations in
        them get another symbol: (object, relocation, name). strict: a C++ name that
        nothing defines is an error, not left to the linker."""
        objects, defined = code.objects, code.defined
        reached: set[tuple[int, int]] = set()
        todo: list[tuple[int, int]] = []

        def reach(at: tuple[int, int]) -> None:
            if at not in reached:
                reached.add(at)
                todo.append(at)

        def resolve(k: int, i: int) -> Sym:
            """A symbol, through a weak external (??_E, which is ??_G by default)."""
            s = objects[k].symbols[i]
            while s.cls == 105 and s.name not in defined:
                s = objects[k].symbols[struct.unpack_from("<I", s.aux)[0]]
            return s

        for name in roots:
            reach(defined[name][:2])
        uses: list[tuple[int, int, str]] = []
        while todo:
            k, sec = todo.pop()
            o = objects[k]
            for at, i, typ in o.relocs(sec):
                s = resolve(k, i)
                external = s.cls in (2, 105)
                bound = self.target(mod, s.name, typ == REL32, s.sec > 0 or s.name in defined,
                                    static_scope(o.path) if s.cls == 3 else "") \
                    if external or s.cls == 3 else None
                if bound:
                    sites = self.probed.get((mod.name, k, sec), {})
                    callee = mod.place(s.name) or mod.learned(s.name) if sites and typ == REL32 else None
                    if callee in sites:
                        bound = self.jump(self.probe_slot(mod.name, sites[callee], callee))
                    uses.append((k, at, bound))
                elif external and s.name in defined:
                    k2, sec2, i2 = defined[s.name]
                    self.usable(mod, objects[k2], sec2, s.name)
                    reach((k2, sec2))
                    uses.append((k, at, f"{mod.name}!{s.name}"))
                elif s.sec > 0:
                    self.usable(mod, o, s.sec, s.name)
                    reach((k, s.sec))
                elif strict and s.name.startswith("?"):
                    raise HookError(f"no address for {fcompare.plain(s.name)} ({s.name}): "
                                    f"name it in config/{mod.name}/symbols.tsv")
                # else hook/'s own, or the libraries': the linker finds it
        return reached, uses

    def write(self, mod: Module, code: Code, roots: list[str], outdir: Path) -> list[Path]:
        """The module's objects rewritten into outdir. Only what roots reach is linked."""
        objects, defined = code.objects, code.defined
        reached, uses = self.gather(mod, code, roots)
        out: list[Path] = []
        for k, at, name in uses:
            objects[k].rebind(at, objects[k].undefined(name))
        used = {(k, i) for k, sec in reached for _, i, _ in objects[k].relocs(sec)}
        named = set(roots)
        outdir.mkdir(parents=True, exist_ok=True)
        for k, o in enumerate(objects):
            scope = static_scope(o.path)
            for sec in range(1, o.nsec + 1):
                if (k, sec) not in reached:
                    o.drop(sec)
            for i, s in o.symbols.items():
                if s.cls in (2, 105) and s.sec == 0 and (k, i) not in used:
                    o.forget(i)
                elif s.cls == 3 and scope + s.name in named:
                    o.rename(i, f"{mod.name}!{scope}{s.name}")
                elif s.cls == 2 and s.sec > 0:
                    first = defined[s.name] == (k, s.sec, i) and (k, s.sec) in reached
                    o.rename(i, f"{mod.name}!{s.name}" if first else f"{mod.name}!unused!{k}!{s.name}")
            out.append(outdir / o.path.name)
            o.write(out[-1])
        return out

    def usable(self, mod: Module, o: Object, sec: int, name: str) -> None:
        """Ours may use this thing of its own? Not a vtable or a variable: the original's is the one."""
        _, _, _, chars = o.section(sec)
        if chars & 0x20:
            self.kept.add(f"{mod.name}: {name}")
        elif name.startswith("??_7"):
            raise HookError(f"uses a vtable of its own, {name}: "
                            f"config/{mod.name}/classes.tsv doesn't have the original's")
        elif chars & 0x80000000 and OUT / "obj" not in o.path.parents and not re.match(r"\?\?_C@|\$SG|__real@|\?\?_R", name):
            raise HookError(f"uses a variable of its own, {name}: name the original's in config/{mod.name}/symbols.tsv")


# --- building ---------------------------------------------------------------------

def link(args: list[str | Path], tool: str = "link") -> None:
    rel = [os.path.relpath(a, OUT) if isinstance(a, Path) else a for a in args]
    out = next(a[5:] for a in rel if a.startswith("/OUT:"))
    (OUT / f"{out}.rsp").write_text("\n".join(f'"{a}"' if " " in a else a for a in rel) + "\n")
    r = subprocess.run(["nice", "-n", "10", str(VC6), tool, f"@{out}.rsp"], cwd=OUT, capture_output=True, text=True)
    said = "\n".join(l for l in r.stdout.replace("\r", "").splitlines()
                     if l.strip() and l not in rel and "Creating library" not in l
                     and not (tool == "lib" and "LNK4078" in l))
    if said:
        print(said)
    if r.returncode:
        raise HookError(f"{tool} failed")


# --- when nothing has changed

MADE = [OUT / "tdhook.dll", OUT / "tdhook.map", OUT / "tdload.exe"]


def stat(paths: list[Path]) -> list[str]:
    return [f"{p.relative_to(ROOT)} {(s := p.stat()).st_size} {s.st_mtime_ns}" for p in paths]


def made_from(objs: list[Path]) -> str:
    """What the DLL is made from, but hooks.tsv, which the build itself writes."""
    text = [p for p in [*(ROOT / "config").rglob("*.tsv"), *(ROOT / "tools").glob("*.*")]
            if p.name != "hooks.tsv" and p.is_file()]
    h = hashlib.sha256("\n".join(f"{p.relative_to(ROOT)} {compiled.digest_now(p)}" for p in sorted(objs)).encode())
    for info in modules.load().values():
        h.update("\n".join(stat([info.path])).encode())
    for p in sorted(text):
        h.update(f"{p.relative_to(ROOT)}\0".encode() + p.read_bytes() + b"\0")
    return h.hexdigest()


def tables() -> str:
    return hashlib.sha256(b"\0".join(p.read_bytes() for p in sorted((ROOT / "config").glob("*/hooks.tsv")))).hexdigest()


class Tee(io.StringIO):
    """What is printed, kept as well: the next build says it again if it has nothing to do."""
    def __init__(self, to: TextIO) -> None:
        super().__init__()
        self.to = to

    def write(self, s: str) -> int:
        self.to.write(s)
        return super().write(s)


def cmd_build(args: argparse.Namespace) -> None:
    pool = ThreadPoolExecutor(match.JOBS)
    objs: dict[str, list[Path]] = {}
    probe_objs: dict[str, list[Path]] = {}
    for name, info in modules.load().items():
        sources = info.sources
        probes = sorted((HOOK / name).glob("*.cpp"))
        if not sources and not probes:
            if load_table(name) or load_probes(name):
                raise HookError(f"config/{name}/ lists hooks or probes, but there is nothing in src/{name}/ or hook/{name}/")
            continue
        objs[name] = compile_sources(sources, functools.partial(match.flags, info), ROOT / "build" / "obj" / name)
        # a file with a fix in it: once more, with the fix, and that is what goes in
        fixed = [p for p in sources if FIXES in p.read_bytes()]
        again = {o.name: o for o in compile_sources(
            fixed, lambda cpp, mod=info: [*match.flags(mod, cpp), "/D" + FIXES.decode()], OUT / "fixed" / name)}
        objs[name] = [again.get(o.name, o) for o in objs[name]]
        probe_objs[name] = compile_sources(probes, functools.partial(match.flags, info), OUT / "obj" / name)
    hook_objs = compile_sources(sorted(HOOK.glob("*.cpp")), lambda _: OUR_FLAGS, OUT / "obj")

    stamp = OUT / "made.json"
    before = made_from([o for group in (*objs.values(), *probe_objs.values(), hook_objs) for o in group])
    if not args.verbose and not args.again and stamp.exists() and all(p.exists() for p in MADE):
        last = json.loads(stamp.read_text())
        if [last["from"], last["tables"], last["made"]] == [before, tables(), stat(MADE)]:
            print(last["said"], end="")
            return
    stamp.unlink(missing_ok=True)
    said = Tee(sys.stdout)
    with contextlib.redirect_stdout(said):
        build(args, pool, objs, probe_objs, hook_objs)
    if not args.verbose:
        stamp.write_text(json.dumps({"from": before, "tables": tables(), "made": stat(MADE), "said": said.getvalue()}))


def build(args: argparse.Namespace, pool: ThreadPoolExecutor, objs: dict[str, list[Path]],
          probe_objs: dict[str, list[Path]], hook_objs: list[Path]) -> None:
    info = modules.load()
    found = {name: pool.submit(Module, info[name], objs[name]) for name in objs}       # a process each
    mods = {name: f.result() for name, f in found.items()}
    load = OUT / "obj" / "load.obj"
    hook_objs = [o for o in hook_objs if o != load]
    loader = pool.submit(link, ["/NOLOGO", "/MACHINE:I386", "/NODEFAULTLIB", "/ENTRY:start", "/SUBSYSTEM:WINDOWS",
                                "/OUT:tdload.exe", load, *LIBS[1:]])

    b = Binder(mods)
    linked: list[Path] = []
    table = b.new.add(".data", NewObject.DATA)
    records: list[tuple[bytes, dict[int, str]]] = []
    total = short = 0
    for m, mod in mods.items():
        f, base = mod.facts, mod.info.base
        code = Code(mod.objs + probe_objs[m])
        hooks = choose(mod, args.verbose, lambda symbol: b.objection(mod, code, symbol))
        total += len(hooks)
        short += sum(h.via != 0 for h in hooks)
        probes = load_probes(m)
        # hook/<module>/'s functions have no mangling to look up: by their plain names
        ours = {fcompare.plain(n): n for n, (k, _, _) in code.defined.items() if k >= len(mod.objs)}
        for p in probes:
            if p.name not in ours:
                raise HookError(f"{m}/probes.tsv: {p.name} isn't defined in hook/{m}/")
            callee = mod.place("_" + p.callee)
            if not callee or f["probes"][str(p.site)] != callee:
                raise HookError(f"{m}/probes.tsv: {p.site:08x} is neither a call to {p.callee} nor a slot with it")
        for h in hooks:                 # one of ours in the place of a function with a probe in it
            end = h.row.address + mod.facts["sizes"].get(str(h.row.address), 0)
            for p in probes:
                if h.row.address <= p.site < end:
                    sites = b.probed.setdefault((m, *code.defined[h.symbol][:2]), {})
                    callee = f["probes"][str(p.site)]
                    if callee in sites:
                        raise HookError(f"{m}/probes.tsv: {p.site:08x} and {sites[callee]:08x} are the same to our {h.row.name}")
                    sites[callee] = p.site
        linked += b.write(mod, code, [h.symbol for h in hooks] + [ours[p.name] for p in probes], OUT / "bound" / m)

        def text(s: str) -> str:
            name = f"text!{m}!{s}"
            if name not in b.made:
                b.made.add(name)
                b.new.put(b.data, s.encode() + b"\0", name)
            return name

        b.new.put(table, b"", f"{m}!hooks")
        for h in hooks:
            b.new.put(table, struct.pack("<4I", h.row.address - base, h.via - base if h.via else 0, 0, 0),
                      refs={8: f"{m}!{h.symbol}", 12: text(h.row.name)})
        b.new.put(table, b"", f"{m}!probes")
        moved = {site for (name, _, _), sites in b.probed.items() if name == m for site in sites.values()}
        for p in probes:
            slot = f"{m}!{p.site:08x}!probe"
            if p.site in moved and slot not in b.made:
                raise HookError(f"{m}/probes.tsv: our function around {p.site:08x} doesn't call {p.callee}")
            b.new.put(table, struct.pack("<5I", p.site - base, f["probes"][str(p.site)] - base, 0, 0, 0),
                      refs={8: f"{m}!{ours[p.name]}", 12: text(p.name), **({16: slot} if p.site in moved else {})})
        records.append((struct.pack("<10I", 0, 0, f["stamp"], base, mod.info.end - base, 0,
                                    0, len(hooks), 0, len(probes)),
                        {0: text(m), 4: text(Path(mod.info.file).name), 20: f"{m}!shadow",
                         24: f"{m}!hooks", 32: f"{m}!probes"}))
    b.new.put(table, b"", "_g_modules")
    for data, refs in records:
        b.new.put(table, data, refs=refs)
    b.new.put(table, struct.pack("<I", len(records)), "_g_moduleCount")
    b.new.write(OUT / "obj" / "new.obj")
    if args.verbose:
        for k in sorted(b.kept):
            print(f"hook: no original for {k}")

    # In a library: the linker opens each object anew for all that it reads of it, 85,000 times in
    # all, and each time asks Wine's server. A library stays open. All we need is named in the table
    (OUT / "bound.lib").unlink(missing_ok=True)
    link(["/NOLOGO", "/OUT:bound.lib", *linked], "lib")
    link(["/NOLOGO", "/MACHINE:I386", "/DLL", "/NODEFAULTLIB", "/ENTRY:DllMain", "/BASE:0x20000000", "/OPT:REF",
          "/IGNORE:4078",       # drop()ped sections beside kept ones of the same name
          "/SUBSYSTEM:WINDOWS", "/MAP:tdhook.map", "/OUT:tdhook.dll", *hook_objs, OUT / "obj" / "new.obj",
          OUT / "bound.lib", *LIBS])
    loader.result()
    print(f"hook: {total} functions ({', '.join(f'{m}: {r[7]}' for m, r in counts(records))}), {short} of them short,"
          f" {sum(r[9] for _, r in counts(records))} probes; build/hook/tdhook.dll, build/hook/tdload.exe")


def counts(records: list[tuple[bytes, dict[int, str]]]) -> list[tuple[str, tuple[int, ...]]]:
    return [(refs[0].split("!")[1], struct.unpack("<10I", data)) for data, refs in records]


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    s = sub.add_parser("build")
    s.add_argument("-v", "--verbose", action="store_true")
    s.add_argument("--again", action="store_true", help="link it even if nothing has changed")
    sub.add_parser("check")
    s = sub.add_parser("place")
    s.add_argument("module")
    s.add_argument("objects", nargs="*")
    args = ap.parse_args()
    try:
        {"build": cmd_build, "check": cmd_check, "place": cmd_place}[args.cmd](args)
    except HookError as e:
        raise SystemExit(f"hook: {e}")


if __name__ == "__main__":
    main()
