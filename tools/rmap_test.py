#!/usr/bin/env python3
"""Compare src/rmap with the original Default.dll, map by map (Wine, VC6).

    tools/rmap_test.py [SEEDS [FIRST [24]]]    # default 50 from 1 on
    tools/rmap_test.py --prove [-v] [-j N] [ADDRESS...]

With 24, the FPU rounds to floats, as Direct3D 7 sets it by default. --prove changes
our machine code, one instruction at a time, in the equivalents (all, or these), and says how
many of the changes some map notices (difftest.py has the same for its tests); -v: which none does. Builds
src/rmap/ as a DLL and tests/rmap/compare.cpp in build/rmap-test/ and runs it
next to links to the player's DLLs and map scripts from orig/ee/. The import
library of Low-Level Engine.dll is made from its export table.
"""

import argparse
import hashlib
import os
import re
import subprocess
import sys
from collections.abc import Iterator
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import difftest  # noqa: E402
import fcompare  # noqa: E402
import match  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "build" / "rmap-test"
ENGINE = "Low-Level Engine.dll"
DLLS = ["Default.dll", ENGINE, "sxlrt233.dll", "Mss32.dll", "binkw32.dll"]


def vc6(*args: str) -> str:
    r = subprocess.run([str(ROOT / "tools" / "vc6.sh"), *args], cwd=OUT, text=True, errors="replace",
                       capture_output=True, timeout=900)
    if r.returncode:
        sys.exit(r.stdout + r.stderr)
    return r.stdout


def exports(dll: Path) -> list[str]:
    import pefile
    pe = pefile.PE(str(dll), fast_load=True)
    pe.parse_data_directories([pefile.DIRECTORY_ENTRY["IMAGE_DIRECTORY_ENTRY_EXPORT"]])
    return [e.name.decode() for e in getattr(pe, "DIRECTORY_ENTRY_EXPORT").symbols if e.name]


# Seeds for --prove, those that notice most first. Twenty-five more noticed nothing that these don't.
PROOF = "2 11 14 15 1 4 23 10 22 24 3".split()


def script_names(scripts: Path) -> str:
    """The names in the scripts that the game has to give them, for compare.cpp."""
    text = "\n".join(p.read_text("latin-1") for p in sorted(scripts.rglob("*.rmv")))
    defined = {n.strip() for n in re.findall(r"#define\s*\(\s*([^,\s)]+)", text)}
    units: set[str] = set()
    textures: set[str] = set()
    for keyword, arguments in re.findall(r"^[ \t]*(\w+)[ \t]*\(([^)\r\n]*)\)", text, re.M):
        names = [n for n in re.split(r"[\s,]+", arguments) if re.match(r"[A-Za-z]", n) and n not in defined]
        if keyword in ("DefineForest", "DeclareRandomMapTerrain"):
            textures.update(names[:1])
            units.update(names[1:])
        elif keyword.startswith("Place") or keyword in ("DefineHerd", "AvailableAnimals"):
            units.update(names)
        else:
            textures.update(names)
    return "".join(f"U {n}\n" for n in sorted(units)) + "".join(f"T {n}\n" for n in sorted(textures - units))


def prepare() -> list[str]:
    """What both programs need beside them, and the compiler's options."""
    OUT.mkdir(parents=True, exist_ok=True)
    for name in DLLS:
        link = OUT / name
        if not link.exists():
            link.symlink_to((ROOT / "orig" / "ee" / name).resolve())
    scripts = ROOT / "orig" / "ee" / "Data" / "Random Map Scripts"
    links = OUT / "scripts"         # a folder of links: Emscripten can't list a folder that is one
    if links.is_symlink():
        links.unlink()
    links.mkdir(exist_ok=True)
    for script in scripts.resolve().iterdir():      # with the folders, from which the scripts include others
        if not (links / script.name).exists():
            (links / script.name).symlink_to(script)
    (OUT / "names.txt").write_text(script_names(scripts), "latin-1")
    (OUT / "keywords.rmv").write_text((ROOT / "tests" / "rmap" / "keywords.txt").read_text())
    names = exports(OUT / ENGINE)
    (OUT / "engine.def").write_text(f'LIBRARY "{ENGINE}"\nEXPORTS\n' + "".join(f"    {n}\n" for n in names))
    vc6("lib", "/nologo", "/machine:ix86", "/def:engine.def", "/out:engine.lib")
    flags = [f for f in match.FLAGS if not f.startswith("/I")] + match.DEFINES.get("rmap", [])
    return [f for f in flags if f != "/c"] + [r"/I..\..\src\dinkum", r"/FI..\..\tests\rmap\library_bodies.h"]


def build() -> None:
    options = prepare()
    # the containers' members are library_bodies.h's here, so not the files of instances
    sources = [f"..\\..\\src\\rmap\\{p.name}" for p in sorted((ROOT / "src" / "rmap").glob("*.cpp"))
               if not re.search(r"Instances|Assigns", p.stem)]
    vc6(*options, "/LD", *sources, "engine.lib", "/Feours.dll", "/link", "/map:ours.map")
    vc6(*options, r"..\..\tests\rmap\compare.cpp", "engine.lib", "user32.lib", "/Fecompare.exe")


def wine() -> dict[str, str]:
    vc6_dir = Path(os.environ.get("VC6_DIR", Path.home() / ".local/share/terrandomain/vc6"))
    return os.environ | {"WINEPREFIX": str(vc6_dir / "prefix"), "WINEDEBUG": "-all", "DISPLAY": "", "WAYLAND_DISPLAY": "",
                         "WINEDLLOVERRIDES": "mscoree,mshtml,winedevice.exe,explorer.exe="}


def compare(*args: str, timeout: float = 1800, quiet: bool = False) -> int:
    out = subprocess.DEVNULL if quiet else None
    try:
        return subprocess.run(["wine", "compare.exe", *args], cwd=OUT, env=wine(), timeout=timeout, stdout=out, stderr=out).returncode
    except subprocess.TimeoutExpired:
        return 3


def original_maps(seeds: list[int], jobs: int = 4) -> dict[int, list[str]]:
    """What the original's generator makes of the tests' maps, a list of lines for each seed (tests/rmap/Print.h).
    Kept in build/rmap-test/maps-*/, until anything that it comes from changes."""
    options = prepare()
    tests = ROOT / "tests" / "rmap"
    parts = [tests / "print.cpp", tests / "Print.h", tests / "Maps.h", tests / "library_bodies.h", OUT / "names.txt",
             OUT / "keywords.rmv", ROOT / "src" / "common" / "RandomMap.h", OUT / "Default.dll",
             *sorted((OUT / "scripts").glob("*.rmv"))]
    kept = OUT / f"maps-{hashlib.sha256(b''.join(p.read_bytes() for p in parts)).hexdigest()[:16]}"
    missing = [s for s in seeds if not (kept / str(s)).exists()]
    if missing:
        kept.mkdir(exist_ok=True)
        vc6(*options, r"..\..\tests\rmap\print.cpp", "engine.lib", "user32.lib", "/Feprint.exe")

        def one(seed: int) -> None:
            done = subprocess.run(["nice", "-n", "10", "wine", "print.exe", "1", str(seed)], cwd=OUT, env=wine(), timeout=300,
                                  capture_output=True)
            if done.returncode:
                raise SystemExit(f"rmap_test: print.exe with seed {seed} ended with {done.returncode}: {done.stdout[-300:]!r}")
            part = kept / f"{seed}.part"
            part.write_bytes(done.stdout.replace(b"\r\n", b"\n"))
            part.rename(kept / str(seed))

        with ThreadPoolExecutor(jobs) as pool:
            list(pool.map(one, missing))
    return {s: (kept / str(s)).read_text("latin-1").splitlines() for s in seeds}


def functions() -> Iterator[tuple[int, str, int, bytes, set[int]]]:
    """Of each equivalent that ours.dll has: its address there, and its name, place in the file, code and relocations."""
    import pefile
    pe = pefile.PE(str(OUT / "ours.dll"), fast_load=True)
    places = dict(re.findall(r"^ [0-9a-f]{4}:[0-9a-f]{8} +(\S+) +([0-9a-f]{8}) ", (OUT / "ours.map").read_text("latin-1"), re.M))
    known = match.equivalents(ROOT / "config" / "rmap" / "equiv.tsv")
    objects = [fcompare.Coff(p) for p in sorted(OUT.glob("*.obj")) if p.stem != "compare"]
    for address, e in sorted(known.items()):
        last = e.name.split("::")[-1]
        for obj in objects:
            f = next((f for f in obj.functions() if re.match(rf"\?{re.escape(last)}@", f.name) and f.name in places), None)
            if f is not None:
                section = obj.sections[f.sec - 1]
                at = pe.get_offset_from_rva(int(places[f.name], 16) - pe.OPTIONAL_HEADER.ImageBase)
                yield address, e.name, at, section.data[f.start:f.end], {o - f.start for o in section.relocs}
                break
        else:
            print(f"rmap_test: {address:08x} {e.name}: the test has the library's own, not ours", flush=True)


def prove(wanted: list[str], jobs: int, verbose: bool) -> int:
    dll = (OUT / "ours.dll").read_bytes()

    def lives(at: int, change: tuple[int, bytes, str]) -> bool:
        address, new, _ = change
        path = OUT / f"changed-{at + address:x}-{new.hex()}.dll"
        path.write_bytes(dll[:at + address] + new + dll[at + address + len(new):])
        try:        # the first that notices is enough
            return all(compare("1", seed, "53", path.name, timeout=60, quiet=True) == 0 for seed in PROOF) \
                and compare("1", "11", "24", path.name, timeout=60, quiet=True) == 0
        finally:
            path.unlink()

    if not lives(0, (0, dll[:1], "")):
        raise SystemExit("rmap_test: differs without a change")
    weak = 0
    for address, name, at, code, relocated in functions():
        if wanted and f"{address:08x}" not in wanted:
            continue
        changes = difftest.mutants(code, 0, relocated)
        with ThreadPoolExecutor(jobs) as pool:
            alive = [c[2] for c, live in zip(changes, pool.map(lambda c: lives(at, c), changes)) if live]
        caught = len(changes) - len(alive)
        weak += caught < 0.8 * len(changes)
        print(f"{caught:4} of {len(changes):3} caught  {address:08x}  {name}", flush=True)
        for text in alive if verbose else ():
            print(f"        lives: {text}")
    print(f"rmap_test: {weak} notice less than 80 %")
    return 0


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("what", nargs="*")
    ap.add_argument("--prove", action="store_true")
    ap.add_argument("-j", "--jobs", type=int, default=4)
    ap.add_argument("-v", "--verbose", action="store_true")
    args = ap.parse_args()
    build()
    return prove(args.what, args.jobs, args.verbose) if args.prove else compare(*args.what)


if __name__ == "__main__":
    sys.exit(main())
