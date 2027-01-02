#!/usr/bin/env python3
"""The game's scenarios, .scn (docs/FORMATS.md): describe, dump, draw, build, check.
Also the ready-made civilizations, .civ, and the campaigns' lists of scenarios, .txt.

  scn.py info FILE...            what a scenario holds: size, players, objects, triggers
  scn.py json FILE... [-o DIR]   all of it as JSON (.civ and .txt too; default DIR: dump/scn)
  scn.py build FILE.json -o OUT  the file again, from its JSON
  scn.py png FILE... [-o DIR]    a map: the terrain, the water, the objects in their players'
         [-s N] [--areas]        colours, N pixels a tile; with the triggers' areas
  scn.py check                   every file in orig/'s archives taken apart field by field, its
                                 references followed, written back byte for byte (make scn-check)

A scenario is a saved game (.ees, which this reads too): a header, then eleven sections, each what one
persistent class of the game writes. The functions below follow the classes'
Save functions field for field; the comment above each gives its address.
Each describes a structure once, for reading and writing alike.

Names: field_a44 is the member at 0xa44 of the object the code saves
(field_4c_38: at 0x38 of the one that 0x4c points to); aoc_ae8 likewise in
EE-AOC.exe's class, which only the expansion's version writes; value_a and so
on have no such place, or it wasn't worked out. Other names say what the code
does with the field, or are what it obviously is (x, y, name).

FILE is a member taken out of an archive (tools/ssa.py extract). What this
writes is the game's: it stays in dump/.
"""
from __future__ import annotations

import argparse
import functools
import json
import math
import struct
import sys
from array import array
from collections import Counter
from collections.abc import Callable, Iterator
from pathlib import Path
from typing import Any

sys.path.insert(0, str(Path(__file__).resolve().parent))
import dat  # noqa: E402
import ssa  # noqa: E402
import sst  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "dump" / "scn"
VERSIONS = (231, 248, 249, 250)     # those that occur; the first is Empire Earth's own
AOC = 248                           # from here on The Art of Conquest's classes write more

Record = dict[str, Any]


class FormatError(Exception):
    pass


# What a field's type is in struct's terms. A bool stays the byte it is.
TYPES = {"bool": "B", "char": "b", "u8": "B", "i16": "h", "u16": "H", "i32": "i", "u32": "I", "f32": "f",
         "cell": "2i", "rect": "4i", "point": "3f", "color": "3f", "transform": "16f"}


@functools.cache
def _spec(spec: str) -> list[tuple[struct.Struct | None, list[tuple[str, int]]]]:
    """A field list ("u32:id f32:field_3c str:name") as runs of numbers and single strings.
    A type can have a count: "u32*10:field_a44". A string is a run with no struct."""
    out: list[tuple[struct.Struct | None, list[tuple[str, int]]]] = []
    fmt, names = "<", []

    def flush() -> None:
        nonlocal fmt, names
        if names:
            out.append((struct.Struct(fmt), names))
        fmt, names = "<", []

    for word in spec.split():
        kind, name = word.split(":")
        kind, _, times = kind.partition("*")
        if kind == "str":
            flush()
            out.append((None, [(name, 0)]))
            continue
        code = TYPES[kind]
        n = (int(code[:-1]) if len(code) > 1 else 1) * int(times or 1)
        fmt += f"{n}{code[-1]}"
        names.append((name, n if n > 1 or times else 0))
    flush()
    return out


def from_hex(v: str) -> float:
    """A float that JSON couldn't hold."""
    x: float = struct.unpack("<f", bytes.fromhex(v))[0]
    return x


class Coder:
    """One description of a structure both reads and writes it: the functions below get a Coder and a
    record, and each call fills the record's fields from the file, or puts them there."""

    def __init__(self, data: bytes | None, what: str, version: int) -> None:
        self.data = data
        self.what = what
        self.version = version
        self.pos = 0
        self.out: list[bytes] = []

    @property
    def epochs(self) -> int:
        return 14 if self.version < AOC else 15

    def fail(self, message: str) -> FormatError:
        return FormatError(f"{self.what}: at {self.pos:#x}: {message}")

    def take(self, n: int) -> bytes:
        if self.data is None or n > len(self.data) - self.pos:
            raise self.fail(f"{n} bytes wanted, {len(self.data or b'') - self.pos} left")
        self.pos += n
        return self.data[self.pos - n:self.pos]

    def fields(self, d: Record, spec: str) -> None:
        for s, names in _spec(spec):
            if s is None:
                self.string(d, names[0][0])
            elif self.data is None:
                values: list[Any] = []
                for name, n in names:
                    if n:
                        values.extend(d[name])
                    else:
                        values.append(d[name])
                self.out.append(s.pack(*(from_hex(v) if isinstance(v, str) else v for v in values)))
            else:
                got = s.unpack(self.take(s.size))
                at = 0
                for name, n in names:
                    if name in d:
                        raise self.fail(f"{name} is described twice")
                    d[name] = list(got[at:at + n]) if n else got[at]
                    at += n or 1

    def string(self, d: Record, name: str) -> None:
        if self.data is None:
            b = d[name].encode("latin-1") + b"\0"
            self.out.append(struct.pack("<I", len(b)) + b)
            return
        n = struct.unpack("<I", self.take(4))[0]
        b = self.take(n)
        if not b or b.index(0) != n - 1:
            raise self.fail(f"{name}: not a string")
        d[name] = b[:-1].decode("latin-1")

    def raw(self, d: Record, name: str, size: int) -> None:
        """Bytes left as they are; hexadecimal once they have been through JSON."""
        if self.data is None:
            b = d[name]
            self.out.append(bytes.fromhex(b) if isinstance(b, str) else b)
        else:
            d[name] = self.take(size)

    def count(self, n: int, kind: str = "u32") -> int:
        """A count: `n` when writing, whatever n is when reading."""
        d: Record = {} if self.data is not None else {"n": n}
        self.fields(d, f"{kind}:n")
        got: int = d["n"]
        if self.data is not None and not 0 <= got <= len(self.data):
            raise self.fail(f"a count of {got}")
        return got

    def expect(self, value: int, kind: str = "u32") -> None:
        if (got := self.count(value, kind)) != value:
            raise self.fail(f"{got}, not {value}")

    def values(self, d: Record, name: str, kind: str = "u32") -> None:
        """A counted list of numbers."""
        n = self.count(len(d.get(name, ())))
        if n:
            d.pop(name, None) if self.data is not None else None
            self.fields(d, f"{kind}*{n}:{name}")
        else:
            d[name] = []

    def records(self, d: Record, name: str, item: Callable[[Coder, Record], None] | str, n: int | None = None) -> None:
        """A list of records, with its count before it unless `n` gives it."""
        items: list[Record] = d.setdefault(name, [])
        size = self.count(len(items)) if n is None else n
        for i in range(size):
            if self.data is not None:
                items.append({})
            if isinstance(item, str):
                self.fields(items[i], item)
            else:
                item(self, items[i])

    def record(self, d: Record, name: str, item: Callable[[Coder, Record], None]) -> None:
        item(self, d.setdefault(name, {}))


# --- the terrain

def rows(width: int, height: int, corners: int = 0) -> list[tuple[int, int]]:
    """The map is a rectangle standing on a corner in a square of width + height tiles. For each of the
    square's rows, the first tile that is on the map and the one after the last (`corners`: 1 for the
    tiles' corners, of which there is one more each way). ee:00518b88, lle:1003f4dd"""
    size = width + height + corners
    return [(max(height - 1 - y, y - height - corners, 0),
             min(height + corners + y, size - 1, size - 1 - (y - width - corners)) + 1) for y in range(size)]


# EEDoppelganger, ee:005f3ca1, and EEComplexDoppelganger, ee:0040698f: an object as this player last
# saw it, whatever has become of it since
def doppelganger(c: Coder, d: Record) -> None:
    c.fields(d, "bool:complex u32:unit u32:player")
    if d["complex"]:
        c.fields(d, "transform:field_10 i32:field_50 i32:field_5c u32:field_68 u32:field_54 f32:field_58 "
                    "i32:field_60 i32:field_64 bool:field_6c")


# EEMap, ee:005138c9; its tiles, 00519136; the mesh, GETerrainMesh::Save, lle:1003f757
def terrain(c: Coder, d: Record) -> None:
    c.fields(d, "i32:width i32:height u32:players")
    if not (0 < d["width"] <= 4096 and 0 < d["height"] <= 4096 and d["players"] <= 64):
        raise c.fail(f"a map of {d['width']} x {d['height']} for {d['players']} players")
    tiles = sum(hi - lo for lo, hi in rows(d["width"], d["height"]))
    corners = sum(hi - lo for lo, hi in rows(d["width"], d["height"], 1))
    seen = (d["players"] + 1) // 2 * 4          # RTSTile, ee:00519ff7: a u16 for each player, or two of them a u32
    tile = struct.Struct(f"<f{seen}s")
    vertex = struct.Struct("<fB")
    if c.data is not None:
        got = []
        d["remembered"] = []                    # EETile, ee:00516d6b: only games have any
        for i in range(tiles):
            got.append(tile.unpack(c.take(tile.size)))
            for _ in range(c.count(0)):
                d["remembered"].append({"tile": i})
                doppelganger(c, d["remembered"][-1])
        d["tile_heights"] = array("f", (t[0] for t in got))
        d["tile_seen"] = b"".join(t[1] for t in got)
        c.expect(d["width"], "i32")
        c.expect(d["height"], "i32")
        cells = c.take(tiles * 2)
        d["types"], d["water"] = cells[::2], cells[1::2]
        points = list(vertex.iter_unpack(c.take(corners * vertex.size)))
        d["corner_heights"] = array("f", (p[0] for p in points))
        d["corner_colors"] = bytes(p[1] for p in points)
    else:
        sight, types, water, colors = (bytes.fromhex(b) if isinstance(b, str) else b for b in
                                       (d["tile_seen"], d["types"], d["water"], d["corner_colors"]))
        remembered: dict[int, list[Record]] = {}
        for r in d["remembered"]:
            remembered.setdefault(r["tile"], []).append(r)
        for i, h in enumerate(d["tile_heights"]):
            c.out.append(tile.pack(h, sight[i * seen:(i + 1) * seen]))
            here = remembered.get(i, [])
            c.count(len(here))
            for r in here:
                doppelganger(c, r)
        c.expect(d["width"], "i32")
        c.expect(d["height"], "i32")
        cells = bytearray(2 * tiles)
        cells[::2], cells[1::2] = types, water
        c.out.append(bytes(cells))
        c.out.extend(vertex.pack(h, k) for h, k in zip(d["corner_heights"], colors, strict=True))
    c.fields(d, "u32:field_17c6dc u32:default_type u32:field_181730 u32:field_181740")


# --- units

GOAL = "u32:field_8 bool:field_1c u32:field_14 bool:field_1d u32:field_c u32:field_10 "
GOALS = {       # the goal's kind: what its class writes
    1: GOAL + "point:field_20 bool:field_30 f32:field_2c bool:field_31 bool:field_32 bool:field_33",  # EEUGLocation
    2: GOAL + "u32:unit u32:field_2c i32:field_34 i32:field_38",  # EEUGAttackUnit
    3: GOAL + "point:field_20",  # EEUGAttackGround
    4: GOAL + "u32:unit bool:field_58 bool:field_59 i32:field_54 bool:field_5a",  # EEUGBuildRepair
    6: GOAL + "u32:unit u32:field_3c bool:field_40 point:field_20 bool:field_41 point:field_2c",  # EEUGGather
    7: GOAL,  # EEUGLoadTransport
    8: GOAL + "u32:unit i32:value_a i32:value_b cell:field_2c cell:field_24",  # EEUGUnloadTransport
    9: GOAL + "u32:field_20 u32:unit bool:field_28",  # EEUGPatrol
    10: GOAL + "u32:value_a cell:field_3c bool:field_48 bool:field_49 u32:field_44",  # EEUGExplore
    11: GOAL + "u32:unit u32:field_24 i32:field_28 i32:field_2c i32:field_30",  # EEUGCastCalamity
    12: GOAL,  # EEUGLoadGarrison
    15: "",  # EEUGHealUnit
}


# ee:005f5d0c
def goal_queue(c: Coder, d: Record) -> None:
    c.records(d, "goals", goal)
    c.fields(d, "u32:field_1c u32:field_20 bool:field_24")


# the RTSUnitGoal classes; made by kind, ee:0062841c
def goal(c: Coder, d: Record) -> None:
    c.fields(d, "u8:kind")
    kind = d["kind"]
    if kind not in GOALS:
        raise c.fail(f"a goal of kind {kind}")
    c.fields(d, GOALS[kind])
    if kind == 2 and c.version >= AOC:
        c.fields(d, "bool:aoc_40")
    if kind in (7, 12):
        c.fields(d, "u32:unit")
        c.values(d, "units")
        c.fields(d, "f32:field_64 point:field_44 cell:field_54 cell:field_5c")
        if kind == 12:
            c.fields(d, "i32:field_6c i32:field_68 bool:field_70")
    elif kind == 15:
        c.fields(d, "bool:has_unit")
        if d["has_unit"]:
            c.fields(d, "u32:unit u32:field_3c")


# EEUnit, ee:00616ebf and 00628e8e
def simple_unit(c: Coder, d: Record) -> None:
    c.fields(d, "i32:x i32:y u32:id bool:field_28 bool:value_a bool:field_2b "
                "u32:resource f32:health i32:amount i32:value_b")


# EEComplexUnit, ee:005e6c29
def complex_unit(c: Coder, d: Record) -> None:
    simple_unit(c, d)
    if c.version < AOC:
        c.values(d, "field_48", "i32")
    else:
        c.records(d, "field_48", "i32:family u32:field_4")
    c.values(d, "field_58")
    c.values(d, "field_6c")
    c.records(d, "field_7c", "point:field_0 f32:field_c f32:field_10")
    c.fields(d, "point:field_10c transform:field_130 bool:field_342 f32:field_174 u32:field_178 point:field_17c "
                "point:field_188 i32:field_1a4 i32:field_1a8 u32:field_1c0 u32:field_1c4 u32:field_1cc u32:field_1d0 "
                "u32:field_1d4 u32:field_1d8 u32:field_1e8")
    c.values(d, "field_204", "f32")
    c.fields(d, "f32:field_210 f32:field_238 f32:field_220 f32:field_21c i32:field_25c u32:field_260 u32:field_264 "
                "u32:field_268 u32:field_26c f32:field_224 f32:field_29c i32:field_294 i32:field_278 i32:field_27c "
                "f32:field_28c i32:field_2a0 i32:field_2a4 i32:field_2a8 i32:field_2ac i32:field_2b8 i32:field_290 "
                "f32:field_22c f32:field_248 i32:field_2b4 i32:field_280 u32:field_2e4 u32:field_2fc u32:value_c "
                "u32:field_2e8 u32:field_304 u32:field_300 u16:field_330 bool:field_33b bool:field_334 bool:field_335 "
                "bool:field_337 bool:field_33f bool:field_33e bool:field_336 bool:field_340 f32:field_218 "
                "bool:field_33a u32:field_1f8 i32:field_2b0 u32:field_2f8 u32:field_1dc u32:field_1e0 f32:field_284 "
                "i32:field_288 bool:field_338 i32:field_274 u32:field_1fc f32*2:field_dc bool:field_341 "
                "color:field_1ac bool:field_33d bool:field_33c u32:field_270 f32:field_228")
    c.records(d, "field_94", goal_queue)
    c.fields(d, "i32:field_2bc i32:field_2c0 u32:field_200 u32:field_1e4")
    c.values(d, "field_b8")
    c.fields(d, "f32:field_240 bool:field_343 bool:field_344 u32:field_318 u32:field_314 u32:field_310 u32:field_30c "
                "bool:value_d cell:value_e i32:field_2c4 i32:field_2c8 f32:field_2d0 i32:field_2cc bool:field_339 "
                "f32*3:value_f f32:field_214 u32:field_208 u16:field_332 u32:field_1f4 bool:field_345")
    c.values(d, "field_d0", "i32")
    c.fields(d, "i32:field_2dc i32:field_2e0 point:field_124 u32:field_31c")
    if c.version >= AOC:
        c.fields(d, "u32:aoc_328 bool:aoc_355 u32:aoc_358 u16:aoc_35c f32:aoc_250 u32:aoc_32c")


# ee:0055b25c
def unit(c: Coder, d: Record) -> None:
    c.fields(d, "u32:dbobject bool:saved")
    if d["saved"]:
        c.fields(d, "bool:complex")
        (complex_unit if d["complex"] else simple_unit)(c, d)


# --- players

def upgrade(c: Coder, d: Record) -> None:
    c.fields(d, "u32:index str:field_4c")
    c.raw(d, "field_4", 64)
    c.fields(d, "i32:field_44")


def tech_tree(c: Coder, d: Record) -> None:
    n = c.epochs
    c.expect(n)
    c.fields(d, "i32:field_4f0")
    c.records(d, "techs", "i32:tech bool:field_1 bool:field_2 bool:field_3")
    c.fields(d, "i32:epoch i32:field_4e8 i32:field_4ec i32*%d:epochs" % n)


def statistic(c: Coder, d: Record) -> None:
    c.fields(d, "u32:field_c bool:field_10")
    c.records(d, "values", "u32:field_0 u32:field_4")


def air(c: Coder, d: Record) -> None:
    c.records(d, "field_8", landing)
    c.fields(d, "i32:field_18 i32:field_1c")


def landing(c: Coder, d: Record) -> None:
    c.fields(d, "u32:unit")
    c.records(d, "queue", "u32:unit u32:field_4")


def group(c: Coder, d: Record) -> None:
    c.fields(d, "u32:formation")
    c.values(d, "units")


def improvement(c: Coder, d: Record) -> None:
    c.fields(d, "u32:field_0 f32:field_4")
    c.values(d, "field_8")


def patrol(c: Coder, d: Record) -> None:
    c.fields(d, "u32:field_18")
    c.values(d, "field_c")
    c.fields(d, "bool:field_1c")


def town(c: Coder, d: Record) -> None:
    c.fields(d, "u32*4:value_a rect:field_84 u16:field_f6 f32:field_b8 bool:field_f8 u32:field_bc u32:field_c0 "
                "u32:field_c4 u32:field_cc u32:field_e4 u32:field_d4 u32:field_d8 i32:field_e8 i32:field_f0 "
                "u16:field_f4 u32:field_d0 cell:field_9c cell:field_94")
    c.values(d, "value_b")
    c.fields(d, "u32:field_e0 u32:field_dc u32:value_c")


# EEPlayer, ee:0055aaa8; the units, 0055fe79
def player(c: Coder, d: Record) -> None:
    c.fields(d, "u32*10:field_a44")
    n = c.count(len(d.get("upgrades", ())))
    c.expect(0x10)
    c.records(d, "upgrades", upgrade, n)
    c.fields(d, "bool:field_466 bool:field_465 u32:field_458 u32:field_45c color:color str:name u32:field_460")
    d.setdefault("units", [[] for _ in range(128)])
    for bucket in d["units"]:
        c.records({"units": bucket}, "units", unit)
    c.fields(d, "bool:field_467 u32:value_a bool:has_tech_tree")
    if d["has_tech_tree"]:
        c.record(d, "tech_tree", tech_tree)
    c.fields(d, "i32:field_b0c")
    c.expect(7)
    c.fields(d, "i32*7:field_af0")
    c.records(d, "patrols", patrol)
    c.fields(d, "str:stat_name u32:field_300")
    c.expect(31)
    c.records(d, "statistics", statistic, 31)
    c.fields(d, "i32:field_b10 i32:field_b14")
    c.records(d, "diplomacy", "u32:field_9e4 bool:field_b2c", 17)
    c.records(d, "air", air)
    c.record(d, "selected", group)
    c.fields(d, "u32:value_b u32:field_a28 i32:field_b18 bool:field_b3f u32:field_9e0")
    c.values(d, "civ", "u32")
    c.fields(d, "u32:field_34 u32:field_38 bool:field_3c bool:field_3d str:civ_name")
    c.records(d, "groups", group, 20)
    c.fields(d, "str:field_7ac")
    c.records(d, "improvements", improvement)
    c.values(d, "field_8a4")
    c.records(d, "towns", town)
    c.expect(2)
    c.expect(5)
    c.fields(d, "u32*10:field_ab8 u32:field_a30")
    c.records(d, "events", "i32*3:field_14 f32:field_18 bool:field_20 i32*3:field_1c")
    c.fields(d, "f32:field_a3c f32:field_a40 bool*4:field_b44")
    c.records(d, "field_7c0", "u32:field_0 cell:field_4 u32:field_10 i32:field_14")
    c.values(d, "field_8f8")
    if c.version >= AOC:
        c.fields(d, "u32:aoc_ae8 i32*5:aoc_b50 i32*5:aoc_b64 i32:aoc_b78 u32:aoc_aec")


# The names: each field is set from a row of dbcpbehavior (ee:00431697), and the row is a
# variable of the scenario effect that sets it (ee:005b0581), a toggle that of ee:005b16ef.
# docs/COMPUTERPLAYER.md says what each does
COMPUTER = (
    "bool:field_efa f32:unit_cost_medium i32:carriers_max f32:carrier_cap_share f32:carrier_chance "
    "i32:air_explorers f32:computer_vs_computer_aggression i32:attack_enemy_chance "
    "i32:attack_claim_resource_chance i32:attack_revenge_chance i32:field_ce4 i32:field_ce8 f32:field_bc4 "
    "i32:attack_delay_max i32:attack_delay_min i32:attack_frequency_max i32:attack_frequency_min i32:field_d04 "
    "i32:initial_attack_delay_bound_max i32:initial_attack_delay_bound_min i32:initial_attack_delay_max "
    "i32:initial_attack_delay_min f32:field_bc8 f32:town_guard_share i32:field_d40 i32:field_d44 "
    "f32:citizen_share i32:defense_group_size_max i32:defense_group_size_min i32:epoch_minutes_max "
    "i32:epoch_minutes_min f32:guard_continent_share f32:guard_chokepoint_air_share f32:guard_chokepoint_share "
    "f32:guard_high_ground_share f32:field_c00 f32:field_c04 f32:field_c08 f32:field_c0c f32:field_c10 "
    "f32:field_c14 f32:field_c18 f32:field_c1c f32:field_c20 f32:guard_town_share f32:field_c28 "
    "f32:guard_waterway_share i32:heroes_max f32:hero_cap_share f32:hero_chance i32:improved_units "
    "i32:improvements_per_unit i32:defense_replenish_delay_max i32:defense_replenish_delay_min i32:land_explorers "
    "i32:field_d94 i32:airports_max i32:archery_ranges_max i32:barracks_max i32:docks_max i32:granaries_max "
    "i32:hospitals_max i32:cyber_factories_max i32:cyber_laboratories_max i32:naval_yards_max "
    "i32:universities_max i32:siege_factories_max i32:stables_max i32:temples_max f32:defensive_unit_cap "
    "f32:attack_response_range f32:field_c44 f32:field_c48 i32:priests_max f32:priest_cap_share f32:priest_chance "
    "i32:prophets_max f32:prophet_cap_share f32:prophet_chance i32:research_seconds i32:field_e10 "
    "i32:sea_explorers i32:priorities_more i32:field_e24 i32:field_e28 i32:field_e2c i32:field_e30 i32:field_e34 "
    "i32:field_e38 i32:field_e3c i32:field_e40 i32:field_e44 i32:field_e48 i32:field_e4c f32:field_c5c "
    "f32:field_c64 f32:field_c60 i32:airports_per_units i32:archery_ranges_per_units i32:barracks_per_units "
    "i32:docks_per_units i32:granaries_per_units i32:hospitals_per_units i32:cyber_factories_per_units "
    "i32:cyber_laboratories_per_units i32:naval_yards_per_units i32:universities_per_units "
    "i32:siege_factories_per_units i32:stables_per_units i32:temples_per_units bool:builds_and_repairs "
    "bool:pays_one_percent bool:defends bool:field_efe bool:explores bool:gathers bool:field_f01 bool:attacks "
    "bool:ignores_humans_level u32:difficulty i32:attack_frequency_factor_easy i32:attack_frequency_factor_hard "
    "i32:initial_attack_factor_easy i32:initial_attack_factor_hard i32:attack_group_factor_easy "
    "i32:attack_group_factor_hard i32:unit_cost_easy i32:unit_cost_hard i32:epoch_factor_easy "
    "i32:epoch_factor_hard i32:population_factor_easy i32:population_factor_hard i32:research_factor_easy "
    "i32:research_factor_hard u32:value_b i32:tank_factories_per_units i32:tank_factories_max "
    "i32:military_buildings_min_easy i32:military_buildings_min_deathmatch_easy i32:military_buildings_min_medium "
    "i32:military_buildings_min_deathmatch_medium i32:military_buildings_min_hard "
    "i32:military_buildings_min_deathmatch_hard f32:counter_share f32:counter_share_islands "
    "f32:counter_specialized_chance u32:field_eec f32:field_be0 f32:naval_unit_weight f32:air_unit_weight "
)
COMPUTER_2 = (
    "i32:flame_throwers bool:has_attacked i32:defense_update_easy i32:defense_update_medium "
    "i32:defense_update_hard i32:defense_update_deathmatch_easy i32:defense_update_deathmatch_medium "
    "i32:defense_update_deathmatch_hard i32:town_guard_update_easy i32:town_guard_update_medium "
    "i32:town_guard_update_hard i32:town_guard_update_deathmatch_easy i32:town_guard_update_deathmatch_medium "
    "i32:town_guard_update_deathmatch_hard i32:population_factor_medium i32:attack_group_factor_medium "
    "i32:ally_aid_easy i32:ally_aid_medium i32:ally_aid_hard i32:ships_deathmatch_easy "
    "i32:ships_deathmatch_medium i32:ships_deathmatch_hard i32:ships_easy i32:ships_medium i32:ships_hard "
    "i32:ship_minutes f32:siege_percentage i32:last_attack_buildings u32:field_bac u32:field_bb0 u32:field_ef0 "
    "i32:expansion_seconds_easy i32:expansion_seconds_medium i32:expansion_seconds_hard "
)


# EECPExplorationManager, ee:0047b257
def exploration(c: Coder, d: Record) -> None:
    c.values(d, "field_4")
    c.fields(d, "bool:field_2c bool:field_2d")
    c.values(d, "field_14", "i32")


# EECPPersonnel, ee:00483ae4
def personnel(c: Coder, d: Record) -> None:
    c.records(d, "field_4", "u32:key u32:field_24")
    c.records(d, "requests", personnel_request)
    c.fields(d, "u32:field_2c")
    c.values(d, "field_1c")


# EECPPersonnelRequest, ee:0048220e
def personnel_request(c: Coder, d: Record) -> None:
    c.fields(d, "i32:key")
    c.records(d, "field_8", "u32:unit u32:field_4 u32:field_8 bool:field_c")
    c.fields(d, "f32:field_24 i32:field_3c u16:field_28 i32:field_2c cell:field_18 u32:field_30 u32:field_34")


def intelligence(c: Coder, d: Record) -> None:
    c.values(d, "field_4")
    c.fields(d, "cell:field_14 u32:player f32:field_24 i32:field_28 i32:field_2c u32:field_30 u32:field_38 "
                "u32:field_34")


# FUN_0047c680, which the classes below hold as well
def location(c: Coder, d: Record) -> None:
    c.fields(d, "cell:field_4 u32:field_c i32:field_10 u32:field_14")


# EECPAGTask, ee:0044213e
def task(c: Coder, d: Record) -> None:
    c.record(d, "location", location)
    c.fields(d, "u32:unit u32:player f32:field_24 i32:field_28 i32:field_2c bool:field_30 bool:field_31")


# EECPAGOrder, ee:00441e2d
def order(c: Coder, d: Record) -> None:
    c.record(d, "location", location)
    c.fields(d, "u32:field_1c u32:field_20 u32:field_24 i32:field_28 i32:field_2c u32:field_34 bool:field_38 "
                "i32:field_30")


# EECPAttackSubGroupUnit, ee:00464088
def member(c: Coder, d: Record) -> None:
    c.fields(d, "i32:kind")
    c.record(d, "location", location)
    c.fields(d, "u32:unit u32:field_48 u32:field_78 u32:field_7c bool:field_80 bool:field_81 bool:field_82 "
                "i32:field_54 f32:field_6c f32:field_64 f32:field_60 f32:field_68 u32:field_50 i32:field_58 "
                "i32:field_5c")


# EECPAttackSubGroup, ee:0045dc5c, and what its subclasses add
def sub_group(c: Coder, d: Record) -> None:
    c.fields(d, "i32:kind")
    c.records(d, "members", member)
    c.records(d, "field_60", "cell:field_0 i32:field_8")
    c.fields(d, "rect:field_74")
    c.record(d, "field_cc", location)
    c.record(d, "field_e4", location)
    c.record(d, "field_fc", task)
    c.fields(d, "i32:field_188 i32:field_198 f32:field_19c u32*8:field_1a0 i32:field_1c8 u32:field_1d0 i32:field_1d4 "
                "bool:field_1dc bool:field_1dd bool:field_1de bool:field_1df i32:field_1d8 i32:field_1cc")
    if d["kind"] in (0, 5, 8):          # EECPASGLand, EECPASGHelicopter: ee:0044c324
        c.record(d, "field_1f4", location)
        c.record(d, "field_20c", location)
        c.fields(d, "u32:field_23c i32:field_240 bool:field_194 cell:field_224 cell:field_22c")
        c.records(d, "field_1e4", "cell:field_0 u32:field_8")
    elif d["kind"] in (3, 4):           # EECPASGSeaTransport, EECPASGAirTransport: ee:004500ab
        c.fields(d, "u32:field_1e4 i32:field_1ec")


# EECPAttackGroup, ee:00456d76
def attack_group(c: Coder, d: Record) -> None:
    c.record(d, "task", task)
    c.records(d, "sub_groups", sub_group)
    c.records(d, "orders", order)
    c.fields(d, "u32:field_60 u16:field_68 bool:field_6a")


# EECPCombatManager, ee:00471cb4
def combat(c: Coder, d: Record) -> None:
    c.record(d, "personnel", personnel)
    c.records(d, "attack_groups", attack_group)
    c.fields(d, "i32:field_48_28 u32:field_4c_38 bool:field_4c_48")

    def one(c: Coder, d: Record) -> None:
        c.fields(d, "bool:live")
        if d["live"]:
            intelligence(c, d)
    c.records(d, "groups", one)
    c.fields(d, "u32:field_4c_3c")
    c.values(d, "field_4c_14")
    c.fields(d, "u32:field_4c_40" + (" u32:aoc_4c_48 u32:aoc_4c_4c" if c.version >= AOC else ""))
    c.fields(d, "u32:field_58 u32:field_5c bool:field_60 bool:field_62")
    c.records(d, "field_10", task)
    c.records(d, "field_20", task)
    c.fields(d, "bool:field_61")
    c.values(d, "field_30")
    c.records(d, "field_4", "cell:field_c i32:field_14")


# EECPResourceManager, ee:0048ca54
def resources(c: Coder, d: Record) -> None:
    lists(c, d, "field_4", 7, lambda c, d: c.values(d, "values"))
    c.fields(d, "i32*7:field_134 u32*7:field_150 bool*7:field_180 bool:field_187 bool:field_188 u32*4:field_170")


def lists(c: Coder, d: Record, name: str, n: int, item: Callable[[Coder, Record], None]) -> None:
    for x in d.setdefault(name, [{} for _ in range(n)]):
        item(c, x)


# EECPBuildManager, ee:00468464
def building(c: Coder, d: Record) -> None:
    lists(c, d, "field_4", c.epochs, lambda c, d: c.records(d, "values", "u32:field_0 cell:field_4"))
    c.fields(d, "cell:field_12c u32:field_144")


# EECPResearchManager, ee:00486808
def research(c: Coder, d: Record) -> None:
    c.values(d, "field_4", "i32")
    lists(c, d, "field_14", c.epochs, lambda c, d: c.values(d, "values", "i32"))
    c.fields(d, "u32:field_110 i32:field_114 bool:field_11a")


# ee:0048ffc1
def production(c: Coder, d: Record) -> None:
    lists(c, d, "field_c", c.epochs, lambda c, d: c.records(d, "values", "u32:field_0 u32:field_4 u16:field_c "
                                                                         "i32:field_8"))
    c.records(d, "field_124", "u32:field_c u32:field_10")
    c.fields(d, "i32:field_138 bool:field_140")


# EECPWallManager, ee:00499a82
def walls(c: Coder, d: Record) -> None:
    c.records(d, "field_4", "u32:unit u32:player")
    c.values(d, "field_14")
    c.fields(d, "cell:field_44 cell:field_60 cell:field_68 f32:field_70 f32:field_74 u32:field_7c bool:field_84 "
                "u32:field_78")


# EECPCivilizationManager, ee:0046dc72
def economy(c: Coder, d: Record) -> None:
    c.record(d, "field_38", resources)
    c.record(d, "field_3c", building)
    c.record(d, "field_40", research)
    c.record(d, "field_44", production)
    c.fields(d, "bool:field_75 bool:field_76 bool:field_77 bool:field_78 u32:field_58 bool:field_79 u32:field_5c "
                "bool:field_74 bool:field_7a bool:field_7b u32:field_50 u32:field_64 u32:field_6c")
    c.record(d, "field_48", walls)
    c.fields(d, "u32:field_54 u32:field_68 bool:field_7c")


def gatherer(c: Coder, d: Record) -> None:
    c.values(d, "units")
    c.fields(d, "u32:unit bool:field_18")


# EEComputerPlayer, ee:0043ded9
def computer(c: Coder, d: Record) -> None:
    c.record(d, "combat", combat)
    c.record(d, "economy", economy)
    c.record(d, "exploration", exploration)
    c.fields(d, "u32:field_ba0 u32:field_ba8 u32:field_edc bool:field_ef6 bool:field_ef8 bool:field_ef7 bool:field_ef5 "
                "u32:value_a bool:active")
    c.records(d, "field_b4c", gatherer)
    c.fields(d, COMPUTER)
    c.records(d, "field_b6c", "u32:field_0 i32:field_4")
    c.fields(d, COMPUTER_2)
    if c.version >= AOC:
        c.fields(d, "i32:aoc_f14 i32:aoc_f1c i32:aoc_f18 i32:aoc_f20 i32:aoc_eb8 i32:aoc_dfc u32:aoc_be8")


# EEPPlayerHelper: the players
def players(c: Coder, d: Record) -> None:
    n = c.count(len(d.get("players", ())))
    c.fields(d, "u32:field_1c u32:local_player")

    def one(c: Coder, d: Record) -> None:
        c.fields(d, "i32:kind")
        player(c, d)
        if d["kind"] == 1:
            c.record(d, "computer", computer)
    c.records(d, "players", one, n)


# --- effects

# The kinds that occur, of those ee:004fbf64 makes: the class, 2 or 3 for EEEffect2D or EEEffect3D, what it adds
EFFECT_KINDS = {
    13: ("EEE2DLightGlow", 2, "f32:value_a"),
    15: ("EEE2DSquareMarchingIcons", 2, "f32:field_8c f32:field_90 u32:field_94 u32:value_a"),
    30: ("EEE3DDestructionSmoke", 3, "f32:field_74 f32:field_78 f32:field_7c"),
    34: ("EEE2DWaterRipple", 2, "transform:field_54 f32:value_a"),
    41: ("EEE3DFarm", 3, "rect:field_74 point:field_84 bool:field_b5 bool:value_a"),
    46: ("EEE2DParticle", 2, "point:field_54 f32:field_74 f32:field_78 f32:field_7c f32:field_80"),
    50: ("EEE2DBattlefieldAmbient", 2, "transform:aoc_98 f32:aoc_dc point:aoc_5c i32:aoc_54 f32:aoc_e4 f32:aoc_e8 "
                                       "i32:aoc_58 point*4:aoc_68"),                       # EE-AOC.exe:004ded67
    51: ("EEE3DCitizenBeam", 3, "f32:aoc_9c point:aoc_78 point*2:aoc_a0 point:aoc_90 bool:aoc_bc"),     # 004e9a7d
    53: ("EEE3DDamageVent", 3, ""),
    70: ("EEE3DScreenFlash", 3, "f32:aoc_78"),                                              # 004f9083
    71: ("EEE3DEnergyWave", 3, "f32:aoc_78 f32:aoc_7c"),                                    # 004ee51f
    52: ("EEE3DEnergyWall", 3, ""),        # The Art of Conquest's, below
    58: ("EEE3DParticleEmitter", 3, "point:field_74 f32:field_88 f32:field_8c u32:value_a"),
}


# EEEffect, ee:004f97bc; EEEffect2D, 004fa265; EEEffect3D, 004fac93
def effect(c: Coder, d: Record) -> None:
    c.fields(d, "u32:kind")
    if d["kind"] not in EFFECT_KINDS:
        raise c.fail(f"an effect of kind {d['kind']}, which no file of the game has")
    _, dimensions, fields = EFFECT_KINDS[d["kind"]]
    c.fields(d, "i32:id i32:field_24 i32:field_28 u32:unit u32:field_1c bool:field_2c")
    if dimensions == 2:
        c.fields(d, "point:field_40 f32:field_50")
        c.records(d, "parts", "point:field_0 u32:field_10 u32:field_14 f32:field_1c bool:field_20")
    else:
        c.fields(d, "transform:field_30 f32:field_70")
    c.fields(d, fields)
    if d["kind"] == 52:                     # EE-AOC.exe:004ede8b, older 004edd9c
        if c.version >= 250:
            c.fields(d, "bool:aoc_9c point*10:aoc_a0 u32:aoc_118 i32:aoc_11c bool:aoc_8c")
        else:
            c.fields(d, "point:aoc_74 point:aoc_80 f32:aoc_90 bool:aoc_8c bool:aoc_9c point*18:aoc_a0 "
                        "u32:aoc_118 i32:aoc_11c")


# EEEffectManager, ee:004fc803
def effects(c: Coder, d: Record) -> None:
    c.fields(d, "u32:next_id")
    c.records(d, "effects", effect)
    c.values(d, "field_10")


def storm(c: Coder, d: Record) -> None:
    c.records(d, "field_18", "cell:field_0")
    c.fields(d, "rect:field_28 cell:field_38 cell:field_40 rect:value_a u32:value_b f32:field_54 f32:field_58 "
                "f32:field_5c i32:field_60 i32:field_64 u32:field_68 bool:field_70 u32:value_c")


# EEEnvironmentManager, ee:005243ad
def environment(c: Coder, d: Record) -> None:
    c.records(d, "storms", storm)
    c.fields(d, "i32:field_30 f32:field_34 f32:field_38 f32:field_3c u32:field_48 i32:field_54 color:field_24 "
                "color:field_18 u32:value_a")


# EEPWorldHelper, ee:0053feb8
def world(c: Coder, d: Record) -> None:
    c.records(d, "teams", lambda c, d: c.values(d, "players"))
    c.fields(d, "u32:field_2c f32:field_1c char:field_36 f32:field_20 u32:field_28 f32:field_24 bool:field_37 "
                "bool:field_38 bool:field_39 bool:field_3a i32:field_30 u16:field_34")
    if c.version >= AOC:
        c.fields(d, "bool:aoc_3b")
    c.records(d, "slots", "u32:value_a str:name color:color str:value_b u32:value_c")
    c.fields(d, "bool:field_5e2 bool:field_5e3")


# EEPMultiplayerHelper, ee:0053ead5
def multiplayer(c: Coder, d: Record) -> None:
    c.fields(d, "u32:field_8 u32:field_28 bool:value_a f32:field_50 u32:field_54 u32:field_58 u32:field_5c "
                "u32:field_64 bool:value_b bool:value_c")
    c.fields(d, "u32:field_80 f32:field_84 f32:field_88 f32:field_8c f32:field_90 f32:field_98 i32:field_a8 "
                "i32:field_ac u32*6:field_b4 f32:field_94 u32:value_d u32:value_e bool:field_e0 f32:field_9c "
                "bool:field_e3 bool:field_e4 bool:field_e5 bool:field_e6")
    if c.version >= 250:
        c.fields(d, "bool:aoc_e8")
    c.fields(d, "u32*8:value_f")


# EEPCalamityHelper, ee:0053d352
def calamities(c: Coder, d: Record) -> None:
    c.records(d, "calamities", calamity)
    c.records(d, "contagions", calamity)


def calamity(c: Coder, d: Record) -> None:
    raise c.fail("a calamity")


# EEPChecksum, ee:0053d67e
def checksums(c: Coder, d: Record) -> None:
    c.fields(d, "bool:value_a")
    n = c.count(len(d.get("sums", ())), "i32")
    c.records(d, "sums", "str:name u32:sum", n)


# --- the scenario manager

# ee:005b571e: names of pictures, sounds and films
def media(c: Coder, d: Record) -> None:
    c.fields(d, "str:field_0 str:field_14 str:field_28 str:field_3c str:field_50 str:field_64 str:field_78")


# EESMTrigger, ee:005b99ae; what its fields do, ee:005b93b0
def trigger(c: Coder, d: Record) -> None:
    c.fields(d, "str:name str:field_18 bool:enabled bool:repeats bool:fired bool:field_5b u32:hold_seconds "
                "u32:true_since u32:id")
    c.records(d, "conditions", "bool:negated u32:connective u32:condition")
    c.records(d, "effects", "u32:delay_seconds u32:connective u32:effect")


# EESMCondition, ee:005ab0e4 and 005ab22e; the test itself, ee:005aa80b
def condition(c: Coder, d: Record) -> None:
    c.fields(d, "str:name str:field_18 str:chat u32:kind u32:object u32:players u32:quantity u32:comparison u32:value "
                "u32:other_players u32:other_quantity i32:tech u32:trigger bool:is_enabled bool:is_fired "
                "bool:with_other_players u32:time_to u32:time_from u32:hour bool:test_difficulty bool:test_time "
                "bool:test_hour u32:difficulty u32:relation u32:id")


# EESMEffect, ee:005af9ec; carried out, ee:005ad29b
def sm_effect(c: Coder, d: Record) -> None:
    c.fields(d, "str:name str:field_28 u32:text_seconds str:text str:field_64 str:field_78 str:field_8c str:sound "
                "str:objective u32:field_c8 u32:field_cc u32:field_d4 u32:field_d8 u32:players u32:field_e0 "
                "u32:text_action u32:field_f4 u32:player_action u32:trigger_action u32:kind u32:object_action "
                "i32:tech u32:field_128 u32:area_12c u32:object_130 u32:field_134 u32:field_138 u32:world_action "
                "u32:objective_list u32:field_148 i32:field_11c u32:field_150 u32:field_154 u32:field_108 "
                "u32:field_14c u32:object u32:field_15c u32:field_160 u32:area_164 u32:object_168 u32:field_16c "
                "u32:field_170 u32:field_174 u32:area_178 u32:object_17c u32:trigger bool:field_18d bool:clears_list "
                "bool:field_18f bool:field_190 bool:field_191 bool:field_192 bool:field_193 u32:computer_action "
                "u32:area_120 u32:field_e8 bool:field_188 f32:field_110 i32:field_114 i32:field_118")
    c.values(d, "objects")
    c.fields(d, "u32:field_d0 u32:object_124 u32:field_ec bool:field_189 bool:field_18c u32:id bool:field_18a "
                "bool:field_18b")


# EESMObject, ee:005b7e6c; what it finds, ee:005b5cae
def sm_object(c: Coder, d: Record) -> None:
    c.fields(d, "str:name")
    c.values(d, "units")
    c.fields(d, "bool:field_80 u32:players u32:type u32:dbobject u32:among_object u32:count_from u32:count_to "
                "bool:field_81 u32:in_area u32:is_near u32:in_range u32:field_74 u32:field_78 u32:field_7c u32:area "
                "u32:distance u32:near_object u32:property u32:range_from u32:range_to u32:field_58 u32:field_5c "
                "u32:field_60 bool:in_percent u32:id")


# EESMArea, ee:005aa4da
def area(c: Coder, d: Record) -> None:
    c.fields(d, "str:name str:field_18 f32:x f32:y f32:left f32:top f32:right f32:bottom bool:is_rect bool:is_point "
                "u32:field_5c u32:field_60 u32:id")


# EESMDialogMessage, ee:0059f80b
def dialog(c: Coder, d: Record) -> None:
    c.fields(d, "str:field_4 u32:field_30 str:field_18 u32:field_34 u32:field_38 i32:field_2c bool:field_3c")


# EEScenarioManager, ee:005a4aca and 005a3dfa
def manager(c: Coder, d: Record) -> None:
    c.records(d, "triggers", trigger)
    c.records(d, "conditions", condition)
    c.records(d, "effects", sm_effect)
    c.records(d, "objects", sm_object)
    c.records(d, "areas", area)
    c.records(d, "pending", "u32:effect u32:due bool:field_8")      # ee:005a1ed2
    c.records(d, "field_134", sm_effect)
    c.fields(d, "u32*5:last_ids f32:elapsed_ms f32:since_test_ms")
    c.record(d, "media", media)
    c.fields(d, "bool:field_235 f32:field_208 f32:field_20c bool:field_236")
    c.records(d, "dialogs", dialog)
    c.fields(d, "str:field_ac str:field_c0")
# --- the file

# EEPSaveGameHeader, ee:0053f69d and 0053f6e6; the game's settings in it, 00525538 and 005248d5
def header(c: Coder, d: Record) -> None:
    c.fields(d, "str:name str:description u32:major u32:version str:players str:date u32:field_4e4")
    c.records(d, "slots", "u32:field_0 str:name f32:field_1c u32:field_20 u32:field_24 u32:field_28 u32:field_2c "
                          "bool:field_34 bool:field_35 bool:field_36", 16)
    c.fields(d, "u32:field_3d4 u32:field_3d8 u32:field_3e8 u32:field_3dc i32:field_3e0 i32:field_3e4 u32:field_3ec "
                "u32:field_3f0 u32:field_3f4 u32:field_3f8 bool:field_400 bool:field_401 bool:field_402 "
                "bool:field_403 bool:field_404 bool:field_405 bool:field_406 bool:field_408 str:field_380 "
                "str:field_394 u32:field_3fc bool:field_409 str:field_3bc u32:field_4e8")
    c.values(d, "tags")
    c.record(d, "media", media)
    c.fields(d, "u32:field_4ec")


def number(c: Coder, d: Record) -> None:
    c.fields(d, "u32:value")


def view(c: Coder, d: Record) -> None:
    c.fields(d, "point:position")


# A section's tag: the class that writes it (registered at ee:00534b1f), its name here, its fields
SECTIONS: dict[int, tuple[str, str, Callable[[Coder, Record], None]]] = {
    1: ("EEPChecksum", "checksums", checksums),
    2: ("EEPTGeneric<unsigned long>", "number", number),
    3: ("EEPTRestorable<GE3DPoint>", "view", view),
    4: ("EEMap", "terrain", terrain),
    5: ("EEPPlayerHelper", "players", players),
    6: ("EEScenarioManager", "manager", manager),
    7: ("EEPWorldHelper", "world", world),
    8: ("EEPMultiplayerHelper", "multiplayer", multiplayer),
    10: ("EEEffectManager", "effects", effects),
    11: ("EEPCalamityHelper", "calamities", calamities),
    12: ("EEEnvironmentManager", "environment", environment),
}
CHUNK = struct.Struct("<4I")        # 0, the version, the tag, the stored size: FSChunk, lle:1002103c


def parse(data: bytes, what: str, dcl: ssa.Dcl, or_bytes: bool = False) -> Record:
    """The whole file as a record, or FormatError if any byte of it isn't accounted for. or_bytes: a section with
    something that no file of the game has is its bytes, four by four."""
    if len(data) < 4 or int.from_bytes(data[:4], "little") != len(data) - 4:
        raise FormatError(f"{what}: doesn't start with its size less 4")
    c = Coder(data[4:], f"{what}: header", 0)
    out: Record = {"header": {}}
    header(c, out["header"])
    version = out["header"]["version"]
    if out["header"]["major"] or version not in VERSIONS:
        raise FormatError(f"{what}: version {out['header']['major']}.{version}, not one of {VERSIONS}")
    pos = c.pos + 4
    for tag in out["header"]["tags"]:
        if pos + CHUNK.size > len(data):
            raise FormatError(f"{what}: ends before section {tag}")
        major, v, got, size = CHUNK.unpack_from(data, pos)
        pos += CHUNK.size
        if (major, v, got) != (0, version, tag) or size > len(data) - pos:
            raise FormatError(f"{what}: at {pos - CHUNK.size:#x}: not section {tag}: {major}, {v}, {got}, {size}")
        if tag not in SECTIONS or SECTIONS[tag][1] in out:
            raise FormatError(f"{what}: a section {tag}, unknown or twice")
        _, name, describe = SECTIONS[tag]
        try:
            c = Coder(dcl.unpack(data[pos:pos + size], what), f"{what}: {name}", version)
        except ssa.FormatError as e:
            raise FormatError(str(e)) from None
        out[name] = {}
        unpacked = c.data or b""
        try:
            describe(c, out[name])
            if c.pos != len(unpacked):
                raise c.fail(f"{len(unpacked) - c.pos} bytes left over")
        except FormatError:
            if not or_bytes:
                raise
            out[name] = {"bytes": [unpacked[i:i + 4].hex() for i in range(0, len(unpacked), 4)]}
        pos += size
    if pos != len(data):
        raise FormatError(f"{what}: {len(data) - pos} bytes after the last section")
    return out


def pack(s: Record, dcl: ssa.Dcl) -> bytes:
    """The file. A section is compressed by the archives' own rule (ssa.Dcl.pack)."""
    version = s["header"]["version"]
    c = Coder(None, "header", version)
    header(c, s["header"])
    out = c.out
    for tag in s["header"]["tags"]:
        _, name, describe = SECTIONS[tag]
        c = Coder(None, name, version)
        describe(c, s[name])
        stored = dcl.pack(b"".join(c.out))
        out += [CHUNK.pack(0, version, tag, len(stored)), stored]
    body = b"".join(out)
    return struct.pack("<I", len(body)) + body


# --- .civ and .txt

def parse_civ(data: bytes, what: str) -> Record:
    """A name, whose length counts no terminating zero here, and a counted list of ids."""
    c = Coder(data, what, 0)
    out: Record = {"name": c.take(c.count(0)).decode("latin-1")}
    c.values(out, "ids")
    if c.pos != len(data):
        raise c.fail(f"{len(data) - c.pos} bytes left over")
    return out


def pack_civ(d: Record) -> bytes:
    name, ids = d["name"].encode("latin-1"), d["ids"]
    return struct.pack("<I", len(name)) + name + struct.pack(f"<I{len(ids)}I", len(ids), *ids)


def parse_list(data: bytes, what: str) -> Record:
    """A campaign's scenarios in order: strings up to the end of the file."""
    c = Coder(data, what, 0)
    names: list[str] = []
    while c.pos < len(data):
        d: Record = {}
        c.string(d, "name")
        names.append(d["name"])
    return {"scenarios": names}


def pack_list(d: Record) -> bytes:
    c = Coder(None, "list", 0)
    for name in d["scenarios"]:
        c.string({"name": name}, "name")
    return b"".join(c.out)


def parse_any(data: bytes, what: str, dcl: ssa.Dcl) -> Record:
    if what.endswith(".civ"):
        return parse_civ(data, what)
    if what.endswith(".txt"):
        return parse_list(data, what)
    return parse(data, what, dcl)


def pack_any(d: Record, dcl: ssa.Dcl) -> bytes:
    return pack_civ(d) if "ids" in d else pack_list(d) if "scenarios" in d else pack(d, dcl)


# --- what refers to what

def units(s: Record) -> Iterator[tuple[int, int, Record]]:
    """Every placed object: its player's number, its bucket in the player's table, itself."""
    for i, p in enumerate(s["players"]["players"]):
        for k, bucket in enumerate(p["units"]):
            for u in bucket:
                yield i, k, u


# A trigger's test or effect names its objects and areas by their place in the manager's lists, in which the
# first object, condition and effect and the first two areas are the game's own and not in the file
# (ee:0059f9a8, 005a4aca). 0 is none.
OWN = {"triggers": 0, "conditions": 1, "effects": 1, "objects": 1, "areas": 2}
REFERENCES = (          # who, the field, into which list: the functions that keep them right when one is deleted,
    ("conditions", "object", "objects"), ("conditions", "trigger", "triggers"),             # ee:005ab054, 005ab08a
    ("effects", "area_164", "areas"), ("effects", "area_120", "areas"),                     # ee:005aeb75
    ("effects", "area_12c", "areas"), ("effects", "area_178", "areas"),
    ("effects", "object", "objects"), ("effects", "object_17c", "objects"),                 # ee:005aec46
    ("effects", "object_168", "objects"), ("effects", "object_130", "objects"),
    ("effects", "object_124", "objects"),
    ("effects", "trigger", "triggers"),                                                     # ee:005aed8b
    ("objects", "area", "areas"),                                                           # ee:005b7d69
    ("objects", "among_object", "objects"), ("objects", "near_object", "objects"),          # ee:005b7d9f
)


def references(s: Record, techs: set[int]) -> Iterator[tuple[str, bool]]:
    """Every reference inside the scenario manager, and from it and the players to the placed objects and the
    techs: its kind, if it leads to one."""
    m = s["manager"]
    size = {k: len(m[k]) + own for k, own in OWN.items()}
    for t in m["triggers"]:
        for w in t["conditions"]:
            yield "trigger's condition", w["condition"] < size["conditions"]
        for w in t["effects"]:
            yield "trigger's effect", w["effect"] < size["effects"]
    for who, name, into in REFERENCES:
        for d in m[who]:
            if d[name]:
                yield f"{who[:-1]}'s {name}", d[name] < size[into]
    for e in m["effects"]:
        for i in e["objects"]:
            yield "effect's objects", i < size["objects"]
    ids = {u["id"] for _, _, u in units(s) if u["saved"]}
    for o in m["objects"]:
        for i in o["units"]:
            yield "object's units", i in ids
    for d in m["conditions"]:
        if d["kind"] == 3:                                  # ee:005aa80b
            yield "condition's tech", d["tech"] in techs
    for d in m["effects"]:
        if (d["kind"], d["player_action"]) == (2, 5):       # ee:005ad29b
            yield "effect's tech", d["tech"] in techs
    for p in s["players"]["players"]:
        for t in p["tech_tree"]["techs"] if p["has_tech_tree"] else ():
            yield "player's techs", t["tech"] in techs


Tables = dict[str, list[dict[str, Any]]]


@functools.cache
def tables(game: str) -> Tables:
    """The rows of the game's dbobjects, dbterrain and dbtechtree."""
    path = ROOT / "orig" / game / "Data" / "data.ssa"
    for _, _, found in dat.tables([str(path)], game):
        read = dat.read_all(dat.load_schema(), game, {k: found[k] for k in ("dbobjects", "dbterrain", "dbtechtree")})
        return {k: v["rows"] for k, v in read.items()}
    raise SystemExit(f"scn: {path} has no tables")


def is_live(table: list[dict[str, Any]], i: int) -> bool:
    return i < len(table) and table[i]["index"] == i


# --- the commands

def game_of(args: argparse.Namespace, s: Record) -> str:
    """Whose tables: by the version, as the expansion's files that have Empire Earth's are its own lessons again."""
    return args.game or ("ee" if s["header"]["version"] < AOC else "aoc")


def cmd_info(args: argparse.Namespace) -> None:
    dcl = ssa.Dcl()
    for p in args.files:
        d = parse_any(Path(p).read_bytes(), p, dcl)
        if "header" not in d:
            print(f"{p}: " + (f"{d['name']}: {d['ids']}" if "ids" in d else ", ".join(d["scenarios"])))
            continue
        objects = tables(game_of(args, d))["dbobjects"]
        t, m = d["terrain"], d["manager"]
        h = d["header"]
        print(f"{p}: version {h['version']}, {t['width']} x {t['height']} tiles, {h['date'].strip()}")
        print("  " + ", ".join(f"{len(m[k])} {k}" for k in OWN) + f", {len(d['effects']['effects'])} running effects")
        for i, player in enumerate(d["players"]["players"]):
            of = [u for b in player["units"] for u in b]
            if not of:
                continue
            names = Counter(label(objects[u["dbobject"]]["name"]) for u in of)
            print(f"  player {i} ({'computer' if player['kind'] else 'human'}) {player['name']}: {len(of)} objects: "
                  + ", ".join(f"{n} {name}" for name, n in names.most_common(args.number)))


def label(name: Any) -> str:
    return name if isinstance(name, str) else name["text"]


def plain(v: Any) -> Any:
    """What JSON can hold: bytes as hexadecimal, and so a float that isn't a number, to keep its bits."""
    if isinstance(v, dict):
        return {k: plain(x) for k, x in v.items()}
    if isinstance(v, (list, array)):
        return [plain(x) for x in v]
    if isinstance(v, bytes):
        return v.hex()
    if isinstance(v, float) and not math.isfinite(v):
        return struct.pack("<f", v).hex()
    return v


def cmd_json(args: argparse.Namespace) -> None:
    dcl = ssa.Dcl()
    out = Path(args.output)
    out.mkdir(parents=True, exist_ok=True)
    for p in args.files:
        d = parse_any(Path(p).read_bytes(), p, dcl)
        to = out / (Path(p).name + ".json")
        to.write_text(json.dumps(plain(d), indent=1, ensure_ascii=False), encoding="utf-8")
        print(f"scn: {to}")


def cmd_build(args: argparse.Namespace) -> None:
    data = pack_any(json.loads(Path(args.file).read_text(encoding="utf-8")), ssa.Dcl())
    Path(args.output).write_bytes(data)
    print(f"scn: {args.output}: {len(data)} bytes")


def draw(s: Record, game: str, scale: int, areas: bool) -> tuple[int, bytes]:
    """The map as the file has it, x to the right and y down: its size in pixels, and the RGBA."""
    t, terrains = s["terrain"], tables(game)["dbterrain"]
    size = t["width"] + t["height"]
    out = bytearray(b"\0\0\0\xff" * (size * scale) ** 2)
    corners = rows(t["width"], t["height"], 1)
    starts = [0]
    for lo, hi in corners:
        starts.append(starts[-1] + hi - lo)

    def height(x: int, y: int) -> float:
        z: float = t["corner_heights"][starts[y] + x - corners[y][0]]
        return z

    def fill(x: int, y: int, w: int, h: int, color: tuple[int, ...]) -> None:
        x0, x1 = max(x, 0), min(x + w, size * scale)
        if x0 < x1:
            line = bytes((*color, 255)) * (x1 - x0)
            for r in range(max(y, 0), min(y + h, size * scale)):
                at = (r * size * scale + x0) * 4
                out[at:at + len(line)] = line

    i = 0
    for y, (lo, hi) in enumerate(rows(t["width"], t["height"])):
        for x in range(lo, hi):
            z = [height(x, y), height(x + 1, y), height(x, y + 1), height(x + 1, y + 1)]
            mean = sum(z) / 4
            light = min(max(1 + (z[0] - z[3]) * -0.35, 0.45), 1.5)
            color = [v * light for v in terrains[t["types"][i]]["color"]]
            if mean < 0:                                    # under water, the darker the deeper
                deep = min(0.55 - mean * 0.12, 0.95)
                color = [v * (1 - deep) + w * deep for v, w in zip(color, (30, 80 + mean * 8, 160 + mean * 14))]
            fill(x * scale, y * scale, scale, scale, tuple(min(max(int(v), 0), 255) for v in color))
            i += 1
    for only_complex in (0, 1):                             # trees and rocks first, then what moves or is built
        for player, _, u in units(s):
            if not u["saved"] or u["complex"] != only_complex or u["x"] < 0:
                continue
            if only_complex:
                rgb = tuple(int(min(max(v, 0), 1) * 255) for v in s["players"]["players"][player]["color"])
                fill(u["x"] * scale - 1, u["y"] * scale - 1, scale + 2, scale + 2, (0, 0, 0))
                fill(u["x"] * scale, u["y"] * scale, scale, scale, rgb)
            else:
                half, quarter = max(scale // 2, 1), scale // 4
                fill(u["x"] * scale + quarter, u["y"] * scale + quarter, half, half, (20, 70, 25))
    if areas:
        for a in s["manager"]["areas"]:
            if a["is_rect"]:
                x0, y0, x1, y1 = (int(a[k]) * scale for k in ("left", "top", "right", "bottom"))
                w, h = x1 - x0 + scale, y1 - y0 + scale
                for box in ((x0, y0, w, 1), (x0, y1 + scale - 1, w, 1), (x0, y0, 1, h), (x1 + scale - 1, y0, 1, h)):
                    fill(*box, (255, 255, 0))
    return size * scale, bytes(out)


def cmd_png(args: argparse.Namespace) -> None:
    dcl = ssa.Dcl()
    out = Path(args.output)
    out.mkdir(parents=True, exist_ok=True)
    for p in args.files:
        s = parse(Path(p).read_bytes(), p, dcl)
        size, rgba = draw(s, game_of(args, s), args.scale, args.areas)
        to = out / (Path(p).name + ".png")
        to.write_bytes(sst.png(size, size, rgba))
        print(f"scn: {to}: {size} x {size}")


def check_scenario(s: Record, what: str, tally: Counter[str]) -> None:
    """The references: those that must hold raise, the others are counted."""
    rows_of = tables(what.split("/")[0])
    seen: set[int] = set()
    for _, bucket, u in units(s):
        if not is_live(rows_of["dbobjects"], u["dbobject"]):
            raise FormatError(f"{what}: an object of the type {u['dbobject']}, which dbobjects doesn't have")
        tally["things"] += 1
        if u["saved"]:
            if u["id"] in seen or u["id"] % 128 != bucket:
                raise FormatError(f"{what}: object {u['id']} is there twice, or in the wrong bucket {bucket}")
            seen.add(u["id"])
            tally["placed"] += u["x"] >= 0
    for kind in set(s["terrain"]["types"]) | {s["terrain"]["default_type"]}:
        if not is_live(rows_of["dbterrain"], kind):
            raise FormatError(f"{what}: terrain {kind}, which dbterrain doesn't have")
    for k in OWN:
        tally[k] += len(s["manager"][k])
    for kind, good in references(s, {r["id"] for r in rows_of["dbtechtree"]}):
        tally["references"] += 1
        if not good:
            tally[f"lost: {kind}"] += 1


def cmd_check(args: argparse.Namespace) -> None:
    dcl = ssa.Dcl()
    bad = 0
    files: Counter[str] = Counter()
    tally: Counter[str] = Counter()
    for suffix in (".scn", ".civ", ".txt"):
        for what, data in sst.members(suffix):
            files[suffix] += 1
            try:
                d = parse_any(data, what, dcl)
                if pack_any(d, dcl) != data:
                    raise FormatError(f"{what}: doesn't write back byte for byte")
                if suffix == ".scn":
                    check_scenario(d, what, tally)
            except FormatError as e:
                print(f"BAD  {e}")
                bad += 1
    if bad:
        raise SystemExit(f"scn-check: {bad} of {files.total()} files don't parse, agree and write back")
    print(f"scn-check: {files['.scn']} scenarios, {files['.civ']} civilizations and {files['.txt']} campaigns' lists"
          " parse to the last byte and write back byte for byte, compression included")
    print(f"scn-check: {tally['things']} objects ({tally['placed']} on the map) and every tile's terrain are in the"
          " database; " + ", ".join(f"{tally[k]} {k}" for k in OWN))
    lost = {k[6:]: n for k, n in tally.items() if k.startswith("lost: ")}
    print(f"scn-check: {tally['references']} references between these and to the techs, {sum(lost.values())} lead"
          " nowhere: "
          + ", ".join(f"{n} of {k}" for k, n in sorted(lost.items())))


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    for name in ("info", "json", "png"):
        s = sub.add_parser(name)
        s.add_argument("files", nargs="+")
        if name != "info":
            s.add_argument("-o", "--output", default=str(OUT))
        if name != "json":
            s.add_argument("--game", choices=dat.GAMES, help="whose tables (default: by the file's version)")
        if name == "info":
            s.add_argument("-n", "--number", type=int, default=6, help="how many kinds of object to name")
        if name == "png":
            s.add_argument("-s", "--scale", type=int, default=4)
            s.add_argument("--areas", action="store_true")
    s = sub.add_parser("build")
    s.add_argument("file")
    s.add_argument("-o", "--output", required=True)
    sub.add_parser("check")
    args = ap.parse_args()
    try:
        {"info": cmd_info, "json": cmd_json, "build": cmd_build, "png": cmd_png, "check": cmd_check}[args.cmd](args)
    except (FormatError, dat.FormatError, ssa.FormatError) as e:
        raise SystemExit(f"scn: {e}") from None


if __name__ == "__main__":
    main()
