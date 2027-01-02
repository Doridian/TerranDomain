#!/usr/bin/env python3
"""Compiling with VC6, but the same thing only once.

What VC6 makes of a source depends on nothing but the source, the files it
includes, the flags and VC6: two objects of the same differ in their date, and
some in the order of what is in them, by how long the path to VC6 is (56 of 479 in
ee, not a byte of a function; tried 2026-12-27). So an object is kept under a hash of all that, in a directory that every
worktree uses ($TD_CACHE, ~/.cache/terrandomain), and taken from there when the
hash comes up again. Beside an object, NAME.key says what it was made from.

The files a source includes are found without looking at #if: more than it
takes, never less.

  tools/compiled.py --check    compiles some sources anew, and compares the functions with what is kept
"""
from __future__ import annotations

import functools
import hashlib
import os
import re
import subprocess
import sys
import tempfile
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
VC6 = ROOT / "tools" / "vc6.sh"
STORE = Path(os.environ.get("TD_CACHE") or Path(os.environ.get("XDG_CACHE_HOME") or Path.home() / ".cache") / "terrandomain") / "obj"
KEPT_DAYS = 5           # what nobody has asked for in so long goes
INCLUDE = re.compile(rb'^[ \t]*#[ \t]*include[ \t]*(?:"([^"\r\n]+)"|<([^>\r\n]+)>|(\S+))', re.M)


# Below, paths are strings: hundreds of thousands are looked up, and a Path takes many times as long to compare

@functools.cache
def digest(path: str) -> str:
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()


@functools.cache
def there(folder: str, name: str) -> str | None:
    path = os.path.normpath(os.path.join(folder, name))
    return path if os.path.isfile(path) else None


@functools.cache
def includes(path: str) -> list[tuple[bool, str]]:
    """What a file includes: whether in quotes, and the name."""
    out: list[tuple[bool, str]] = []
    for quoted, angled, other in INCLUDE.findall(Path(path).read_bytes()):
        if other:
            raise SystemExit(f"compiled: {path}: #include {other.decode()}: give the file's name, so that it's known")
        out.append((bool(quoted), (quoted or angled).decode().replace("\\", "/")))
    return list(dict.fromkeys(out))


@functools.cache
def taken(path: str, beside: tuple[str, ...], paths: tuple[str, ...]) -> tuple[list[str], list[str]]:
    """What a file includes of ours, and the names that are VC6's."""
    ours: list[str] = []
    theirs: list[str] = []
    for quoted, name in includes(path):
        # in quotes: beside the file, then beside those that include it, then as the others
        found = next((f for d in ((os.path.dirname(path), *beside, *paths) if quoted else paths) if (f := there(d, name))), None)
        if found is None:
            theirs.append(name)
        else:
            ours.append(found)
    return ours, theirs


def sources(cpp: str, paths: tuple[str, ...]) -> tuple[list[str], list[str]]:
    """cpp and all it includes of ours, in however many steps, and the names that are VC6's."""
    seen = {cpp}
    beside = (os.path.dirname(cpp),)
    theirs: set[str] = set()
    todo = [cpp]
    while todo:
        ours, others = taken(todo.pop(), beside, paths)
        theirs.update(others)
        for f in ours:
            if f not in seen:
                seen.add(f)
                todo.append(f)
                if os.path.dirname(f) not in beside:
                    beside += os.path.dirname(f),
    return sorted(seen), sorted(theirs)


@functools.cache
def line(path: str) -> str:
    return f"{os.path.relpath(path, ROOT)} {digest(path)}"


@functools.cache
def compiler() -> str:
    """VC6 as it is here: its programs, and its headers by name and size."""
    home = Path(os.environ.get("VC6_DIR") or Path(os.environ.get("XDG_DATA_HOME") or Path.home() / ".local/share") / "terrandomain/vc6") / "vc98"
    h = hashlib.sha256(VC6.read_bytes() + os.environ.get("CL", "").encode())
    for p in sorted((home / "bin").glob("*")):
        if p.suffix.lower() in (".exe", ".dll") and p.stem.lower() in ("cl", "c1", "c1xx", "c2"):
            h.update(p.name.lower().encode() + p.read_bytes())
    for d in ("include", "atl/include", "mfc/include"):
        for p in sorted((home / d).rglob("*")):
            if p.is_file():
                h.update(f"{p.relative_to(home)} {p.stat().st_size}\n".encode())
    return h.hexdigest()


def key(cpp: Path, flags: list[str]) -> str:
    paths = tuple(os.path.normpath(cpp.parent / f[2:].replace("\\", "/")) for f in flags if f.startswith("/I"))
    ours, theirs = sources(str(cpp), paths)
    said = [compiler(), *flags, *map(line, ours), *theirs]
    return hashlib.sha256("\n".join(said).encode()).hexdigest()


def undated(data: bytes) -> str:
    """An object's hash without its date."""
    return hashlib.sha256(data[:4] + data[8:]).hexdigest()


def run(cpp: Path, out: Path, flags: list[str]) -> tuple[bool, str]:
    """VC6 itself: whether it made out, and its words."""
    out.unlink(missing_ok=True)
    r = subprocess.run(["nice", "-n", "10", str(VC6), *flags, f"/Fo{os.path.relpath(out, cpp.parent)}", cpp.name],
                       cwd=cpp.parent, capture_output=True, text=True)
    words = "\n".join(line for line in (r.stdout + r.stderr).replace("\r", "").splitlines() if line.strip() not in ("", cpp.name))
    return r.returncode == 0 and out.exists(), words


def put(path: Path, data: bytes) -> None:
    """Whole or not at all, as others read there at the same time."""
    path.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.NamedTemporaryFile(dir=path.parent, delete=False) as f:
        f.write(data)
    os.replace(f.name, path)


def source(cpp: Path, out: Path, flags: list[str], again: bool = False) -> tuple[bool, str]:
    """cpp to out with these flags, if out isn't that already: whether it's there, and what the compiler said.
    again: by the compiler, whatever is kept."""
    out.parent.mkdir(parents=True, exist_ok=True)
    k = key(cpp, flags)
    beside = out.with_suffix(".key")
    kept, words = STORE / k[:2] / f"{k}.obj", STORE / k[:2] / f"{k}.txt"
    if not again:
        if out.exists() and out.stat().st_size and beside.exists() and beside.read_text().split("\n")[:2] == [k, digest_now(out)]:
            return True, beside.read_text().split("\n", 2)[2]
        try:
            data, said = kept.read_bytes(), words.read_text()
            if not data:                    # what a crash of the computer leaves of a new file
                raise FileNotFoundError(kept)
            os.utime(kept)
        except FileNotFoundError:
            pass
        else:
            put(out, data)
            beside.write_text(f"{k}\n{undated(data)}\n{said}")
            return True, said
    beside.unlink(missing_ok=True)
    good, said = run(cpp, out, flags)
    if good:
        data = out.read_bytes()
        put(words, said.encode())           # first: who finds the object finds the words
        put(kept, data)
        beside.write_text(f"{k}\n{undated(data)}\n{said}")
        tidy()
    return good, said


def digest_now(out: Path) -> str:
    return undated(out.read_bytes())


@functools.cache
def tidy() -> None:
    """Once a day, what hasn't been used for days."""
    mark = STORE / "tidied"
    now = time.time()
    if mark.exists() and now - mark.stat().st_mtime < 86400:
        return
    mark.touch()
    for p in STORE.glob("??/*.obj"):
        if now - p.stat().st_mtime > KEPT_DAYS * 86400:
            p.unlink(missing_ok=True)
            p.with_suffix(".txt").unlink(missing_ok=True)


def functions(path: Path) -> list[tuple[str, bytes, list[tuple[int, str, int]]]]:
    """An object's functions with what they refer to, in the order of their names."""
    import fcompare
    obj = fcompare.Coff(path)
    out: list[tuple[str, bytes, list[tuple[int, str, int]]]] = []
    for f in obj.functions():
        section = obj.sections[f.sec - 1]
        out.append((f.name, bytes(section.data[f.start:f.end]),
                    sorted((at - f.start, obj.symbols[i].name if i in obj.symbols else "", typ)
                           for at, (i, typ) in section.relocs.items() if f.start <= at < f.end)))
    return sorted(out)


def main() -> int:
    if sys.argv[1:] != ["--check"]:
        print(__doc__)
        return 2
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    import match
    import modules
    mod = modules.current()
    wrong = 0
    chosen = mod.sources[::20]
    with tempfile.TemporaryDirectory(dir=ROOT / "build") as d:
        for cpp in chosen:
            flags = match.flags(mod, cpp)
            a, b = Path(d) / "kept.obj", Path(d) / f"{cpp.stem}.obj"
            source(cpp, a, flags)
            good, _ = run(cpp, b, flags)
            if not good or functions(a) != functions(b):
                wrong += 1
                print(f"compiled: {cpp.name}: what is kept isn't what VC6 makes of it now")
    print(f"compiled: {len(chosen)} sources compiled anew, {wrong} differ from what is kept in {STORE}")
    return 1 if wrong else 0


if __name__ == "__main__":
    sys.exit(main())
