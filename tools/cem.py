#!/usr/bin/env python3
"""The game's models, .cem (docs/FORMATS.md): describe, export, render, check.

  cem.py info [-v] FILE.cem...    the tree of models: counts, levels of detail, materials
                                  (-v: tag points and frames too)
  cem.py obj FILE.cem...          Wavefront OBJ of one frame, z up, with its textures
  cem.py glb FILE.cem...          binary glTF, y up: the tree with its tag points; the
                                  frames as morph targets and moving nodes
  cem.py render FILE.cem...       a picture of one frame, drawn here in software
  cem.py check                    every .cem in orig/'s archives parsed, its derived fields
                                  recomputed, and written back byte for byte (make cem-check)

  -f N   the frame (obj, render)          -l N   the level of detail (default 0, the finest)
  -t F   the .sst for every material      -o DIR  default dump/cem, which git ignores
  --fps N   glb: frames a second (the file has none; default 15)
  --turn DEG   render: the direction looked from

A file is a tree of models. Version 2.0 is what GEModel::Save writes
(lle:10030321); 1.0 to 1.3 are older and GEModel::ConvertLegacyModel
(lle:1002a974) turns them into the same thing at loading. Both are read
here as the code does, field for field, and convert() does likewise.

The materials' own texture names are the artists': the game gives an object's
model the texture its table names (dbgraphics.dat). So without -t that is the
one used, else one the materials name, from dump/ssa/ (make ssa-extract).
Exports are the game's: they stay in dump/.
"""
from __future__ import annotations

import argparse
import json
import math
import os
import struct
import sys
from collections import Counter
from collections.abc import Iterator
from dataclasses import dataclass, field
from pathlib import Path
from typing import Any

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import ssa  # noqa: E402
import sst  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent

MAGIC = b"SSMF"
CURRENT = (2, 0)
LEGACY = ((1, 0), (1, 1), (1, 2), (1, 3))
VERTEX = struct.Struct("<8f")       # position, normal, texture coordinates
PLAYER_COLOUR = b"player color"     # the material the game colours (ee:4d2f81)

Vec = tuple[float, ...]
Triangle = tuple[int, int, int]


class FormatError(Exception):
    pass


class Reader:
    def __init__(self, data: bytes, what: str) -> None:
        self.data, self.pos, self.what = data, 0, what

    def take(self, n: int) -> bytes:
        if self.pos + n > len(self.data):
            raise FormatError(f"{self.what}: ends inside a field at {self.pos}")
        b = self.data[self.pos:self.pos + n]
        self.pos += n
        return b

    def u8(self) -> int:
        return self.take(1)[0]

    def u32(self) -> int:
        return struct.unpack("<I", self.take(4))[0]

    def u32s(self, n: int) -> tuple[int, ...]:
        return struct.unpack(f"<{n}I", self.take(4 * n))

    def floats(self, n: int) -> Vec:
        return struct.unpack(f"<{n}f", self.take(4 * n))

    def points(self, n: int) -> list[Vec]:
        return [self.floats(3) for _ in range(n)]

    def string(self) -> bytes:
        """A length, which counts the terminating zero, and the bytes (UString::Load)."""
        b = self.take(self.u32())
        if b.find(b"\0") != len(b) - 1:
            raise FormatError(f"{self.what}: a string without its terminator before {self.pos}")
        return b[:-1]


def u32s(*v: int) -> bytes:
    return struct.pack(f"<{len(v)}I", *v)


def floats(v: Vec) -> bytes:
    return struct.pack(f"<{len(v)}f", *v)


def points(v: list[Vec]) -> bytes:
    return b"".join(floats(p) for p in v)


def string(b: bytes) -> bytes:
    return u32s(len(b) + 1) + b + b"\0"


@dataclass
class Material:
    name: bytes
    image: int                      # which of the texture's images it takes (ee:50b4ac)
    ranges: list[tuple[int, int]]   # its first triangle and their number, per level of detail
    first_vertex: int               # its triangles' indices count from here
    vertices: int
    texture: bytes                  # the .sst's name, without the suffix

    def pack(self) -> bytes:
        return (string(self.name) + u32s(self.image) + b"".join(u32s(*r) for r in self.ranges)
                + u32s(self.first_vertex, self.vertices) + string(self.texture))


@dataclass
class Frame:
    radius: float                   # the farthest vertex's distance from the model's centre
    vertices: bytes                 # VERTEX each
    tags: list[Vec]                 # each tag point's place
    transform: Vec                  # 4x4, row by row, for column vectors: to the parent's space
    box: Vec                        # the vertices' least x, y, z, then their greatest

    def vertex(self, i: int) -> Vec:
        return VERTEX.unpack_from(self.vertices, i * VERTEX.size)

    def pack(self) -> bytes:
        return (floats((self.radius,)) + self.vertices + points(self.tags)
                + floats(self.transform) + floats(self.box))


@dataclass
class Model:
    """Version 2.0 (GEModel::LoadCurrentVersion, lle:1002e496)."""
    triangles_count: int            # the finest level's
    vertices_count: int
    name: bytes = b""
    centre: Vec = (0.0, 0.0, 0.0)
    lods: list[list[Triangle]] = field(default_factory=list)
    materials: list[Material] = field(default_factory=list)
    tags: list[bytes] = field(default_factory=list)
    frames: list[Frame] = field(default_factory=list)
    children: list[AnyModel] = field(default_factory=list)

    @classmethod
    def read(cls, r: Reader) -> Model:
        n_tri, n_vert, n_tag, n_mat, n_frame, n_child, n_lod = r.u32s(7)
        m = cls(n_tri, n_vert, r.string(), r.floats(3))
        for _ in range(n_lod):
            m.lods.append(list(struct.iter_unpack("<3I", r.take(12 * r.u32()))))
        for _ in range(n_mat):
            name, image = r.string(), r.u32()
            ranges = [(r.u32(), r.u32()) for _ in range(n_lod)]
            m.materials.append(Material(name, image, ranges, r.u32(), r.u32(), r.string()))
        m.tags = [r.string() for _ in range(n_tag)]
        for _ in range(n_frame):
            m.frames.append(Frame(r.floats(1)[0], r.take(VERTEX.size * n_vert), r.points(n_tag),
                                  r.floats(16), r.floats(6)))
        m.children = [read_model(r) for _ in range(n_child)]
        return m

    def pack(self) -> bytes:
        out = [MAGIC, struct.pack("<2H", *CURRENT),
               u32s(self.triangles_count, self.vertices_count, len(self.tags), len(self.materials),
                    len(self.frames), len(self.children), len(self.lods)),
               string(self.name), floats(self.centre)]
        for lod in self.lods:
            out += [u32s(len(lod)), *(u32s(*t) for t in lod)]
        out += [m.pack() for m in self.materials] + [string(t) for t in self.tags]
        out += [f.pack() for f in self.frames] + [c.pack() for c in self.children]
        return b"".join(out)

    def convert(self) -> Model:
        return self


@dataclass
class Corner:
    vertex: int
    uv: Vec
    colour: Vec                     # white in every file; read and dropped
    field_18: Vec                   # four floats, read and dropped

    def pack(self) -> bytes:
        return u32s(self.vertex) + floats(self.uv + self.colour + self.field_18)


@dataclass
class LegacyMaterial:
    triangles: tuple[int, ...]
    texture: bytes | None           # None: the file has a zero byte and no name
    field_after_texture: int = 0    # 2 in every file; read and dropped

    def pack(self) -> bytes:
        out = u32s(len(self.triangles), *self.triangles)
        if self.texture is None:
            return out + b"\0"
        return out + b"\1" + string(self.texture) + u32s(self.field_after_texture)


@dataclass
class LegacyFrame:
    radius: float
    points: list[Vec]
    normals: tuple[int, ...]        # one for each vertex, an index: normal()
    tags: list[Vec]
    transform: Vec
    box: Vec

    def pack(self) -> bytes:
        return (floats((self.radius,)) + points(self.points) + struct.pack(f"<{len(self.normals)}H", *self.normals)
                + points(self.tags) + floats(self.transform) + floats(self.box))


@dataclass
class LegacyModel:
    """Version 1.3 (GEModel::LoadLegacyVersion, lle:1002c248). 1.0 to 1.2 lack some of
    the fields; no file has them, so they aren't read here."""
    name: bytes = b""
    centre: Vec = (0.0, 0.0, 0.0)
    field_after_centre: int = 0     # a byte, 0 in every file; read and dropped
    point_words: tuple[int, ...] = ()   # one for each point; read and dropped
    triangles: list[list[Corner]] = field(default_factory=list)
    groups: list[tuple[bytes, tuple[int, ...]]] = field(default_factory=list)   # named sets of triangles
    materials: list[LegacyMaterial] = field(default_factory=list)
    vertices: list[tuple[int, float]] = field(default_factory=list)     # its point; a float, dropped
    tags: list[bytes] = field(default_factory=list)
    frames: list[LegacyFrame] = field(default_factory=list)
    children: list[AnyModel] = field(default_factory=list)

    @classmethod
    def read(cls, r: Reader) -> LegacyModel:
        n_frame, n_mat, n_point, n_tri, n_group, n_vert, n_tag, n_child = r.u32s(8)
        m = cls(r.string(), r.floats(3), r.u8(), r.u32s(n_point))
        m.triangles = [[Corner(r.u32(), r.floats(2), r.floats(3), r.floats(4)) for _ in range(3)]
                       for _ in range(n_tri)]
        m.groups = [(r.string(), r.u32s(r.u32())) for _ in range(n_group)]
        for _ in range(n_mat):
            triangles, named = r.u32s(r.u32()), r.u8()
            if named > 1:
                raise FormatError(f"{r.what}: a material's flag is {named}")
            m.materials.append(LegacyMaterial(triangles, r.string(), r.u32()) if named
                               else LegacyMaterial(triangles, None))
        m.vertices = [(r.u32(), r.floats(1)[0]) for _ in range(n_vert)]
        m.tags = [r.string() for _ in range(n_tag)]
        for _ in range(n_frame):
            m.frames.append(LegacyFrame(r.floats(1)[0], r.points(n_point),
                                        struct.unpack(f"<{n_vert}H", r.take(2 * n_vert)),
                                        r.points(n_tag), r.floats(16), r.floats(6)))
        m.children = [read_model(r) for _ in range(n_child)]
        return m

    def pack(self) -> bytes:
        out = [MAGIC, struct.pack("<2H", *LEGACY[3]),
               u32s(len(self.frames), len(self.materials), len(self.point_words), len(self.triangles),
                    len(self.groups), len(self.vertices), len(self.tags), len(self.children)),
               string(self.name), floats(self.centre), bytes([self.field_after_centre]), u32s(*self.point_words)]
        out += [c.pack() for t in self.triangles for c in t]
        out += [string(name) + u32s(len(which), *which) for name, which in self.groups]
        out += [m.pack() for m in self.materials]
        out += [u32s(point) + floats((x,)) for point, x in self.vertices]
        out += [string(t) for t in self.tags]
        out += [f.pack() for f in self.frames] + [c.pack() for c in self.children]
        return b"".join(out)

    def convert(self) -> Model:
        """As the loader does: each material split into its own triangles and those of the
        group "player color", and a vertex for each pair of coordinates it's used with."""
        coloured = {t for name, which in self.groups if name == PLAYER_COLOUR for t in which}
        m = Model(len(self.triangles), 0, self.name, self.centre, [[]], tags=self.tags)
        used: list[tuple[int, Vec]] = []
        for i, mat in enumerate(self.materials):
            for name, part in ((b"", [t for t in mat.triangles if t not in coloured]),
                               (PLAYER_COLOUR, [t for t in mat.triangles if t in coloured])):
                if not part:
                    continue
                first, start = len(used), len(m.lods[0])
                index: dict[tuple[int, Vec], int] = {}
                for t in part:
                    a, b, c = (index.setdefault((k.vertex, k.uv), len(index)) for k in self.triangles[t])
                    m.lods[0].append((a, b, c))
                used += index
                m.materials.append(Material(name, i, [(start, len(part))], first, len(index), mat.texture or b""))
        m.vertices_count = len(used)
        for f in self.frames:
            data = b"".join(VERTEX.pack(*f.points[self.vertices[v][0]], *normal(f.normals[v]), *uv) for v, uv in used)
            m.frames.append(Frame(f.radius, data, f.tags, f.transform, f.box))
        m.children = list(self.children)
        return m


AnyModel = Model | LegacyModel

NORMALS = 6 * 41 * 41


def normal(index: int) -> Vec:
    """A quantised normal (GEVector::GetQuantizedVersion, lle:10047b6c): a point of a 41x41
    grid on one of the faces -x, -y, -z, x, y, z of a cube. Past the end: no direction."""
    if index >= NORMALS:
        return (0.0, 0.0, 0.0)
    column, rest = divmod(index, 6 * 41)
    face, row = divmod(rest, 41)
    p = [column / 20 - 1, row / 20 - 1]
    p.insert(face % 3, 1.0 if face >= 3 else -1.0)
    size = math.hypot(*p)
    return tuple(x / size for x in p)


def read_model(r: Reader) -> AnyModel:
    if r.take(4) != MAGIC:
        raise FormatError(f"{r.what}: no model at {r.pos - 4}")
    version = struct.unpack("<2H", r.take(4))
    if version == CURRENT:
        return Model.read(r)
    if version == LEGACY[3]:
        return LegacyModel.read(r)
    raise FormatError(f"{r.what}: version {version[0]}.{version[1]}")


@dataclass
class File:
    model: AnyModel
    rest: bytes = b""       # what follows the model, which the game doesn't read

    def pack(self) -> bytes:
        return self.model.pack() + self.rest


def parse(data: bytes, what: str = "model") -> File:
    r = Reader(data, what)
    m = read_model(r)
    return File(m, data[r.pos:])


def tree(m: AnyModel, depth: int = 0) -> Iterator[tuple[int, AnyModel]]:
    yield depth, m
    for c in m.children:
        yield from tree(c, depth + 1)


def text(b: bytes) -> str:
    return b.decode("latin-1")


# --- textures ---

Picture = tuple[int, int, bytes]    # width, height, RGBA


class Textures:
    """The pictures of a model's materials."""

    def __init__(self, path: Path, given: str | None) -> None:
        # the model's own data.ssa first
        bases = sorted((ROOT / "dump" / "ssa").glob("*/data.ssa"), key=lambda p: p not in path.resolve().parents)
        self.given = Path(given) if given else self.from_table(bases, path.stem)
        self.dirs = [p / "textures" for p in path.resolve().parents if (p / "textures").is_dir()]
        self.dirs += [p / "textures" for p in bases]
        self.cache: dict[Path, list[sst.Level]] = {}

    @staticmethod
    def from_table(bases: list[Path], model: str) -> Path | None:
        """The texture dbgraphics.dat has right after the model: each a length and a name."""
        want = f"models\\{model}".lower().encode("latin-1")
        for base in bases:
            table = base / "db" / "dbgraphics.dat"
            data = table.read_bytes() if table.is_file() else b""
            low = data.lower()
            at = -1
            while (at := low.find(want, at + 1)) >= 0:
                end = at + len(want)
                if u32s(len(want)) != data[at - 4:at] or end + 4 > len(data):
                    continue
                size = struct.unpack_from("<I", data, end)[0]
                name = text(low[end + 4:end + 4 + min(size, 256)]).replace("\\", "/")
                for b in bases:
                    for p in (b / name, b / f"{name}.sst", b / f"{name}.tga"):
                        if name.startswith("textures/") and p.is_file():
                            return p
        return None

    def load(self, p: Path) -> list[sst.Level]:
        if p not in self.cache:
            data = p.read_bytes()
            self.cache[p] = ([sst.parse_tga(data, 0, str(p))[0]] if p.suffix == ".tga"
                             else [image[0] for image in sst.parse(data, str(p)).images])
        return self.cache[p]

    def find(self, m: Model, mat: Material) -> tuple[str, Picture] | None:
        names = [mat.texture] + [x.texture for x in m.materials if x.image == mat.image]
        named = [d / f"{text(n).lower()}{kind}" for n in names if n for d in self.dirs for kind in (".sst", ".tga")]
        for p in [self.given] if self.given else named:
            if p.is_file():
                images = self.load(p)
                # a material past the last image gets the first (ee:50b4ac)
                i = mat.image if mat.image < len(images) else 0
                return f"{p.stem}_{i:02}", (images[i].width, images[i].height, images[i].rgba())
        return None


# --- geometry ---

IDENTITY: Vec = (1.0, 0, 0, 0, 0, 1.0, 0, 0, 0, 0, 1.0, 0, 0, 0, 0, 1.0)


def mul(a: Vec, b: Vec) -> Vec:
    return tuple(sum(a[4 * i + k] * b[4 * k + j] for k in range(4)) for i in range(4) for j in range(4))


def apply(t: Vec, p: Vec, w: float = 1.0) -> Vec:
    return tuple(t[4 * i] * p[0] + t[4 * i + 1] * p[1] + t[4 * i + 2] * p[2] + t[4 * i + 3] * w for i in range(3))


def unit(v: Vec) -> Vec:
    """The expansion's models have normals all scaled alike, as if by the model's size."""
    size = math.hypot(*v)
    return tuple(x / size for x in v) if size > 1e-9 else v


@dataclass
class Part:
    """One material's triangles at one frame, in the file's space."""
    model: Model
    material: Material
    positions: list[Vec]
    normals: list[Vec]
    uvs: list[Vec]
    triangles: list[Triangle]


def material_triangles(m: Model, mat: Material, lod: int) -> list[Triangle]:
    lod = min(lod, len(m.lods) - 1)
    first, count = mat.ranges[lod]
    return m.lods[lod][first:first + count]


def parts(m: AnyModel, frame: int, lod: int, above: Vec = IDENTITY) -> Iterator[Part]:
    m = m.convert()
    f = m.frames[min(frame, len(m.frames) - 1)]
    t = mul(above, f.transform)
    for mat in m.materials:
        if triangles := material_triangles(m, mat, lod):
            vs = [f.vertex(mat.first_vertex + i) for i in range(mat.vertices)]
            yield Part(m, mat, [apply(t, v[:3]) for v in vs], [unit(apply(t, v[3:6], 0.0)) for v in vs],
                       [v[6:8] for v in vs], triangles)
    for c in m.children:
        yield from parts(c, frame, lod, t)


# --- commands ---

def describe(m: AnyModel, pad: str, verbose: bool) -> Iterator[str]:
    old = isinstance(m, LegacyModel)
    c = m.convert()
    yield (f"{pad}{text(c.name)!r}{' (version 1.3)' if old else ''}: {len(c.frames)} frames,"
           f" {c.vertices_count} vertices, triangles by level {[len(x) for x in c.lods]}")
    for mat in c.materials:
        yield (f"{pad}  material {text(mat.name)!r}: image {mat.image} of {text(mat.texture)!r},"
               f" {mat.ranges[0][1]} triangles, vertices {mat.first_vertex} +{mat.vertices}")
    if verbose:
        for name, p in zip(c.tags, c.frames[0].tags):
            yield f"{pad}  tag {text(name)!r} at ({p[0]:.3f}, {p[1]:.3f}, {p[2]:.3f})"
        for i, f in enumerate(c.frames):
            t = f.transform
            yield (f"{pad}  frame {i}: radius {f.radius:.3f}, box {' '.join(f'{x:.3f}' for x in f.box)},"
                   f" at ({t[3]:.3f}, {t[7]:.3f}, {t[11]:.3f})")
    for child in m.children:
        yield from describe(child, pad + "  ", verbose)


def cmd_info(args: argparse.Namespace) -> None:
    for p in args.files:
        f = parse(Path(p).read_bytes(), p)
        print(p + (f" ({len(f.rest)} bytes after the model)" if f.rest else ""))
        for line in describe(f.model, "  ", args.verbose):
            print(line)


def out_dir(args: argparse.Namespace) -> Path:
    out = Path(args.output)
    out.mkdir(parents=True, exist_ok=True)
    return out


def word(s: str) -> str:
    """OBJ's names end at a space."""
    return "_".join(s.split())


def cmd_obj(args: argparse.Namespace) -> None:
    out = out_dir(args)
    for p in args.files:
        stem = Path(p).stem
        textures = Textures(Path(p), args.texture)
        lines, materials, base = [f"mtllib {stem}.mtl"], {}, 1
        for i, part in enumerate(parts(parse(Path(p).read_bytes(), p).model, args.frame, args.lod)):
            found = textures.find(part.model, part.material)
            coloured = part.material.name == PLAYER_COLOUR
            key = word(found[0] if found else "none") + ("_player" if coloured else "")
            if key not in materials:
                materials[key] = f"newmtl {key}\nKd {'0.3 0.4 1' if coloured else '1 1 1'}\n"
                if found:
                    name, (w, h, rgba) = word(found[0]), found[1]
                    (out / f"{name}.png").write_bytes(sst.png(w, h, rgba))
                    materials[key] += f"map_Kd {name}.png\n"
            lines += [f"g part{i}_{word(text(part.model.name))}", f"usemtl {key}"]
            lines += ["v {:.6g} {:.6g} {:.6g}".format(*v) for v in part.positions]
            lines += ["vn {:.6g} {:.6g} {:.6g}".format(*v) for v in part.normals]
            lines += [f"vt {u:.6g} {1 - v:.6g}" for u, v in part.uvs]
            lines += ["f " + " ".join(f"{base + k}/{base + k}/{base + k}" for k in t) for t in part.triangles]
            base += len(part.positions)
        (out / f"{stem}.obj").write_text("\n".join(lines) + "\n")
        (out / f"{stem}.mtl").write_text("\n".join(materials.values()))
        print(f"cem: {p}: to {out / stem}.obj")


def quaternion(t: Vec) -> Vec:
    """The rotation of a transform, x y z w. The files' are rotations and translations only
    (GEModel::RemoveModelScale, lle:100318d4)."""
    d = (t[0], t[5], t[10])
    # the largest component first, for precision
    squares = (1 + d[0] - d[1] - d[2], 1 - d[0] + d[1] - d[2], 1 - d[0] - d[1] + d[2], 1 + sum(d))
    k = max(range(4), key=lambda i: squares[i])
    s = 2 * math.sqrt(squares[k])
    x, y, z = t[9] - t[6], t[2] - t[8], t[4] - t[1]
    xy, xz, yz = t[1] + t[4], t[2] + t[8], t[6] + t[9]
    q = [(s * s / 4, xy, xz, x), (xy, s * s / 4, yz, y), (xz, yz, s * s / 4, z), (x, y, z, s * s / 4)][k]
    size = math.hypot(*q)
    return tuple(v / size for v in q)


class Glb:
    FLOAT, U32 = 5126, 5125

    def __init__(self, textures: Textures, fps: float, lod: int) -> None:
        self.textures, self.fps, self.lod = textures, fps, lod
        self.blob = bytearray()
        self.doc: dict[str, Any] = {k: [] for k in ("nodes", "meshes", "accessors", "bufferViews", "materials",
                                                    "images", "textures")}
        self.channels: list[dict[str, Any]] = []
        self.samplers: list[dict[str, Any]] = []
        self.materials: dict[tuple[str, bool], int] = {}
        self.times: dict[int, int] = {}

    def view(self, data: bytes) -> int:
        self.blob += b"\0" * (-len(self.blob) % 4)
        self.doc["bufferViews"].append({"buffer": 0, "byteOffset": len(self.blob), "byteLength": len(data)})
        self.blob += data
        return len(self.doc["bufferViews"]) - 1

    def accessor(self, rows: list[Vec], bounds: bool = False) -> int:
        kind = {1: "SCALAR", 2: "VEC2", 3: "VEC3", 4: "VEC4"}[len(rows[0])]
        data = b"".join(floats(r) for r in rows)
        a: dict[str, Any] = {"bufferView": self.view(data), "componentType": self.FLOAT,
                             "count": len(rows), "type": kind}
        if bounds:
            single = [struct.unpack_from(f"<{len(rows[0])}f", data, i * 4 * len(rows[0])) for i in range(len(rows))]
            a["min"], a["max"] = [min(c) for c in zip(*single)], [max(c) for c in zip(*single)]
        self.doc["accessors"].append(a)
        return len(self.doc["accessors"]) - 1

    def indices(self, triangles: list[Triangle]) -> int:
        self.doc["accessors"].append({"bufferView": self.view(b"".join(u32s(*t) for t in triangles)),
                                      "componentType": self.U32, "count": 3 * len(triangles), "type": "SCALAR"})
        return len(self.doc["accessors"]) - 1

    def material(self, m: Model, mat: Material) -> int:
        found = self.textures.find(m, mat)
        coloured = mat.name == PLAYER_COLOUR
        key = (found[0] if found else "none", coloured)
        if key not in self.materials:
            pbr: dict[str, Any] = {"metallicFactor": 0, "roughnessFactor": 1,
                                   "baseColorFactor": [0.1, 0.15, 1, 1] if coloured else [1, 1, 1, 1]}
            if found:
                self.doc["images"].append({"bufferView": self.view(sst.png(*found[1])), "mimeType": "image/png"})
                self.doc["textures"].append({"source": len(self.doc["images"]) - 1})
                pbr["baseColorTexture"] = {"index": len(self.doc["textures"]) - 1}
            self.doc["materials"].append({"name": key[0] + (" player color" if coloured else ""),
                                          "pbrMetallicRoughness": pbr, "alphaMode": "MASK"})
            self.materials[key] = len(self.doc["materials"]) - 1
        return self.materials[key]

    def animate(self, node: int, path: str, rows: list[Vec], frames: int) -> None:
        if frames not in self.times:
            self.times[frames] = self.accessor([(i / self.fps,) for i in range(frames)], True)
        self.samplers.append({"input": self.times[frames], "output": self.accessor(rows), "interpolation": "LINEAR"})
        self.channels.append({"sampler": len(self.samplers) - 1, "target": {"node": node, "path": path}})

    def move(self, node: dict[str, Any], index: int, places: list[Vec]) -> None:
        node["translation"] = list(places[0])
        if any(p != places[0] for p in places):
            self.animate(index, "translation", places, len(places))

    def node(self, m: AnyModel) -> int:
        m = m.convert()
        index = len(self.doc["nodes"])
        node: dict[str, Any] = {"name": text(m.name)}
        self.doc["nodes"].append(node)
        self.move(node, index, [(f.transform[3], f.transform[7], f.transform[11]) for f in m.frames])
        turns = [quaternion(f.transform) for f in m.frames]
        for i in range(1, len(turns)):      # the shorter way round
            if sum(a * b for a, b in zip(turns[i - 1], turns[i])) < 0:
                turns[i] = tuple(-x for x in turns[i])
        node["rotation"] = list(turns[0])
        if any(q != turns[0] for q in turns):
            self.animate(index, "rotation", turns, len(turns))
        # one frame is the mesh; the others are morph targets, when the vertices move at all
        def vertex(f: Frame, i: int) -> Vec:
            v = f.vertex(i)
            return v[:3] + unit(v[3:6]) + v[6:]

        moving = len({f.vertices for f in m.frames}) > 1
        primitives = []
        for mat in m.materials:
            triangles = material_triangles(m, mat, self.lod)
            if not triangles:
                continue
            which = range(mat.first_vertex, mat.first_vertex + mat.vertices)
            first = [vertex(m.frames[0], i) for i in which]
            prim: dict[str, Any] = {
                "attributes": {"POSITION": self.accessor([v[:3] for v in first], True),
                               "NORMAL": self.accessor([v[3:6] for v in first]),
                               "TEXCOORD_0": self.accessor([v[6:8] for v in first])},
                "indices": self.indices(triangles), "material": self.material(m, mat)}
            if moving:
                prim["targets"] = []
                for f in m.frames[1:]:
                    delta = [tuple(a - b for a, b in zip(vertex(f, i), v)) for i, v in zip(which, first)]
                    prim["targets"].append({"POSITION": self.accessor([d[:3] for d in delta], True),
                                            "NORMAL": self.accessor([d[3:6] for d in delta])})
            primitives.append(prim)
        if primitives:
            mesh: dict[str, Any] = {"name": text(m.name), "primitives": primitives}
            self.doc["meshes"].append(mesh)
            node["mesh"] = len(self.doc["meshes"]) - 1
            if moving:
                n = len(m.frames)
                mesh["weights"] = [0.0] * (n - 1)
                self.animate(index, "weights", [(float(t == i + 1),) for t in range(n) for i in range(n - 1)], n)
        children = []
        for i, tag in enumerate(m.tags):
            place: dict[str, Any] = {"name": text(tag)}
            children.append(len(self.doc["nodes"]))
            self.doc["nodes"].append(place)
            self.move(place, children[-1], [f.tags[i] for f in m.frames])
        children += [self.node(c) for c in m.children]
        if children:
            node["children"] = children
        return index

    def build(self, m: AnyModel) -> bytes:
        root = self.node(m)
        half = math.sqrt(0.5)
        self.doc["nodes"].append({"name": "z up to y up", "rotation": [-half, 0, 0, half], "children": [root]})
        doc = {k: v for k, v in self.doc.items() if v}
        doc |= {"asset": {"version": "2.0", "generator": "tools/cem.py"}, "scene": 0,
                "scenes": [{"nodes": [len(self.doc["nodes"]) - 1]}]}
        if self.channels:
            doc["animations"] = [{"channels": self.channels, "samplers": self.samplers}]
        self.blob += b"\0" * (-len(self.blob) % 4)
        doc["buffers"] = [{"byteLength": len(self.blob)}]
        head = json.dumps(doc, separators=(",", ":")).encode()
        head += b" " * (-len(head) % 4)
        return (struct.pack("<4sII", b"glTF", 2, 28 + len(head) + len(self.blob))
                + struct.pack("<I4s", len(head), b"JSON") + head
                + struct.pack("<I4s", len(self.blob), b"BIN\0") + self.blob)


def cmd_glb(args: argparse.Namespace) -> None:
    out = out_dir(args)
    for p in args.files:
        glb = Glb(Textures(Path(p), args.texture), args.fps, args.lod)
        (out / f"{Path(p).stem}.glb").write_bytes(glb.build(parse(Path(p).read_bytes(), p).model))
        print(f"cem: {p}: to {out / Path(p).stem}.glb")


def draw(m: AnyModel, textures: Textures, frame: int, lod: int, turn: float, size: int) -> bytes:
    """An orthographic view from 30 degrees above, lit from the viewer's left: RGBA."""
    a, e = math.radians(turn), math.radians(30)
    right = (-math.sin(a), math.cos(a), 0.0)
    back = (math.cos(a) * math.cos(e), math.sin(a) * math.cos(e), math.sin(e))      # towards the viewer
    up = (-math.cos(a) * math.sin(e), -math.sin(a) * math.sin(e), math.cos(e))
    light = tuple(0.6 * b + 0.6 * u - 0.5 * r for b, u, r in zip(back, up, right))

    def dot(p: Vec, q: Vec) -> float:
        return p[0] * q[0] + p[1] * q[1] + p[2] * q[2]

    everything = list(parts(m, frame, lod))
    seen = [(dot(right, p), dot(up, p)) for part in everything for p in part.positions]
    if not seen:
        return bytes(4 * size * size)
    xs, ys = [s[0] for s in seen], [s[1] for s in seen]
    scale = 0.94 * size / max(max(xs) - min(xs), max(ys) - min(ys), 1e-6)
    cx, cy = (max(xs) + min(xs)) / 2, (max(ys) + min(ys)) / 2
    depth = [-math.inf] * (size * size)
    out = bytearray(bytes((40, 44, 52, 255)) * (size * size))
    for part in everything:
        found = textures.find(part.model, part.material)
        w, h, rgba = found[1] if found else (1, 1, b"\xc0\xc0\xc0\xff")
        tint = (0.35, 0.45, 1.0) if part.material.name == PLAYER_COLOUR else (1.0, 1.0, 1.0)
        view = [(size / 2 + (dot(right, p) - cx) * scale, size / 2 - (dot(up, p) - cy) * scale, dot(back, p))
                for p in part.positions]
        shade = [0.45 + 0.6 * max(0.0, dot(light, n)) for n in part.normals]
        for t in part.triangles:
            (x0, y0, z0), (x1, y1, z1), (x2, y2, z2) = (view[i] for i in t)
            area = (x1 - x0) * (y2 - y0) - (x2 - x0) * (y1 - y0)
            if area >= 0:       # counter-clockwise faces the viewer, and y is down here
                continue
            uv = [part.uvs[i] for i in t]
            for y in range(max(0, math.floor(min(y0, y1, y2))), min(size, math.ceil(max(y0, y1, y2)) + 1)):
                for x in range(max(0, math.floor(min(x0, x1, x2))), min(size, math.ceil(max(x0, x1, x2)) + 1)):
                    b1 = ((x - x0) * (y2 - y0) - (x2 - x0) * (y - y0)) / area
                    b2 = ((x1 - x0) * (y - y0) - (x - x0) * (y1 - y0)) / area
                    b0 = 1 - b1 - b2
                    if b0 < 0 or b1 < 0 or b2 < 0:
                        continue
                    z = b0 * z0 + b1 * z1 + b2 * z2
                    at = y * size + x
                    if z <= depth[at]:
                        continue
                    u = b0 * uv[0][0] + b1 * uv[1][0] + b2 * uv[2][0]
                    v = b0 * uv[0][1] + b1 * uv[1][1] + b2 * uv[2][1]
                    texel = 4 * (math.floor(v * h) % h * w + math.floor(u * w) % w)
                    if rgba[texel + 3] < 128:
                        continue
                    depth[at] = z
                    s = b0 * shade[t[0]] + b1 * shade[t[1]] + b2 * shade[t[2]]
                    out[4 * at:4 * at + 3] = bytes(min(255, int(rgba[texel + k] * s * tint[k])) for k in range(3))
    return bytes(out)


def cmd_render(args: argparse.Namespace) -> None:
    out = out_dir(args)
    for p in args.files:
        rgba = draw(parse(Path(p).read_bytes(), p).model, Textures(Path(p), args.texture),
                    args.frame, args.lod, args.turn, args.size)
        (out / f"{Path(p).stem}.png").write_bytes(sst.png(args.size, args.size, rgba))
        print(f"cem: {p}: to {out / Path(p).stem}.png")


def check_derived(m: Model, what: str) -> int:
    """What the tools that made the files computed from the rest agrees with it. Returns the
    number of frames whose radius isn't the farthest vertex's distance."""
    def need(ok: bool, message: str) -> None:
        if not ok:
            raise FormatError(f"{what}: {text(m.name)}: {message}")

    need(bool(m.lods) and len(m.lods[0]) == m.triangles_count, "the first level hasn't every triangle")
    for k, lod in enumerate(m.lods):
        used = sorted(i for mat in m.materials for i in range(mat.ranges[k][0], sum(mat.ranges[k])))
        need(used == list(range(len(lod))), f"level {k}: the materials don't share out the triangles")
        for mat in m.materials:
            need(mat.first_vertex + mat.vertices <= m.vertices_count, "a material's vertices run past the end")
            need(all(max(t) < mat.vertices for t in material_triangles(m, mat, k)), "an index past its material's vertices")
    odd = 0
    for f in m.frames:
        vs = [v[:3] for v in struct.iter_unpack("<8f", f.vertices)]
        box = [min(c) for c in zip(*vs)] + [max(c) for c in zip(*vs)]
        need(all(abs(a - b) < 1e-3 for a, b in zip(box, f.box)), "the box isn't the vertices'")
        need(f.transform[12:] == (0, 0, 0, 1), "a transform's last row")
        odd += abs(max(math.dist(v, m.centre) for v in vs) - f.radius) > 1e-3
    return odd


def cmd_check(args: argparse.Namespace) -> None:
    bad = files = frames = odd = 0
    versions: Counter[str] = Counter()
    for what, data in sst.members(".cem"):
        files += 1
        try:
            f = parse(data, what)
            if f.pack() != data:
                raise FormatError(f"{what}: doesn't write back byte for byte")
            for _, m in tree(f.model):
                versions["2.0" if isinstance(m, Model) else "1.3"] += 1
                c = m.convert()
                if len(c.frames) != len(f.model.frames):
                    raise FormatError(f"{what}: {text(c.name)} hasn't its parent's number of frames")
                frames += len(c.frames)
                odd += check_derived(c, what)
        except FormatError as e:
            print(f"BAD  {e}")
            bad += 1
            continue
        if f.rest:
            print(f"note {what}: {len(f.rest)} bytes after the model, which the game doesn't read")
    if bad:
        raise SystemExit(f"cem-check: {bad} of {files} files don't parse, agree and write back")
    print(f"cem-check: {files} files ({versions['2.0']} models of version 2.0, {versions['1.3']} of 1.3, {frames} frames)"
          " parse to the last byte and write back byte for byte")
    print(f"cem-check: levels, ranges and boxes agree with the vertices; so do all but {odd} frames' radii")


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    s = sub.add_parser("info")
    s.add_argument("files", nargs="+")
    s.add_argument("-v", "--verbose", action="store_true")
    for name in ("obj", "glb", "render"):
        s = sub.add_parser(name)
        s.add_argument("files", nargs="+")
        s.add_argument("-l", "--lod", type=int, default=0)
        s.add_argument("-t", "--texture")
        s.add_argument("-o", "--output", default=str(ROOT / "dump" / "cem"))
        if name == "glb":
            s.add_argument("--fps", type=float, default=15)
        else:
            s.add_argument("-f", "--frame", type=int, default=0)
        if name == "render":
            s.add_argument("--turn", type=float, default=-50)
            s.add_argument("--size", type=int, default=400)
    sub.add_parser("check")
    args = ap.parse_args()
    try:
        {"info": cmd_info, "obj": cmd_obj, "glb": cmd_glb, "render": cmd_render, "check": cmd_check}[args.cmd](args)
    except (FormatError, sst.FormatError, ssa.FormatError) as e:
        raise SystemExit(f"cem: {e}") from None


if __name__ == "__main__":
    main()
