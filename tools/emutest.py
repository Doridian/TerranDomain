#!/usr/bin/env python3
"""Our equivalents run against the original's functions in an emulator (make emutest).

  tools/emutest.py [ADDRESS...]   the inputs kept in tests/<module>/emulated/
                                  ($TD_MODULE), all or for these functions: both
                                  have to do the same with each
  --search SECONDS                looks for inputs instead: for that long, for each
                                  function (without addresses: each that equiv.tsv
                                  has as `read`), and says what differs. It begins with
                                  what tools/solve.py finds for each branch, and goes on from there
  --prove                         changes our machine code, one instruction at a
                                  time, and counts the changes that an input notices
  --keep                          with --search: keeps the inputs that notice them, and of
                                  those that were kept before what is still needed
  --tidy                          only writes the kept inputs anew: each in its file, and none
                                  of functions that aren't `emulated` in equiv.tsv
  -v                              what differs with the input, what lives, and
                                  which branches were never taken

docs/DECOMPILING.md, "In an emulator". No test has to be written: the function runs
on made-up memory, which has the same numbers for both, and what it calls answers at
random. Compared are the calls in their order with their arguments, all that is
written outside the stack up to each call, and the result.
"""
from __future__ import annotations

import argparse
import functools
import multiprocessing
import multiprocessing.connection
import os
import random
import re
import struct
import sys
import time
import zlib
from collections import Counter
from collections.abc import Callable, Iterable, Iterator, Sequence
from pathlib import Path
from typing import Any, NamedTuple

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import capstone  # noqa: E402
import demangle  # noqa: E402
import difftest  # noqa: E402
import fcompare  # noqa: E402
import hook  # noqa: E402
import match  # noqa: E402
import modules  # noqa: E402
from capstone import x86  # noqa: E402

try:
    import unicorn
    from unicorn import x86_const as ux
except ImportError:
    raise SystemExit("emutest: no unicorn in .env: make setup")

ROOT = Path(__file__).resolve().parent.parent
MOD = modules.current()

OURS = 0x20000000           # our code and data
SCRATCH = 0x1F000000        # stubs of the emulator's own
STACK = 0x18000000 if MOD.base == 0x10000000 else 0x10000000     # its lowest address: not where the DLLs are
STACK_SIZE = 0x40000
ENTRY = STACK + 0x30000     # where esp is when a function starts
HEAP = 0x30000000           # any pointer of the made-up world is in here
NEW = 0x50000000            # what operator new gives
ENGINE = 0x60000000         # lle, for the other modules
IMPORTS = 0x7E000000        # what isn't in the module: 0x100 for each name
END = 0x7D000000            # where a function returns to
M32 = 0xFFFFFFFF

REGS = {n: getattr(ux, f"UC_X86_REG_{n.upper()}") for n in
        ("eax", "ebx", "ecx", "edx", "esi", "edi", "ebp", "esp",
         "ax", "bx", "cx", "dx", "si", "di", "bp", "al", "bl", "cl", "dl", "ah", "bh", "ch", "dh")}
EAX, ECX, EDX, ESP, EIP = REGS["eax"], REGS["ecx"], REGS["edx"], REGS["esp"], ux.UC_X86_REG_EIP

# classes that functions are given by reference on the stack: as src/ says, and a few it can't
SIZES = {m[1]: int(m[2], 0) for d in ("ee", "lle") for h in sorted((ROOT / "src" / d).glob("*.h"))
         for m in re.finditer(r"ASSERT_SIZE\((\w+), (\w+)\)", h.read_text())}
SIZES |= {"U2DPoint<long>": 8, "U2DPoint<float>": 8, "U2DRectangle<long>": 16}
CONTAINERS = {"vector": 16, "map": 16, "multimap": 16, "set": 16, "multiset": 16, "tree": 16, "list": 12, "deque": 20, "basic_string": 16}
NATIVE = {
    "_ftol": "558bec83c4f49bd97dfe9b668b45fe80cc0c668945fcd96dfcdf7df4d96dfe8b45f48b55f8c9c3",
    "__ftol": "558bec83c4f49bd97dfe9b668b45fe80cc0c668945fcd96dfcdf7df4d96dfe8b45f48b55f8c9c3",      # the plug-ins'
    "_EH_prolog": "6aff5064a100000000508b44240c64892500000000896c240c8d6c240c50c3",
    "_CIsqrt": "d9fac3", "sqrt": "dd442404d9fac3", "_CIcos": "d9ffc3", "_CIsin": "d9fec3", "cos": "dd442404d9ffc3",
    "sin": "dd442404d9fec3", "fabs": "dd442404d9e1c3", "_CIfabs": "d9e1c3",
    "abs": "8b44240499 33c2 2bc2 c3".replace(" ", ""),
    # edi, esi kept; the loops as rep movsb, rep stosb
    "memcpy": "56578b7c240c8b7424108b4c2414fcf3a48b44240c5f5ec3",
    "memset": "578b7c24088a44240c8b4c2410fcf3aa8b4424085fc3",
    # small ones of lle's that are inline in some functions and imported in others: a colour's
    # assignment, a point of two numbers, and a rectangle of a point, a width and a height
    # (src/lle/GEColor.h, GE2DPoint.h, GERectangle.h)
    "??4GEColor@@QAEAAV0@ABV0@@Z": "8b442404 8b10 8911 8b5004 895104 8b5008 895108 8bc1 c20400".replace(" ", ""),
    "??0GE2DPoint@@QAE@MM@Z": "8b442404 8901 8b442408 894104 8bc1 c20800".replace(" ", ""),
    "??0GERectangle@@QAE@ABVGE2DPoint@@MM@Z": "8b442404 8b10 895104 8b5004 89510c d9442408 d9e8 dee9 d84104 d95908"
                                              "d944240c d9e8 dee9 d8410c d919 8bc1 c20c00".replace(" ", ""),
}
STOPS = {"_CxxThrowException", "_purecall", "exit", "abort"}


def f2i(v: float) -> int:
    return struct.unpack("<I", struct.pack("<f", v))[0]


class Stop(Exception):
    pass


class Site:
    """A call."""
    __slots__ = ("addr", "size", "target", "pops", "float_result", "mem", "reg", "byte_result")

    def __init__(self, addr: int, size: int) -> None:
        self.addr, self.size = addr, size
        self.target: int | None = None      # where it goes, if that's known
        self.pops: int | None = None
        self.float_result = False
        self.byte_result = False
        self.mem: tuple[int, int, int, int] | None = None       # base, index, scale, displacement
        self.reg = 0


class Body:
    """A function's code, decoded."""

    def is_leaf(self) -> bool:
        """It calls nothing, and doesn't end in a jump to something else either."""
        for i in self.ins:
            if i.mnemonic == "jmp":
                o = i.operands[0]
                if o.type != x86.X86_OP_IMM or not self.addr <= o.imm < self.end:
                    return False
        return not self.sites and bool(self.ins) and self.ins[-1].mnemonic in ("ret", "jmp")

    def reached(self, edges: Iterable[tuple[int, int]]) -> set[int]:
        """The instructions that a run gets to at most, by the ways it took."""
        out: set[int] = set()
        for a in (self.addr, *(to for _, to in edges)):
            while a not in out and (i := self.at.get(a)) is not None:
                out.add(a)
                if i.mnemonic == "jmp":
                    if i.operands[0].type != x86.X86_OP_IMM:        # a switch: anywhere
                        return set(self.at)
                    a = i.operands[0].imm & M32
                elif i.mnemonic == "ret" or i.mnemonic.startswith("j"):
                    break
                else:
                    a += i.size
        return out

    def rooms(self) -> list[int]:
        """Each push ecx at its start that stands for sub esp, 4: it makes room for a local."""
        out = []
        for i in self.ins:
            text = f"{i.mnemonic} {i.op_str}"
            if text == "push ecx":
                out.append(i.address)
            elif out or text not in ("push ebp", "mov ebp, esp") and not (
                    i.mnemonic in ("mov", "call") and i.op_str.startswith(("eax, 0x", "0x")) and i.address < self.addr + 10):
                break
        return out

    def __init__(self, world: World, addr: int, end: int) -> None:
        self.addr, self.end = addr, end
        code = world.read(addr, end - addr)
        self.ins = list(world.md.disasm(code, addr))
        self.at = {i.address: i for i in self.ins}
        self.sites: dict[int, Site] = {}
        self.compares: list[capstone.CsInsn] = []
        self.jumps: list[capstone.CsInsn] = []
        self.constants: set[int] = set()
        self.sums: set[int] = set()     # what a register was when a chain of sub and dec gets to 0: a switch's cases
        taken: dict[int, int] = {}
        self.globals: set[int] = set()
        self.memory: dict[int, tuple[int, bool]] = {}   # instruction: the base register, x87
        slots: dict[int, int] = {}
        for n, i in enumerate(self.ins):
            m = i.mnemonic
            ops = i.operands
            if m == "call":
                taken.clear()
            elif ops and ops[0].type == x86.X86_OP_REG and ops[0].reg not in (x86.X86_REG_ESP, x86.X86_REG_EBP):
                by = 1 if m == "dec" else ops[1].imm if len(ops) == 2 and ops[1].type == x86.X86_OP_IMM else None
                if m in ("sub", "dec", "cmp") and by is not None:
                    total = taken.get(ops[0].reg, 0) + by
                    self.sums.add(total & M32)
                    if m != "cmp":
                        taken[ops[0].reg] = total
                elif m not in ("cmp", "test", "push"):
                    taken.pop(ops[0].reg, None)
            for o in ops:
                if o.type == x86.X86_OP_MEM:
                    self.memory[i.address] = (o.mem.base, i.bytes[0] in range(0xD8, 0xE0))
                    d = o.mem.disp & M32
                    if world.is_data(d) and m != "call":
                        self.globals.add(d)
                elif o.type == x86.X86_OP_IMM and m in ("cmp", "sub", "add", "test"):
                    self.constants.add(o.imm & M32)
            if m == "call":
                s = Site(i.address, i.size)
                o = ops[0]
                if o.type == x86.X86_OP_IMM:
                    s.target = world.through(o.imm & M32)
                elif o.type == x86.X86_OP_MEM:
                    s.mem = (o.mem.base, o.mem.index, o.mem.scale, o.mem.disp)
                    if not o.mem.base and not o.mem.index:
                        s.target = world.imported_at(o.mem.disp & M32)
                else:
                    s.reg = o.reg
                    s.target = slots.get(o.reg)
                self.sites[i.address] = s
                for after in self.ins[n + 1:n + 9]:
                    k, b = after.mnemonic, after.bytes
                    if k in ("call", "ret") or k.startswith("j"):
                        break
                    if 0xD8 <= b[0] <= 0xDF:
                        # what puts something on the FPU's stack before it takes: no result there
                        pushes = k in ("fld", "fild", "fldz", "fld1") and not (after.operands and after.operands[0].type == x86.X86_OP_REG)
                        s.float_result = not pushes and k not in ("fnstcw", "fldcw", "fnstsw", "fnclex")
                        break
                if n + 1 < len(self.ins) and self.ins[n + 1].op_str.startswith("al"):
                    s.byte_result = True
            elif m == "mov" and len(ops) == 2 and ops[0].type == x86.X86_OP_REG:
                slots.pop(ops[0].reg, None)
                if ops[1].type == x86.X86_OP_MEM and not ops[1].mem.base and not ops[1].mem.index:
                    t = world.imported_at(ops[1].mem.disp & M32)
                    if t is not None:
                        slots[ops[0].reg] = t
            elif m in ("cmp", "test") or m.startswith(("fcom", "fucom", "ficom", "ftst")):
                self.compares.append(i)
            elif m.startswith("j") and m != "jmp":
                self.jumps.append(i)
        self.solve(world)

    def solve(self, world: World) -> None:
        """How much each indirect call takes off the stack: what makes the stack's
        height the same wherever two ways meet and at the end."""
        sys.setrecursionlimit(20000)
        ins = self.ins
        unknown: dict[int, int] = {}
        limit = [200000]

        def height(i: capstone.CsInsn, h: int) -> int:
            m = i.mnemonic
            if m == "push":
                return h + 4
            if m == "pop":
                return h - 4
            if m in ("sub", "add") and i.op_str.startswith("esp, ") and i.operands[1].type == x86.X86_OP_IMM:
                return h + (i.operands[1].imm if m == "sub" else -i.operands[1].imm)
            return h

        slots: dict[str, int] = {}      # what calls by a slot of a virtual table took so far

        def scan(n: int, h: int | None, at: dict[int, int], before: int | None = None) -> bool:
            fresh = 0           # what was pushed since the last call or jump: this call's arguments, most likely
            limit[0] -= 1
            if limit[0] < 0:
                return False
            at = dict(at)
            while n < len(ins):
                i = ins[n]
                known = at.get(i.address)
                if h is None:
                    if known is None:       # only reached from further down: as before the jump, or between statements
                        return any(scan(n, x, at) for x in dict.fromkeys((before, self.floor)) if x is not None)
                    h = known
                elif known is not None and known != h:
                    return False
                at[i.address] = h
                m = i.mnemonic
                if m == "leave":
                    h = 0
                elif m == "call":
                    s = self.sites[i.address]
                    pops = world.pops(s.target) if s.target is not None else None
                    if pops is None:
                        room = h - self.floor
                        # a call by the same slot takes as much, most likely: arguments pushed before a jump aren't fresh
                        slot = i.op_str.partition("+")[2]
                        same = [slots[slot]] if slots.get(slot, room + 4) <= room else []
                        for take in dict.fromkeys((*same, min(fresh, max(room, 0)), *range(max(room, 0), -1, -4))):
                            unknown[i.address] = take
                            if slot:
                                slots[slot] = take
                            if scan(n + 1, h - take, at):
                                return True
                        return False
                    h -= pops
                    if h < self.floor and self.floor:
                        return False
                elif m == "ret":
                    if h != 0:
                        return False
                    before = h = None
                elif m.startswith("j"):
                    o = i.operands[0]
                    if o.type == x86.X86_OP_IMM:
                        t = o.imm & M32
                        if at.get(t, h) != h:
                            return False
                        if self.addr <= t < self.end:
                            at[t] = h
                    if m == "jmp":
                        before, h = h, None
                else:
                    fresh = max(fresh + height(i, h) - h, 0)
                    h = height(i, h)
                    if h < 0:
                        return False
                if m == "call" or m.startswith("j"):
                    fresh = 0
                n += 1
            return True

        # the lowest the stack is between statements: after the last push of ebx, esi, edi
        self.floor = 0
        h = 0
        floors = [0]
        for i in ins[:40]:
            if i.mnemonic in ("call", "ret") and not (i.mnemonic == "call" and world.name(self.sites[i.address].target) == "_EH_prolog"):
                break
            if i.mnemonic.startswith("j"):
                break
            h = height(i, h)
            if i.mnemonic == "push" and i.op_str in ("ebx", "esi", "edi", "ebp") or i.mnemonic == "sub" and i.op_str.startswith("esp"):
                floors.append(h)
        for f in sorted(set(floors), reverse=True):
            self.floor = f
            unknown.clear()
            slots.clear()
            limit[0] = 20000
            if scan(0, 0, {}):
                break
        else:
            self.floor = 0
            unknown.clear()
            if self.sites and any(s.target is None for s in self.sites.values()):
                world.notes.append(f"{self.addr:08x}: the stack doesn't come out even")
        for a, s in self.sites.items():
            s.pops = world.pops(s.target) if s.target is not None else None
            if s.pops is None:
                s.pops = unknown.get(a, 0)


class Callee:
    """What is known of a function that is called."""

    def __init__(self, name: str) -> None:
        self.name = name
        self.func: demangle.Func | None = None
        self.has_this = False
        self.cls = ""
        self.special = ""
        if name.startswith("?"):
            try:
                s = demangle.demangle(name)
                if s.kind == "function":
                    self.func = s.func
                    self.has_this = s.has_this
                    self.cls = s.cls.spell(tags=False) if s.cls else ""
                    self.special = s.name.last.special
            except (demangle.Error, AssertionError, AttributeError):
                pass


def tag_name(t: demangle.Type) -> str:
    return t.name.spell(tags=False).replace("> >", ">>") if isinstance(t, demangle.Tag) else ""


def element(t: demangle.Type | None) -> int:
    """The size of what a std::vector holds; 0 if it isn't one, or that isn't known."""
    if not isinstance(t, demangle.Tag) or t.name.last.text != "vector" or not t.name.last.args:
        return 0
    of = t.name.last.args[0]
    return width(of) if isinstance(of, demangle.Type) else 0


def width(t: demangle.Type) -> int:
    if isinstance(t, demangle.Prim):
        return {"bool": 1, "char": 1, "signed char": 1, "unsigned char": 1, "short": 2, "unsigned short": 2,
                "double": 8, "long double": 8, "__int64": 8, "unsigned __int64": 8}.get(t.name, 4)
    if isinstance(t, demangle.Tag):
        if t.key == "enum" or t.name.last.text == "vector_iterator":
            return 4
        return 16 if element(t) else SIZES.get(tag_name(t), 0)
    return 4


class World:
    """The original's image and our functions in one address space."""

    def __init__(self) -> None:
        self.md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
        self.md.detail = True
        objs = [match.object_path(MOD, cpp) for cpp in MOD.sources]
        self.module = hook.Module(MOD, objs)
        self.exe = fcompare.Exe()
        self.coffs = [fcompare.Coff(p) for p in objs]
        self.scopes = [hook.static_scope(p) for p in objs]
        # what our sources declare of the functions of Windows: _SetBkMode@8
        self.stdcall = {m[1]: int(m[2]) for o in self.coffs for s in o.symbols.values()
                        if (m := re.fullmatch(r"(?:__imp_)?_(\w+)@(\d+)", s.name))}
        self.defined: dict[str, tuple[int, int, int]] = {}
        for k, o in enumerate(self.coffs):
            for i, s in o.symbols.items():
                if s.cls == 2 and s.sec > 0:
                    self.defined.setdefault(s.name, (k, s.sec, i))
        self.uc = unicorn.Uc(unicorn.UC_ARCH_X86, unicorn.UC_MODE_32)
        self.notes: list[str] = []
        self.fake: dict[str, int] = {}
        self.fake_names: dict[int, str] = {}
        self.mangled: dict[int, str] = {}
        self.dlls: dict[str | None, tuple[Any, dict[str, int]]] = {}
        self.folded: dict[int, int] = {}        # where lle has a function: its address here
        self.engine: dict[int, int] = {}        # lle's functions as they are mapped here, and their sizes
        self.engine_code = (0, 0)
        self.engine_names: dict[int, str] = {}
        self.engine_image = bytearray()
        if MOD.name != "lle":
            self.map_engine()
        self.load_original()
        if MOD.name != "lle":
            self.link_engine()
        self.uc.mem_map(OURS, 0x1000000)
        self.uc.mem_map(SCRATCH, 0x10000)
        self.uc.mem_map(STACK, STACK_SIZE)
        self.uc.mem_map(0, 0x1000)                          # fs:[0]
        self.next = OURS
        self.loaded: dict[tuple[int, int], int] = {}
        self.our_functions: dict[int, tuple[int, str]] = {}      # address: end, name
        self.natives: dict[str, int] = {}
        self.private: set[int] = set()          # variables of ours whose place in the original nobody knows
        self.uses: dict[int, list[int]] = {}    # where our code has their addresses
        at = SCRATCH + 0x100
        for n, code in NATIVE.items():
            self.uc.mem_write(at, bytes.fromhex(code))
            self.natives[n] = at
            at += 0x80
        # fld qword [SCRATCH]; jmp [SCRATCH + 8]
        self.uc.mem_write(SCRATCH + 0x40, b"\xdd\x05" + struct.pack("<I", SCRATCH) + b"\xff\x25" + struct.pack("<I", SCRATCH + 8))
        self.push_float = SCRATCH + 0x40
        for f in self.module.facts["functions"]:
            self.mangled.setdefault(f["address"], f["symbol"].split("|")[-1])
        for n, a in self.module.facts["exports"].items():
            self.mangled.setdefault(a, n)
        for n, a in self.module.facts["names"].items():
            if n.startswith("?"):
                self.mangled.setdefault(a, n)
        self.popped: dict[int, int | None] = {}
        self.ours_as_loaded = b""
        self.bodies: dict[int, Body] = {}
        self.callees: dict[str, Callee] = {}

    def load_original(self) -> None:
        pe = self.exe.pe
        base = MOD.base
        size = (MOD.end - base + 0xFFF) & ~0xFFF
        self.uc.mem_map(base, size)
        image = bytearray(size)
        self.data: list[tuple[int, int]] = []
        self.text = (0, 0)
        sections: Any = pe.sections
        for s in sections:
            d = s.get_data()[:s.Misc_VirtualSize]
            image[s.VirtualAddress:s.VirtualAddress + len(d)] = d
            lo = base + s.VirtualAddress
            if s.Name.startswith(b".data"):
                self.data.append((lo, lo + s.Misc_VirtualSize))
            if s.Name.startswith(b".text"):
                self.text = (lo, lo + s.Misc_VirtualSize)
        self.slots: dict[int, str] = {}
        for n, slot in self.module.facts["imports"].items():
            struct.pack_into("<I", image, slot - base, self.import_address(n))
            self.slots[slot] = n
        self.image = bytes(image)
        self.uc.mem_write(base, self.image)

    def map_engine(self) -> None:
        """The engine's DLL: a function that is inline on one side only and called there on the other is stepped into."""
        pe, _ = self.exports_of(None)
        lle = modules.load()["lle"]
        size = (lle.end - lle.base + 0xFFF) & ~0xFFF
        image = bytearray(size)
        for s in pe.sections:
            d = s.get_data()[:s.Misc_VirtualSize]
            image[s.VirtualAddress:s.VirtualAddress + len(d)] = d
            if s.Name.startswith(b".text"):
                self.engine_code = ENGINE + s.VirtualAddress, ENGINE + s.VirtualAddress + s.Misc_VirtualSize
        table = lle.map / "functions.tsv"
        for line in table.read_text().splitlines()[1:] if table.exists() else []:
            c = line.split("\t")
            self.engine[int(c[0], 16) - lle.base + ENGINE] = int(c[1])
        self.engine_image = image

    def link_engine(self) -> None:
        """Its addresses, and what it imports. A variable that the module imports as well is the same one."""
        pe, exports = self.exports_of(None)
        image, base = self.engine_image, modules.load()["lle"].base
        shared = {exports[n] + base: a for n, a in self.fake.items() if n in exports and a >= IMPORTS}
        d = pe.OPTIONAL_HEADER.DATA_DIRECTORY[5]
        at, end = d.VirtualAddress, d.VirtualAddress + d.Size
        while at < end:
            page, size = struct.unpack_from("<II", image, at)
            if not size:
                break
            for (e,) in struct.iter_unpack("<H", image[at + 8:at + size]):
                if e >> 12 == 3:
                    v = struct.unpack_from("<I", image, page + (e & 0xFFF))[0]
                    struct.pack_into("<I", image, page + (e & 0xFFF), shared.get(v, v - base + ENGINE))
            at += size
        import pefile
        pe.parse_data_directories(directories=[pefile.DIRECTORY_ENTRY["IMAGE_DIRECTORY_ENTRY_IMPORT"]])
        for dll in pe.DIRECTORY_ENTRY_IMPORT:
            for i in dll.imports:
                name = i.name.decode() if i.name else f"{dll.dll.decode()}#{i.ordinal}"
                slot = i.address - pe.OPTIONAL_HEADER.ImageBase
                struct.pack_into("<I", image, slot, self.import_address(name))
                self.slots[ENGINE + slot] = name
        self.uc.mem_map(ENGINE, len(image))
        self.uc.mem_write(ENGINE, bytes(image))

    def in_engine(self, a: int) -> bool:
        return self.engine_code[0] <= a < self.engine_code[1]

    def size(self, a: int) -> int | None:
        """A function's, of the module or of the engine."""
        return self.engine.get(a) if self.in_engine(a) else self.exe.size(a)

    def import_address(self, name: str) -> int:
        if name not in self.fake:
            # functions of lle's with the same code are one there: the linker folded them
            exports = self.exports_of(None)[1] if name.startswith("?") and MOD.name != "lle" else {}
            a = IMPORTS + 0x100 * len(self.fake)
            if name in exports and self.in_engine(ENGINE + exports[name]):
                a = ENGINE + exports[name]
            self.fake[name] = a = self.folded.setdefault(exports[name], a) if name in exports else a
            if a not in self.fake_names or name in NATIVE:
                self.fake_names[a] = name
        return self.fake[name]

    def exports_of(self, dll: str | None) -> tuple[Any, dict[str, int]]:
        """A DLL (None: lle) and where its exports are."""
        if dll not in self.dlls:
            import pefile
            path = MOD.path.parent / dll if dll else modules.load()["lle"].path
            pe: Any = pefile.PE(str(path), fast_load=True)
            pe.parse_data_directories(directories=[pefile.DIRECTORY_ENTRY["IMAGE_DIRECTORY_ENTRY_EXPORT"]])
            self.dlls[dll] = pe, {e.name.decode(): e.address for e in pe.DIRECTORY_ENTRY_EXPORT.symbols if e.name}
        return self.dlls[dll]

    def is_data(self, a: int) -> bool:
        return any(lo <= a < hi for lo, hi in self.data) and a not in self.slots

    def inside(self, a: int) -> bool:
        return MOD.base <= a < MOD.end

    def read(self, a: int, n: int) -> bytes:
        if self.inside(a):
            return self.image[a - MOD.base:a - MOD.base + n]
        return bytes(self.uc.mem_read(a, n))

    def imported_at(self, slot: int) -> int | None:
        n = self.slots.get(slot)
        return self.import_address(n) if n is not None else None

    def through(self, a: int) -> int:
        """Behind a jmp [slot] or a jmp."""
        for _ in range(4):
            b = self.read(a, 6) if self.inside(a) or OURS <= a < self.next or self.in_engine(a) else b""
            if b[:2] == b"\xff\x25":
                t = self.imported_at(struct.unpack("<I", b[2:])[0])
                if t is None:
                    return a
                a = t
            else:
                return a
        return a

    def name(self, a: int | None) -> str:
        if a is None:
            return "?"
        if a in self.fake_names:
            return self.fake_names[a]
        if a in self.our_functions:
            return self.our_functions[a][1]
        if self.in_engine(a):
            if not self.engine_names:
                for n, rva in self.exports_of(None)[1].items():
                    self.engine_names.setdefault(ENGINE + rva, n)
            return self.engine_names.get(a) or f"lle:{a - ENGINE + modules.load()['lle'].base:08x}"
        return self.mangled.get(a) or self.exe.names.get(a) or f"{a:08x}"

    def pops(self, a: int) -> int | None:
        """What a function takes off the stack itself."""
        if a not in self.popped:
            self.popped[a] = self.find_pops(a)
        return self.popped[a]

    def find_pops(self, a: int) -> int | None:
        if a in self.fake_names:
            n = self.fake_names[a]
            if n in NATIVE:
                code = NATIVE[n]
                return int(code[-4:-2], 16) if code[-6:-4] == "c2" else 0
            for dll in ("sxlrt233.dll", None):
                pe, exports = self.exports_of(dll)
                if n in exports:
                    rva = exports[n]
                    return self.first_ret(lambda at, k: pe.get_data(at, k), rva)
            m = re.search(r"@(\d+)$", n)
            return int(m[1]) if m else self.declared_pops(n)
        if a in self.our_functions:
            return self.first_ret(self.read, a, self.our_functions[a][0] - a)
        if not self.inside(a) and not self.in_engine(a):
            return None             # what looked like a call, in a table for example
        size = self.size(a) or 0x4000
        return self.first_ret(self.read, a, size)

    WINDOWS = {"timeGetTime": 0, "Sleep": 4, "PostQuitMessage": 4, "EnterCriticalSection": 4, "LeaveCriticalSection": 4,
               "GetTickCount": 0, "GetCurrentThreadId": 0, "SetCursorPos": 8, "GetCursorPos": 4, "ShowCursor": 4}

    def declared_pops(self, n: str) -> int:
        if n in self.stdcall:
            return self.stdcall[n]
        if n in self.WINDOWS:
            return self.WINDOWS[n]
        c = Callee(n)
        if c.func is None or c.func.cc == "__cdecl":
            return 0
        return sum(max(width(p), 4) for p in c.func.params)

    def first_ret(self, read, a: int, size: int = 0x4000) -> int | None:
        for _ in range(3):
            code = read(a, 6)
            if code[:1] == b"\xe9":
                a = (a + 5 + struct.unpack("<i", code[1:5])[0]) & M32
            else:
                break
        last = None
        for i in self.md.disasm(read(a, size), a):
            if i.mnemonic == "ret":
                return i.operands[0].imm if i.operands else 0
            last = i
        if last is not None and last.mnemonic == "jmp" and last.operands[0].type == x86.X86_OP_IMM:
            return self.pops(self.through(last.operands[0].imm & M32))
        return 0

    # --- ours

    def resolve(self, k: int, i: int, relative: bool) -> int:
        """Where a symbol of an object of ours is: the original's, if it has it."""
        o = self.coffs[k]
        s = o.symbols[i]
        mod = self.module
        if s.cls in (2, 3, 105):
            at = mod.place(s.name)
            if at is None:
                at = mod.learned((self.scopes[k] if s.cls == 3 else "") + s.name)
            if at is not None:
                if s.name.startswith("?") and self.inside(at):
                    self.mangled.setdefault(at, s.name)
                return at
        if s.name in self.defined and s.cls != 3:
            k2, sec, i2 = self.defined[s.name]
            return self.load(k2, sec) + self.coffs[k2].symbols[i2].value
        if s.sec > 0:
            a = self.load(k, s.sec) + s.value
            if o.sections[s.sec - 1].name.startswith((".data", ".bss")) and not s.name.startswith(("??_C@", "$SG")):
                self.private.add(a)
            return a
        slot = mod.slot(s.name)
        if s.name.startswith("__imp_"):
            if slot is not None:
                return slot
            a = self.next
            self.next += 16
            self.uc.mem_write(a, struct.pack("<I", self.import_address(s.name[6:])))
            self.slots[a] = s.name[6:]
            return a
        if slot is not None and s.name.startswith("_"):
            return self.import_address(self.slots[slot])
        n = s.name
        if n.startswith("??_E") and "??_G" + n[4:] in self.defined:
            k2, sec, i2 = self.defined["??_G" + n[4:]]
            return self.load(k2, sec) + self.coffs[k2].symbols[i2].value
        plain = n[1:] if n.startswith("_") else n
        if plain not in NATIVE and plain not in STOPS and not n.startswith(("??2@", "??3@")):
            self.notes.append(f"nobody has {fcompare.plain(n)} ({n})")
        return self.import_address(plain)

    def load(self, k: int, sec: int) -> int:
        """A section of an object of ours, with all it needs."""
        if (k, sec) in self.loaded:
            return self.loaded[k, sec]
        o = self.coffs[k]
        s = o.sections[sec - 1]
        a = self.next
        self.next += (len(s.data) + 0x1F) & ~0xF
        self.loaded[k, sec] = a
        data = bytearray(s.data)
        if s.code:
            for f in o.functions():
                if f.sec == sec:
                    self.our_functions[a + f.start] = a + f.end, f.name
        for off, (i, typ) in s.relocs.items():
            t = self.resolve(k, i, typ == 0x14)
            if typ == 6:
                t += struct.unpack_from("<I", data, off)[0]
            elif typ == 0x14:
                t += struct.unpack_from("<i", data, off)[0] - (a + off + 4)
            else:
                continue
            struct.pack_into("<I", data, off, t & M32)
            if s.code and t in self.private:
                self.uses.setdefault(t, []).append(a + off)
        self.uc.mem_write(a, bytes(data))
        return a

    def matches(self, address: int) -> bool:
        return {f["verdict"] for f in self.module.facts["functions"] if f["address"] == address} == {"match"}

    def ours(self, address: int) -> tuple[int, str]:
        for f in self.module.facts["functions"]:
            if f["address"] == address and f["verdict"] != "match":
                name = f["symbol"].split("|")[-1]
                if name in self.defined:
                    k, sec, i = self.defined[name]
                else:
                    k = next(k for k, s in enumerate(self.scopes) if f["symbol"].startswith(s))
                    i, sym = next((i, s) for i, s in self.coffs[k].symbols.items() if s.name == name and s.sec > 0)
                    sec = sym.sec
                return self.load(k, sec) + self.coffs[k].symbols[i].value, name
        raise SystemExit(f"emutest: {address:08x}: src/{MOD.name} has no equivalent of it")

    def body(self, a: int) -> Body:
        if a not in self.bodies:
            if a in self.our_functions:
                end = self.our_functions[a][0]
            else:
                end = a + (self.size(a) or 0)
            self.bodies[a] = Body(self, a, end)
        return self.bodies[a]


class Result:
    def __init__(self) -> None:
        self.lost = False
        self.events: list[Event] = []
        self.writes: dict[int, int] = {}
        self.how = ""
        self.value: object = None
        self.edges: set[tuple[int, int]] = set()        # a conditional jump and where it went
        self.order: list[tuple[int, int]] = []
        self.ways: set[tuple] = set()                   # each with the two before it
        self.start: dict[int, int] = {}
        self.trace: list[tuple] = []        # reads and compares, in order


class Event:
    __slots__ = ("callee", "key", "this", "args", "writes", "site")

    def __init__(self, callee: Callee, key: object, site: int) -> None:
        self.callee, self.key, self.site = callee, key, site
        self.this: tuple | None = None
        self.args: list[tuple] = []
        self.writes: dict[int, int] = {}


class Pair:
    """A function of the original's and ours of it."""

    def __init__(self, world: World, address: int, deep: bool = False) -> None:
        self.w = world
        self.address = address
        world.notes = []
        self.entry, self.name = world.ours(address)
        world.ours_as_loaded = b""
        self.callee = Callee(self.name)
        # whether to go into all of the engine's small functions, not only where one side does: a container's
        # member copies its elements: a point by its constructor or its assignment, which are one function
        # in the engine, and which copy is inline isn't the same in ours
        self.deep = deep or self.callee.cls.startswith(("std::", "vector<"))
        self.low: set[str] = set()      # what to look at: whether that argument is a bool
        self.low_only = False
        self.pair_variables()
        self.floats = {f2i(x) for x in (0.0, 1.0, -1.0, 0.5, 2.0, 10.0, 0.001, 100.0, 3.1415927)}
        self.plan()
        world.ours_as_loaded = bytes(world.uc.mem_read(OURS, (world.next - OURS + 0xFFF) & ~0xFFF))
        self.hooks: list[int] = []
        self.install()

    def pair_variables(self) -> None:
        """A function's own static variables: ours are the original's in the order they come up."""
        w = self.w

        def used(start: int, end: int) -> list[int]:
            out: list[int] = []
            for i in w.md.disasm(w.read(start, end - start), start):
                for o in i.operands:
                    a = (o.mem.disp if o.type == x86.X86_OP_MEM else o.imm if o.type == x86.X86_OP_IMM else 0) & M32
                    if (w.is_data(a) or a in w.private) and a not in out:
                        out.append(a)
            return out

        ours = used(self.entry, w.our_functions[self.entry][0])
        theirs = [a for a in used(self.address, self.address + (w.exe.size(self.address) or 0)) if a not in ours]
        own = [a for a in ours if a in w.private]
        if len(own) != len(theirs):

            def ways(a: int, start: int, end: int) -> list[str]:
                return [i.mnemonic for i in w.md.disasm(w.read(start, end - start), start)
                        if any(a in (o.mem.disp & M32 if o.type == x86.X86_OP_MEM else 0,
                                     o.imm & M32 if o.type == x86.X86_OP_IMM else 0) for o in i.operands)]

            def alike(a: int, b: int) -> int:
                x = Counter(ways(a, self.entry, w.our_functions[self.entry][0]))
                y = Counter(ways(b, self.address, self.address + (w.exe.size(self.address) or 0)))
                return (x & y).total() - (x - y).total()

            best = [max(theirs, key=lambda b: alike(a, b)) for a in own] if theirs else []
            if len(set(best)) == len(own):
                theirs = best
        theirs = [a for a in theirs if w.read(a, 4) == bytes(4)]        # not a text
        if own and len(own) == len(theirs):
            for a, b in zip(own, theirs):
                for at in w.uses.get(a, ()):
                    w.uc.mem_write(at, struct.pack("<I", b))
        elif own:
            w.notes.append(f"{len(own)} variables of ours nobody knows in the original: {theirs}")

    def plan(self) -> None:
        w = self.w
        stepped: set[int] = set()
        while True:
            sides = []
            for start in (self.address, self.entry):
                bodies: dict[int, Body] = {}
                todo = [start]
                calls: Counter[int] = Counter()
                while todo:
                    a = todo.pop()
                    if a in bodies:
                        continue
                    b = bodies[a] = w.body(a)
                    for s in b.sites.values():
                        if s.target is None:
                            continue
                        t = s.target
                        if t in w.our_functions or t in stepped:
                            todo.append(t)
                        else:
                            calls[t] += 1
                sides.append((bodies, calls))
            (_, a), (_, b) = sides
            new = {t for t in a.keys() | b.keys() if w.inside(t) and t != self.address
                   and (a[t] != b[t] and (w.exe.size(t) or 9999) < 0x200
                        or (w.exe.size(t) or 99) <= 0x40 and w.body(t).is_leaf()
                        or (w.exe.size(t) or 99) < 0x50 and re.search(r"@std@@|@V\?\$", w.name(t)) is not None)} - stepped
            new |= {t for t in a.keys() | b.keys() if w.in_engine(t) and (w.size(t) or 9999) < 0x100
                    and (a[t] != b[t] or self.deep or self.elsewhere(t, a, b))} - stepped
            if not new:
                break
            stepped |= new
        self.stepped = stepped
        self.calls = a, b
        self.bodies: dict[int, Body] = {**sides[0][0], **sides[1][0]}
        self.sides = [set(sides[0][0]), set(sides[1][0])]
        self.sites = {s.addr: s for body in self.bodies.values() for s in body.sites.values()}
        self.compares = {c.address: c for body in self.bodies.values() for c in body.compares}
        self.ins = {i.address: i for body in self.bodies.values() for i in body.ins}
        # what each function reads itself of its frame, for each call in it: how large
        self.locals: dict[tuple[int, int], int] = {}
        for body in self.bodies.values():
            sizes: dict[int, int] = {}
            for i in body.ins:
                for o in i.operands:
                    if o.type == x86.X86_OP_MEM and o.mem.base == x86.X86_REG_EBP and not o.mem.index and i.mnemonic != "lea":
                        sizes[o.mem.disp] = max(sizes.get(o.mem.disp, 0), o.size)
            for site in body.sites:
                self.locals.update({(site, d): n for d, n in sizes.items()})
        self.contained: dict[int, int] | None = None
        self.fs = {a for a, i in self.ins.items() if "fs:" in i.op_str}
        self.jumps = {j.address: j for body in self.bodies.values() for j in body.jumps}
        self.rooms = [r for body in self.bodies.values() for r in body.rooms()]
        self.after_jump: dict[int, list[int]] = {}
        # of the original's alone: the inputs mustn't change with ours
        self.constants = sorted(c for c in w.body(self.address).constants if c not in (0, 1))
        self.sums = sorted(w.body(self.address).sums - {0, 1})
        self.globals = w.body(self.address).globals
        # the edges there are: each conditional jump's two ways
        self.all_edges = [{(j.address, t) for a in side for j in self.bodies[a].jumps
                           for t in (j.address + j.size, j.operands[0].imm & M32)} for side in self.sides]

    def elsewhere(self, target: int, a: Counter[int], b: Counter[int]) -> bool:
        """Whether a getter that both call as often is inline in different places: other calls of the module's own,
        of which there is one on each side, come before it on one side and after it on the other."""
        getter = Callee(self.w.name(target)).func
        if getter is None or not getter.this_const:
            return False
        places = []
        for start in (self.address, self.entry):
            calls = [s.target for _, s in sorted(self.w.body(start).sites.items()) if s.target is not None]
            once = {t for t in calls if a[t] == b[t] == 1 and not self.w.in_engine(t)}
            places.append((once, [[t for t in calls[:k] if t in once] for k, c in enumerate(calls) if c == target]))
        both = places[0][0] & places[1][0]
        return [[t for t in p if t in both] for p in places[0][1]] != [[t for t in p if t in both] for p in places[1][1]]

    def of_container(self, target: int) -> int:
        """A function without a name that a container's member calls: how large the container is that both are of, most
        likely. (push_back's insert is one for all pointers, and nobody gave it a name.) Also where the other side has
        the member inline."""
        if self.contained is None:
            self.contained = {}
            for a, body in self.bodies.items():
                c = Callee(self.w.name(a))
                if c.has_this and (size := CONTAINERS.get(c.cls.partition("<")[0].removeprefix("std::"))):
                    for s in body.sites.values():
                        if s.target is not None and Callee(self.w.name(s.target)).func is None:
                            self.contained[s.target] = size
        return self.contained.get(target, 0)

    # --- running

    def install(self) -> None:
        uc = self.w.uc
        for s in self.sites:
            self.hooks.append(uc.hook_add(unicorn.UC_HOOK_CODE, self.on_call, begin=s, end=s))
        for c in self.compares:
            self.hooks.append(uc.hook_add(unicorn.UC_HOOK_CODE, self.on_compare, begin=c, end=c))
        for j in self.jumps:
            self.hooks.append(uc.hook_add(unicorn.UC_HOOK_CODE, self.on_jump, begin=j, end=j))
        for r in self.rooms:
            self.hooks.append(uc.hook_add(unicorn.UC_HOOK_CODE, self.on_room, begin=r, end=r))
        self.hooks.append(uc.hook_add(unicorn.UC_HOOK_BLOCK, self.on_block))
        self.hooks.append(uc.hook_add(unicorn.UC_HOOK_MEM_READ, self.on_read))
        self.hooks.append(uc.hook_add(unicorn.UC_HOOK_MEM_WRITE, self.on_write))
        self.hooks.append(uc.hook_add(unicorn.UC_HOOK_MEM_UNMAPPED, self.on_unmapped))

    def close(self) -> None:
        for h in self.hooks:
            self.w.uc.hook_del(h)

    def pick(self, rng: random.Random) -> int:
        r = rng.random()
        if r < 0.25:
            return 0
        if r < 0.42:
            return rng.choice((1, 1, 2, 3, 4, 7))
        if r < 0.72:
            return HEAP + rng.randrange(0x10000) * 0x1000 + rng.choice((0, 0, 0x100, 0x400))
        if r < 0.82:
            return f2i(rng.choice((0.0, 1.0, 0.5, -1.0, rng.uniform(-10, 10), rng.uniform(0, 100))))
        if r < 0.92 and self.constants:
            return (rng.choice(self.constants) + rng.choice((0, 0, 0, 1, -1))) & M32
        if r < 0.96:
            return rng.choice((0x01000000, 0x100, 0x10000, 0x01010101, 0x0001, M32))
        return rng.getrandbits(32)

    def page(self, a: int) -> bytes:
        """A page of the made-up world as it is at first."""
        rng = random.Random(self.seed * 0x100000 + (a >> 12))
        out: list[int] = []
        while len(out) < 1024:
            if rng.random() < 0.12:
                n = rng.choice((0, 1, 1, 2, 3)) * rng.choice((4, 4, 4, 8, 12))
                p = HEAP + rng.randrange(0x10000) * 0x1000 + 0x800
                out += (p, p + n, p + n + rng.choice((0, 4, 16)))
            else:
                out.append(self.pick(rng))
        d = bytearray(struct.pack("<1024I", *out[:1024]))
        for at in self.by_page.get(a >> 12, ()):
            if (at & 0xFFF) <= 0xFFC:
                struct.pack_into("<I", d, at & 0xFFF, self.input["mem", at] & M32)
        return bytes(d)

    def on_unmapped(self, uc, access, address, size, value, data) -> bool:
        a = address & ~0xFFF
        if address < 0x10000 or address >= 0x7D000000 and not IMPORTS <= address < IMPORTS + 0x1000000 or access == unicorn.UC_MEM_FETCH_UNMAPPED:
            self.crash = address
            return False
        for q in dict.fromkeys((a, (address + size - 1) & ~0xFFF)):     # one across two pages needs both
            if q in self.mapped or STACK <= q < STACK + STACK_SIZE or self.w.inside(q) or OURS <= q < OURS + 0x1000000:
                continue
            uc.mem_map(q, 0x1000)
            uc.mem_write(q, self.page(q))
            self.mapped.append(q)
        return True

    def value_of(self, key: tuple, low_bits: bool = False) -> int:
        if key in self.input:
            return self.input[key] & M32
        if key[0] == "out" and key[1:] in self.vectors:
            return self.vectors[key[1], key[2]]
        return self.pick(random.Random(self.number(key)))

    def number(self, key: tuple) -> int:
        """One for each input and key, the same in every process."""
        return zlib.crc32(repr(key).encode(), self.seed & M32)

    def on_read(self, uc, access, address, size, value, data) -> None:
        if address < 0x1000:
            eip = uc.reg_read(EIP)
            if address or not SCRATCH <= eip < SCRATCH + 0x10000 and eip not in self.fs:      # not fs:[0]
                self.crash = address
                uc.emu_stop()
            return
        if STACK <= address < STACK + STACK_SIZE:
            o = address - STACK
            if 0 in self.mask[o:o + size]:
                for n in range(o, min(o + size, STACK_SIZE)):
                    if not self.mask[n]:
                        self.fill(n)
            if address < ENTRY and not self.origin.get(address):
                return
            if address == ENTRY:            # where it returns to
                return
            key = self.origin.get(address, ("arg", (address - ENTRY) // 4 - 1))
        elif OURS <= address < OURS + 0x1000000 or ENGINE <= address < ENGINE + 0x1000000 \
                or self.w.inside(address) and not self.w.is_data(address):
            if self.side == 0 and OURS <= address < OURS + 0x1000000:
                self.astray(address)
            return          # a constant
        else:
            key = ("mem", address)
        v = int.from_bytes(uc.mem_read(address, size), "little")
        self.result.trace.append(("r", key, v, size, uc.reg_read(EIP)))

    def astray(self, address: int) -> None:
        """A made-up pointer of the original's happens to point into our code: such an input says nothing."""
        self.result.lost = True
        self.crash = address
        self.w.uc.emu_stop()

    def fill(self, n: int) -> None:
        """A byte of the stack that nobody has written: from a function that was given its place, or anything."""
        best = None
        for p, idx in self.escaped:
            if p <= n < p + 0x100 and (best is None or p >= best[0]):
                best = p, idx
        if best is None:
            v = 0x5A
            self.uninitialised += 1
        else:
            off = n - best[0]
            key = ("out", best[1], off & ~3)
            v = self.value_of(key) >> (8 * (off & 3)) & 0xFF
            self.origin[STACK + (n - (off & 3))] = key
        self.w.uc.mem_write(STACK + n, bytes([v]))
        self.mask[n] = 1

    def on_room(self, uc, address, size, data) -> None:
        self.room = uc.reg_read(ESP) - 4

    def on_write(self, uc, access, address, size, value, data) -> None:
        if address < 0x1000:
            eip = uc.reg_read(EIP)
            if address or not SCRATCH <= eip < SCRATCH + 0x10000 and eip not in self.fs:      # not fs:[0]
                self.crash = address
                uc.emu_stop()
            return
        if STACK <= address < STACK + STACK_SIZE:
            o = address - STACK
            # push ecx makes room for a local, too: that isn't written
            self.mask[o:o + size] = (b"\0" if address == self.room else b"\1") * size
            self.room = None
            if self.origin:
                self.origin.pop(address, None)
            return
        if self.side == 0 and OURS <= address < OURS + 0x1000000:
            self.astray(address)
        self.written.append((address, size))

    def on_block(self, uc, address, size, data) -> None:
        self.blocks += 1
        if self.jumped is not None:
            way = self.jumped, address
            self.result.edges.add(way)
            self.result.order.append(way)
            self.result.ways.add((*self.last_ways, way))
            self.last_ways = (*self.last_ways, way)[-2:]
            self.jumped = None
        if self.blocks > 2500:
            self.how = "long"
            uc.emu_stop()

    def on_jump(self, uc, address, size, data) -> None:
        self.jumped = address
        self.result.trace.append(("j", address))

    def operand(self, i, o) -> int | None:
        uc = self.w.uc
        if o.type == x86.X86_OP_IMM:
            return o.imm & ((1 << 8 * o.size) - 1)
        if o.type == x86.X86_OP_REG:
            n = i.reg_name(o.reg)
            return uc.reg_read(REGS[n]) if n in REGS else None
        a = o.mem.disp
        if o.mem.base:
            a += uc.reg_read(REGS[i.reg_name(o.mem.base)])
        if o.mem.index:
            a += uc.reg_read(REGS[i.reg_name(o.mem.index)]) * o.mem.scale
        a &= M32
        try:
            return int.from_bytes(uc.mem_read(a, o.size), "little")
        except unicorn.UcError:
            if 0x10000 <= a < 0x7D000000 and self.on_unmapped(uc, 0, a, o.size, 0, None):
                return int.from_bytes(uc.mem_read(a, o.size), "little")
            return None

    def on_compare(self, uc, address, size, data) -> None:
        i = self.compares[address]
        if i.mnemonic[0] == "f":
            self.result.trace.append(("f", address))
        elif len(i.operands) == 2:
            a, b = (self.operand(i, o) for o in i.operands)
            self.result.trace.append(("c", address, i.mnemonic, a, b, i.operands[0].size))

    def on_call(self, uc, address, size, data) -> None:
        if self.go == address:
            self.go = 0
            return
        self.at_call = address
        uc.emu_stop()

    def bytes_at(self, a: int, n: int) -> tuple:
        """What a pointer into the stack points at: None for what nobody wrote."""
        o = a - STACK
        d = self.w.uc.mem_read(a, min(n, STACK_SIZE - o))
        return tuple(b if self.mask[o + k] else None for k, b in enumerate(d))

    def look(self, v: int, t: demangle.Type | None, soft: bool = False) -> tuple:
        """A value as it's compared."""
        if t is not None and not isinstance(t, demangle.Ptr) and not STACK <= v < STACK + STACK_SIZE:
            n = width(t)
            return "v", v & ((1 << 8 * min(n, 4)) - 1) if n else v
        if STACK <= v < STACK + STACK_SIZE:
            to = t.to if isinstance(t, demangle.Ptr) else None
            const = to is not None and to.const
            n = width(to) if to is not None else 0
            if isinstance(to, demangle.Prim) and to.name == "char":
                n = 1
            if n and not const and isinstance(to, demangle.Tag) and to.key != "enum" and not element(to):
                return "stack", self.bytes_at(v, n)     # an object that the callee may change: it reads it, too
            return "stack", self.bytes_at(v, n) if const and n else ()
        if OURS <= v < self.w.next or any(lo <= v < hi for lo, hi in ((MOD.base, MOD.end),)):
            d = bytes(self.w.uc.mem_read(v, 64))
            return "p", v, d.split(b"\0")[0] if d[0] in range(9, 127) else d[:8]
        return ("s" if soft else "v"), v

    def emit(self, site: Site) -> bool:
        """A call: goes into it (True), or notes it and answers."""
        w, uc = self.w, self.w.uc
        esp = uc.reg_read(ESP)
        ecx = uc.reg_read(ECX)
        target = site.target
        key: object
        if site.reg and target is not None:
            # `target` is what the listing's last mov before it put there, and the call may be reached from elsewhere
            v = uc.reg_read(REGS[w.md.reg_name(site.reg)])
            if v in w.fake_names:
                target = w.through(v)
        if target is None:
            if site.mem is not None:
                base, index, scale, disp = site.mem
                if site.size in (3, 6) and OURS <= site.addr < w.next:      # as it is now: prove() may have changed it
                    code = uc.mem_read(site.addr, site.size)
                    disp = int.from_bytes(code[2:], "little", signed=True)
                a = disp + (uc.reg_read(REGS[w.md.reg_name(base)]) if base else 0) \
                    + (uc.reg_read(REGS[w.md.reg_name(index)]) * scale if index else 0)
                a &= M32
                if a < 0x1000:
                    self.crash = a
                    raise Stop
                try:
                    v = struct.unpack("<I", uc.mem_read(a, 4))[0]
                except unicorn.UcError:
                    if not self.on_unmapped(uc, 0, a, 4, 0, None):
                        raise Stop from None
                    v = struct.unpack("<I", uc.mem_read(a, 4))[0]
                key = "at", a
            else:
                v = uc.reg_read(REGS[w.md.reg_name(site.reg)])
                key = "to", v
            if v in w.fake_names or w.text[0] <= v < w.text[1] and v in w.exe.sizes:
                target = w.through(v)
        if target is not None:
            key = target
            if target in w.our_functions or target in self.stepped:
                return True
        name = w.name(target) if target is not None else "virtual"
        if name in STOPS:
            self.how = "stops at " + name
            raise Stop
        if name in w.natives:
            ret = site.addr + site.size
            uc.reg_write(ESP, esp - 4)
            uc.mem_write(esp - 4, struct.pack("<I", ret))
            self.mask[esp - 4 - STACK:esp - STACK] = b"\1\1\1\1"
            self.resume = w.natives[name]
            return False
        c = w.callees.get(name) or w.callees.setdefault(name, Callee(name))
        e = Event(c, key, site.addr)
        idx = len(self.result.events)
        n = site.pops if target is None or site.pops is not None else w.pops(target)
        n = n or 0
        if target is not None:
            n = w.pops(target) or 0
        # its arguments
        types: list[demangle.Type | None] = []
        hidden = False
        if c.func is not None:
            total = 0
            for p in c.func.params:
                k = width(p) or 0
                types.append(p)
                total += (k + 3) & ~3
            r = c.func.ret
            if isinstance(r, demangle.Tag) and r.key != "enum":
                hidden = total + 4 == n or n == 0
        at = esp
        escapes: list[tuple[int, int]] = []     # where, and how much of it may be new after the call
        vectors: dict[int, int] = {}
        ebp = uc.reg_read(REGS["ebp"])

        def word() -> int:
            nonlocal at
            o = at - STACK
            if 0 in self.mask[o:o + 4]:
                for k in range(o, o + 4):
                    if not self.mask[k]:
                        self.fill(k)
            v = struct.unpack("<I", uc.mem_read(at, 4))[0]
            at += 4
            return v

        def on_stack(v: int) -> bool:
            return STACK <= v < STACK + STACK_SIZE

        if c.func is not None:
            if c.has_this or c.func.cc == "__thiscall":
                e.this = self.look(ecx, None)
                if on_stack(ecx):
                    if c.special not in ("ctor", "dtor") and SIZES.get(c.cls):
                        e.this = "stack", self.bytes_at(ecx, SIZES[c.cls])
                    escapes.append((ecx, 0 if c.func.this_const else SIZES.get(c.cls, 0)))
            if hidden:
                v = word()
                e.args.append(self.look(v, None))
                if on_stack(v):
                    escapes.append((v, width(c.func.ret) if c.func.ret else 0))
            for p in types:
                k = width(p) if p is not None else 4
                if isinstance(p, demangle.Tag) and k == 0:      # by value, of a size nobody knows
                    rest = n - (at - esp)
                    for _ in range(max(rest, 0) // 4):
                        e.args.append(self.look(word(), None, soft=True))
                    break
                for j in range((k + 3) // 4):
                    v = word()
                    if j == 0 and isinstance(p, demangle.Tag) and element(p):
                        continue        # a vector by value begins with its allocator, a byte nobody sets
                    e.args.append(self.look(v, p if k <= 4 else None))
                    if on_stack(v) and isinstance(p, demangle.Ptr):
                        escapes.append((v, 0 if p.to.const else width(p.to)))
                        if element(p.to):
                            vectors[v] = element(p.to)
            if c.func.variadic and e.args and e.args[-1][0] == "p":     # as many more as its format has
                text = bytes(uc.mem_read(e.args[-1][1], 0x200))
                text = text[::2].split(b"\0")[0] if text[0] and not text[1] else text.split(b"\0")[0]
                for _, kind in re.findall(rb"%([-+ #0-9.hlw]*)([a-zA-Z%])", text):
                    for _ in range(0 if kind == b"%" else 2 if kind in b"feEgG" else 1):
                        e.args.append(self.look(word(), None))
        else:
            e.this = self.look(ecx, None) if target is None else None
            if target is None and on_stack(ecx):
                escapes.append((ecx, 0))
            elif target is not None and on_stack(ecx) and (k := self.of_container(target)):
                e.this = self.look(ecx, None)
                escapes.append((ecx, k))
            for _ in range(n // 4):
                v = word()
                # nobody knows what it does with a local, or how large that is. What is there may be left over from something
                # else, so it's compared only to see whether a change of ours is noticed (compare())
                # A virtual function's number may be a bool, of which a byte counts; Windows' and the CRT's take whole ones
                e.args.append(("local", self.bytes_at(v, 128)) if on_stack(v) else
                              self.look(v, None, soft=target is None or name.startswith("?")))
                if on_stack(v):         # a number that the function reads by itself may be another after the call
                    escapes.append((v, self.locals.get((site.addr, v - ebp), 0) if self.number(("new", idx, v - ebp > 0)) & 1 else 0))
        e.writes = self.collect()
        self.result.events.append(e)
        for p, k in escapes:
            o = p - STACK
            if k:
                k = min(k, STACK_SIZE - o)
                self.mask[o:o + k] = bytes(k)
                for z in range(k):
                    self.origin.pop(p + z, None)
            self.escaped.append((o, idx))
            if p in vectors and k:
                q = HEAP + (self.number(("vector", idx)) & 0xFFFF) * 0x1000 + 0x800
                long = vectors[p] * (self.number(("size", idx)) % 5 % 4)
                self.vectors[idx, 4], self.vectors[idx, 8], self.vectors[idx, 12] = q, q + long, q + long
        # and its answer
        rkey = ("ret", idx)
        v = self.value_of(rkey)
        ret = site.addr + site.size
        is_float = site.float_result if c.func is None else \
            isinstance(c.func.ret, demangle.Prim) and c.func.ret.name in ("float", "double", "long double")
        self.resume = ret
        eax = v
        if name.startswith(("??2@", "??_U@")) or name in ("malloc", "operator new"):
            eax = NEW + 0x1000 * self.news
            self.news += 1
        elif name == "__RTDynamicCast" and rkey not in self.input and v & 3:       # mostly it is one
            eax = v = struct.unpack("<I", uc.mem_read(esp, 4))[0]
        elif c.special == "ctor" and c.func is not None:
            eax = ecx
        elif hidden:
            eax = struct.unpack("<I", uc.mem_read(esp, 4))[0]
        elif is_float:
            f = struct.unpack("<f", struct.pack("<I", v))[0]
            if f != f or abs(f) > 1e9:
                f = float(v % 7) - 3
            elif abs(f) < 1e-9:
                f = 0.0
            uc.mem_write(SCRATCH, struct.pack("<dI", f, ret))
            self.resume = w.push_float
            self.result.trace.append(("r", rkey, f2i(f), 4, site.addr))
            eax = 0xDEAD0000
        elif c.func is not None and isinstance(c.func.ret, demangle.Prim):
            k = width(c.func.ret)
            if c.func.ret.name == "void":
                eax = 0xDEAD0010
            elif k == 1:
                if c.func.ret.name == "bool" and rkey not in self.input:
                    v = random.Random(self.number(rkey)).random() < 0.5
                eax = 0xCDCDCD00 | (v & 0xFF)
                self.result.trace.append(("r", rkey, v & 0xFF, 1, site.addr))
        if eax == v:
            self.result.trace.append(("r", rkey, v, 4, site.addr))
        uc.reg_write(EAX, eax & M32)
        uc.reg_write(ECX, 0xC0DE0000)
        uc.reg_write(EDX, 0xC0DE1000)
        uc.reg_write(ESP, esp + n)
        return False

    def collect(self) -> dict[int, int]:
        """What was written since last time, outside the stack: by address."""
        out: dict[int, int] = {}
        uc = self.w.uc
        for a, n in self.written:
            try:
                for k, b in enumerate(uc.mem_read(a, n)):
                    out[a + k] = b
            except unicorn.UcError:         # the write that ended it
                pass
        self.written.clear()
        return out

    def run(self, side: int, seed: int, given: dict[tuple, int], bits: int = 53) -> Result:
        w, uc = self.w, self.w.uc
        self.side, self.seed, self.input = side, seed, given
        self.by_page: dict[int, list[int]] = {}
        for key in given:
            if key[0] == "mem":
                self.by_page.setdefault(key[1] >> 12, []).append(key[1])
        self.result = r = Result()
        self.crash: int | None = None
        self.mapped: list[int] = []
        self.written: list[tuple[int, int]] = []
        self.escaped: list[tuple[int, int]] = []
        self.origin: dict[int, tuple] = {}
        self.vectors: dict[tuple, int] = {}
        self.mask = bytearray(STACK_SIZE)
        self.uninitialised = 0
        self.blocks = 0
        self.jumped: int | None = None
        self.room: int | None = None            # where a push ecx is about to make room
        self.last_ways: tuple = ()
        self.go = 0
        self.at_call = 0
        self.news = 0
        self.how = str()
        dirty: set[int] = set()
        self.start = r.start = {}       # the original's variables, where they aren't as in its file

        def put(a: int, v: int) -> None:
            uc.mem_write(a, struct.pack("<I", v))
            for k in range(4):
                dirty.add(a + k >> 12)
                self.start[a + k] = v >> 8 * k & 0xFF

        rng = random.Random(seed ^ 0x5EED)
        for g in sorted(self.globals):
            if rng.random() < 0.7 and w.name(g).find("vftable") < 0:
                put(g, self.pick(rng))
        for p, ats in self.by_page.items():
            if w.inside(p << 12):
                for a in ats:
                    put(a, given["mem", a] & M32)
        args = [self.value_of(("arg", i)) for i in range(16)]
        uc.mem_write(STACK, bytes(STACK_SIZE))          # not what the function before left there
        uc.mem_write(ENTRY, struct.pack("<17I", END, *args))
        self.mask[ENTRY - STACK:ENTRY - STACK + 68] = b"\1" * 68
        uc.mem_write(0, bytes(0x1000))
        for n, v in (("eax", 0xAAAA0000), ("ebx", 0xBBBB0000), ("ecx", HEAP), ("edx", 0xDDDD0000), ("esi", 0x51510000),
                     ("edi", 0xD1D10000), ("ebp", 0xEBEB0000), ("esp", ENTRY)):
            uc.reg_write(REGS[n], v)
        uc.reg_write(ux.UC_X86_REG_EFLAGS, 0x202)
        uc.reg_write(ux.UC_X86_REG_FPCW, 0x027F if bits == 53 else 0x007F)
        uc.reg_write(ux.UC_X86_REG_FPSW, 0)
        uc.reg_write(ux.UC_X86_REG_FPTAG, 0xFFFF)
        at = self.address if side == 0 else self.entry
        calls = 0
        try:
            while True:
                self.at_call = 0
                try:
                    uc.emu_start(at, END)
                except unicorn.UcError as e:
                    if self.crash is None:
                        self.how = "fault"
                        self.fault = f"{e} at {uc.reg_read(EIP):08x}"
                    raise Stop from None
                if self.crash is not None or self.how:
                    raise Stop
                if not self.at_call:
                    if uc.reg_read(EIP) != END:         # a division by 0 may stop it without an error
                        self.how = "fault"
                        self.fault = f"stopped at {uc.reg_read(EIP):08x}"
                        raise Stop
                    break
                calls += 1
                if calls > 400:
                    self.how = "long"
                    raise Stop
                if self.emit(self.sites[self.at_call]):
                    self.go = self.at_call
                    at = self.at_call
                else:
                    at = self.resume
            r.how = "returns"
            self.returned(r)
        except Stop:
            r.how = self.how or "crash"
            if self.crash is not None:
                eip = uc.reg_read(EIP)
                base = self.bases(eip)
                r.trace.append(("x", self.crash, eip, base))
        r.writes = self.collect()
        for a in self.mapped:
            uc.mem_unmap(a, 0x1000)
        written = {a >> 12 for a in r.writes} | {a >> 12 for e in r.events for a in e.writes}
        for p in dirty | written:
            if w.inside(p << 12):
                uc.mem_write(p << 12, w.image[(p << 12) - MOD.base:][:0x1000])
            elif OURS <= p << 12 < w.next:
                uc.mem_write(p << 12, w.ours_as_loaded[(p << 12) - OURS:][:0x1000])
            elif ENGINE <= p << 12 < ENGINE + len(w.engine_image):
                uc.mem_write(p << 12, bytes(w.engine_image[(p << 12) - ENGINE:][:0x1000]))
            else:
                continue
            if p in written:            # code may have run as it was
                uc.ctl_remove_cache(p << 12, (p << 12) + 0x1000)
        return r

    def bases(self, eip: int) -> list[int]:
        """The registers that the memory an instruction reads is found by."""
        for body in self.bodies.values():
            i = body.at.get(eip)
            if i is not None:
                return [self.w.uc.reg_read(REGS[i.reg_name(r)]) for o in i.operands if o.type == x86.X86_OP_MEM
                        for r in (o.mem.base, o.mem.index) if r]
        return []

    def returned(self, r: Result) -> None:
        uc = self.w.uc
        esp = uc.reg_read(ESP)
        f = self.callee.func
        t = f.ret if f else None
        eax = uc.reg_read(EAX)
        value: tuple = ()
        if f is not None and t is None:
            value = ("ctor", eax) if self.callee.special == "ctor" else ()
        elif isinstance(t, demangle.Prim):
            if t.name in ("float", "double", "long double"):
                value = ("st0", uc.reg_read(ux.UC_X86_REG_ST0))
            elif t.name != "void":
                value = self.look(eax, t)
                if t.name == "bool":
                    value = "v", eax & 0xFF
        elif t is not None:
            value = self.look(eax, t if isinstance(t, demangle.Ptr) or isinstance(t, demangle.Tag) and t.key == "enum" else None)
        r.value = (value, esp - ENTRY, uc.reg_read(ux.UC_X86_REG_FPSW) >> 11 & 7)

    # --- comparing

    def initial(self, a: int) -> int:
        if self.w.inside(a):
            return self.start.get(a, self.w.image[a - MOD.base])
        if OURS <= a < self.w.next:
            return -1               # a variable of ours that nobody has placed
        if ENGINE <= a < ENGINE + len(self.w.engine_image):
            return self.w.engine_image[a - ENGINE]
        if ("p", a >> 12) not in self.pages:
            self.pages["p", a >> 12] = self.page(a & ~0xFFF)
        return self.pages["p", a >> 12][a & 0xFFF]

    def same(self, a: tuple, b: tuple) -> bool:
        if a == b or a[0] in "vs" and b[0] in "vs" and a[1] & ~0x1001 == b[1] & ~0x1001 == 0xC0DE0000:
            return True         # c0de: what a call left in ecx or edx, pushed to make room
        if a[0] == "s" and b[0] == "s":         # a virtual function's: perhaps only a byte or two of it count
            if a[1] & 0xFF == b[1] & 0xFF:
                self.low_only = True
                return True
            return False
        if a[0] == b[0] == "stack":
            return all(x == y or x is None or y is None for x, y in zip(a[1], b[1]))
        if a[0] == "p" and b[0] == "p":
            return OURS <= b[1] < self.w.next and a[2] == b[2]
        return False

    def compare(self, a: Result, b: Result, seed: int, given: dict) -> str | None:
        """The same for two runs that aren't the last ones."""
        self.seed, self.input = seed, given
        self.start = a.start
        self.by_page = {}
        for key in given:
            if key[0] == "mem":
                self.by_page.setdefault(key[1] >> 12, []).append(key[1])
        return self.difference(a, b, True)

    def difference(self, a: Result, b: Result, strict: bool = False) -> str | None:
        """What isn't the same on both sides, in words. Strict: also what may be nothing."""
        if a.lost:
            return None
        self.pages: dict = {}
        whole = a.how == b.how == "returns"
        seen: tuple[dict[int, int], dict[int, int]] = ({}, {})

        def memory() -> str | None:
            for at in sorted(seen[0].keys() | seen[1].keys()):
                x, y = (s.get(at) for s in seen)
                if x is None:
                    x = self.initial(at)
                if y is None:
                    y = self.initial(at)
                if x != y and -1 not in (x, y):
                    def dw(s: dict[int, int]) -> str:
                        q = [s.get((at & ~3) + k, self.initial((at & ~3) + k)) for k in range(4)]
                        return "".join(f"{z & 0xFF:02x}" for z in reversed(q))
                    x4, y4 = (int(dw(s), 16) for s in seen)
                    if OURS <= y4 < self.w.next and self.w.inside(x4):
                        continue
                    if STACK <= x4 < STACK + STACK_SIZE and STACK <= y4 < STACK + STACK_SIZE:
                        continue
                    return f"[{at:08x}{f' = this+{at - HEAP:x}' if HEAP <= at < HEAP + 0x1000 else ''}] is {dw(seen[0])}, ours {dw(seen[1])}"
            return None

        for n in range(max(len(a.events), len(b.events))):
            if n >= len(a.events) or n >= len(b.events):
                if not whole:
                    return None
                who, e = ("the original", a.events[n]) if n < len(a.events) else ("ours", b.events[n])
                return f"only {who} calls {self.show(e)} (call {n})"
            x, y = a.events[n], b.events[n]
            if x.key != y.key or len(x.args) != len(y.args):
                return f"call {n}: {self.show(x)}, ours {self.show(y)}"
            if (x.this is None) != (y.this is None) or x.this is not None and y.this is not None and not self.same(x.this, y.this):
                return f"call {n}: {self.show(x)}: this {x.this}, ours {y.this}"
            for k, (p, q) in enumerate(zip(x.args, y.args)):
                self.low_only = False
                if p[0] == q[0] == "local":
                    if strict and p[1] != q[1][:len(p[1])]:
                        return f"call {n}: {self.show(x)}: argument {k}: what is in the local"
                    continue
                if not self.same(p, q):
                    return f"call {n}: {self.show(x)}: argument {k}: {fmt(p)}, ours {fmt(q)}"
                if self.low_only:
                    self.low.add(f"only the low byte of argument {k} of {fcompare.plain(x.callee.name)} from {x.site:08x} is the same")
            seen[0].update(x.writes)
            seen[1].update(y.writes)
            if (m := memory()) is not None:
                return f"at call {n}, {self.show(x)}: {m}"
        if a.how != b.how:
            if "long" in (a.how, b.how):
                return None
            return f"{a.how}, ours {b.how}"
        if not whole:
            return None
        if (a.value or ()) != (b.value or ()):
            av, bv = a.value, b.value
            if not (isinstance(av, tuple) and isinstance(bv, tuple) and av[1:] == bv[1:] and av[0] and bv[0] and av[0][0] in "ps" and self.same(av[0], bv[0])):
                return f"returns {av}, ours {bv}"
        seen[0].update(a.writes)
        seen[1].update(b.writes)
        m = memory()
        return f"at the end: {m}" if m else None

    def show(self, e: Event) -> str:
        n = fcompare.plain(e.callee.name)
        k = f"{e.key:08x}" if isinstance(e.key, int) else f"{e.key[0]} {e.key[1]:x}" if isinstance(e.key, tuple) else ""
        return f"{n}[{k}]({', '.join(fmt(x) for x in e.args)}) from {e.site:08x}"

    # --- looking for inputs

    def numbers(self, rng: random.Random, v: int | None = None) -> int:
        """A value to try: near the one it's compared with, or any."""
        if v is not None and rng.random() < 0.85:
            return (v + rng.choice((0, 0, 0, 1, -1, 4, -4))) & M32
        return self.pick(rng)

    def mutate(self, rng: random.Random, given: dict[tuple, int], trace: list[tuple], wanted: set[int]) -> dict[tuple, int]:
        out = dict(given)
        reads = [t for t in trace if t[0] == "r"]
        if not reads:
            out["arg", rng.randrange(6)] = self.pick(rng)
            return out

        def put(read: tuple, v: int) -> None:
            _, key, old, size, _ = read
            if key[0] == "mem" and size < 4:
                a = key[1]
                whole = out.get(("mem", a))
                if whole is None:
                    whole = rng.getrandbits(32) & ~((1 << 8 * size) - 1)
                    q = ("mem", a & ~3)
                    if q in out and a & 3:      # it's in the middle of one that was set
                        sh = 8 * (a & 3)
                        out[q] = out[q] & ~(((1 << 8 * size) - 1) << sh) & M32 | (v & ((1 << 8 * size) - 1)) << sh
                        return
                out[key] = whole & ~((1 << 8 * size) - 1) & M32 | v & ((1 << 8 * size) - 1)
            elif size == 8:
                out[key] = 0
                out[key[0], key[1] + 4] = struct.unpack("<2I", struct.pack("<d", rng.choice((0.0, 1.0, 0.5, 100.0, -1.0, rng.uniform(-10, 10)))))[1]
            else:
                out[key] = v & M32

        r = rng.random()
        if trace and trace[-1][0] == "x" and r < 0.9:
            # a pointer that isn't one: the last read of what it was
            _, _, _, base = trace[-1]
            for v in base:
                if v >= 0x10000 and v < 0x7D000000:
                    continue
                hits = [t for t in reads[-300:] if t[2] == v and t[3] == 4][-6:]
                if hits:
                    put(hits[-1] if rng.random() < 0.6 else rng.choice(hits), HEAP + rng.randrange(0x10000) * 0x1000 + rng.choice((0, 0x100)))
                    return out
        if wanted and r < 0.85:
            spots = [n for n, t in enumerate(trace) if t[0] == "j" and t[1] in wanted]
            if spots:
                n = rng.choice(spots)
                before = trace[max(0, n - 60):n]
                c = next((t for t in reversed(before) if t[0] in "cf"), None)
                near = [t for t in before if t[0] == "r"]
                if near and self.sums and rng.random() < 0.15:
                    put(rng.choice(near[-12:]), rng.choice(self.sums))
                    return out
                if c is not None and c[0] == "c" and rng.random() < 0.85:
                    _, _, m, a, b, size = c
                    all_reads = [t for t in trace[:n] if t[0] == "r"][-400:]
                    top = (1 << 8 * size) - 1
                    hits = [(t, b) for t in all_reads if a is not None and t[2] & top == a]
                    if m == "cmp":
                        hits += [(t, a) for t in all_reads if b is not None and t[2] & top == b]
                    if hits:
                        t, other = rng.choice(hits[-4:] if rng.random() < 0.7 else hits)
                        if m == "test" and other == a:
                            put(t, rng.choice((0, 1, self.pick(rng), HEAP + rng.randrange(0x10000) * 0x1000)))
                        else:
                            put(t, self.numbers(rng, other))
                        return out
                if near:
                    t = rng.choice(near[-5:])
                    x87 = c is not None and c[0] == "f"
                    if x87:
                        others = [q[2] for q in near if q[3] == 4]
                        put(t, rng.choice((*self.floats, f2i(rng.uniform(-10, 10)), f2i(rng.uniform(0, 1000)), f2i(10 ** rng.uniform(-2, 8)), *others)))
                    elif rng.random() < 0.4 and t[1][0] in ("mem", "out") and t[3] == 4:      # a vector there
                        *where, a = t[1]
                        a -= rng.choice((0, 4))
                        p = HEAP + rng.randrange(0x10000) * 0x1000
                        out[*where, a] = p
                        out[*where, a + 4] = out[*where, a + 8] = p + rng.choice((0, 1, 2, 3, 5)) * rng.choice((4, 4, 4, 8, 12, 16))
                    else:
                        put(t, self.numbers(rng))
                    return out
        for _ in range(rng.choice((1, 1, 2, 4))):
            t = rng.choice(reads)
            if rng.random() < 0.1:
                put(t, f2i(10 ** rng.uniform(-2, 8)))
            else:
                put(t, self.numbers(rng, rng.choice(reads)[2] if rng.random() < 0.2 else None))
        return out

    def search(self, seconds: float, seed: int = 1, bits: int = 53, start: list[Input] | None = None) -> dict[str, tuple]:
        """Runs both on as many inputs as there's time for, those of `start` first, and gives what differs."""
        rng = random.Random(seed)
        corpus: list[tuple[int, dict, list, int]] = []
        covered: set[tuple[int, int]] = set()
        ways: set[tuple] = set()
        comes_by: dict[int, list[int]] = {}         # a jump: the inputs that get to it
        found: dict[str, tuple] = {}
        chased: Counter[int] = Counter()
        began = time.monotonic()
        spent = 0.0
        end = began + seconds
        self.runs = 0
        self.tried: list[tuple[int, dict]] = []
        self.ends: Counter[str] = Counter()
        every = self.all_edges[0] | self.all_edges[1]
        while time.monotonic() < end:
            if start and self.runs < len(start):
                s, given = start[self.runs]
            elif not corpus or rng.random() < 0.08:
                s, given = rng.getrandbits(31), {}
            else:
                # mostly one that comes by a jump with a way not taken yet
                missing = sorted({j for j, _ in every - covered if j in comes_by})
                if missing and rng.random() < 0.75:
                    jump = rng.choice(missing)
                    those = comes_by[jump]
                    s, old, trace, _ = corpus[rng.choice(those[-30:] if rng.random() < 0.5 else those)]
                    given = self.mutate(rng, old, trace, {jump})
                else:
                    s, old, trace, _ = rng.choice(corpus[-40:] if rng.random() < 0.5 else corpus)
                    given = self.mutate(rng, old, trace, set(missing))
            a = self.run(0, s, given, bits)
            b = self.run(1, s, given, bits)
            self.runs += 1
            last = a.trace[-1] if a.trace else ()
            if last and last[0] == "x" and chased[last[2]] < 40 and spent < 0.4 * (time.monotonic() - began):
                # one pointer after the other until it gets past them all
                chased[last[2]] += 1
                tries = 0
                since = time.monotonic()
                for _ in range(60):
                    better = self.mutate(rng, given, a.trace, set())
                    c = self.run(0, s, better, bits)
                    if len(c.trace) > len(a.trace):
                        given, a, tries = better, c, 0
                        if not a.trace or a.trace[-1][0] != "x":
                            break
                    else:
                        tries += 1
                        if tries > 4:
                            break
                b = self.run(1, s, given, bits)
                spent += time.monotonic() - since
            if rng.random() < 0.2:
                self.tried.append((s, given))
            self.ends[a.how.split(" at ")[0]] += 1
            d = self.difference(a, b)
            if d is not None:
                kind = re.sub(r"(?<![\w@?])(0x)?[0-9a-f]{1,8}\b|\d+|\(.*", "#", d)[:120]
                size = len(given) * 1000 + len(a.events)
                if kind not in found or size < found[kind][0]:
                    found[kind] = size, d, s, given
            new = (a.edges | b.edges) - covered
            last = a.trace[-1] if a.trace else ()
            new_ways = (a.ways | {(a.how, last[2] if last and last[0] == "x" else 0, min(len(a.events), 60))}) - ways
            if new or new_ways or rng.random() < 0.02:
                covered |= new
                ways |= new_ways
                for r in (a, b) if b.edges - a.edges else (a,):
                    for jump in {t[1] for t in r.trace if t[0] == "j"}:
                        comes_by.setdefault(jump, []).append(len(corpus))
                    corpus.append((s, given, r.trace, len(new)))
        self.corpus = corpus
        self.covered = covered & every
        return found


Input = tuple[int, dict]


def spelled(given: dict) -> str:
    return " ".join(":".join([k[0], *(f"{n:x}" for n in k[1:])]) + f"={v:x}" for k, v in given.items())


def inputs_path(address: int) -> Path:
    """A file for each 64 KB of the module, so that none gets too large and two people's rarely conflict."""
    return ROOT / "tests" / MOD.name / "emulated" / f"{address >> 16:04x}.tsv"


def old_inputs_path() -> Path:
    """All in one, as it was until 2026-12-26: a branch from before has rows there (--tidy)."""
    return ROOT / "tests" / MOD.name / "emulated.tsv"


def read_inputs(path: Path) -> dict[int, list[Input]]:
    out: dict[int, list[Input]] = {}
    if path.exists():
        for line in path.read_text().splitlines():
            if line and not line.startswith("#"):
                address, seed, *given = line.split("\t")
                keys: dict[tuple, int] = {}
                for g in (given[0].split() if given else []):
                    k, v = g.split("=")
                    kind, *numbers = k.split(":")
                    keys[kind, *(int(n, 16) for n in numbers)] = int(v, 16)
                out.setdefault(int(address, 16), []).append((int(seed), keys))
    return out


def load_inputs() -> dict[int, list[Input]]:
    out: dict[int, list[Input]] = {}
    for path in [*sorted(inputs_path(0).parent.glob("*.tsv")), old_inputs_path()]:
        out |= read_inputs(path)
    return out


def save_inputs(path: Path, inputs: dict[int, list[Input]]) -> None:
    if not inputs:
        path.unlink(missing_ok=True)
        return
    lines = [f"{a:08x}\t{seed}\t{spelled(given)}" for a, rows in sorted(inputs.items()) for seed, given in rows]
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(INPUTS_HEADER + "".join(line.rstrip() + "\n" for line in lines))


def keep(address: int, rows: list[Input]) -> None:
    """Into its file, as that is now: another run may have written there meanwhile."""
    path = inputs_path(address)
    save_inputs(path, read_inputs(path) | {address: rows})


def tidy(known: dict[int, match.Equivalent]) -> None:
    """The rows of `emulated` functions, each in its file; the old file goes."""
    files: dict[Path, dict[int, list[Input]]] = {p: {} for p in inputs_path(0).parent.glob("*.tsv")}
    for a, rows in load_inputs().items():
        if a in known and known[a].sure == "emulated":
            files.setdefault(inputs_path(a), {})[a] = rows
        else:
            print(f"emutest: {a:08x} isn't `emulated` in equiv.tsv: its inputs go")
    for path, inputs in files.items():
        save_inputs(path, inputs)
    old_inputs_path().unlink(missing_ok=True)


INPUTS_HEADER = """\
# What tools/emutest.py runs the `emulated` functions of config/{0}/equiv.tsv on. It writes these
# files itself (--search SECONDS --keep).
# Columns: address	seed	what isn't as the seed has it
# mem:ADDRESS a number in memory, arg:N an argument, ret:N what the Nth call returns, out:N:OFFSET what
# it leaves where it was given a place on the stack
""".format(MOD.name)


def level(a: Result, b: Result) -> dict[tuple[int, int], int]:
    """What is in a local that an unknown function is given: from here on compared only as far as both have the same in it.
    What follows may be another local. Returns where that is soon, and how soon."""
    apart: dict[tuple[int, int], int] = {}
    for x, y in zip(a.events, b.events):
        if x.key != y.key:
            break
        for k, (u, v) in enumerate(zip(x.args, y.args)):
            if u[0] == v[0] == "local":
                same = next((z for z, (g, h) in enumerate(zip(u[1], v[1])) if g != h), min(len(u[1]), len(v[1])))
                x.args[k] = "local", u[1][:same]
                if same < 16:
                    apart[x.site, k] = same
    return apart


def vary(p: Pair, rng: random.Random, given: dict[tuple, int], trace: list[tuple], at: int, calls: int) -> dict[tuple, int]:
    """Another input that gets to the instruction at `at`: other numbers for what is read around it,
    so that they differ from each other and aren't beyond what fits."""
    reads = [t for t in trace if t[0] == "r" and t[3] == 4]
    near = [t for t in reads if abs(t[4] - at) < rng.choice((8, 0x30, 0x80))] or reads
    out = dict(given)
    if calls and rng.random() < 0.5:        # and small ones for what it calls
        for n in rng.sample(range(calls), min(calls, rng.choice((1, 2, 4)))):
            out["ret", n] = rng.randrange(1, 40)
    if not near:
        return out
    memory = p.bodies[p.entry].memory
    for _, key, v, _, eip in rng.sample(near, min(len(near), rng.choice((1, 2, 4, 8)))):
        if HEAP <= v < HEAP + 0x20000000 and rng.random() < 0.95:
            continue        # a pointer
        if memory.get(eip, (0, False))[1] or 0x3a000000 < v < 0x4c000000:
            n = f2i(rng.choice((rng.uniform(0, 1), rng.uniform(0, 1), rng.uniform(-10, 10), rng.uniform(0, 1000))))
            if rng.random() < 0.3:
                n = rng.randrange(1, 40)        # fild
        else:
            n = rng.choice((rng.randrange(12), rng.randrange(1, 40), rng.randrange(1, 1000), v + 1, v - 1, 0)) & M32
        out[key] = n
        if key[0] == "mem" and rng.random() < 0.5:      # and what is beside it
            for d in (-4, 4):
                out.setdefault((key[0], key[1] + d), f2i(rng.uniform(0, 1)) if rng.random() < 0.5 else rng.randrange(1, 40))
    return out


def prove(p: Pair, bits: int, kept: list[Input], tries: int = 0) -> tuple[int, int, list[Input], list[str]]:
    """Changes our code one instruction at a time and sees whether the inputs found notice:
    how many do, of how many, the inputs that it takes, and the changes that live. With `tries`
    it looks for an input for those, that many times for each."""
    w = p.w
    end = w.our_functions[p.entry][0]
    o = next((k, sec) for (k, sec), a in w.loaded.items() if a <= p.entry < a + len(w.coffs[k].sections[sec - 1].data))
    start = w.loaded[o]
    relocated = {at - (p.entry - start) for at in w.coffs[o[0]].sections[o[1] - 1].relocs}
    code = bytes(w.uc.mem_read(p.entry, end - p.entry))
    # those that were kept before, so that none gets lost for a worse one; then the inputs that
    # found something new, then some of the others
    rng = random.Random(1)
    inputs = list(kept)
    inputs += [(s, given) for s, given, _, new in p.corpus if new and (s, given) not in kept]
    others = [(s, given) for s, given, _, new in p.corpus if not new]
    inputs += rng.sample(others, min(len(others), 250))
    inputs += rng.sample(p.tried, min(len(p.tried), 150))
    originals = [p.run(0, s, g, bits) for s, g in inputs]
    ours = [p.run(1, s, g, bits) for s, g in inputs]
    apart: dict[tuple[int, int], int] = {}
    for a, b in zip(originals, ours):
        apart |= level(a, b)
    keep = [n for n in range(len(inputs)) if p.compare(originals[n], ours[n], *inputs[n]) is None and originals[n].how == ours[n].how]
    caught = 0
    needed: list[int] = []
    living: list[str] = []
    covered: set[tuple[int, int]] = set()
    for n in sorted(keep, key=lambda n: -len(originals[n].edges)):
        if not originals[n].edges | ours[n].edges <= covered:
            covered |= originals[n].edges | ours[n].edges
            needed.append(n)
    keep = needed + [n for n in keep if n not in needed]
    # compare() is stricter than difference(): one that was kept and gets further stays all the same
    for n in range(len(kept)):
        if not originals[n].edges | ours[n].edges <= covered:
            covered |= originals[n].edges | ours[n].edges
            needed.append(n)
    body = p.bodies[p.entry]
    reached = [body.reached(b.edges) for b in ours]
    changes = difftest.mutants(code, p.entry, relocated)
    differs: dict[str, str] = {}
    for at, new, what in changes:
        old = bytes(w.uc.mem_read(at, len(new)))
        w.uc.mem_write(at, new)
        w.uc.ctl_remove_cache(at, at + len(new))
        lives = True
        for k, n in enumerate(keep):
            if at not in reached[n] and at in body.at:
                continue
            s, g = inputs[n]
            try:
                b = p.run(1, s, g, bits)
            except Exception:
                b = None
            if b is None or p.compare(originals[n], b, s, g) is not None or b.how != originals[n].how:
                lives = False
                if n not in needed:
                    needed.append(n)
                keep.insert(0, keep.pop(k))
                break
        w.uc.mem_write(at, old)
        w.uc.ctl_remove_cache(at, at + len(new))
        bases = [n for n in keep if at in reached[n]] if lives and tries else []
        for _ in range(tries if bases else 0):
            n = rng.choice(bases[:40])
            s, g = inputs[n]
            g = vary(p, rng, g, ours[n].trace, at, len(ours[n].events))
            a, b = p.run(0, s, g, bits), p.run(1, s, g, bits)
            parts = level(a, b)
            if (d := p.compare(a, b, s, g)) is not None or a.how != b.how:
                if d is not None and p.difference(a, b) is not None:
                    differs.setdefault(d[:60], f"DIFFER? {d[:300]} seed {s} {spelled(g)}")
                continue
            w.uc.mem_write(at, new)
            w.uc.ctl_remove_cache(at, at + len(new))
            c = p.run(1, s, g, bits)
            noticed = p.compare(a, c, s, g) is not None or a.how != c.how
            w.uc.mem_write(at, old)
            w.uc.ctl_remove_cache(at, at + len(new))
            if noticed:
                lives = False
                apart |= parts
                needed.append(len(inputs))
                keep.insert(0, len(inputs))
                inputs.append((s, g))
                originals.append(a)
                ours.append(b)
                reached.append(body.reached(b.edges))
                break
        caught += not lives
        if lives:
            living.append(what)
    living += [f"(the local that argument {k} of the call at {site:08x} points at is only compared for {same} bytes)"
               for (site, k), same in sorted(apart.items())]
    living += differs.values()
    return caught, len(changes), [inputs[n] for n in needed], living


def fmt(x: tuple) -> str:
    if x and x[0] in ("v", "s", "p") and isinstance(x[1], int):
        s = f"{x[1]:x}"
        if x[0] == "p":
            s += f"={x[2][:24]!r}"
        return s
    if x and x[0] in ("stack", "local"):
        b = [q for q in x[1]]
        return "&" + "".join("??" if q is None else f"{q:02x}" for q in b[:16])
    return str(x)


def replay(p: Pair, inputs: list[Input], bits: int) -> dict[str, tuple]:
    """Both on inputs that were kept."""
    found: dict[str, tuple] = {}
    p.runs, p.ends, p.covered = 0, Counter(), set()
    p.corpus, p.tried = [], list(inputs)
    for s, given in inputs:
        a, b = p.run(0, s, given, bits), p.run(1, s, given, bits)
        p.runs += 1
        p.ends[a.how] += 1
        p.covered |= a.edges | b.edges
        p.corpus.append((s, given, a.trace, 0))
        d = p.difference(a, b)
        if d is not None and len(found) < 20:
            found[d] = len(found), d, s, given
    p.covered &= p.all_edges[0] | p.all_edges[1]
    return found


class Job(NamedTuple):
    """What to do with each function."""
    known: dict[int, match.Equivalent]
    inputs: dict[int, list[Input]]
    search: float
    seed: int
    prove: bool
    keep: bool
    most: int
    verbose: bool


class Answer(NamedTuple):
    address: int
    agrees: bool
    text: str
    needed: list[Input]         # to notice the changes that any input notices
    reach: float = 1.0          # the share of the original's branches that were taken


WORLD: World | None = None      # made once, before the processes that share the work


def work(a: int, job: Job) -> Answer:
    """One function."""
    assert WORLD is not None
    w = WORLD
    name = job.known[a].name if a in job.known else "?"
    out: list[str] = []
    needed: list[Input] = []
    p = None
    try:
        if a in job.known and match.SOMETIMES in job.known[a].reason and w.matches(a):
            return Answer(a, True, f"   agree  {a:08x}  {name}  (matches as the headers are now)", [])
        p = Pair(w, a)
        if job.search:
            import solve        # it needs this module, by its name
            found = p.search(job.search, job.seed, start=job.inputs.get(a, []) + solve.inputs(p, job.seed))
        else:       # and as the graphics thread has the FPU
            found = replay(p, job.inputs.get(a, []), 24) or replay(p, job.inputs.get(a, []), 53)
        if not p.runs and not found:
            why = "no run of the search came to anything" if job.search else \
                f"no input is kept in tests/{MOD.name}/emulated/: --search SECONDS --keep finds some"
            return Answer(a, False, f"NO PROOF  {a:08x}  {name}  ({why})", [])
        taken = [f"{len(p.covered & e)}/{len(e)}" for e in p.all_edges]
        ends = ", ".join(f"{n} {how}" for how, n in p.ends.most_common(3))
        out.append(f"{'DIFFER' if found else 'agree':>8}  {a:08x}  {name}  ({p.runs} runs: {ends}; branches {taken[0]}, ours {taken[1]})"
                   + "".join(f"; {n}" for n in w.notes[:2]))
        if job.search:
            out += [f"            {x}" for x in sorted(p.low)]
        for _, d, s, given in sorted(found.values(), key=lambda f: f[0])[:job.most]:
            out.append(f"            {d[:400]}")
            if job.verbose:
                out.append(f"              seed {s} {spelled(given)}")
        if job.verbose and job.search:
            out.append("            not taken: " + " ".join(f"{j:08x}>{t:x}" for j, t in sorted(p.all_edges[0] - p.covered)[:60]))
        if (job.prove or job.keep) and not found:
            caught, of, needed, lives = prove(p, 53, job.inputs.get(a, []), 60 if job.search and job.keep else 0)
            out.append(f"            {caught} of {of} changes caught, by {len(needed)} inputs")
            if job.verbose:
                out += [f"                lives: {x}" for x in lives]
        edges = p.all_edges[0]
        return Answer(a, not found, "\n".join(out), needed, len(p.covered & edges) / len(edges) if edges else 1.0)
    except (Exception, SystemExit) as e:
        return Answer(a, False, f"   ERROR  {a:08x}  {name}: {type(e).__name__}: {e}", [])
    finally:
        if p is not None:
            p.close()


def in_own_process[A, B](do: Callable[[A], B], what: Sequence[A], jobs: int) -> Iterator[tuple[A, B]]:
    """x and do(x) for each, jobs at a time, in the order they end. Each in a process of its own, forked from this one: what
    has been loaded for one function (the names, the places) would change what the next is found to call."""
    context = multiprocessing.get_context("fork")
    running: dict[Any, tuple[A, Any]] = {}
    todo = list(what)[::-1]

    def one(x: A, end: Any) -> None:
        end.send(do(x))
        end.close()

    while todo or running:
        while todo and len(running) < max(jobs, 1):
            x = todo.pop()
            ours, theirs = context.Pipe(False)
            process = context.Process(target=one, args=(x, theirs))
            process.start()
            theirs.close()
            running[ours] = x, process
        ready: Any = multiprocessing.connection.wait(list(running))
        for end in ready:
            x, process = running.pop(end)
            try:
                answer = end.recv()
            except EOFError:
                process.join()
                raise SystemExit(f"{Path(sys.argv[0]).stem}: the process for {f'{x:08x}' if isinstance(x, int) else x} "
                                 f"ended with {process.exitcode} and no answer") from None
            process.join()
            yield x, answer


def main() -> int:
    global WORLD
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("addresses", nargs="*")
    ap.add_argument("--search", type=float, default=0, metavar="SECONDS")
    ap.add_argument("--keep", action="store_true")
    ap.add_argument("--prove", action="store_true")
    ap.add_argument("--tidy", action="store_true")
    ap.add_argument("--seed", type=int, default=1, help="of the search: another finds other inputs")
    ap.add_argument("--most", type=int, default=6, help="of the differences, to say")
    ap.add_argument("-j", "--jobs", type=int, default=min(match.JOBS, 8))
    ap.add_argument("-v", "--verbose", action="store_true")
    args = ap.parse_args()
    known = match.equivalents(MOD.config / "equiv.tsv")
    if args.tidy:
        tidy(known)
        return 0
    inputs = load_inputs()
    which = [int(a, 16) for a in args.addresses] or \
        ([a for a, e in known.items() if e.sure == "read"] if args.search else sorted(inputs))
    ok = True
    if not args.search and not args.addresses:
        for a in sorted(known.keys() | inputs.keys()):
            sure = known[a].sure if a in known else "not"
            if (sure == "emulated") != (a in inputs):
                ok = False
                print(f"emutest: {a:08x} is `{sure}` in equiv.tsv, but tests/{MOD.name}/emulated/ has {len(inputs.get(a, ()))} inputs for it")
    WORLD = World()
    job = Job(known, inputs, args.search, args.seed, args.prove, args.keep, args.most, args.verbose)
    agreeing = 0
    thin: list[int] = []
    for a, (_, agrees, text, needed, reach) in in_own_process(functools.partial(work, job=job), which, args.jobs):
        print(text, flush=True)
        ok &= agrees
        agreeing += agrees
        if reach < 0.5:
            thin.append(a)
        if args.keep and needed:
            keep(a, needed)
        elif args.keep and agrees:
            ok = False
            print(f"            {a:08x}: no input was worth keeping, so there is no proof: write a test")
    if not args.addresses:
        if thin:
            print(f"emutest: {len(thin)} take less than half of their branches, which proves little (a test does more): "
                  + " ".join(f"{a:08x}" for a in sorted(thin)))
        print(f"emutest: {MOD.name}: {agreeing} of {len(which)} functions agree")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
