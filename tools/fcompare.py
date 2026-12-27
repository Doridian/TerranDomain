#!/usr/bin/env python3
"""Compare our compiled functions with the original's (make compare).

  tools/fcompare.py OBJ                       every function in OBJ that the module
                                              exports or config/symbols.tsv names,
                                              with a FUN_ name, or that the
                                              vtables give (tools/overrides.py)
  tools/fcompare.py OBJ SYMBOL ADDRESS        one function, by its symbol in OBJ
                                              and the original's address
  -v                                          the instructions side by side

OBJ is an i386 COFF object (what VC6's cl /c writes). Each function is
disassembled from the object and from the original module ($TD_MODULE) (its size from
build/map/<module>/functions.tsv), and every operand that is an address is replaced
by what it points at: in ours the relocation's symbol, in the original the
name the export and import tables, config/symbols.tsv or the map give the
target. A C++ name is compared as the compiler mangles it, so overloads are
told apart, wherever the original's mangled name is known: an export, an import
(`__imp_?f@C@@...`, what __declspec(dllimport) compiles to), or one written so in
config/symbols.tsv. A function the linker folded has several, all of them right.
Then:

  match      same bytes, and every address names the same thing, or something
             the original hasn't named yet (-v lists those: names to add to
             config/symbols.tsv, with the match as their evidence); the
             compiler's anonymous symbols (jump tables, string literals)
             pair with the original's unnamed addresses
  reloc      same bytes, but an address names one thing in ours and another
             in the original, or a constant (a string, a float) has another
             value: check it
  NN%        the instructions' similarity (difflib), for a near miss
  cases      a near miss in which a switch's number leads to other code
  casts      one in which a dynamic_cast is to another class, or from another, by the RTTI's names
  data       not a function: a variable that starts with another value
"""
from __future__ import annotations

import argparse
import difflib
import os
import re
import struct
import sys
from bisect import bisect_left
from collections import Counter
from collections.abc import Callable
from dataclasses import dataclass
from functools import cached_property
from pathlib import Path
from typing import Any, NamedTuple

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import demangle  # noqa: E402
import exports  # noqa: E402
import modules  # noqa: E402
import overrides  # noqa: E402
import symbols  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
EXE = modules.current().path
MAP = modules.current().map / "functions.tsv"
IMAGE = modules.current().image


# --- COFF objects -------------------------------------------------------------

@dataclass
class Section:
    name: str
    data: bytes
    relocs: dict[int, tuple[int, int]]     # offset: (symbol index, type)
    code: bool


@dataclass
class Symbol:
    name: str
    value: int
    sec: int        # section number from 1; 0 undefined, -1 absolute
    func: bool
    cls: int        # storage class: 2 external, 3 static


class Function(NamedTuple):
    name: str
    sec: int        # section number, from 1
    start: int
    end: int


class Coff:
    def __init__(self, path: str | Path) -> None:
        d = Path(path).read_bytes()
        machine, nsec, _, symoff, nsym, optsz, _ = struct.unpack_from("<HHIIIHH", d, 0)
        if machine != 0x14C:
            raise SystemExit(f"fcompare: {path}: not an i386 COFF object (machine {machine:#x})")
        strtab = symoff + 18 * nsym
        self.sections: list[Section] = []
        for i in range(nsec):
            o = 20 + optsz + 40 * i
            name = d[o:o + 8].rstrip(b"\0").decode("latin-1")
            if name.startswith("/"):
                name = self._str(d, strtab + int(name[1:]))
            size, rawoff, reloff, _, nrel, _, chars = struct.unpack_from("<IIIIHHI", d, o + 16)
            relocs: dict[int, tuple[int, int]] = {}
            for k in range(nrel):
                va, si, typ = struct.unpack_from("<IIH", d, reloff + 10 * k)
                relocs[va] = (si, typ)
            self.sections.append(Section(name=name, data=d[rawoff:rawoff + size] if rawoff else b"\0" * size,
                                         relocs=relocs, code=bool(chars & 0x20)))
        self.symbols: dict[int, Symbol] = {}
        self.inline: set[int] = set()       # the sections that any object may have, too: inline functions, templates
        i = 0
        while i < nsym:
            o = symoff + 18 * i
            raw = d[o:o + 8]
            name = self._str(d, strtab + struct.unpack_from("<I", raw, 4)[0]) if raw[:4] == b"\0\0\0\0" \
                else raw.rstrip(b"\0").decode("latin-1")
            value, secno, typ, cls, aux = struct.unpack_from("<IhHBB", d, o + 8)
            self.symbols[i] = Symbol(name=name, value=value, sec=secno, func=(typ >> 4) == 2, cls=cls)
            if aux and cls == 3 and secno > 0 and name == self.sections[secno - 1].name and d[o + 18 + 14] == 2:
                self.inline.add(secno)
            i += 1 + aux

    @cached_property
    def overloaded(self) -> set[str]:
        """The plain names that several functions here have."""
        n = Counter(plain(f.name) for f in self.functions())
        return {k for k, v in n.items() if v > 1}

    def title(self, name: str) -> str:
        """The name to print: with the parameters where there are overloads."""
        t = plain(name)
        s = exports.parse(name) if t in self.overloaded else None
        return t + demangle.params(s.func, tags=False) if s is not None and s.kind == "function" else t

    @cached_property
    def statics(self) -> set[tuple[str, int]]:
        return {(s.name, s.sec) for s in self.symbols.values() if s.cls == 3}

    def is_static(self, fn: Function) -> bool:
        return (fn.name, fn.sec) in self.statics

    @staticmethod
    def _str(d: bytes, o: int) -> str:
        return d[o:d.index(b"\0", o)].decode("latin-1")

    def functions(self) -> list[Function]:
        """(name, section index, start, end) for each function defined here."""
        out: list[Function] = []
        for sec_i, sec in enumerate(self.sections, 1):
            if not sec.code:
                continue
            # external (2) and static (3) symbols in a code section start
            # functions: VC6 doesn't mark statics as functions in their type
            syms = sorted({(s.value, s.name) for s in self.symbols.values()
                           if s.sec == sec_i and s.cls in (2, 3) and not s.name.startswith((".", "$"))})
            # data in the section (switch jump tables, which VC6 puts after
            # their function's code): where absolute relocations point into it
            # a table is a run of 4-byte absolute relocations to code labels in
            # this section; it starts where the run starts
            sites = sorted(off for off, (si, typ) in sec.relocs.items()
                           if typ == 6 and si in self.symbols and self.symbols[si].sec == sec_i)
            tables = [o for i, o in enumerate(sites)
                      if i + 1 < len(sites) and sites[i + 1] == o + 4 and (i == 0 or sites[i - 1] != o - 4)]
            for k, (v, n) in enumerate(syms):
                end = syms[k + 1][0] if k + 1 < len(syms) else len(sec.data)
                end = min([t for t in tables if v < t < end] + [end])
                out.append(Function(n, sec_i, v, end))
        return out


    def vtables(self) -> dict[str, dict[int, str]]:
        """The classes' vtables here by symbol, and in each the functions by slot."""
        out: dict[str, dict[int, str]] = {}
        for s in self.symbols.values():
            if s.name.startswith("??_7") and s.sec > 0:
                relocs = self.sections[s.sec - 1].relocs
                slots = out[s.name] = {}
                while (r := relocs.get(s.value + 4 * len(slots))) is not None:
                    f = self.symbols[r[0]]
                    # ??_E that isn't here stands for ??_G (a weak symbol): no array of these is deleted
                    slots[len(slots)] = f.name.replace("??_E", "??_G", 1) if f.sec == 0 else f.name
        return out


def plain(name: str) -> str:
    """A COFF symbol as config/symbols.tsv may name it: _f -> f, @f@8 -> f,
    _f@8 -> f, ?f@Class@@... -> Class::f, ??0Class@@... -> Class::Class,
    ??_7Class@@6B@ -> Class::vftable, and ??_S, the copy of a dllimport class's
    that the compiler makes, as well."""
    if name.startswith("?"):
        try:
            n = demangle.demangle(name).name.spell(tags=False)
            for t in ("`vftable'", "`local vftable'"):
                if n.endswith("::" + t):
                    return n[:-len(t)].replace("> ", ">") + "vftable"     # as classes.tsv closes nested templates
            return n
        except demangle.Error:
            parts = name[1:].split("@@", 1)[0].split("@")
            return "::".join(reversed(parts))
    n = name[1:] if name[:1] in "_@" else name
    return re.sub(r"@\d+$", "", n)


def key(name: str) -> str:
    """A COFF symbol as this comparer names it: a C++ name stays mangled, for
    only that tells overloads apart; so does an import's (__imp_?f@@... is
    _imp_?f@@...); others are plain()."""
    if name.startswith("__imp_?"):
        return name[1:]
    if name.startswith(("?", "__real@", "$")):
        return name
    return plain(name)


def imported(name: str) -> str:
    """The key() of the import table's slot for the DLL's export `name`. An
    export that kept its decoration (Miles's and Bink's _F@8) is the symbol."""
    if name.startswith("?"):
        return key("__imp_" + name)
    if re.match(r"^_.*@\d+$", name):
        return key("__imp_" + name)
    return "_imp__" + name


def cpp(name: str) -> bool:
    return name.startswith(("?", "_imp_?"))


def same(ours: str, names: set[str], addr: int) -> bool:
    """Whether our symbol (its key()) names what the original has at addr,
    whose names are given. Mangled names must be equal; a name that isn't
    mangled (the map's, or config/symbols.tsv's Class::f) says less."""
    # the guard of a function's static variables: symbols.tsv has it without its number, as hook.py does
    ours = re.sub(r"^_?\?\$S\d+@", "?$S@", ours)
    if ours in names:
        return True
    if re.fullmatch(rf"(?:FUN|DAT)_{addr:08x}", plain(ours).rsplit("::", 1)[-1]):
        return True         # our own address name for it
    if cpp(ours) and any(cpp(y) for y in names):
        return False
    for y in names:
        # the map keeps library names as the linker spells them (_malloc),
        # a method by its last name alone, and a static function that several
        # files have by name@file
        x = plain(ours) if cpp(ours) else ours
        # classes.tsv spells a template's arguments as RTTI does (A<B*>)
        x, y = x.replace(" *", "*"), y.replace(" *", "*")
        if (x == y or x == plain(y) or x == y.split("@")[0] or x.endswith("::" + y)
                or x.lstrip("_") == y.lstrip("_")):
            return True
    return False


# --- the original ---------------------------------------------------------------

def names_in(text: str) -> list[str]:
    """Names with commas between them, which a template's arguments have too."""
    out: list[str] = []
    for part in text.split(", "):
        if out and out[-1].count("<") > out[-1].count(">"):
            out[-1] += ", " + part
        else:
            out.append(part)
    return out


def alike(evidence: str) -> list[str]:
    """The other names of a function's code, by symbols.tsv."""
    m = re.search(r"the same code as (.+), which the linker folds", evidence)
    return names_in(m[1]) if m else []


class Exe:
    def __init__(self) -> None:
        import pefile
        setattr(pefile, "MAX_SYMBOL_NAME_LENGTH", 4096)     # 512 cuts the names of maps of maps
        self.pe = pefile.PE(str(EXE), fast_load=True)
        self.sizes: dict[int, int] = {}
        self._starts: list[int] = []            # sizes' keys in order
        self.names: dict[int, str] = {}
        self.exact: dict[int, set[str]] = {}    # names as key() has them, from the tables
        if MAP.exists():
            for line in MAP.read_text().splitlines()[1:]:
                c = line.split("\t")
                a = int(c[0], 16)
                self.sizes[a] = int(c[1])
                self.names[a] = c[3]
        # identical functions the linker folded into one, by the evidence's words
        self.folded: dict[str, str] = {}        # use folded_into(): a plain name can have overloads
        self.given: dict[int, str] = {}         # config/symbols.tsv's
        classes = modules.current().config / "classes.tsv"
        for line in classes.read_text().splitlines() if classes.exists() else []:
            c = line.split("\t")
            if re.fullmatch(r"[0-9a-f]{8}", c[0]):
                self.names[int(c[0], 16)] = f"{overrides.spelled(c[1])}::vftable"
        for s in symbols.load():
            self.names[s.address] = self.given[s.address] = s.name
            self.folded.update((n, s.name) for n in alike(s.evidence))
        img = exports.Image(modules.current())
        # the exports by their full (mangled) names, overloads apart. Folding
        # gives one address many: each names it as well as the others
        self.exported: dict[str, int] = {}
        for a, n in img.exports:
            self.exact.setdefault(a, set()).add(n)
            self.exported[n] = a
        slot = {i.slot: i.name for i in img.imports}
        for a, n in slot.items():
            self.exact[a] = {imported(n)}
        for a, t in exports.import_thunks(img).items():
            self.exact[a] = {imported(slot[t]).removeprefix("_imp_").removeprefix("" if cpp(slot[t]) else "_")}
        self.addresses = {n: a for a, n in self.names.items()} | self.exported
        self.functions = {s.name: s.address for s in symbols.load() if s.kind == "func"}
        self.overrides = overrides.Overrides(classes, self.read)

    def starts(self, first: int, end: int) -> list[int]:
        """The addresses of the functions from first up to end."""
        if len(self._starts) != len(self.sizes):
            self._starts = sorted(self.sizes)
        return self._starts[bisect_left(self._starts, first):bisect_left(self._starts, end)]

    def size(self, addr: int) -> int | None:
        """A function's, by the map. Ghidra doesn't always follow a switch, and ends
        the function in it: VC6 puts the jump table right behind the code. Nor does a
        function end with a comparison, or jump past its end on a condition: the next
        one is its other part."""
        size = self.sizes.get(addr)
        if size is None:
            return None
        if size > 2 and self.read(addr + size - 2, 1) in b"\x39\x3b" and self.sizes.get(addr + size) \
                and disasm(self.read(addr, size), addr, lambda *_: None)[-1][1].startswith("cmp"):
            size += self.sizes[addr + size]
        if self.sizes.get(addr + size) and self.jumps_to(addr, size):
            size += self.sizes[addr + size]
        size = self.before_tail(addr, size)
        end = addr + size
        after = next(iter(self.starts(end, end + 0x10000)), end)
        for m in re.finditer(rb"\xff\x24[\x85\x8d\x95\x9d\xad\xb5\xbd](.{4})", self.read(addr, size), re.S):
            table = struct.unpack("<I", m.group(1))[0]
            if end <= table <= after:
                return table - addr
            # the map can have functions in between that are the switch's cases
            if end < table < addr + 0x10000 and addr < struct.unpack("<I", self.read(table, 4))[0] < table \
                    and all(self.names[a].startswith("FUN_") for a in self.starts(addr + 1, table)):
                return table - addr
        return size

    def before_tail(self, addr: int, size: int) -> int:
        """Ghidra counts a function that nobody calls, only jumps to, as a part of the one
        that jumps there, wherever it is: without it, if the jump is right before the next."""
        later = next(iter(self.starts(addr + 1, addr + size)), addr + size) - addr
        if later < size and disasm(self.read(addr, later), addr, lambda *_: None)[-1][1].startswith("jmp"):
            return later
        return size

    def jumps_to(self, addr: int, size: int) -> bool:
        """Whether the function jumps on a condition to the place right behind it."""
        data = self.read(addr, size)
        near = re.finditer(rb"\x0f[\x80-\x8f](?=(.{4}))", data, re.S)
        short = re.finditer(rb"[\x70-\x7f](?=(.))", data, re.S)
        if not any(m.end() + 4 + struct.unpack("<i", m.group(1))[0] == size for m in near) \
                and not any(m.end() + 1 + struct.unpack("b", m.group(1))[0] == size for m in short):
            return False
        there = f"\u2039{addr + size:x}\u203a"
        return any(re.match("j(?!mp)", text) and there in text
                   for _, text in disasm(data, addr, lambda _off, value, _branch: f"{value:x}"))

    def learn(self, obj: Coff) -> None:
        """Where obj's virtual functions are, by its classes' vtables."""
        for vtable, slots in obj.vtables().items():
            self.overrides.learn(vtable, slots)

    def folded_into(self, symbol: str) -> str | None:
        """The function that symbol (as COFF has it) was folded into. A plain name in the
        evidence is for all of its overloads: place() has them compared, so that one that
        isn't the same code fails, and is told apart by the mangled name."""
        return self.folded.get(symbol) or self.folded.get(plain(symbol))

    def place(self, symbol: str) -> int | None:
        """The original's address of a function of ours by its symbol, or None."""
        name = plain(symbol)
        if symbol.startswith("??_G") and "??_E" + symbol[4:] in self.functions:
            return None     # the linker took the one with the loop for arrays, from another object
        for a in (self.exported.get(key(symbol)), self.functions.get(symbol), self.functions.get(name),
                  self.functions.get(self.folded_into(symbol) or ""), self.overrides.address(name, symbol)):
            if a is not None:
                return a
        m = re.fullmatch(r"(?:\w+::)?FUN_([0-9a-f]{8})", name)
        return int(m.group(1), 16) if m else None   # an address name: the address is in it

    def read(self, addr: int, size: int) -> bytes:
        # zeros past the section's bytes in the file (.data's uninitialised end)
        return self.pe.get_data(addr - self.pe.OPTIONAL_HEADER.ImageBase, size).ljust(size, b"\0")

    def name(self, addr: int) -> str:
        # Ghidra's default names for what nobody has named yet, so our C can
        # declare `extern int DAT_00767b28;` and still compare equal
        if addr in self.exact:
            return min(self.exact[addr])
        return self.names.get(addr, f"DAT_{addr:08x}")

    def all_names(self, addr: int) -> set[str]:
        """Every name the address has. A name in config/symbols.tsv stands
        beside the tables', for C code folded with an export."""
        named = self.given if addr in self.exact else self.names
        return self.exact.get(addr, set()) | ({named[addr]} if addr in named else set())


# --- comparing --------------------------------------------------------------------

def disasm(code: bytes, base: int, addr_name: Callable[[int, int, bool], str | None],
           has_reloc: Callable[[int], bool] = lambda off: False) -> list[tuple[bytes, str]]:
    """[(bytes with addresses masked, text with addresses named)].

    Branches (jumps and calls with a target) inside the function become
    `+offset` from its start on both sides, whatever their encoding's size.
    Other branches, and every 4-byte displacement or immediate, go through
    addr_name(offset_in_function, value, is_branch), which names what the
    operand points at, or returns None if it isn't an address."""
    import capstone
    from capstone import x86
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    md.detail = True
    end = base + len(code)
    out: list[tuple[bytes, str]] = []
    for ins in md.disasm(code, base):
        b = bytearray(ins.bytes)
        off = ins.address - base
        ops: list[str] = []
        is_branch = ins.group(x86.X86_GRP_BRANCH_RELATIVE)
        for op in ins.operands:
            if op.type == x86.X86_OP_IMM:
                if is_branch:
                    t = op.imm & 0xFFFFFFFF
                    size = ins.imm_size or (ins.size - ins.imm_offset)
                    fo = ins.size - size
                    b[fo:] = b"\0" * size
                    if base <= t < end and not has_reloc(off + fo):
                        ops.append(f"+{t - base:x}")
                    else:
                        nm = addr_name(off + fo, t, True)
                        ops.append(nm if nm and nm.startswith("+") else f"‹{nm}›")
                    continue
                v = op.imm & 0xFFFFFFFF
                nm = addr_name(off + ins.imm_offset, v, False) if ins.imm_size == 4 else None
                if nm is not None:
                    b[ins.imm_offset:ins.imm_offset + 4] = b"\0\0\0\0"
                    ops.append(f"‹{nm}›")
                else:
                    ops.append(f"{op.imm:#x}")
            elif op.type == x86.X86_OP_MEM:
                m = op.mem
                parts: list[str] = []
                if m.base:
                    parts.append(ins.reg_name(m.base))
                if m.index:
                    parts.append(f"{ins.reg_name(m.index)}*{m.scale}")
                disp = m.disp & 0xFFFFFFFF
                nm = addr_name(off + ins.disp_offset, disp, False) if ins.disp_size == 4 else None
                if nm is not None:
                    b[ins.disp_offset:ins.disp_offset + 4] = b"\0\0\0\0"
                    parts.append(f"‹{nm}›")
                elif m.disp or not parts:
                    parts.append(f"{m.disp:#x}")
                seg = f"{ins.reg_name(m.segment)}:" if m.segment else ""
                ops.append(f"{op.size * 8}:{seg}[{'+'.join(parts)}]")
            elif op.type == x86.X86_OP_REG:
                ops.append(ins.reg_name(op.reg))
        text = f"{' '.join(ins.prefix_names) if hasattr(ins, 'prefix_names') else ''}{ins.mnemonic} {', '.join(ops)}".strip()
        # where a branch inside the function goes is part of what's compared
        if is_branch and ops and ops[0].startswith("+"):
            b += ops[0].encode()
        out.append((bytes(b), text))
    return out


PADDING = {"90", "cc", "8bff", "8bc0", "8bc9", "8bd2", "8bdb", "8bf6", "8d4900", "8d642400",
           "8da42400000000", "8d9b00000000", "8da4240000000000", "8d4000", "8d7600", "8dbf00000000"}


def anonymous(n: str) -> bool:
    """The compiler's own symbols: jump tables and labels ($L), string literals
    (??_C@), floating-point constants (__real@), static data ($S, $SG)."""
    return bool(re.match(r"^(\$L|\$S|\$SG|\?\?_C@|__real@|[0-9a-f]{8}$)", n))


def unnamed(n: str) -> bool:
    # Ghidra's own names, thunk_FUN_x for a function that only jumps to x among them
    return bool(re.match(r"^(thunk_)?(DAT|FUN|LAB|switchD|caseD)_[0-9a-f]+$", n))


def offsets(code: bytes) -> list[int]:
    """Where each instruction starts."""
    import capstone
    return [i[0] for i in capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32).disasm_lite(code, 0)]


def different_cases(a: list[tuple[bytes, str]], b: list[tuple[bytes, str]], at_a: list[int], at_b: list[int],
                    ways: list[list[int | None]], theirs: list[list[int | None]],
                    matcher: difflib.SequenceMatcher) -> list[tuple[int, int, int, int]]:
    """(switch, number, where ours leads, where the original leads) for the numbers that lead to
    other code. In functions that aren't the same, only where both places are known to be others:
    the instruction there is the same as another one of the other side, what follows isn't alike,
    and it isn't the same one of the switch's places, counted from the first."""
    if len(ways) != len(theirs):
        return []       # one of them has made a chain of comparisons of it
    twin = {x + i: y + i for x, y, n in matcher.get_matching_blocks() for i in range(n)}
    index_a, index_b = ({at: i for i, at in enumerate(ats)} for ats in (at_a, at_b))

    def block(side: list[tuple[bytes, str]], i: int) -> list[str]:
        out: list[str] = []
        for _, text in side[i:i + 12]:
            out.append(re.sub(r"\+[0-9a-f]+$", "", text) if text.startswith("j") else text)
            if text.startswith(("jmp", "ret")):
                break
        return out

    out: list[tuple[int, int, int, int]] = []
    for k, (ours, original) in enumerate(zip(ways, theirs), 1):
        order_a, order_b = (sorted({w for w in side if w is not None}) for side in (ours, original))
        for n, (x, y) in enumerate(zip(ours, original)):
            i, j = index_a.get(-1 if x is None else x), index_b.get(-1 if y is None else y)
            if x is None or y is None or i is None or j is None:
                continue
            if a != b and len(order_a) == len(order_b) and order_a.index(x) == order_b.index(y):
                continue
            if i in twin and twin[i] != j and block(a, i) != block(b, j):
                out.append((k, n, x, y))
    return out


def described(symbol: str) -> str | None:
    """The class's name as its RTTI has it (.?AVEEUnit@@), if symbol is the type descriptor of one."""
    m = re.fullmatch(r"\?\?_R0(\?A.*)@8", symbol)
    return "." + m[1] if m else None


def different_types(ours: list[str], original: list[str], same_bytes: bool) -> list[tuple[str, str]]:
    """(original's, ours) for the type descriptors that differ: a dynamic_cast is given two, of the class it
    makes and of the one it has. In functions that aren't the same, only which there are, not how often:
    the compiler joins equal ends of blocks."""
    if same_bytes:
        return [(y, x) for x, y in zip(ours, original) if x != y]
    more, less = sorted({*ours} - {*original}), sorted({*original} - {*ours})
    return [(" ".join(less) or "no such", " ".join(more) or "none")] if more or less else []


def switches(code: bytes, base: int, table: Callable[[int, int], int | None],
             read: Callable[[int, int], bytes]) -> list[list[int | None]]:
    """For each switch with a table, where each number leads, as an offset in the function.
    table(offset, value) is the place that an instruction's displacement means, and
    read(place, n) what is there; a table's entry is a place as well, by table(-1, place)."""
    import capstone
    from capstone import x86
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    md.detail = True
    before: list[Any] = []
    out: list[list[int | None]] = []
    for ins in md.disasm(code, base):
        op = ins.operands[0] if ins.mnemonic == "jmp" and ins.operands else None
        if op is not None and op.type == x86.X86_OP_MEM and op.mem.index and op.mem.scale == 4 and not op.mem.base:
            most, small = None, None
            for i, b in reversed(list(enumerate(before[-14:]))):
                rest = before[-14:][i + 1:]
                if small is None and b.mnemonic in ("mov", "movzx") and b.operands[1].type == x86.X86_OP_MEM \
                        and b.operands[1].size == 1 and b.disp_size == 4:
                    small = table(b.address - base + b.disp_offset, b.operands[1].mem.disp & 0xFFFFFFFF)
                if b.mnemonic == "cmp" and b.operands[1].type == x86.X86_OP_IMM and rest and rest[0].mnemonic == "ja":
                    most = b.operands[1].imm & 0xFFFFFFFF
                    break
            large = table(ins.address - base + ins.disp_offset, op.mem.disp & 0xFFFFFFFF)
            if most is not None and most < 0x1000 and large is not None:
                out.append([table(-1, large + 4 * (read(small + n, 1)[0] if small is not None else n)) for n in range(most + 1)])
        before.append(ins)
    return out


def compare(obj: Coff, fn: Function, exe: Exe, addr: int, verbose: bool = False) -> tuple[str, list[str]]:
    """The verdict, and the lines that report it."""
    name, sec_i, start, end = fn
    sec = obj.sections[sec_i - 1]
    ours_code = sec.data[start:end]

    def named(symbol: str) -> str:
        # an exported name is its address, whichever of the address's names it is
        if symbol in exe.exported:
            return exe.name(exe.exported[symbol])
        folded = exe.folded_into(symbol)
        if folded is None and symbol.startswith("?") and (at := exe.overrides.address(plain(symbol), symbol)) is not None \
                and symbol not in exe.functions and plain(symbol) not in exe.functions:
            return exe.name(at)
        return folded or key(symbol)

    def ours_name(off: int, val: int, branch: bool) -> str | None:
        r = sec.relocs.get(start + off)
        if r is None:
            if branch:  # a call to a function in the same section: no relocation
                for s_ in obj.symbols.values():
                    if s_.sec == sec_i and s_.value == start + val and s_.cls in (2, 3):
                        return named(s_.name)
                return f"{val:08x}"
            return None
        target = obj.symbols[r[0]]
        if branch and target.sec == sec_i and target.value == start:
            return "+0"     # a call to itself, as the original's side shows one
        sym = named(target.name)
        # a field of a global known by its address name (DAT_x.field): the
        # address it reaches, named as the original's side names it
        m = re.fullmatch(r"DAT_([0-9a-f]{8})", sym)
        if m and val and not branch:
            return exe.name(int(m.group(1), 16) + val)
        if val and not branch and not anonymous(sym):
            # past the symbol's start (a field, an array's end): the address it
            # reaches where the symbol's is known
            at = exe.addresses.get(sym)
            return exe.name(at + val) if at is not None else f"{sym}+{val:x}"
        return sym

    size = exe.size(addr)
    if size is None:
        size = len(ours_code)
        note = " (no size in the map: ours used)"
    else:
        note = ""
        # the map ends a function at a call it takes not to return (abort,
        # ExitThread): the rest is up to the next function
        if size < len(ours_code) and not exe.starts(addr + 1, addr + len(ours_code)) \
                and exe.read(addr + size, len(ours_code) - size) == ours_code[size:]:
            size = len(ours_code)
    orig_code = exe.read(addr, size)

    where: dict[str, int] = {}      # a name in the original's text: its address
    casts: list[str] = []           # its type descriptors, by the names in them

    def orig_name(off: int, val: int, branch: bool) -> str | None:
        if not branch and start + off not in sec.relocs and ours_code[off:off + 4] == orig_code[off:off + 4]:
            return None         # a number that only looks like an address
        if branch or IMAGE[0] <= val < IMAGE[1]:
            n = exe.name(val)
            where[n] = val
            if not branch and exe.read(val + 8, 3) == b".?A":
                casts.append(exe.read(val + 8, 512).split(b"\0")[0].decode("latin-1"))
            return n
        return None

    def constant(off: int) -> bytes | None:
        """What a relocation to a constant of ours (a literal, a float) points at."""
        r = sec.relocs.get(start + off)
        if r is None:
            return None
        t = obj.symbols[r[0]]
        # static const float kSmall: a constant with a name of ours
        named = t.cls == 3 and re.match(r"_k[A-Z]\w*$", t.name)
        if t.sec <= 0 or obj.sections[t.sec - 1].code or not (named or re.match(r"__real@|\?\?_C@|\$SG", t.name)):
            return None
        d = obj.sections[t.sec - 1].data
        ends = [s_.value for s_ in obj.symbols.values() if s_.sec == t.sec and s_.value > t.value]
        d = d[t.value:min(ends, default=len(d))]
        if named:
            at = struct.unpack_from("<I", ours_code, off)[0]     # one of its fields or elements
            here = t.value + at in obj.sections[t.sec - 1].relocs
            return None if here else d[at:at + 4]
        return d if t.name.startswith("__real@") else d[:d.find(b"\0") + 1] or d

    def elsewhere(symbol: str, at: int) -> bool:
        """Whether a function of ours is known to be at another address than at: another
        instance of the same template, or an overload, that has no name of its own yet.
        The hook would call the one that's known."""
        known = exe.place(symbol)
        # the original may call it through a jump
        code = exe.read(at, 5)
        jump = at + 5 + struct.unpack("<i", code[1:])[0] if code[0] == 0xE9 else None
        return known is not None and known not in (at, jump)

    def elsewhere_data(symbol: str, at: int | None) -> bool:
        """Whether a variable of ours with an address name, or a field of it, isn't at at.
        What's before it (its array's index less a constant) is added as a negative one."""
        m = re.match(r"\??DAT_([0-9a-f]{8})(?:@.*?)?(?:\+([0-9a-f]+))?$", symbol)
        return m is not None and at is not None and (int(m[1], 16) + int(m[2] or "0", 16)) & 0xffffffff != at

    a = disasm(ours_code, 0, ours_name, lambda off: start + off in sec.relocs)
    # the compiler's padding to the next function isn't part of this one
    # (nop, int3, and the no-op moves and leas VC6 aligns jump tables with)
    b = disasm(orig_code, addr, orig_name)
    for side in (a, b):
        while len(side) > 1 and side[-1][0].hex() in PADDING:
            side.pop()
    same_bytes = [x for x, _ in a] == [x for x, _ in b]
    proposals: dict[str, str] = {}
    conflicts: set[tuple[str, str]] = set()
    if same_bytes:
        for (_, ta), (_, tb) in zip(a, b):
            na, nb = re.findall(r"‹([^›]*)›", ta), re.findall(r"‹([^›]*)›", tb)
            for x, y in zip(na, nb):
                if elsewhere_data(x, where.get(y)):
                    conflicts.add((y, x))
                    continue
                if (x == y or same(x, exe.all_names(where[y]), where[y]) or (anonymous(x) and unnamed(y))
                        # two instances of one code, of which the evidence says so
                        or exe.folded_into(y) == x
                        # past the start of something nobody has placed yet
                        or re.search(r"\+[0-9a-f]+$", x)):
                    continue
                if unnamed(y) and not elsewhere(x, where[y]):
                    proposals[y] = x  # ours names what the original doesn't yet
                else:
                    conflicts.add((y, x))
        # the constants' names say nothing about their values: compare those
        for off in sorted(o - start for o in sec.relocs if start <= o < end and o - start + 4 <= size):
            want = constant(off)
            at = struct.unpack_from("<I", orig_code, off)[0]
            if want and IMAGE[0] <= at < IMAGE[1] and exe.read(at, len(want)) != want:
                conflicts.add((f"constant at {at:08x} ({exe.read(at, len(want)).hex()})", want.hex()))
    matcher = difflib.SequenceMatcher(None, [x for x, _ in a], [x for x, _ in b], autojunk=False)
    ratio = matcher.ratio()

    def ours_table(off: int, val: int) -> int | None:
        r = sec.relocs.get(start + off if off >= 0 else val)
        if r is None or obj.symbols[r[0]].sec != sec_i:
            return None
        to = obj.symbols[r[0]].value + struct.unpack_from("<I", sec.data, start + off if off >= 0 else val)[0]
        return to if off >= 0 else to - start

    def orig_table(off: int, val: int) -> int | None:
        return val if off >= 0 else struct.unpack("<I", exe.read(val, 4))[0] - addr

    # where a switch's numbers lead is in its table, not in the code
    ways = switches(ours_code, 0, ours_table, lambda at, n: sec.data[at:at + n])
    theirs = switches(orig_code, addr, orig_table, exe.read)
    if ways or theirs:
        wrong = different_cases(a, b, offsets(ours_code), offsets(orig_code), ways, theirs, matcher)
        conflicts |= {(f"case {n} of switch {k} goes to +{y:x}", f"to +{x:x}") for k, n, x, y in wrong}
    wrong_cases = bool(conflicts)
    # which class a dynamic_cast is to: the descriptors have no name in the original's side, but one in them
    described_here = [described(obj.symbols[r[0]].name) for off, r in sorted(sec.relocs.items()) if start <= off < end]
    conflicts |= {(f"cast has {y}", x) for y, x in
                  different_types([d for d in described_here if d], casts, same_bytes)}
    if same_bytes:
        status = "reloc" if conflicts else "match"
    else:
        status = "cases" if wrong_cases else "casts" if conflicts else f"{ratio * 100:.0f}%"
    lines = [f"{status:>6}  {addr:08x}  {obj.title(name)}{note}"]
    if verbose and proposals:
        for y, x in sorted(proposals.items()):
            lines.append(f"        name: {y} is {x}")
    if verbose and conflicts:
        for y, x in sorted(conflicts):
            lines.append(f"        differs: the original's {y}, ours {x}")
    if verbose and not same_bytes:
        ta = [t for _, t in a]
        tb = [t for _, t in b]
        for line in difflib.unified_diff(tb, ta, "original", "ours", lineterm="", n=3):
            lines.append("        " + line)
    return status, lines


def only_names(verdict: tuple[str, list[str]]) -> bool:
    """Whether a "reloc" of compare(verbose=True) is the same code whose calls go to other names."""
    differs = [l for l in verdict[1] if l.startswith("        differs: ")]
    return verdict[0] == "reloc" and all(not re.search(r"'s (?:constant at|cast has) |(?:'s |ours )\??DAT_", l) for l in differs)


def compare_data(obj: Coff, exe: Exe) -> list[str]:
    """The variables here that the module exports or config/symbols.tsv names as
    data: a line for each that starts with other bytes than the original's.
    Addresses in them aren't compared, nor the compiler's own tables."""
    named = {s.name: s.address for s in symbols.load() if s.kind == "data"}
    lines: list[str] = []
    for s in obj.symbols.values():
        if s.name.startswith(("??_", ".", "$", "__real@")) or s.cls not in (2, 3):
            continue
        address = exe.exported.get(key(s.name), named.get(s.name, named.get(plain(s.name))))
        if address is None:
            continue
        if s.sec > 0 and not obj.sections[s.sec - 1].code:
            section = obj.sections[s.sec - 1]
            end = min([o.value for o in obj.symbols.values() if o.sec == s.sec and o.value > s.value],
                      default=len(section.data))
            ours, relocs = bytearray(section.data[s.value:end]), section.relocs
        elif s.sec == 0 and s.value:        # not initialised: the linker's to place, this big
            ours, relocs = bytearray(s.value), {}
        else:
            continue
        original = bytearray(exe.read(address, len(ours)))
        for at in relocs:
            if s.sec > 0 and s.value <= at < s.value + len(ours):
                ours[at - s.value:at - s.value + 4] = original[at - s.value:at - s.value + 4] = b"\0\0\0\0"
        if ours != original:
            at = next(i for i, (x, y) in enumerate(zip(ours, original)) if x != y) & ~3
            lines.append(f"  data  {address:08x}  {plain(s.name)}: at +{at:x} the original starts with "
                         f"{original[at:at + 8].hex()}, ours with {ours[at:at + 8].hex()}")
    return lines


def report(verdict: tuple[str, list[str]]) -> str:
    print("\n".join(verdict[1]))
    return verdict[0]


def whole(path: Path, exe: Exe, verbose: bool, facts: bool) -> list[str]:
    """Every function and variable of an object, printed; each one's verdict. exe learns the object's classes.
    facts: what tools/audit.py needs is kept beside it."""
    obj = Coff(path)
    exe.learn(obj)
    results: list[str] = []
    placed: dict[Function, tuple[int, str]] = {}
    for fn in obj.functions():
        a = exe.place(fn[0])
        if a is None:
            print(f"     -            {plain(fn[0])} (not exported, not in config/symbols.tsv)")
            continue
        results.append(report(compare(obj, fn, exe, a, verbose)))
        placed[fn] = a, results[-1]
    if facts:
        import audit
        audit.save(path, audit.facts(obj, path, placed, exe.overrides.learned))
    for line in compare_data(obj, exe):
        print(line)
        results.append("data")
    return results


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("obj")
    ap.add_argument("symbol", nargs="?")
    ap.add_argument("address", nargs="?")
    ap.add_argument("-v", "--verbose", action="store_true")
    ap.add_argument("--facts", action="store_true", help="keep what tools/audit.py needs beside OBJ")
    args = ap.parse_args()
    if not EXE.exists():
        raise SystemExit("fcompare: no the original module ($TD_MODULE): run make import")
    exe = Exe()
    results: list[str] = []
    if args.symbol:
        obj = Coff(args.obj)
        exe.learn(obj)
        fns = obj.functions()
        fn = [f for f in fns if f[0] == args.symbol] or [f for f in fns if plain(f[0]) == args.symbol]
        if not fn:
            raise SystemExit(f"fcompare: no function {args.symbol} in {args.obj}: {[f[0] for f in fns]}")
        addr = int(args.address, 16)
        if len(fn) > 1:     # overloads: the one the address exports, else all
            fn = [f for f in fn if f.name in exe.exact.get(addr, set())] or fn
        results += [report(compare(obj, f, exe, addr, args.verbose)) for f in fn]
    else:
        results = whole(Path(args.obj), exe, args.verbose, args.facts)
    return 0 if results and all(r == "match" for r in results) else 1


if __name__ == "__main__":
    sys.exit(main())
