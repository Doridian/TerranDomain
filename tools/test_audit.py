#!/usr/bin/env python3
"""The self-test of tools/audit.py (make audit-check): no game files, a module and objects made here."""
from __future__ import annotations

import difflib
import os
import struct
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import audit  # noqa: E402
import fcompare  # noqa: E402
import modules  # noqa: E402

ONE = b"\xb8\1\0\0\0\xc3"                       # mov eax, 1; ret
TWO = b"\xb8\2\0\0\0\xc3"
LONG = b"\x8b\x44\x24\4\x03\x44\x24\x08\x0f\xaf\x44\x24\x0c\xc2\x0c\0"     # (a + b) * c
CALL = b"\xe8\0\0\0\0\xc3"
HELPER = "?Get@Helper@@QAEHXZ"


class Original(fcompare.Exe):
    """0x401000 calls 0x401100, which returns 1; 0x401200 returns 2 and 0x401300 computes.
    0x401400 has the type descriptor at 0x401500."""

    def __init__(self) -> None:
        call = b"\xe8" + struct.pack("<i", 0x100 - 5) + b"\xc3"
        self.code = {0x401000: call, 0x401100: ONE, 0x401200: TWO, 0x401300: LONG,
                     0x401400: b"\x68" + struct.pack("<I", 0x401500) + b"\xc3", 0x401500: b"\0" * 8 + b".?AVUnit@@\0"}
        self.sizes = {a: len(c) for a, c in self.code.items()}
        self._starts = []
        self.names = {a: f"FUN_{a:08x}" for a in self.sizes}
        self.exact = {}
        self.folded = {"Other::Same": "Str::Same", "?Same@Third@@QAEHH@Z": "Str::Same"}
        self.given = {}
        self.exported = {}
        self.addresses = {}
        self.functions = {"Str::Same": 0x401200}
        self.overrides = fcompare.overrides.Overrides(Path("none"), self.read)

    def read(self, addr: int, size: int) -> bytes:
        start = max((a for a in self.code if a <= addr), default=addr)
        return self.code.get(start, b"")[addr - start:addr - start + size].ljust(size, b"\0")


def coff(functions: list[tuple[str, bytes, str, bool]], at_byte: int = 1) -> bytes:
    """An object with a section for each function: name, code, what a call at its start is to (or the address
    at at_byte is of), is it inline?"""
    names = [f[0] for f in functions]
    names += sorted({f[2] for f in functions} - {*names, ""})
    strings = syms = body = b""
    heads = b""
    raw = 20 + 40 * len(functions)
    for i, (_, code, _, inline) in enumerate(functions):        # the sections' symbols, for the selection of inline ones
        syms += struct.pack("<8sIhHBB", b".text", 0, i + 1, 0, 3, 1)
        syms += struct.pack("<IHHIHB3x", len(code), 0, 0, 0, 0, 2 if inline else 0)
    for i, name in enumerate(names):
        syms += struct.pack("<IIIhHBB", 0, 4 + len(strings), 0, i + 1 if i < len(functions) else 0, 0x20, 2, 0)
        strings += name.encode() + b"\0"
    for _, code, callee, _ in functions:
        relocs = struct.pack("<IIH", at_byte, 2 * len(functions) + names.index(callee), 20) if callee else b""
        at = raw + len(body)
        heads += struct.pack("<8sIIIIIIHHI", b".text", 0, 0, len(code), at, at + len(code), 0, len(relocs) // 10, 0, 0x60000020)
        body += code + relocs
    head = struct.pack("<HHIIIHH", 0x14C, len(functions), 0, raw + len(body), 3 * len(functions) + len(names) - len(functions), 0, 0)
    return head + heads + body + syms + struct.pack("<I", 4 + len(strings)) + strings


def main() -> int:
    bad = 0

    def check(what: str, got: object, want: object) -> None:
        nonlocal bad
        if got != want:
            print(f"test_audit: {what}: {got!r}, not {want!r}", file=sys.stderr)
            bad += 1

    original = Original()
    setattr(audit, "exe", lambda: original)
    setattr(audit, "Pool", ThreadPoolExecutor)       # the other processes would look for the game

    with tempfile.TemporaryDirectory() as d:
        n = 0

        def run(*functions: tuple[str, bytes, str, bool], caller: str = "match") -> audit.Audit:
            nonlocal n
            n += 1
            path = Path(d) / f"{n}.obj"
            path.write_bytes(coff([("_caller", CALL, functions[0][0], False), *functions]))
            obj = fcompare.Coff(path)
            placed = {f: (0x401000, caller) for f in obj.functions() if f.name == "_caller"}
            audit.save(path, audit.facts(obj, path, placed, {}))
            found.append(audit.Audit(modules.current(), [path], 1))
            findings.append([(f.name, f.address) for f in found[-1].run()])
            return found[-1]

        found: list[audit.Audit] = []
        findings: list[list[tuple[str, int]]] = []
        run((HELPER, ONE, "", True))
        check("a helper that is the original's", findings[-1], [])
        run((HELPER, TWO, "", True))
        check("one that returns something else", findings[-1], [(HELPER, 0x401100)])
        run((HELPER, ONE, "", True), caller="90%")
        check("an equivalent's", findings[-1], [])
        run((HELPER, LONG, "", True), caller="90%")
        check("one that the original has inline", findings[-1], [(HELPER, audit.NOWHERE)])
        a = run((HELPER, ONE, "", True), ("?Own@@YAHXZ", TWO, "", False), ("?Inline@@YAHXZ", TWO, "", True))
        check("one of our own that nobody calls", a.lost(), ["?Own@@YAHXZ"])
        name = "?FUN_00401200@?$List@H@@QAEHXZ"
        a = run((name, ONE, "", True))
        check("a template's member with another one's number", a.misplaced(), [(name, 0x401200, 0x401100)])

        table = Path(d) / "helpers.tsv"
        table.write_text("# a comment\n?Get@*@@QAEHXZ\twhy\n?Get@A@@QAEHXZ\twhy\n?Put@*\twhy\n")
        rows = audit.Table(audit.table(table))
        check("rows", [rows.find(n) is not None for n in ("?Get@B@@QAEHXZ", "?Get@A@@QAEHXZ", "?Set@B@@QAEHXZ")], [True, True, False])
        check("rows without use", [r.symbol for r in rows.unused], ["?Put@*"])
        # the last two: a row with an address, which would hide a whole function
        for wrong in ("?B@@YAHXZ\twhy\n?A@@YAHXZ\twhy\n", "?A@@YAHXZ\t \n", "?A@@YAHXZ\t-\twhy\n", "?A@@YAHXZ\t00401100\twhy\n"):
            table.write_text(wrong)
            try:
                check(repr(wrong), audit.table(table), "an error")
            except SystemExit:
                pass

    # a name that is folded into another: a plain one is for all overloads, a mangled one for itself
    check("folded", [original.place(s) for s in ("?Same@Other@@QAEHXZ", "?Same@Other@@QAEHH@Z", "?Same@Third@@QAEHH@Z",
                                                 "?Same@Third@@QAEHXZ")], [0x401200, 0x401200, 0x401200, None])
    # a switch: where its numbers lead is in the table alone (0 and 1 return 1 and 2, or the other way round)
    code = b"\x83\xf8\x01\x77\x0d\xff\x24\x85" + struct.pack("<I", 0x401018) + ONE + ONE.replace(b"\1", b"\2")
    ways = []
    for first, second in ((0xC, 0x12), (0x12, 0xC)):
        memory = code + struct.pack("<II", 0x401000 + first, 0x401000 + second)

        def read(at: int, n: int, memory: bytes = memory) -> bytes:
            return memory[at - 0x401000:at - 0x401000 + n]
        ways.append(fcompare.switches(code, 0x401000, lambda off, val, read=read:
                                      val if off >= 0 else struct.unpack("<I", read(val, 4))[0] - 0x401000, read))
    check("a switch's ways", ways, [[[0xC, 0x12]], [[0x12, 0xC]]])
    side = fcompare.disasm(code, 0x401000, lambda *_: None)
    at = fcompare.offsets(code)
    same = difflib.SequenceMatcher(None, [x for x, _ in side], [x for x, _ in side], autojunk=False)
    check("the same cases", fcompare.different_cases(side, side, at, at, ways[0], ways[0], same), [])
    check("other cases", fcompare.different_cases(side, side, at, at, ways[1], ways[0], same), [(1, 0, 0x12, 0xC), (1, 1, 0xC, 0x12)])
    # what unwritten.tsv says is another type's code: a call may go elsewhere, the numbers may not
    with tempfile.TemporaryDirectory() as d:
        path, rows = Path(d) / "one.obj", Path(d) / "unwritten.tsv"
        path.write_bytes(coff([("?Get@One@@QAEHXZ", ONE, "", False)]))
        rows.write_text("# text\n00401100\tlibrary\tX: another type's is the same code\n00401300\tpiece\tof a switch\n")
        check("rows that claim the same code", audit.claimed(rows), [0x401100])
        before = audit.exe
        setattr(audit, "exe", lambda: original)
        check("the same code as ours", audit.unlike([0x401100, 0x401200], [path]), [0x401200])
        setattr(audit, "exe", before)
    # a function that is only jumped to, counted as a part of the one that jumps, with another one in between
    for code, size in ((b"\x90\xeb\x0e", 3), (b"\x90\x90\x90", 0x20)):
        original.code.update({0x401600: code, 0x401603: b"\xc3", 0x401611: ONE})
        original.sizes.update({0x401600: 0x20, 0x401603: 1})
        check("a function's size before a tail", original.size(0x401600), size)
    # a dynamic_cast: only the names in the type descriptors tell the classes apart
    with tempfile.TemporaryDirectory() as d:
        push = b"\x68\0\0\0\0\xc3"
        verdicts = []
        for code, name in ((push, "Unit"), (push, "Dummy"), (b"\x90" + push, "Unit"), (b"\x90" + push, "Dummy")):
            path = Path(d) / "cast.obj"
            path.write_bytes(coff([("_caster", code, f"??_R0?AV{name}@@@8", False)], len(code) - 5))
            obj = fcompare.Coff(path)
            verdicts.append(fcompare.compare(obj, obj.functions()[0], original, 0x401400, True))
    check("casts", [v[0] for v in verdicts], ["match", "reloc", "80%", "casts"])
    check("a cast isn't only a name", fcompare.only_names(verdicts[1]), False)
    check("a cast that one side has inline twice", fcompare.different_types(["A", "B", "A", "B"], ["A", "B"], False), [])
    print("audit: ok" if not bad else f"audit: {bad} wrong")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
