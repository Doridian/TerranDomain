"""The game's modules (config/modules.tsv), and the one a tool works on.

The game is an executable and the developers' DLLs. A tool works on one of
them at a time: $TD_MODULE, or `make TARGET MOD=lle`; `ee` by default.
"""
from __future__ import annotations

import os
from pathlib import Path
from typing import NamedTuple

ROOT = Path(__file__).resolve().parent.parent
CONFIG = ROOT / "config"


class Module(NamedTuple):
    name: str
    file: str
    base: int
    text: tuple[int, int]
    end: int
    folders: tuple[str, ...]
    what: str

    @property
    def path(self) -> Path:
        return ROOT / "orig" / self.file

    @property
    def image(self) -> tuple[int, int]:
        return (self.base, self.end)

    @property
    def config(self) -> Path:
        return CONFIG / self.name

    @property
    def map(self) -> Path:
        return ROOT / "build" / "map" / self.name

    @property
    def sources(self) -> list[Path]:
        """The .cpp files it's compiled from: its own, and those it shares with another module (dx7tnl has all of dx7's)."""
        return sorted((cpp for d in self.folders for cpp in (ROOT / "src" / d).glob("*.cpp")), key=lambda cpp: cpp.name)

    @property
    def program(self) -> str:
        """The program's path in the Ghidra project."""
        return "/" + Path(self.file).name


def load() -> dict[str, Module]:
    out: dict[str, Module] = {}
    for line in (CONFIG / "modules.tsv").read_text().splitlines():
        if not line.strip() or line.startswith("#"):
            continue
        name, file, base, lo, hi, end, folders, what = line.split("\t")
        out[name] = Module(name, file, int(base, 16), (int(lo, 16), int(hi, 16)), int(end, 16), tuple(folders.split()), what)
    return out


def current() -> Module:
    mods = load()
    name = os.environ.get("TD_MODULE") or "ee"
    if name not in mods:
        raise SystemExit(f"modules: no module {name!r} in config/modules.tsv ({', '.join(mods)})")
    return mods[name]
