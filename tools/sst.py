#!/usr/bin/env python3
"""The game's textures, .sst (docs/FORMATS.md): describe, export to PNG, check.

  sst.py info FILE.sst...            the header and each level's fields
  sst.py png FILE.sst... [-o DIR]    each image as PNG, the largest level (-m: every level)
                                     (default DIR: dump/sst, which git ignores)
  sst.py check                       every .sst in orig/'s archives parsed and written back
                                     byte for byte (make sst-check)

A file is one or more images of one size, each with its smaller levels, and
each level a whole TGA file behind a byte saying so. The layout is
GETexture::Load's and Save's (lle:100449b3, lle:10045190).

Exported pictures are the game's: they stay in dump/.
"""
from __future__ import annotations

import argparse
import os
import struct
import sys
import zlib
from collections import Counter
from collections.abc import Iterator
from dataclasses import dataclass, field
from pathlib import Path

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import ssa  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent

HEADER = struct.Struct("<BBIII")
# TGA's own header: id length, colour map type, image type, the colour map's
# first entry, length and depth, x and y origin, width, height, bits, descriptor
TGA = struct.Struct("<BBBHHBHHHHBB")
TRUE_COLOUR = 2
FROM_RIGHT, FROM_TOP = 0x10, 0x20   # the descriptor's bits; its low four count alpha bits
KINDS = ("tga", "bmp", "jpeg", "jpeg with an alpha jpeg")  # GESurface::Load, lle:10038694


class FormatError(Exception):
    pass


@dataclass
class Level:
    """One TGA, uncompressed true colour: all that GESurface::LoadTGA (lle:10037f54) reads."""
    header: tuple[int, ...]
    ident: bytes
    pixels: bytes       # B, G, R and, with 32 bits, A

    @property
    def width(self) -> int:
        return self.header[8]

    @property
    def height(self) -> int:
        return self.header[9]

    @property
    def bits(self) -> int:
        return self.header[10]

    @property
    def descriptor(self) -> int:
        return self.header[11]

    def pack(self) -> bytes:
        return TGA.pack(*self.header) + self.ident + self.pixels

    def rgba(self) -> bytes:
        """Top row first, left to right."""
        w, h, n = self.width, self.height, self.bits // 8
        out = bytearray(b"\xff" * (4 * w * h))
        out[0::4], out[1::4], out[2::4] = self.pixels[2::n], self.pixels[1::n], self.pixels[0::n]
        if n == 4:
            out[3::4] = self.pixels[3::4]
        rows = [bytes(out[4 * w * y:4 * w * (y + 1)]) for y in range(h)]
        if not self.descriptor & FROM_TOP:
            rows.reverse()
        if self.descriptor & FROM_RIGHT:
            rows = [b"".join(r[4 * x:4 * x + 4] for x in reversed(range(w))) for r in rows]
        return b"".join(rows)


@dataclass
class Texture:
    compressed: int     # GETexture's +0x68, which GetIsCompressed returns: 0 in every file
    levels: int
    width: int
    height: int
    images: list[list[Level]] = field(default_factory=list)

    def misfits(self) -> list[tuple[int, int]]:
        """Levels (image, level) that aren't the header's size, halved for each level."""
        return [(i, k) for i, image in enumerate(self.images) for k, v in enumerate(image)
                if (v.width, v.height) != (max(self.width >> k, 1), max(self.height >> k, 1))]

    def pack(self) -> bytes:
        out = [HEADER.pack(self.compressed, self.levels, len(self.images), self.width, self.height)]
        # the byte before each level is its kind: 0, a TGA (parse refuses others)
        out += [b"\0" + level.pack() for image in self.images for level in image]
        return b"".join(out)


def parse_tga(data: bytes, pos: int, what: str) -> tuple[Level, int]:
    """The TGA at pos and where it ends."""
    if pos + TGA.size > len(data):
        raise FormatError(f"{what}: ends inside a TGA's header at {pos}")
    header = TGA.unpack_from(data, pos)
    ident_size, map_type, image_type, w, h, bits = (*header[:3], *header[8:11])
    if map_type or image_type != TRUE_COLOUR or bits not in (24, 32):
        raise FormatError(f"{what}: a TGA of type {image_type} with {bits} bits")
    start = pos + TGA.size
    pixels = start + ident_size
    end = pixels + w * h * bits // 8
    if end > len(data):
        raise FormatError(f"{what}: the pixels run past the end")
    return Level(header, data[start:pixels], data[pixels:end]), end


def parse(data: bytes, what: str = "texture") -> Texture:
    """The whole file, or FormatError if any byte of it isn't accounted for."""
    if len(data) < HEADER.size:
        raise FormatError(f"{what}: shorter than its header")
    compressed, levels, count, width, height = HEADER.unpack_from(data)
    t = Texture(compressed, levels, width, height)
    if compressed or not levels or not count:
        raise FormatError(f"{what}: compressed {compressed}, {levels} levels, {count} images")
    pos = HEADER.size
    for _ in range(count):
        image: list[Level] = []
        for k in range(levels):
            if pos >= len(data):
                raise FormatError(f"{what}: ends at {pos}, before level {k}")
            if (kind := data[pos]) != 0:
                name = KINDS[kind] if kind < len(KINDS) else "unknown"
                raise FormatError(f"{what}: a level of kind {kind} ({name}), not a TGA")
            level, pos = parse_tga(data, pos + 1, what)
            image.append(level)
        t.images.append(image)
    if pos != len(data):
        raise FormatError(f"{what}: {len(data) - pos} bytes left over")
    return t


def png(width: int, height: int, rgba: bytes) -> bytes:
    """A plain RGBA PNG."""
    rows = b"".join(b"\0" + rgba[y * width * 4:(y + 1) * width * 4] for y in range(height))

    def chunk(kind: bytes, body: bytes) -> bytes:
        return struct.pack(">I", len(body)) + kind + body + struct.pack(">I", zlib.crc32(kind + body))
    return (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 6, 0, 0, 0))
            + chunk(b"IDAT", zlib.compress(rows, 6)) + chunk(b"IEND", b""))


def members(suffix: str) -> Iterator[tuple[str, bytes]]:
    """Every member of orig/'s archives with this suffix: archive and name, contents."""
    dcl = ssa.Dcl()
    paths = sorted((ROOT / "orig").glob("*/Data/**/*.ssa"))
    if not paths:
        raise SystemExit("no archives in orig/ (make import first)")
    for p in paths:
        arc = ssa.parse(p.read_bytes(), str(p))
        label = p.relative_to(ROOT / "orig").as_posix()
        for m in arc.members:
            name = m.name.decode("latin-1")
            if name.endswith(suffix):
                yield f"{label}:{name}", dcl.unpack(arc.stored(m), name)


def cmd_info(args: argparse.Namespace) -> None:
    for p in args.files:
        t = parse(Path(p).read_bytes(), p)
        print(f"{p}: {t.width}x{t.height}, {len(t.images)} images of {t.levels} levels")
        for i, image in enumerate(t.images):
            for k, v in enumerate(image):
                print(f"  image {i} level {k}: {v.width}x{v.height}, {v.bits} bits, descriptor {v.descriptor:#04x}")


def cmd_png(args: argparse.Namespace) -> None:
    out = Path(args.output)
    out.mkdir(parents=True, exist_ok=True)
    for p in args.files:
        t = parse(Path(p).read_bytes(), p)
        n = 0
        for i, image in enumerate(t.images):
            for k, v in enumerate(image if args.mips else image[:1]):
                name = Path(p).stem + (f"_{i:02}" if len(t.images) > 1 else "") + (f"_mip{k}" if k else "")
                (out / f"{name}.png").write_bytes(png(v.width, v.height, v.rgba()))
                n += 1
        print(f"sst: {p}: {n} pictures to {out}/")


def cmd_check(args: argparse.Namespace) -> None:
    bad = files = images = levels = 0
    bits: Counter[int] = Counter()
    for what, data in members(".sst"):
        files += 1
        try:
            t = parse(data, what)
            if t.pack() != data:
                raise FormatError(f"{what}: doesn't write back byte for byte")
        except FormatError as e:
            print(f"BAD  {e}")
            bad += 1
            continue
        for i, k in t.misfits():
            v = t.images[i][k]
            print(f"note {what}: image {i} level {k} is {v.width}x{v.height}, the header says {t.width}x{t.height}")
        images += len(t.images)
        for v in (v for image in t.images for v in image):
            levels += 1
            bits[v.bits] += 1
    if bad:
        raise SystemExit(f"sst-check: {bad} of {files} textures don't parse and write back")
    print(f"sst-check: {files} textures ({images} images, {levels} levels: {bits[24]} of 24 bits,"
          f" {bits[32]} of 32) parse to the last byte and write back byte for byte")


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    s = sub.add_parser("info")
    s.add_argument("files", nargs="+")
    s = sub.add_parser("png")
    s.add_argument("files", nargs="+")
    s.add_argument("-m", "--mips", action="store_true")
    s.add_argument("-o", "--output", default=str(ROOT / "dump" / "sst"))
    sub.add_parser("check")
    args = ap.parse_args()
    try:
        {"info": cmd_info, "png": cmd_png, "check": cmd_check}[args.cmd](args)
    except (FormatError, ssa.FormatError) as e:
        raise SystemExit(f"sst: {e}") from None


if __name__ == "__main__":
    main()
