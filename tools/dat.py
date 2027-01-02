#!/usr/bin/env python3
"""The game's database, the db\\*.dat tables in data.ssa (docs/FORMATS.md): check, dump, build.

  dat.py check [ARCHIVE...]        every table in the archives (default: every one in orig/)
                                   taken apart field by field, written back and compared
                                   (make dat-check)
  dat.py dump [-o DIR] [--tsv]     each table as JSON (or TSV, which doesn't build again) to
       [ARCHIVE...]                DIR/<game>/<table> (default DIR: dump/dat, which git ignores)
  dat.py build FILE.json -o OUT    a table again, from its dump
  dat.py refs [-v] [ARCHIVE...]    follow every reference between the tables: how many rows
                                   hold one, and those that lead nowhere
  dat.py schema [RECORD]           the schema is well-formed; print a record's fields
  dat.py rows [--check]            write the rows as C++ to src/ee/DbRows.{h,cpp}; --check:
                                   they are what the schema says

The schema is config/dat/tables.tsv (which file holds which record, and how)
and config/dat/fields.tsv (each record's fields, in both games). Their
headers say what the columns mean.

A dump is the game's data: it stays in dump/ (or another ignored directory),
never in the repository.
"""
from __future__ import annotations

import argparse
import json
import math
import re
import struct
import sys
from collections import Counter
from collections.abc import Iterator
from dataclasses import dataclass, field
from functools import cached_property
from pathlib import Path
from typing import Any

sys.path.insert(0, str(Path(__file__).resolve().parent))
import ssa  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
CONFIG = ROOT / "config" / "dat"
GAMES = ("ee", "aoc")
SIZES = {"i32": 4, "u32": 4, "f32": 4, "u8": 1, "bool": 1, "char": 1, "pad": 1}
LAYOUTS = ("rows", "headed", "bare", "events", "techtree")
EPOCHS = {"ee": 14, "aoc": 15}      # how many the loaders read: ee:5bb41b, aoc:5cbdf0
EVENTS = 1500                       # ee:5b9f42

Row = dict[str, Any]


class SchemaError(Exception):
    pass


class FormatError(Exception):
    pass


# --- the schema -------------------------------------------------------------

@dataclass(frozen=True)
class Field:
    record: str
    at: dict[str, int]      # game -> offset in the row
    type: str
    count: int | None       # of an array, a string or padding
    name: str
    ref: str
    evidence: str

    @property
    def size(self) -> int:
        return SIZES[self.type] * (self.count or 1)

    @property
    def spelled(self) -> str:
        return self.type + (f"[{self.count}]" if self.count is not None else "")


@dataclass(frozen=True)
class Table:
    file: str
    layout: str
    strings: int            # before each row
    record: str
    sizes: dict[str, int]   # game -> a row's size
    evidence: str


@dataclass
class Schema:
    tables: dict[str, Table] = field(default_factory=dict)
    fields: dict[str, list[Field]] = field(default_factory=dict)

    def row(self, record: str, game: str) -> list[Field]:
        return sorted((f for f in self.fields[record] if game in f.at), key=lambda f: f.at[game])


def _tsv(path: Path, columns: int) -> Iterator[tuple[str, list[str]]]:
    for n, line in enumerate(path.read_text().splitlines(), 1):
        if line and not line.startswith("#"):
            cells = line.split("\t")
            if len(cells) != columns:
                raise SchemaError(f"{path.name}:{n}: {len(cells)} columns, not {columns}")
            yield f"{path.name}:{n}", cells


def _offsets(where: str, cells: list[str]) -> dict[str, int]:
    try:
        return {g: int(c, 0) for g, c in zip(GAMES, cells) if c != "-"}
    except ValueError:
        raise SchemaError(f"{where}: not a number or -: {cells}") from None


def load_schema(config: Path = CONFIG) -> Schema:
    """Both files, checked: every row of every table is covered, byte for byte, in each game that has it."""
    s = Schema()
    for where, c in _tsv(config / "fields.tsv", 7):
        m = re.fullmatch(r"(\w+?)(?:\[(\d+)\])?", c[3])
        if not m or m[1] not in SIZES or (m[1] in ("char", "pad") and not m[2]):
            raise SchemaError(f"{where}: no such type: {c[3]}")
        f = Field(c[0], _offsets(where, c[1:3]), m[1], int(m[2]) if m[2] else None, c[4], c[5], c[6])
        if not re.fullmatch(r"[a-z]\w*", f.name):
            raise SchemaError(f"{where}: not a name: {f.name}")
        unknown = re.fullmatch(r"(?:field|pad)_(aoc_)?([0-9a-f]+)", f.name)
        if unknown and int(unknown[2], 16) != f.at.get("aoc" if unknown[1] else "ee"):
            raise SchemaError(f"{where}: {f.name} isn't at the offset it says")
        if not unknown and not f.evidence:
            raise SchemaError(f"{where}: {f.record}.{f.name} is named without evidence")
        s.fields.setdefault(f.record, []).append(f)
    for where, c in _tsv(config / "tables.tsv", 7):
        if c[1] not in LAYOUTS:
            raise SchemaError(f"{where}: no such layout: {c[1]}")
        t = Table(c[0], c[1], int(c[2]), c[3], _offsets(where, c[4:6]), c[6])
        if t.record not in s.fields:
            raise SchemaError(f"{where}: no fields for {t.record}")
        s.tables[t.file] = t
    for record in s.fields:
        names = Counter(f.name for f in s.fields[record])
        if twice := [n for n, k in names.items() if k > 1]:
            raise SchemaError(f"{record}: named twice: {', '.join(twice)}")
        users = [t for t in s.tables.values() if t.record == record]
        if not users:
            raise SchemaError(f"{record}: no table uses it")
        for game in GAMES:
            sizes = {t.sizes[game] for t in users if game in t.sizes}
            at = 0
            for f in s.row(record, game):
                if f.at[game] != at:
                    raise SchemaError(f"{record}.{f.name}: at 0x{f.at[game]:x} in {game}, but the last field ends at 0x{at:x}")
                at += f.size
            if sizes != ({at} if at else set()):
                raise SchemaError(f"{record}: the fields make {at} bytes in {game}, the tables say {sorted(sizes)}")
    for fields in s.fields.values():
        for f in fields:
            if f.ref and f.ref != "language":
                table, _, key = f.ref.partition(".")
                if table not in s.tables or not any(k.name == key for k in s.fields[s.tables[table].record]) and key != "row":
                    raise SchemaError(f"{f.record}.{f.name}: refers to {f.ref}, which isn't there")
    return s


# --- values: every byte survives, whatever it holds ---------------------------

def text(b: bytes) -> Any:
    """A char array: its string, or with what lies behind the terminator when that isn't zeros."""
    s, zero, tail = b.partition(b"\0")
    if zero and not any(tail):
        return s.decode("latin-1")
    return {"text": s.decode("latin-1"), "rest": bytes.hex(zero + tail)}


def untext(v: Any, size: int) -> bytes:
    if isinstance(v, dict):
        b = v["text"].encode("latin-1") + bytes.fromhex(v["rest"])
    else:
        b = v.encode("latin-1").ljust(size, b"\0")
        if len(b) == size and b[-1]:
            raise FormatError(f"{v!r} leaves no room for its terminator in {size} bytes")
    if len(b) != size:
        raise FormatError(f"{v!r} doesn't fill {size} bytes")
    return b


def number(bits: int) -> Any:
    """A float in as few digits as give the same bits back, or the bits themselves."""
    x: float = struct.unpack("<f", struct.pack("<I", bits))[0]
    if math.isfinite(x):
        for digits in range(6, 10):
            short = float(f"{x:.{digits}g}")
            if struct.pack("<f", short) == struct.pack("<I", bits):
                return short
    return f"0x{bits:08x}"


def unnumber(v: Any) -> int:
    if isinstance(v, str):
        return int(v, 16)
    return struct.unpack("<I", struct.pack("<f", v))[0]


def decode(f: Field, b: bytes) -> Any:
    if f.type == "char":
        return text(b)
    if f.type == "pad":
        return bytes.hex(b)
    values: list[Any]
    if f.type == "f32":
        values = [number(x) for x in struct.unpack(f"<{len(b) // 4}I", b)]
    elif f.type == "bool":
        values = [bool(x) if x < 2 else x for x in b]
    else:
        values = list(struct.unpack(f"<{f.count or 1}{ {'i32': 'i', 'u32': 'I', 'u8': 'B'}[f.type]}", b))
    return values[0] if f.count is None else values


def encode(f: Field, v: Any) -> bytes:
    if f.type == "char":
        return untext(v, f.size)
    if f.type == "pad":
        return bytes.fromhex(v)
    values: list[Any] = [v] if f.count is None else v
    if f.type == "f32":
        return struct.pack(f"<{len(values)}I", *map(unnumber, values))
    return struct.pack(f"<{len(values)}{ {'i32': 'i', 'u32': 'I', 'u8': 'B', 'bool': 'B'}[f.type]}", *map(int, values))


# --- files --------------------------------------------------------------------

class Reader:
    def __init__(self, data: bytes) -> None:
        self.data, self.at = data, 0

    def take(self, n: int) -> bytes:
        b = self.data[self.at:self.at + n]
        if len(b) != n:
            raise FormatError(f"ends inside a field, at {self.at} + {n} of {len(self.data)}")
        self.at += n
        return b

    def u32(self) -> int:
        return struct.unpack("<I", self.take(4))[0]

    def u32s(self) -> list[int]:
        n = self.u32()
        return list(struct.unpack(f"<{n}I", self.take(4 * n)))

    def string(self) -> str:
        return self.take(self.u32()).decode("latin-1")


def _u32s(v: list[int]) -> bytes:
    return struct.pack(f"<{len(v) + 1}I", len(v), *v)


@dataclass
class Codec:
    """One table's file in one game, to rows and back."""

    schema: Schema
    table: Table
    game: str

    @cached_property
    def fields(self) -> list[Field]:
        if self.game not in self.table.sizes:
            raise FormatError(f"the schema has no {self.table.file} in {self.game}")
        return self.schema.row(self.table.record, self.game)

    @cached_property
    def size(self) -> int:
        return sum(f.size for f in self.fields)

    def row(self, r: Reader) -> Row:
        row: Row = {}
        if self.table.strings:
            row["strings"] = [r.string() for _ in range(self.table.strings)]
        b = r.take(self.size)
        for f in self.fields:
            row[f.name] = decode(f, b[f.at[self.game]:f.at[self.game] + f.size])
        return row

    def pack(self, row: Row) -> bytes:
        out = bytearray()
        for s in row.get("strings", []):
            b = s.encode("latin-1")
            out += struct.pack("<I", len(b)) + b
        for f in self.fields:
            out += encode(f, row[f.name])
        return bytes(out)

    def read(self, data: bytes) -> dict[str, Any]:
        r = Reader(data)
        out: dict[str, Any] = {"table": self.table.file, "game": self.game}
        layout = self.table.layout
        if layout == "headed":
            out["header"] = r.u32()
        if layout in ("rows", "headed"):
            out["rows"] = [self.row(r) for _ in range(r.u32())]
        elif layout == "bare":
            if len(data) % self.size:
                raise FormatError(f"{len(data)} bytes aren't rows of {self.size}")
            out["rows"] = [self.row(r) for _ in range(len(data) // self.size)]
        elif layout == "events":
            out["rows"] = [self.row(r) | {"effects": r.u32s()} for _ in range(EVENTS)]
        else:
            out["rows"] = []
            for epoch in range(EPOCHS[self.game]):
                n = r.u32()
                for i in range(n + 1):      # the epoch's own row, then its techs
                    out["rows"].append({"epoch": epoch, "tech": i > 0} | self.row(r) | {"parents": r.u32s()})
        if r.at != len(data):
            raise FormatError(f"{len(data) - r.at} bytes left over")
        return out

    def write(self, table: dict[str, Any]) -> bytes:
        rows: list[Row] = table["rows"]
        layout = self.table.layout
        if layout in ("rows", "headed", "bare"):
            head = b"" if layout == "bare" else struct.pack("<I", len(rows))
            if layout == "headed":
                head = struct.pack("<I", table["header"]) + head
            return head + b"".join(map(self.pack, rows))
        if layout == "events":
            return b"".join(self.pack(row) + _u32s(row["effects"]) for row in rows)
        techs = Counter(row["epoch"] for row in rows if row["tech"])
        return b"".join((b"" if row["tech"] else struct.pack("<I", techs[row["epoch"]])) + self.pack(row)
                        + _u32s(row["parents"]) for row in rows)


def tables(given: list[str], game: str | None) -> Iterator[tuple[Path, str, dict[str, bytes]]]:
    """Each archive that has tables: its path, its game, and their bytes by name."""
    dcl = ssa.Dcl()
    for path in ssa._archives(given):
        arc = ssa.parse(path.read_bytes(), str(path))
        found: dict[str, bytes] = {}
        for m in arc.members:
            name = ssa._s(m.name)
            if name.startswith("db\\") and name.endswith(".dat"):
                found[name[3:-4]] = dcl.unpack(arc.stored(m), name)
        if found:
            label = ssa._label(path).parts[0]
            if not game and label not in GAMES:
                raise SystemExit(f"dat: {path} isn't in orig/: say which game with --game")
            yield path, game or label, found


def read_all(schema: Schema, game: str, found: dict[str, bytes]) -> dict[str, dict[str, Any]]:
    out = {}
    for name, data in sorted(found.items()):
        if name not in schema.tables:
            raise FormatError(f"the schema doesn't have {name}")
        try:
            out[name] = Codec(schema, schema.tables[name], game).read(data)
        except FormatError as e:
            raise FormatError(f"{game}: {name}: {e}") from None
    return out


# --- references -----------------------------------------------------------------

NO_TECH = 100000        # ee:61c35b and others give an object without a tech this id


@dataclass
class Tally:
    held: int = 0           # resolved, to a live row
    none: int = 0
    deleted: list[tuple[int, int]] = field(default_factory=list)    # (row, value)
    missing: list[tuple[int, int]] = field(default_factory=list)


def live_rows(rows: list[Row]) -> Iterator[tuple[int, Row]]:
    """The rows but those of what was deleted from the database, or never used: they hold a wrong index,
    and stale memory in the other fields."""
    for i, row in enumerate(rows):
        if row.get("index", i) == i and not ("parents" in row and row["value"] < 0):
            yield i, row


def language(game: str) -> set[int]:
    """The ids of the strings in the game's Language.dll."""
    import pefile
    pe = pefile.PE(str(ROOT / "orig" / game / "Language.dll"), fast_load=True)
    pe.parse_data_directories(directories=[pefile.DIRECTORY_ENTRY["IMAGE_DIRECTORY_ENTRY_RESOURCE"]])
    ids: set[int] = set()
    root: Any = getattr(pe, "DIRECTORY_ENTRY_RESOURCE")
    for kind in root.entries:
        if kind.id != pefile.RESOURCE_TYPE["RT_STRING"]:
            continue
        for block in kind.directory.entries:
            at = block.directory.entries[0].data.struct
            r = Reader(pe.get_data(at.OffsetToData, at.Size))
            for i in range(16):
                n = struct.unpack("<H", r.take(2))[0]
                r.take(2 * n)
                if n:
                    ids.add((block.id - 1) * 16 + i)
    return ids


def follow(schema: Schema, data: dict[str, dict[str, Any]], strings: set[int]) -> Iterator[tuple[str, str, Tally]]:
    """Every reference of the live rows, field by field, with where its values lead."""
    live: dict[str, set[int]] = {}
    dead: dict[str, set[int]] = {}

    def targets(ref: str) -> None:
        table, _, key = ref.partition(".")
        rows = data[table]["rows"] if table in data else []
        live[ref] = {i if key == "row" else r[key] for i, r in live_rows(rows)}
        dead[ref] = set(range(len(rows))) - live[ref] if key in ("row", "index") else set()

    live["language"], dead["language"] = strings, set()
    lists = {"dbevents": ("effects", "dbeffects.row"), "dbtechtree": ("parents", "dbobjects.index")}
    for name, table in data.items():
        record = schema.tables[name].record
        refs = [(f.name, f.ref) for f in schema.row(record, table["game"]) if f.ref]
        if name in lists:
            refs.append(lists[name])
        for column, ref in refs:
            if ref not in live:
                targets(ref)
            t = Tally()
            for i, row in live_rows(table["rows"]):
                v = row[column]
                if column == "build_techs":
                    v = v[:row["build_tech_count"]]
                for x in v if isinstance(v, list) else [v]:
                    # 0 is no string, and no row where the first one was deleted
                    if (x < 0 or (x == 0 and (ref == "language" or x not in live[ref]))
                            or (x == NO_TECH and ref == "dbtechtree.id")):
                        t.none += 1
                    elif x in live[ref]:
                        t.held += 1
                    else:
                        (t.deleted if x in dead[ref] else t.missing).append((i, x))
            yield f"{name}.{column}", ref, t


def cmd_refs(args: argparse.Namespace) -> None:
    schema = load_schema()
    for path, game, found in tables(args.archives, args.game):
        data = read_all(schema, game, found)
        print(f"{path}:\n  {'field':38} {'finds':24} {'held':>6} {'none':>6} {'deleted':>8} {'missing':>8}")
        total: Counter[str] = Counter()
        for column, ref, t in follow(schema, data, language(game)):
            print(f"  {column:38} {ref:24} {t.held:6} {t.none:6} {len(t.deleted):8} {len(t.missing):8}")
            total.update(held=t.held, deleted=len(t.deleted), missing=len(t.missing))
            if args.verbose:
                for what, them in (("deleted", t.deleted), ("missing", t.missing)):
                    for i, x in them:
                        print(f"      row {i}: {x} is {what}")
        builds = {(i, t) for i, o in live_rows(data["dbobjects"]["rows"])
                  for t in o["build_techs"][:o["build_tech_count"]]}
        parents = {(o, t["id"]) for _, t in live_rows(data["dbtechtree"]["rows"]) for o in t["parents"]}
        print(f"  {total['held']} held, {total['deleted']} to a deleted row, {total['missing']} missing")
        print(f"  dbobjects.build_techs and dbtechtree.parents: {len(builds & parents)} pairs in both,"
              f" {len(builds - parents)} only in the first, {len(parents - builds)} only in the second")


# --- the rest ---------------------------------------------------------------------

def cmd_check(args: argparse.Namespace) -> None:
    schema, bad = load_schema(), 0
    for path, game, found in tables(args.archives, args.game):
        rows = size = 0
        for name, data in sorted(found.items()):
            try:
                if name not in schema.tables:
                    raise FormatError("the schema doesn't have it")
                codec = Codec(schema, schema.tables[name], game)
                # through JSON, so that a dump is known to build again
                table = json.loads(json.dumps(codec.read(data), allow_nan=False))
                if codec.write(table) != data:
                    raise FormatError("written back, it differs")
                rows += len(table["rows"])
                size += len(data)
            except FormatError as e:
                print(f"BAD  {path}: {name}: {e}")
                bad += 1
        print(f"dat: {path}: {len(found)} tables, {rows} rows, {size} bytes")
    if bad:
        raise SystemExit(f"dat: {bad} tables aren't understood")
    print("dat: every table read and written back byte for byte")


def _cell(v: Any) -> str:
    if isinstance(v, (list, dict)):
        v = json.dumps(v)
    return str(v).replace("\\", "\\\\").replace("\t", "\\t").replace("\r", "\\r").replace("\n", "\\n")


def cmd_dump(args: argparse.Namespace) -> None:
    schema = load_schema()
    for path, game, found in tables(args.archives, args.game):
        out = Path(args.output) / game
        out.mkdir(parents=True, exist_ok=True)
        for name, table in read_all(schema, game, found).items():
            if args.tsv:
                rows = table["rows"]
                lines = ["\t".join(rows[0])] + ["\t".join(map(_cell, r.values())) for r in rows]
                (out / f"{name}.tsv").write_text("\n".join(lines) + "\n", encoding="utf-8")
            else:
                (out / f"{name}.json").write_text(json.dumps(table, indent=1, ensure_ascii=False) + "\n",
                                                  encoding="utf-8")
        print(f"dat: {path}: {len(found)} tables to {out}/")


def cmd_build(args: argparse.Namespace) -> None:
    schema = load_schema()
    table: dict[str, Any] = json.loads(Path(args.file).read_text(encoding="utf-8"))
    data = Codec(schema, schema.tables[table["table"]], table["game"]).write(table)
    Path(args.output).write_bytes(data)
    print(f"dat: {args.output}: {len(table['rows'])} rows, {len(data)} bytes")


def cmd_schema(args: argparse.Namespace) -> None:
    schema = load_schema()
    if args.record:
        if args.record not in schema.fields:
            raise SchemaError(f"no record {args.record}")
        for f in schema.fields[args.record]:
            at = " ".join(f"{hex(f.at[g]) if g in f.at else '-':>6}" for g in GAMES)
            print(f"{at}  {f.spelled:10} {f.name:28} {f.ref:22} {f.evidence}")
        return
    fields = [f for fs in schema.fields.values() for f in fs]
    unknown = sum(f.name.startswith("field_") for f in fields)
    pad = sum(f.type == "pad" for f in fields)
    print(f"dat: {len(schema.tables)} tables, {len(fields)} fields cover every row in both games: "
          f"{len(fields) - unknown - pad} named, {unknown} not, {pad} padding")


# --- the rows as C++ -------------------------------------------------------------------

# the records that ee reads, and what src/ee calls them: the table's name (lle has its own, the dbui*)
ROWS = {
    "dbaiunittargeting": "DbAIUnitTargetingRow", "dbambientsounds": "DbAmbientSoundRow", "dbanimals": "DbAnimalRow",
    "dbareaeffect": "DbAreaEffectRow", "dbbuttons": "DbButtonRow", "dbcalamity": "DbCalamityRow",
    "dbcivilization": "DbCivilizationRow", "dbcliffterrain": "DbCliffTerrainRow", "dbcolortable": "DbColorTableRow",
    "dbcpbehavior": "DbCPBehaviorRow", "dbeffects": "DbEffectRow", "dbevents": "DbEventRow",
    "dbfamily": "DbFamilyRow", "dbgamevariant": "DbGameVariantRow", "dbgfxeffects": "DbGfxEffectRow",
    "dbgraphics": "DbGraphicRow", "dbmusic": "DbMusicRow", "dbobjects": "DbObjectRow",
    "dbpremadecivs": "DbPremadeCivRow", "dbrandommap": "DbRandomMapRow", "dbsounds": "DbSoundRow",
    "dbstartingresources": "DbStartingResourcesRow", "dbtechtree": "DbTechTreeRow", "dbterrain": "DbTerrainRow",
    "dbterraintype": "DbTerrainTypeRow", "dbunitbehavior": "DbUnitBehaviorRow", "dbunitset": "DbUnitSetRow",
    "dbupgrade": "DbUpgradeRow", "dbweapontohit": "DbWeaponToHitRow", "dbworld": "DbWorldRow",
}
# the rows with a constructor, which the original's code runs: record -> the field it clears
CPP_CLEARS = {"dbcpbehavior": "in_editor"}
# the records with other fields in The Art of Conquest: the port reads either
CPP_GROWN = ("dbcivilization", "dbeffects", "dbobjects", "dbtechtree")
# the records that only The Art of Conquest has
CPP_CONQUEST = {"dbcivpowers": "DbCivPowerRow"}
CPP_TYPES = {"i32": "S32", "u32": "U32", "f32": "float", "u8": "unsigned char", "bool": "bool", "char": "char",
             "pad": "unsigned char"}
CPP_HEADER = """\
// The rows of the game's tables, db\\*.dat (docs/FORMATS.md). Written by
// tools/dat.py rows from config/dat/, which has the evidence for each name:
// change them there.
"""


def cpp_name(f: Field) -> str:
    """name_string as nameString; what has no name keeps its offset."""
    if re.match(r"(field|pad)_", f.name):
        return f.name
    first, *others = f.name.split("_")
    return first + "".join(w.capitalize() for w in others)


def cpp_rows(schema: Schema) -> dict[str, str]:
    """The header with a struct for each record, and for the port what reads them."""
    header = [CPP_HEADER + "#ifndef EE_DBROWS_H", "#define EE_DBROWS_H", "", '#include "../common/StaticAssert.h"',
              '#include "../common/Types.h"', "", "#ifdef PORT", '#include "../common/Edition.h"', "", "class DbRowReader;", "#endif", ""]
    source = [CPP_HEADER + "//", "// How the port reads them: field by field, whatever its compiler does with a struct.",
              "#ifdef PORT", '#include "DbRows.h"', '#include "DbRowReader.h"', ""]
    for record, name in ROWS.items():
        fields = schema.row(record, "ee")
        header += [f"struct {name} {{"]
        for f in fields:
            line = f"    {CPP_TYPES[f.type]} {cpp_name(f)}{f'[{f.count}]' if f.count is not None else ''};"
            note = "a string of Language.dll" if f.ref == "language" else f.ref
            header.append(f"{line:<40}// {note}" if note else line)
        others = schema.row(record, "aoc") if record in CPP_GROWN else []
        size = sum(f.size for f in fields)
        if others:
            header += ["#ifdef PORT", "    // The Art of Conquest's, else 0"]
            header += [f"    {CPP_TYPES[f.type]} {cpp_name(f)}{f'[{f.count}]' if f.count is not None else ''};"
                       for f in others if f not in fields and f.type != "pad"]
            header += ["#endif"]
        cleared = [cpp_name(f) for f in fields if f.name == CPP_CLEARS.get(record)]
        if cleared:
            header += ["", f"    {name}() {{ {cleared[0]} = false; }}"]
        header += ["", "#ifdef PORT", "    void Read(DbRowReader &from);",
                   *([f"    static U32 GetFileSize() {{ return IsConquest() ? {sum(f.size for f in others)} : {size}; }}"] if others else
                     [f"    static U32 GetFileSize() {{ return {size}; }}"]),
                   "#endif", "};", "",
                   f"ASSERT_SIZE({name}, 0x{sum(f.size for f in fields):x});", ""]
        source += [f"void {name}::Read(DbRowReader &from)", "{"]
        if others:
            source += ["    if (IsConquest()) {"]
            source += [f"        from.Skip({f.size});" if f.type == "pad" and f not in fields else f"        from.Get({cpp_name(f)});" for f in others]
            source += ["        return;", "    }"]
        source += [f"    from.Get({cpp_name(f)});" for f in fields]
        source += [f"    memset({name}, 0, sizeof({name}));" if f.count is not None else f"    {name} = 0;"
                   for f in others if f not in fields and f.type != "pad" for name in [cpp_name(f)]]
        source += ["}", ""]
    header += ["#ifdef PORT", "// The Art of Conquest's"]
    for record, name in CPP_CONQUEST.items():
        fields = schema.row(record, "aoc")
        header += [f"struct {name} {{"]
        for f in fields:
            line = f"    {CPP_TYPES[f.type]} {cpp_name(f)}{f'[{f.count}]' if f.count is not None else ''};"
            header.append(f"{line:<40}// {f.ref}" if f.ref else line)
        header += ["", "    void Read(DbRowReader &from);",
                   f"    static U32 GetFileSize() {{ return {sum(f.size for f in fields)}; }}", "};"]
        source += [f"void {name}::Read(DbRowReader &from)", "{", *(f"    from.Get({cpp_name(f)});" for f in fields), "}", ""]
    header += ["#endif", ""]
    return {"DbRows.h": "\n".join([*header, "#endif", ""]), "DbRows.cpp": "\n".join([*source, "#endif", ""])}


def cmd_rows(args: argparse.Namespace) -> None:
    for name, text_ in cpp_rows(load_schema()).items():
        path = ROOT / "src" / "ee" / name
        if not args.check:
            path.write_text(text_)
        elif not path.exists() or path.read_text() != text_:
            raise SystemExit(f"dat: src/ee/{name} isn't what config/dat says: tools/dat.py rows writes it")
    print(f"dat: {len(ROWS)} rows in src/ee/DbRows.h")


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    for name in ("check", "dump", "refs"):
        p = sub.add_parser(name)
        p.add_argument("archives", nargs="*")
        p.add_argument("--game", choices=GAMES, help="for an archive that isn't in orig/")
        if name == "dump":
            p.add_argument("-o", "--output", default=str(ROOT / "dump" / "dat"))
            p.add_argument("--tsv", action="store_true")
        if name == "refs":
            p.add_argument("-v", "--verbose", action="store_true", help="and each value that leads nowhere")
    p = sub.add_parser("build")
    p.add_argument("file")
    p.add_argument("-o", "--output", required=True)
    p = sub.add_parser("schema")
    p.add_argument("record", nargs="?")
    p = sub.add_parser("rows")
    p.add_argument("--check", action="store_true")
    args = ap.parse_args()
    try:
        {"check": cmd_check, "dump": cmd_dump, "refs": cmd_refs, "build": cmd_build,
         "schema": cmd_schema, "rows": cmd_rows}[args.cmd](args)
    except (SchemaError, FormatError, ssa.FormatError) as e:
        raise SystemExit(f"dat: {e}")


if __name__ == "__main__":
    main()
