#!/usr/bin/env python3
"""The open-source libraries built with VC6, against a module's copies (make libs-check).

ee links zlib 1.1.3, libpng 1.0.12 and libjpeg 6b, lle links libjpeg 6b, all
built from source by the game's makers. So they are the toolchain's test:
fetch them (pinned sha256) into build/libs/, compile them with the flags
below through tools/vc6.sh, and compare every function config/<module>/
symbols.tsv names in the libraries' regions (tools/fcompare.py). Every one
must match: these are the libraries as released, so there's no other reason
for a difference than a wrong flag or a wrong name.

  --find          instead, look for every function of the libraries in the
                  module's .text (addresses masked, calls checked against each
                  other) and print symbols.tsv and regions.tsv lines
  --flags "..."   other cl flags, to try alternatives

A static function whose name several files have is NAME@FILE in symbols.tsv.
"""
from __future__ import annotations

import argparse
import hashlib
import os
import re
import shutil
import struct
import subprocess
import sys
import tarfile
import urllib.request
from collections.abc import Iterator, Sequence
from pathlib import Path
from typing import NamedTuple

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import fcompare  # noqa: E402
import modules  # noqa: E402
import symbols  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
WORK = ROOT / "build" / "libs"


class Source(NamedTuple):
    what: str
    url: str
    sha256: str
    files: Sequence[str]


SOURCES = {
    "zlib": Source(
        "zlib 1.1.3", "https://zlib.net/fossils/zlib-1.1.3.tar.gz",
        "cae5847bc0e1cf113d3f70d037400da3e47c2e2b7b1c96b0b08447a5fbb906f4",
        "adler32 crc32 inflate infblock infcodes inffast inftrees infutil zutil".split()),
    "libpng": Source(
        "libpng 1.0.12",
        "https://downloads.sourceforge.net/project/libpng/libpng10/older-releases/1.0.12/libpng-1.0.12.tar.gz",
        "e2ba46d58e7a1a7034d01a27da8ac1d189ae3fb233dbf06f0cf00e4d5d33645f",
        "png pngerror pngget pngmem pngread pngrio pngrtran pngrutil pngset pngtrans".split()),
    "libjpeg": Source(
        "libjpeg 6b", "https://www.ijg.org/files/jpegsrc.v6b.tar.gz",
        "75c3ec241e9996504fe02a9ed4d12f16b74ade713972f3db9e65ce95cd27e35d",
        """jcapimin jcapistd jccoefct jccolor jcdctmgr jchuff jcinit jcmainct jcmarker jcmaster
           jcparam jcphuff jcprepct jcsample jfdctflt jfdctfst jfdctint jdatadst
           jcomapi jdapimin jdapistd jdatasrc jdcoefct jdcolor jddctmgr jdhuff jdinput jdmainct
           jdmarker jdmaster jdmerge jdphuff jdpostct jdsample jerror jidctflt jidctfst jidctint
           jidctred jmemmgr jquant1 jquant2 jutils""".split()),
}
DIRS = {"zlib": "zlib-1.1.3", "libpng": "libpng-1.0.12", "libjpeg": "jpeg-6b"}


class Build(NamedTuple):
    flags: str
    libs: dict[str, list[str]]      # library: the files it adds to its source's


BUILDS = {
    "ee": Build("/O2 /MD", {"zlib": [], "libpng": [], "libjpeg": ["jmemansi"]}),
    "lle": Build("/O1 /G6 /MD", {"libjpeg": ["jmemnobs"]}),
}


# the libraries' trivial functions the linker folded with one of the module's
# own (an empty one, a `return 0`), so symbols.tsv doesn't name them
FOLDED = {
    "ee": {"jpeg_mem_term": 0x006F03C0},
    "lle": {"jpeg_mem_init": 0x10046B2C},
}


def fetch(lib: str) -> Path:
    """The library's source, downloaded once and checked."""
    s = SOURCES[lib]
    src = WORK / "src" / DIRS[lib]
    if not src.is_dir():
        (WORK / "src").mkdir(parents=True, exist_ok=True)
        tgz = WORK / s.url.rsplit("/", 1)[1]
        if not tgz.exists():
            print(f"libs-check: fetching {s.url}")
            # curl first: it uses the system's certificates where Python's may not find them
            if subprocess.run(["curl", "-sSfL", "-o", str(tgz), s.url]).returncode:
                urllib.request.urlretrieve(s.url, tgz)
        if hashlib.sha256(tgz.read_bytes()).hexdigest() != s.sha256:
            tgz.unlink()
            raise SystemExit(f"libs-check: {s.what}: the download's sha256 is wrong")
        with tarfile.open(tgz) as t:
            t.extractall(WORK / "src", filter="data")
    if lib == "libjpeg":    # its own configuration for Visual C++
        shutil.copyfile(src / "jconfig.vc", src / "jconfig.h")
    return src


def compile_all(module: str, flags: str) -> Iterator[tuple[str, str, fcompare.Coff]]:
    """(library, file, object) for each of the module's library files."""
    out = WORK / "obj" / module
    out.mkdir(parents=True, exist_ok=True)
    for lib, extra in BUILDS[module].libs.items():
        if lib == "libpng":
            fetch("zlib")   # its headers
        src = fetch(lib)
        for f in [*SOURCES[lib].files, *extra]:
            obj = out / f"{f}.obj"
            r = subprocess.run(["nice", "-n", "10", str(ROOT / "tools" / "vc6.sh"), "/nologo", "/c", *flags.split(),
                                "/I..\\zlib-1.1.3", f"/Fo{obj}", f"{f}.c"], cwd=src, capture_output=True, text=True)
            if r.returncode:
                sys.stdout.write(r.stdout + r.stderr)
                raise SystemExit(f"libs-check: {f}.c didn't compile")
            yield lib, f, fcompare.Coff(obj)


# --- finding them -----------------------------------------------------------------

class Candidate(NamedTuple):
    lib: str
    file: str
    fn: fcompare.Function
    size: int
    hits: list[int]
    relocs: list[tuple[int, str, bool, bool, int]]   # offset, symbol, static, relative, addend


def candidates(lib: str, file: str, obj: fcompare.Coff, text: bytes, base: int) -> Iterator[Candidate]:
    for fn in obj.functions():
        sec = obj.sections[fn.sec - 1]
        code = bytearray(sec.data[fn.start:fn.end])
        while len(code) > 1 and code[-1] in (0x90, 0xCC):
            code.pop()
        pat, i, relocs = b"", 0, []
        for off in sorted(o - fn.start for o in sec.relocs if fn.start <= o < fn.start + len(code)):
            si, typ = sec.relocs[fn.start + off]
            sym = obj.symbols[si]
            relocs.append((off, sym.name, sym.cls == 3, typ == 0x14, struct.unpack_from("<i", code, off)[0]))
            pat += re.escape(bytes(code[i:off])) + b"[\\x00-\\xff]{4}"
            i = off + 4
        pat += re.escape(bytes(code[i:]))
        hits = [m.start() + base for m in re.finditer(b"(?=" + pat + b")", text)]
        yield Candidate(lib, file, fn, len(code), hits, relocs)


def find(module: str, flags: str) -> int:
    exe = fcompare.Exe()
    lo, hi = modules.current().text
    text = exe.read(lo, hi - lo)
    cands = [c for lib, f, obj in compile_all(module, flags) for c in candidates(lib, f, obj, text, lo)]

    def key(file: str, name: str, static: bool) -> str:
        return f"{file}:{name}" if static else name

    defs: dict[str, Candidate] = {}
    for c in cands:
        defs.setdefault(c.fn.name, c)
        defs[f"{c.file}:{c.fn.name}"] = c

    def target(c: Candidate, at: int, r: tuple[int, str, bool, bool, int]) -> int:
        v = struct.unpack_from("<i", text, at - lo + r[0])[0]
        return (at + r[0] + 4 + v if r[3] else v - r[4]) & 0xFFFFFFFF

    # what a hit calls must itself be a hit of what's called; until nothing changes
    hits: dict[int, set[int]] = {id(c): set(c.hits) for c in cands}
    changed = True
    while changed:
        changed = False
        for c in cands:
            for at in list(hits[id(c)]):
                for r in c.relocs:
                    d = defs.get(key(c.file, r[1], r[2])) or defs.get(r[1])
                    if d and target(c, at, r) not in hits[id(d)]:
                        hits[id(c)].discard(at)
                        changed = True
                        break
    # a function too small to be sure of by its bytes is one that something of
    # the libraries reaches, or sits between its file's neighbours
    reached: dict[int, set[int]] = {id(c): set() for c in cands}
    for c in cands:
        if len(hits[id(c)]) == 1:
            at = next(iter(hits[id(c)]))
            for r in c.relocs:
                d = defs.get(key(c.file, r[1], r[2])) or defs.get(r[1])
                if d:
                    reached[id(d)].add(target(c, at, r))
    span: dict[str, tuple[int, int]] = {}
    for c in cands:
        if len(hits[id(c)]) == 1 and c.size >= 24:
            at = next(iter(hits[id(c)]))
            a, b = span.get(c.file, (at, at))
            span[c.file] = (min(a, at), max(b, at + c.size))
    found: dict[int, list[Candidate]] = {}
    for c in cands:
        h = hits[id(c)]
        sure = h & reached[id(c)]
        if not sure and c.file in span:
            a, b = span[c.file]
            sure = {x for x in h if a - 0x40 <= x < b + 0x40}
        if not sure and c.size >= 24:
            sure = h
        if len(sure) == 1:
            found.setdefault(next(iter(sure)), []).append(c)
        elif sure:
            print(f"# {c.file}: {fcompare.plain(c.fn.name)} ({c.size} bytes): {len(sure)} places", file=sys.stderr)
    count: dict[str, int] = {}
    for at, cs in found.items():
        n = fcompare.plain(cs[0].fn.name)
        count[n] = count.get(n, 0) + 1
    names: set[str] = set()
    data: dict[int, tuple[str, str]] = {}
    for at, cs in sorted(found.items()):
        c, n = cs[0], fcompare.plain(cs[0].fn.name)
        if count[n] > 1:
            n = f"{n}@{c.file}"
        names.add(n)
        same = sorted({fcompare.plain(x.fn.name) for x in cs[1:]} - {n})
        print(f"{at:08x}\tfunc\t{n}\t{SOURCES[c.lib].what}, {c.file}.c: matches byte for byte (make libs-check)"
              + (f"; the same code as {', '.join(same)}, which the linker folds" if same else ""))
        for r in c.relocs:
            t = target(c, at, r)
            if r[1] not in defs and not r[3] and re.fullmatch(r"_[A-Za-z]\w*", r[1]) and not lo <= t < hi:
                data.setdefault(t, (fcompare.plain(r[1]), f"{SOURCES[c.lib].what}, {c.file}.c: what {n} refers to"))
    for t, (n, ev) in sorted(data.items()):
        if n not in names:
            names.add(n)
            print(f"{t:08x}\tdata\t{n}\t{ev}")
    runs: list[list[object]] = []
    for at, cs in sorted(found.items()):
        if runs and runs[-1][2] == cs[0].lib:
            runs[-1][1] = at + cs[0].size
        else:
            runs.append([at, at + cs[0].size, cs[0].lib])
    for a, b, lib in runs:
        print(f"# region {a:08x} {b:08x} {lib}")
    return 0


# --- checking them ----------------------------------------------------------------

def check(module: str, flags: str, verbose: bool) -> int:
    regions = symbols.load_regions()
    libs = BUILDS[module].libs
    named = {s.name: s for s in symbols.load()
             if s.kind == "func" and symbols.region_of(regions, s.address) in libs}
    if not named:
        raise SystemExit(f"libs-check: no library names in config/{module}/symbols.tsv")
    exe = fcompare.Exe()
    exe.folded.update((n, exe.name(a)) for n, a in FOLDED[module].items())
    good: set[str] = set()
    bad = 0
    for _, f, obj in compile_all(module, flags):
        for fn in obj.functions():
            n = fcompare.plain(fn.name)
            s = named.get(f"{n}@{f}") or named.get(n)
            if s is None or f"{f}.c" not in s.evidence:
                continue
            # its size is ours: Ghidra cuts some of these functions short
            exe.sizes[s.address] = fn.end - fn.start
            status, lines = fcompare.compare(obj, fn, exe, s.address, verbose)
            if status == "match":
                good.add(s.name)
            else:
                bad += 1
            if verbose or status != "match":
                print("\n".join(lines))
    missing = sorted(set(named) - good)
    print(f"libs-check: {module}: {len(good)} of {len(named)} library functions match byte for byte ({flags})")
    if missing and not bad:
        print(f"libs-check: not in the objects: {', '.join(missing)}")
    return 1 if missing else 0


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--find", action="store_true")
    ap.add_argument("--flags")
    ap.add_argument("-v", "--verbose", action="store_true")
    args = ap.parse_args()
    module = modules.current().name
    if module not in BUILDS:
        print(f"libs-check: {module}: no open-source libraries")
        return 0
    flags = args.flags or BUILDS[module].flags
    return find(module, flags) if args.find else check(module, flags, args.verbose)


if __name__ == "__main__":
    sys.exit(main())
