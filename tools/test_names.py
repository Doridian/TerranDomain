#!/usr/bin/env python3
"""The name tools' self-test (make selftest): no game files, no venv.

Mangled names of our own making, as VC6 writes them, through demangle.py and
through fcompare.py's comparison of names, and an object file with two
overloads, made here.
"""
from __future__ import annotations

import os
import struct
import sys
import tempfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import demangle  # noqa: E402
import fcompare  # noqa: E402

DECLARATIONS = {
    "?Same@Str@@QBE_NABV1@@Z": "public: bool __thiscall Str::Same(class Str const &) const",
    "?Same@Str@@QBE_NPBD@Z": "public: bool __thiscall Str::Same(char const *) const",
    "??0Str@@QAE@ABV0@@Z": "public: __thiscall Str::Str(class Str const &)",
    "??1Str@@UAE@XZ": "public: virtual __thiscall Str::~Str(void)",
    "??BStr@@QBEPBDXZ": "public: __thiscall Str::operator char const *(void) const",
    "?Print@Str@@QAAXPBDZZ": "public: void __cdecl Str::Print(char const *, ...)",
    "?Sort@@YGXPAPAVStr@@P6AHPBV1@1@ZW4Order@List@@@Z":
        "void __stdcall Sort(class Str **, int (__cdecl *)(class Str const *, class Str const *), enum List::Order)",
    "??H@YA?AVStr@@ABV0@0@Z": "class Str __cdecl operator+(class Str const &, class Str const &)",
    "?sCount@Str@@0KA": "private: static unsigned long Str::sCount",
    "?kName@@3PBDB": "char const *kName",
    "??_7Str@@6B@": "const Str::`vftable'",
    "?Get@?$Map@VStr@@V?$Less@VStr@@@@@@MAEPAV1@AAV?$Vec@M$02@@@Z":
        "protected: virtual class Map<class Str, class Less<class Str>> *__thiscall "
        "Map<class Str, class Less<class Str>>::Get(class Vec<float, 3> &)",
}

# our symbol, the names of what the original has there, its address, the same?
NAMES: list[tuple[str, set[str], int, bool]] = [
    ("?Same@Str@@QBE_NABV1@@Z", {"?Same@Str@@QBE_NABV1@@Z"}, 0x1000, True),
    ("?Same@Str@@QBE_NABV1@@Z", {"?Same@Str@@QBE_NPBD@Z"}, 0x1000, False),
    ("?Same@Str@@QBE_NABV1@@Z", {"Str::Same"}, 0x1000, True),
    ("?Len@Str@@QBEKXZ", {"?Len@Str@@QBEKXZ", "?Size@Map@@QBEKXZ"}, 0x1000, True),     # folded
    ("__imp_?Same@Str@@QBE_NPBD@Z", {fcompare.imported("?Same@Str@@QBE_NPBD@Z")}, 0x1000, True),
    ("__imp_?Same@Str@@QBE_NPBD@Z", {fcompare.imported("?Same@Str@@QBE_NABV1@@Z")}, 0x1000, False),
    ("__imp_?Same@Str@@QBE_NPBD@Z", {"?Same@Str@@QBE_NPBD@Z"}, 0x1000, False),    # the slot isn't the function
    ("__imp__GetTickCount@0", {fcompare.imported("GetTickCount")}, 0x1000, True),
    ("__imp___controlfp", {fcompare.imported("_controlfp")}, 0x1000, True),
    ("__imp__Close@4", {fcompare.imported("_Close@4")}, 0x1000, True),
    ("_malloc", {"_malloc"}, 0x1000, True),
    ("??_7Str@@6B@", {"Str::vftable"}, 0x1000, True),
    ("?FUN_00001000@Str@@QAEXXZ", {"?Same@Str@@QBE_NPBD@Z"}, 0x1000, True),
    ("?FUN_00001000@Str@@QAEXXZ", {"?Same@Str@@QBE_NPBD@Z"}, 0x2000, False),
    ("_empty", {"?f@A@@QAEXXZ", "empty"}, 0x10001000, True),       # C code folded with an export
    ("?f@A@@QAEXH@Z", {"?f@A@@QAEXXZ", "A::f"}, 0x10001000, False),   # the wrong overload
]


def overloads() -> bytes:
    """A COFF object with both Str::Same in .text, one of them calling an import."""
    names = ["?Same@Str@@QBE_NABV1@@Z", "?Same@Str@@QBE_NPBD@Z", "__imp_?Len@Str@@QBEKXZ"]
    code = b"\xb0\x01\xc2\x04\x00" + b"\xff\x15\0\0\0\0\xc2\x04\x00"
    reloc = struct.pack("<IIH", 7, 2, 6)
    raw = 20 + 40
    head = struct.pack("<HHIIIHH", 0x14C, 1, 0, raw + len(code) + len(reloc), 3, 0, 0)
    sec = struct.pack("<8sIIIIIIHHI", b".text", 0, 0, len(code), raw, raw + len(code), 0, 1, 0, 0x60000020)
    strings, syms = b"", b""
    for n, (value, secno) in zip(names, [(0, 1), (5, 1), (0, 0)]):
        syms += struct.pack("<IIIhHBB", 0, 4 + len(strings), value, secno, 0x20, 2, 0)
        strings += n.encode() + b"\0"
    return head + sec + code + reloc + syms + struct.pack("<I", 4 + len(strings)) + strings


def main() -> int:
    bad = 0

    def check(what: str, got: object, want: object) -> None:
        nonlocal bad
        if got != want:
            print(f"test_names: {what}: {got!r}, not {want!r}", file=sys.stderr)
            bad += 1

    for n, want in DECLARATIONS.items():
        check(n, demangle.declaration(demangle.demangle(n)), want)
    for broken in ("?Same@Str@@QBE_N", "?Same@Str@@QBE_NABV9@@Z", "Same", "?Same@Str@@QBE_NPBD@Zx"):
        try:
            check(broken, str(demangle.demangle(broken)), "an error")
        except demangle.Error:
            pass
    for ours, names, addr, want in NAMES:
        check(f"{ours} against {names}", fcompare.same(fcompare.key(ours), names, addr), want)
    with tempfile.NamedTemporaryFile(suffix=".o") as f:
        f.write(overloads())
        f.flush()
        obj = fcompare.Coff(f.name)
        check("the object's functions", [(x.name, x.start, x.end) for x in obj.functions()],
              [("?Same@Str@@QBE_NABV1@@Z", 0, 5), ("?Same@Str@@QBE_NPBD@Z", 5, 14)])
        check("the import's relocation", fcompare.key(obj.symbols[obj.sections[0].relocs[7][0]].name), "_imp_?Len@Str@@QBEKXZ")
    print("names: ok" if not bad else f"names: {bad} wrong")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
