#!/usr/bin/env python3
"""Compare src/rmap with the original Default.dll, map by map (Wine, VC6).

    tools/rmap_test.py [SEEDS [FIRST [24]]]    # default 50 from 1 on

With 24, the FPU rounds to floats, as Direct3D 7 sets it by default. Builds tests/rmap/compare.cpp with src/rmap/*.cpp in build/rmap-test/ and runs
it next to links to the player's DLLs from orig/ee/. Low-Level Engine.dll's
import library is made from its export table.
"""

import os
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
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


def main() -> int:
    OUT.mkdir(parents=True, exist_ok=True)
    for name in DLLS:
        link = OUT / name
        if not link.exists():
            link.symlink_to((ROOT / "orig" / "ee" / name).resolve())
    names = exports(OUT / ENGINE)
    (OUT / "engine.def").write_text(f'LIBRARY "{ENGINE}"\nEXPORTS\n' + "".join(f"    {n}\n" for n in names))
    vc6("lib", "/nologo", "/machine:ix86", "/def:engine.def", "/out:engine.lib")
    flags = [f for f in match.FLAGS if not f.startswith("/I")] + match.DEFINES.get("rmap", [])
    sources = [f"..\\..\\src\\rmap\\{p.name}" for p in sorted((ROOT / "src" / "rmap").glob("*.cpp"))]
    vc6(*[f for f in flags if f != "/c"], r"/I..\..\src\dinkum", r"/FI..\..\tests\rmap\vector_bodies.h", r"..\..\tests\rmap\compare.cpp", *sources,
        "engine.lib", "user32.lib", "/Fecompare.exe")
    vc6_dir = Path(os.environ.get("VC6_DIR", Path.home() / ".local/share/terrandomain/vc6"))
    env = os.environ | {"WINEPREFIX": str(vc6_dir / "prefix"), "WINEDEBUG": "-all", "DISPLAY": "", "WAYLAND_DISPLAY": "",
                        "WINEDLLOVERRIDES": "mscoree,mshtml="}
    return subprocess.run(["wine", "compare.exe", *sys.argv[1:]], cwd=OUT, env=env, timeout=1800).returncode


if __name__ == "__main__":
    sys.exit(main())
