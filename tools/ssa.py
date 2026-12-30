#!/usr/bin/env python3
"""The game's .ssa archives (docs/FORMATS.md): list, extract, rebuild.

  ssa.py list ARCHIVE...                  the tags and the members
  ssa.py extract ARCHIVE... [-o DIR]      members to DIR/<name>/, with DIR/<name>.json
                                          (default DIR: dump/ssa, which git ignores; <name> is
                                          the path below orig/, as ee/data.ssa)
  ssa.py build DIR/<name>.json -o OUT     an archive again, from an extracted tree
  ssa.py check [ARCHIVE...]               account for every byte, rebuild each in memory and
                                          compare (default: every one in orig/; make ssa-check)
  ssa.py survey [ARCHIVE...]              the members by extension: counts, sizes, first bytes
  ssa.py resolve NAME... [PLACES]         which file or archive the game opens NAME from
  ssa.py overrides [PLACES]               every name held more than once, and which copy wins

PLACES are where the game looks: --root DIR, the install it runs from
(default orig/ee); --second DIR, the install its registry values name (the
expansion's is Empire Earth's); --campaign ARCHIVE, those opened since.

Compression is tools/dcl.c, built here with the system's C compiler ($CC,
else cc) into build/ssa/. It makes the same choices as the original's
library, which is what makes a rebuild byte for byte.

Everything extracted is the game's: it stays in dump/ (or another ignored
directory), never in the repository.
"""
from __future__ import annotations

import argparse
import ctypes
import hashlib
import json
import os
import struct
import subprocess
import threading
from collections import Counter
from collections.abc import Iterator
from dataclasses import dataclass, field
from pathlib import Path
from typing import Any

ROOT = Path(__file__).resolve().parent.parent

MAGIC = b"rass"
VERSION = (1, 0)
PACKED = b"PK01"    # a compressed member's first bytes, then u32 size, u32 0, the stream
PACKED_HEADER = 12
WINDOW = 4096       # the dictionary size every compressed member of the game uses


class FormatError(Exception):
    pass


class Dcl:
    """tools/dcl.c, compiled when it has changed."""

    def __init__(self) -> None:
        src = ROOT / "tools" / "dcl.c"
        digest = hashlib.sha1(src.read_bytes()).hexdigest()[:12]
        lib = ROOT / "build" / "ssa" / f"libdcl-{digest}.so"
        if not lib.exists():
            lib.parent.mkdir(parents=True, exist_ok=True)
            tmp = lib.with_suffix(f".{os.getpid()}-{threading.get_ident()}.tmp")
            cc = os.environ.get("CC", "cc")
            try:
                subprocess.run([cc, "-std=c11", "-O2", "-fPIC", "-shared", "-o", str(tmp), str(src)], check=True)
            except (OSError, subprocess.CalledProcessError):
                raise SystemExit("ssa: couldn't build tools/dcl.c (needs a C compiler: $CC or cc)") from None
            tmp.replace(lib)
        z = ctypes.CDLL(str(lib))
        self._explode = z.dcl_explode
        self._explode.restype = ctypes.c_size_t
        self._explode.argtypes = [ctypes.c_char_p, ctypes.c_size_t, ctypes.c_char_p, ctypes.c_size_t]
        self._implode = z.dcl_implode
        self._implode.restype = ctypes.c_size_t
        self._implode.argtypes = [ctypes.c_char_p, ctypes.c_size_t, ctypes.c_uint, ctypes.c_char_p, ctypes.c_size_t]

    def explode(self, data: bytes, size: int) -> bytes | None:
        """The stream's contents, or None unless data is one whole stream of size bytes."""
        # a stream spends 7 bits or more on every 518 bytes; anything larger is a damaged header
        if size > len(data) * 1024:
            return None
        out = ctypes.create_string_buffer(size + 1)
        used = self._explode(data, len(data), out, size)
        return ctypes.string_at(out, size) if used == len(data) else None

    def implode(self, data: bytes, limit: int) -> bytes | None:
        """The stream, or None when it's longer than limit."""
        out = ctypes.create_string_buffer(limit + 1)
        n = self._implode(data, len(data), WINDOW, out, limit)
        if n == 0:
            raise MemoryError
        return ctypes.string_at(out, n) if n <= limit else None

    def pack(self, data: bytes) -> bytes:
        """A member's stored bytes, by the engine's rule: compressed unless that makes it larger."""
        if len(data) <= PACKED_HEADER:
            return data
        if data.startswith(PACKED):
            raise FormatError("a member that starts like a compressed one can't be stored")
        stream = self.implode(data, len(data) - PACKED_HEADER)
        return data if stream is None else PACKED + struct.pack("<II", len(data), 0) + stream

    def unpack(self, stored: bytes, what: str) -> bytes:
        if not is_packed(stored):
            return stored
        size, zero = struct.unpack_from("<II", stored, 4)
        out = self.explode(stored[PACKED_HEADER:], size)
        if zero != 0 or out is None:
            raise FormatError(f"{what}: not one whole compressed stream of {size} bytes")
        return out


def is_packed(stored: bytes) -> bool:
    return len(stored) > PACKED_HEADER and stored.startswith(PACKED)


@dataclass
class Member:
    name: bytes
    offset: int
    length: int


@dataclass
class Archive:
    tags: list[tuple[bytes, bytes]] = field(default_factory=list)
    members: list[Member] = field(default_factory=list)
    data: bytes = b""

    def stored(self, m: Member) -> bytes:
        return self.data[m.offset:m.offset + m.length]


class Reader:
    def __init__(self, data: bytes, what: str) -> None:
        self.data, self.pos, self.what = data, 0, what

    def take(self, n: int) -> bytes:
        if self.pos + n > len(self.data):
            raise FormatError(f"{self.what}: ends inside a field at {self.pos}")
        b = self.data[self.pos:self.pos + n]
        self.pos += n
        return b

    def u32(self) -> int:
        return struct.unpack("<I", self.take(4))[0]

    def string(self) -> bytes:
        b = self.take(self.u32())
        if b.find(b"\0") != len(b) - 1:
            raise FormatError(f"{self.what}: a string without its terminator before {self.pos}")
        return b[:-1]


def parse(data: bytes, what: str = "archive") -> Archive:
    """The whole archive, or FormatError if any byte of it isn't accounted for."""
    r = Reader(data, what)
    if r.take(4) != MAGIC or (r.u32(), r.u32()) != VERSION:
        raise FormatError(f"{what}: not an archive of version 1.0")
    arc = Archive(data=data)
    size = r.u32()
    end = r.pos + size
    ends: list[int] = []
    while r.pos < end:
        name = r.string()
        offset, last, length = r.u32(), r.u32(), r.u32()
        arc.members.append(Member(name, offset, length))
        ends.append(last)
    if r.pos != end:
        raise FormatError(f"{what}: the directory's size is wrong")
    arc.tags = [(r.string(), r.string()) for _ in range(r.u32())]
    pos = r.pos
    for m, last in zip(arc.members, ends):
        if m.offset != pos or last != _last(m.offset, m.length):
            raise FormatError(f"{what}: {_s(m.name)}: not where the member before it ends")
        pos += m.length
    if pos != len(data):
        raise FormatError(f"{what}: {len(data) - pos} bytes after the last member")
    for table in ([m.name for m in arc.members], [k for k, _ in arc.tags]):
        if any(a >= b for a, b in zip(table, table[1:])):
            raise FormatError(f"{what}: names out of order")
    return arc


def _last(offset: int, length: int) -> int:
    return offset + length - 1 if length else offset


def _string(b: bytes) -> bytes:
    return struct.pack("<I", len(b) + 1) + b + b"\0"


def build(tags: list[tuple[bytes, bytes]], contents: dict[bytes, bytes], dcl: Dcl) -> bytes:
    """An archive's bytes, as the engine's FSArchive::Create writes them."""
    names = sorted(contents)
    stored = [dcl.pack(contents[n]) for n in names]
    tagged = struct.pack("<I", len(tags)) + b"".join(_string(k) + _string(v) for k, v in sorted(tags))
    size = sum(len(n) + 1 + 16 for n in names)
    pos = 16 + size + len(tagged)
    out = [MAGIC, struct.pack("<III", *VERSION, size)]
    for n, b in zip(names, stored):
        out += [_string(n), struct.pack("<III", pos, _last(pos, len(b)), len(b))]
        pos += len(b)
    return b"".join([*out, tagged, *stored])


# names and tags are in the game's 8-bit codepage; latin-1 keeps every byte
def _s(b: bytes) -> str:
    return b.decode("latin-1")


def _b(s: str) -> bytes:
    return s.encode("latin-1")


def _local(name: bytes) -> Path:
    """A member's path under the extraction directory, refusing anything that escapes it."""
    parts = _s(name).replace("\\", "/").split("/")
    if any(p in ("", ".", "..") or ":" in p for p in parts):
        raise FormatError(f"unsafe member name {name!r}")
    return Path(*parts)


def _label(path: Path) -> Path:
    """What an archive is called in dump/: ee/data.ssa, aoc/Campaigns/AOCAsian.ssa."""
    try:
        rel = path.absolute().relative_to(ROOT / "orig")
    except ValueError:
        return Path(path.name)
    return Path(*(p for p in rel.parts if p != "Data"))


def _archives(given: list[str]) -> list[Path]:
    paths = [Path(p) for p in given] or sorted((ROOT / "orig").glob("*/Data/**/*.ssa"))
    if not paths:
        raise SystemExit("ssa: no archives (make import first)")
    return paths


def cmd_list(args: argparse.Namespace) -> None:
    for p in _archives(args.archives):
        arc = parse(p.read_bytes(), str(p))
        print(f"{p}: {len(arc.members)} members")
        for k, v in arc.tags:
            print(f"  tag {_s(k)}: {_s(v)!r}")
        for m in arc.members:
            b = arc.stored(m)
            size = struct.unpack_from("<I", b, 4)[0] if is_packed(b) else len(b)
            print(f"  {m.offset:10} {m.length:10} {size:10} {'packed' if is_packed(b) else 'raw   '}  {_s(m.name)}")


def cmd_extract(args: argparse.Namespace) -> None:
    dcl = Dcl()
    for p in _archives(args.archives):
        arc = parse(p.read_bytes(), str(p))
        base = Path(args.output) / _label(p)
        for m in arc.members:
            out = base / _local(m.name)
            out.parent.mkdir(parents=True, exist_ok=True)
            out.write_bytes(dcl.unpack(arc.stored(m), _s(m.name)))
        base.mkdir(parents=True, exist_ok=True)
        manifest = {"tags": {_s(k): _s(v) for k, v in arc.tags}, "members": [_s(m.name) for m in arc.members]}
        base.with_name(base.name + ".json").write_text(json.dumps(manifest, indent=1) + "\n")
        print(f"ssa: {p}: {len(arc.members)} members to {base}/")


def cmd_build(args: argparse.Namespace) -> None:
    path = Path(args.manifest)
    m: dict[str, Any] = json.loads(path.read_text())
    base = path.with_suffix("")
    contents = {_b(n): (base / _local(_b(n))).read_bytes() for n in m["members"]}
    data = build([(_b(k), _b(v)) for k, v in m["tags"].items()], contents, Dcl())
    Path(args.output).write_bytes(data)
    print(f"ssa: {args.output}: {len(contents)} members, {len(data)} bytes")


def cmd_check(args: argparse.Namespace) -> None:
    dcl = Dcl()
    bad = 0
    paths = _archives(args.archives)
    for p in paths:
        data = p.read_bytes()
        try:
            arc = parse(data, str(p))
            contents = {m.name: dcl.unpack(arc.stored(m), _s(m.name)) for m in arc.members}
            same = build(arc.tags, contents, dcl) == data
        except FormatError as e:
            print(f"BAD  {e}")
            bad += 1
            continue
        bad += not same
        packed = sum(is_packed(arc.stored(m)) for m in arc.members)
        print(f"{'ok  ' if same else 'DIFF'} {str(_label(p)):38} {len(arc.members):5} members, {packed:4} compressed")
    if bad:
        raise SystemExit(f"ssa-check: {bad} of {len(paths)} archives don't parse and rebuild byte for byte")
    print(f"ssa-check: all {len(paths)} archives rebuild byte for byte")


def cmd_survey(args: argparse.Namespace) -> None:
    dcl = Dcl()
    count: Counter[str] = Counter()
    size: Counter[str] = Counter()
    stored: Counter[str] = Counter()
    packed: Counter[str] = Counter()
    first: dict[str, Counter[bytes]] = {}
    for p in _archives(args.archives):
        arc = parse(p.read_bytes(), str(p))
        for m in arc.members:
            kind = Path(*_s(m.name).split("\\")).suffix
            raw = arc.stored(m)
            data = dcl.unpack(raw, _s(m.name))
            count[kind] += 1
            size[kind] += len(data)
            stored[kind] += len(raw)
            packed[kind] += is_packed(raw)
            first.setdefault(kind, Counter())[data[:4]] += 1
    print(f"{'kind':6} {'count':>6} {'packed':>6} {'bytes':>11} {'stored':>11}  most common first bytes")
    for kind in sorted(count):
        top = ", ".join(f"{b.hex()} x{n}" for b, n in first[kind].most_common(3))
        print(f"{kind:6} {count[kind]:6} {packed[kind]:6} {size[kind]:11} {stored[kind]:11}  {top}")


# --- where the game looks for a file (docs/FORMATS.md, "Which copy wins") ---

def _loose(data_dir: Path) -> Iterator[tuple[str, Path]]:
    for p in sorted(data_dir.rglob("*")):
        if p.is_file():
            yield str(p.relative_to(data_dir)).replace("/", "\\").lower(), p


def _index(args: argparse.Namespace) -> dict[str, list[str]]:
    """Every name, with the places that hold it, the winner first."""
    roots = [Path(args.root)] + ([Path(args.second)] if args.second else [])
    found: dict[str, list[str]] = {}
    for r in roots:
        if not (r / "Data").is_dir():
            raise SystemExit(f"ssa: no {r}/Data")
        for name, path in _loose(r / "Data"):
            found.setdefault(name, []).append(str(path))
    for a in [r / "Data" / "data.ssa" for r in roots] + [Path(c) for c in args.campaign]:
        for m in parse(a.read_bytes(), str(a)).members:
            found.setdefault(_s(m.name), []).append(str(a))
    return found


def cmd_resolve(args: argparse.Namespace) -> None:
    found = _index(args)
    for name in args.names:
        places = found.get(name.replace("/", "\\").lower())
        print(f"{name}: {places[0] if places else 'not found'}")


def cmd_overrides(args: argparse.Namespace) -> None:
    shared = {k: v for k, v in _index(args).items() if len(v) > 1}
    for name in sorted(shared):
        print(f"{name}: {shared[name][0]}, not {', '.join(shared[name][1:])}")
    print(f"ssa: {len(shared)} names held more than once")


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    s = sub.add_parser("list")
    s.add_argument("archives", nargs="+")
    s = sub.add_parser("extract")
    s.add_argument("archives", nargs="*")
    s.add_argument("-o", "--output", default=str(ROOT / "dump" / "ssa"))
    s = sub.add_parser("build")
    s.add_argument("manifest")
    s.add_argument("-o", "--output", required=True)
    for name in ("check", "survey"):
        s = sub.add_parser(name)
        s.add_argument("archives", nargs="*")
    for name in ("resolve", "overrides"):
        s = sub.add_parser(name)
        if name == "resolve":
            s.add_argument("names", nargs="+")
        s.add_argument("--root", default=str(ROOT / "orig" / "ee"))
        s.add_argument("--second")
        s.add_argument("--campaign", action="append", default=[])
    args = ap.parse_args()
    try:
        {"list": cmd_list, "extract": cmd_extract, "build": cmd_build, "check": cmd_check, "survey": cmd_survey,
         "resolve": cmd_resolve, "overrides": cmd_overrides}[args.cmd](args)
    except FormatError as e:
        raise SystemExit(f"ssa: {e}")


if __name__ == "__main__":
    main()
