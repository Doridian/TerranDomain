#!/usr/bin/env python3
"""A module's exports and imports, with the types their names carry (make exports).

  tools/exports.py            $TD_MODULE's tables, into build/map/<module>/:
    exports.tsv    address, mangled name, declaration
    imports.tsv    import table slot, DLL, name, declaration, uses: how many
                   times the module's .text names the slot
    slots.tsv      each exported vtable's slots: class, slot, address, name
    classes/X.h    for each class with exported members, what its declaration
                   must hold: bases (RTTI), virtual functions in slot order,
                   the other members, the static data

and a check printed: the bytes each function pops (`ret N`) against what its
name says its parameters take.

sizes.tsv has the sizes of classes: from the vector deleting destructor in the
vtable, or, for one passed by value, from the bytes popped.

The linker folded identical functions (/OPT:ICF), so one address may carry
many names: none of them says more than the others what that code is.
"""
from __future__ import annotations

import re
import struct
import sys
from collections import Counter, defaultdict
from functools import cache, cached_property
from pathlib import Path
from typing import TYPE_CHECKING, NamedTuple

sys.path.insert(0, str(Path(__file__).resolve().parent))
import demangle  # noqa: E402
import modules  # noqa: E402
import rtti  # noqa: E402
from demangle import Func, Prim, Ptr, Symbol, Tag, Type  # noqa: E402

if TYPE_CHECKING:
    import capstone


EXPORT_CLASSES = ("lle", "dx7", "dx7tnl")       # the modules that do


class Export(NamedTuple):
    address: int
    name: str


class Import(NamedTuple):
    slot: int
    dll: str
    name: str


class Base(NamedTuple):
    name: str           # as RTTI mangles it: .?AVFoo@@
    offset: int


def parse(name: str) -> Symbol | None:
    """The name's parts; None for a C name or one that can't be read (the
    linker cut one of lle's at 512 characters)."""
    if not demangle.is_mangled(name):
        return None
    try:
        return demangle.demangle(name)
    except demangle.Error:
        return None


def declaration(name: str) -> str:
    s = parse(name)
    if s is not None:
        return demangle.declaration(s)
    return "(cut off by the linker)" if demangle.is_mangled(name) else f'extern "C" {name}'


class Image:
    """A module's file, read as the loader maps it."""

    def __init__(self, mod: modules.Module) -> None:
        import pefile
        self.mod = mod
        self.pe = pefile.PE(str(mod.path), fast_load=True)
        want = [pefile.DIRECTORY_ENTRY[f"IMAGE_DIRECTORY_ENTRY_{d}"] for d in ("EXPORT", "IMPORT")]
        self.pe.parse_data_directories(directories=want)
        self.mem: bytes = self.pe.get_memory_mapped_image()

    def u32(self, a: int) -> int:
        return struct.unpack_from("<I", self.mem, a - self.mod.base)[0]

    def text_at(self, a: int) -> str:
        o = a - self.mod.base
        return self.mem[o:self.mem.index(b"\0", o)].decode("latin-1")

    def inside(self, a: int) -> bool:
        return self.mod.base <= a < self.mod.base + len(self.mem) - 4

    def in_text(self, a: int) -> bool:
        return self.mod.text[0] <= a < self.mod.text[1]

    @cached_property
    def exports(self) -> list[Export]:
        d = getattr(self.pe, "DIRECTORY_ENTRY_EXPORT", None)
        rows = [Export(self.mod.base + s.address, s.name.decode()) for s in (d.symbols if d else []) if s.name]
        return sorted(rows)

    @cached_property
    def imports(self) -> list[Import]:
        out: list[Import] = []
        for d in getattr(self.pe, "DIRECTORY_ENTRY_IMPORT", []):
            # pefile takes a DLL's name with spaces for an invalid one: read it ourselves
            dll = self.text_at(self.mod.base + d.struct.Name)
            for i in d.imports:
                out.append(Import(i.address, dll, i.name.decode() if i.name else f"#{i.ordinal}"))
        return sorted(out)

    # RTTI: the complete object locator is the pointer before the vtable
    def _locator(self, vt: int) -> int | None:
        c = self.u32(vt - 4)
        if not self.inside(c) or self.in_text(c) or self.u32(c) != 0:
            return None
        td = self.u32(c + 12)
        return c if self.inside(td) and self.text_at(td + 8).startswith(".?A") else None

    def rtti_bases(self, vt: int) -> list[Base]:
        """The direct bases of the class the vtable at vt belongs to."""
        c = self._locator(vt)
        if c is None:
            return []
        h = self.u32(c + 16)
        n, arr = self.u32(h + 8), self.u32(h + 12)
        out: list[Base] = []
        i = 1
        while i < n:
            b = self.u32(arr + 4 * i)
            out.append(Base(self.text_at(self.u32(b) + 8), self.u32(b + 8)))
            i += 1 + self.u32(b + 4)
        return out

    def vtable(self, vt: int, stops: set[int]) -> list[int]:
        """The targets of the vtable at vt, up to the next one's locator."""
        out: list[int] = []
        a = vt
        while self.in_text(self.u32(a)) and (a == vt or a not in stops):
            out.append(self.u32(a))
            a += 4
        return out


# --- the classes ----------------------------------------------------------------

class Class:
    def __init__(self, img: Image, name: str) -> None:
        self.img = img
        self.name = name
        self.members: list[tuple[int, Symbol]] = []
        self.vtable = 0
        self.slots: list[int] = []
        self.bases: list[tuple[str, int]] = []
        self.key = "class"
        self.deleting: set[int] = set()     # slots with a deleting destructor

    @property
    def primary(self) -> str | None:
        return next((n for n, o in self.bases if o == 0), None)


class Hierarchy:
    """A module's exported classes, their bases, and their vtables' slots
    named. The other modules that export classes help: a renderer's names
    say what the pure functions of lle's base classes are."""

    def __init__(self, img: Image, others: list[Image]) -> None:
        self.loose: list[tuple[int, str]] = []      # not a class's
        self.at: dict[tuple[str, int], list[Symbol]] = defaultdict(list)
        self.all: dict[tuple[str, str], Class] = {}
        for i in (img, *others):
            self._read(i, self.loose if i is img else [])
        self.classes = {n: c for (m, n), c in self.all.items() if m == img.mod.name}
        for c in self.all.values():
            c.deleting = {i for i, t in enumerate(c.slots) if is_deleting(c.img, t)}
        self.names = self._name_slots()
        self.sizes = {n: s for c in self.classes.values() for n, s in class_size(c)}

    def _read(self, img: Image, loose: list[tuple[int, str]]) -> None:
        stops = {a for a, _ in img.exports}
        for a, n in img.exports:
            s = parse(n)
            if s is None or s.cls is None:
                loose.append((a, n))
                continue
            name = s.cls.spell()
            c = self.all.setdefault((img.mod.name, name), Class(img, name))
            c.members.append((a, s))
            self.at[img.mod.name, a].append(s)
            if s.kind == "vftable":
                c.vtable = a
                c.slots = img.vtable(a, stops)
                c.bases = [(rtti_name(b.name), b.offset) for b in img.rtti_bases(a)]
            for t in tags_in(s):
                if t.name == s.cls:
                    c.key = t.key

    def base(self, c: Class) -> Class | None:
        """The primary base, where some module exports it."""
        n = c.primary
        if n is None:
            return None
        return self.all.get((c.img.mod.name, n)) or self.all.get(("lle", n))

    def chain(self, c: Class) -> list[Class]:
        """The class and its primary bases, itself first."""
        out: list[Class] = []
        n: Class | None = c
        while n is not None and n not in out:
            out.append(n)
            n = self.base(n)
        return out

    def key(self, c: Class, slot: int) -> tuple[Class, int]:
        """The slot, by the class of the chain that introduced it."""
        return [k for k in self.chain(c) if len(k.slots) > slot][-1], slot

    def _name_slots(self) -> dict[tuple[Class, int], set[str]]:
        """The signatures each slot can have. An override has the slot and the
        signature of what it overrides, so the names of every class of the
        family narrow it down where one address has many."""
        cand: dict[tuple[Class, int], set[str]] = {}
        for c in self.all.values():
            chain = {k.name for k in self.chain(c)}
            for i, t in enumerate(c.slots):
                if i in c.deleting:
                    sigs = {"~"}
                else:
                    sigs = {s.signature for s in self.at.get((c.img.mod.name, t), [])
                            if s.virtual and s.cls and s.cls.spell() in chain} - {"~"}
                if not sigs:
                    continue        # pure or not exported
                k = self.key(c, i)
                cand[k] = cand[k] & sigs if k in cand else sigs
        self._ask_imports(cand)
        # a signature belongs to one slot of a class: what one slot is, no other is
        changed = True
        while changed:
            changed = False
            for c in self.all.values():
                keys = [k for i in range(len(c.slots)) if (k := self.key(c, i)) in cand]
                sure = {next(iter(cand[k])) for k in keys if len(cand[k]) == 1}
                for k in keys:
                    if len(cand[k]) > 1 and (less := cand[k] - sure) and less != cand[k]:
                        cand[k] = less
                        changed = True
                # and one that only one slot can be, is that slot's
                where: dict[str, list[tuple[Class, int]]] = defaultdict(list)
                for k in keys:
                    for sig in cand[k]:
                        where[sig].append(k)
                own = {s.signature for _, s in c.members if s.virtual}
                for sig, ks in where.items():
                    if sig in own and len(ks) == 1 and len(cand[ks[0]]) > 1:
                        cand[ks[0]] = {sig}
                        changed = True
        return cand

    def _ask_imports(self, cand: dict[tuple[Class, int], set[str]]) -> None:
        """Where one function of lle is in several slots, the classes other
        modules derive say which is which: an inherited slot of theirs has a
        jump to the import, by its own name."""
        votes: dict[tuple[Class, int], Counter[str]] = defaultdict(Counter)
        for d in derived(self):
            for i, t in enumerate(d.slots[:len(d.base.slots)]):
                n = d.img.import_of(t)
                s = parse(n) if n else None
                if s is not None and s.virtual:
                    votes[self.key(d.base, i)][s.signature] += 1
        for k, v in votes.items():
            (sig, n), *rest = v.most_common()
            # an override that only calls another function is the same jump, but rare
            if len(cand.get(k, ())) > 1 and sig in cand[k] and all(10 * m <= n for _, m in rest):
                cand[k] = {sig}

    def slot(self, c: Class, i: int) -> set[str]:
        return self.names.get(self.key(c, i), set())

    def declared(self, c: Class, i: int, sig: str) -> Symbol | None:
        """The virtual function of a slot as some class of the family exports
        it: for a pure one, whose own name nobody exports."""
        root = self.key(c, i)
        for k in self.all.values():
            if len(k.slots) > i and self.key(k, i) == root:
                for _, s in k.members:
                    if s.virtual and s.signature == sig:
                        return s
        return None


@cache
def decoder() -> capstone.Cs:
    """One for all: making one is slow."""
    import capstone
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    md.detail = True
    return md


def code(img: Image, a: int, limit: int = 60) -> list[capstone.CsInsn]:
    """The instructions from a in a row, up to a `ret`."""
    md = decoder()
    out: list[capstone.CsInsn] = []
    o = a - img.mod.base
    for ins in md.disasm(img.mem[o:o + 16 * limit], a, limit):
        out.append(ins)
        if ins.mnemonic == "ret":
            break
    return out


class Derived(NamedTuple):
    """A class of any module, not exported by lle, on top of one that is."""
    img: rtti.Image
    name: str
    vtable: int
    slots: tuple[int, ...]
    parent: tuple[int, ...]     # the slots of its nearest base with a vtable in the same module
    base: Class                 # the nearest one that lle exports


def derived(h: Hierarchy, module: str | None = None) -> list[Derived]:
    """Every such class of the module, or of all the modules that are there."""
    lle = {plain_type(c.name).replace(" ", ""): c for (m, _), c in h.all.items() if m == "lle" and c.slots}
    out: list[Derived] = []
    for m in modules.load().values():
        if module not in (None, m.name) or not m.path.exists():
            continue
        img = rtti.read(m.name)
        tables = {v.cls: v for v in img.vtables if v.offset == 0}
        for v in tables.values():
            if m.name == "lle" and v.cls.replace(" ", "") in lle:
                continue
            chain = primary_bases(img, v.cls)
            base = next((lle[n.replace(" ", "")] for n in chain if n.replace(" ", "") in lle), None)
            if base is not None:
                parent = next((tables[n].slots for n in chain if n in tables), ())
                out.append(Derived(img, v.cls, v.address, v.slots, parent, base))
    return out


def primary_bases(img: rtti.Image, cls: str) -> list[str]:
    """The bases whose vtable the class's extends, nearest first."""
    out: list[str] = []
    n: str | None = cls
    while n is not None:
        n = next((b.name for b in img.bases.get(n, []) if b.direct and b.offset == 0), None)
        if n is not None:
            out.append(n)
    return out


@cache
def is_deleting(img: Image, a: int) -> bool:
    """Whether a is a deleting destructor (??_G or ??_E, never exported): it
    tests bit 0 or 1 of its argument at once, and pops 4 bytes."""
    head = code(img, a, 12)
    return any(i.mnemonic == "test" and i.op_str.endswith((", 1", ", 2")) for i in head) and popped(img, a) == 4


def element_size(img: Image, a: int) -> int | None:
    """The class's size, from its vector deleting destructor (??_E): it goes
    to the end of the array, this + count * size, and back by size, or gives
    size to the CRT's iterator. Both must say the same."""
    from capstone import x86
    ends: set[int] = set()
    steps: set[int] = set()
    per: dict[int, int] = {}        # register: how many times the count it holds
    cookie: set[int] = set()        # registers that point at the count, before the array
    for i in code(img, a):
        ops = i.operands
        if len(ops) == 1 and i.mnemonic == "push" and ops[0].type == x86.X86_OP_IMM and not img.inside(ops[0].imm):
            ends.add(ops[0].imm)
            steps.add(ops[0].imm)
        if len(ops) < 2 or ops[0].type != x86.X86_OP_REG:
            continue
        r = ops[0].reg
        k = ops[1].imm if ops[1].type == x86.X86_OP_IMM else None
        src = ops[1].reg if ops[1].type == x86.X86_OP_REG else None
        new: int | None = None
        mem = ops[1].mem if ops[1].type == x86.X86_OP_MEM else None
        if i.mnemonic == "mov" and mem is not None and (mem.disp == -4 or mem.disp == 0 and mem.base in cookie):
            new = 1
        elif i.mnemonic == "mov" and src is not None:
            new = per.get(src)
        elif i.mnemonic == "lea":
            m = ops[1].mem
            if m.base in per or m.index in per:
                new = per.get(m.base, 0) + per.get(m.index, 0) * m.scale
        elif i.mnemonic == "shl" and r in per and k is not None:
            new = per[r] << k
        elif i.mnemonic == "imul" and len(ops) == 3 and ops[1].reg in per:
            new = per[ops[1].reg] * ops[2].imm
        elif i.mnemonic in ("add", "sub") and src is not None and (r in per or src in per):
            new = per.get(r, 0) + per.get(src, 0) * (1 if i.mnemonic == "add" else -1)
        elif i.mnemonic in ("add", "sub") and k is not None:
            if r != x86.X86_REG_ESP:
                steps.add(k if i.mnemonic == "sub" else -k)
            new = per.get(r)
        elif i.mnemonic in ("test", "cmp"):
            continue
        cookie.discard(r)
        if i.mnemonic == "lea" and ops[1].mem.disp == -4:
            cookie.add(r)
        if new is None:
            per.pop(r, None)
        else:
            per[r] = new
            ends.add(new)
    both = {n for n in ends & steps if n > 2}
    return next(iter(both)) if len(both) == 1 else None


def rtti_name(n: str) -> str:
    """.?AVFoo@@ as the exports spell the class."""
    try:
        t = demangle.Parser(n[4:]).qualified()
    except demangle.Error:
        return n
    return t.spell()


def tags_in(s: Symbol) -> list[Tag]:
    """Every class, struct and enum the symbol's type names."""
    out: list[Tag] = []

    def walk(t: Type | None) -> None:
        if isinstance(t, Tag):
            out.append(t)
            for p in t.name.parts:
                for x in p.args or ():
                    if isinstance(x, Type):
                        walk(x)
        elif isinstance(t, Ptr):
            walk(t.to)
        elif isinstance(t, Func):
            walk(t.ret)
            for p in t.params:
                walk(p)
        elif isinstance(t, demangle.Array):
            walk(t.of)
    walk(s.type)
    return out


# --- what a function pops ----------------------------------------------------------

def size_of(t: Type, sizes: dict[str, int]) -> int | None:
    """The stack a parameter takes; None for a class whose size isn't known."""
    if isinstance(t, Prim):
        return {"double": 8, "long double": 8, "__int64": 8, "unsigned __int64": 8}.get(t.name, 4)
    if isinstance(t, Tag) and t.key != "enum":
        n = sizes.get(t.name.spell())
        return None if n is None else (n + 3) & ~3
    return 4


def hidden_result(s: Symbol) -> bool:
    """Whether the caller passes the address of the result (a class by value).
    A free function returns a small plain struct in registers instead, which
    the name can't tell."""
    r = s.func.ret
    return isinstance(r, Tag) and r.key != "enum"


def popped(img: Image, start: int) -> int | None:
    """N of the function's `ret N`, following its code; None if it only ends
    in a jump elsewhere (a tail call through a pointer) or never returns."""
    from capstone import x86
    md = decoder()
    todo, seen = [start], set[int]()
    while todo:
        a = todo.pop()
        while a not in seen and img.in_text(a):
            seen.add(a)
            ins = next(md.disasm(img.mem[a - img.mod.base:a - img.mod.base + 16], a), None)
            if ins is None:
                break
            if ins.id == x86.X86_INS_RET:
                return ins.operands[0].imm if ins.operands else 0
            if ins.group(x86.X86_GRP_JUMP):
                op = ins.operands[0]
                if op.type == x86.X86_OP_IMM:
                    todo.append(op.imm)
                if ins.id == x86.X86_INS_JMP:
                    break
            a += ins.size
    return None


class Popped(NamedTuple):
    agree: int
    differ: list[tuple[int, str, int, int]]     # address, name, says, pops
    unknown: int
    sizes: dict[str, int]


def check_popped(img: Image) -> Popped:
    sizes: dict[str, int] = {}
    todo: list[tuple[int, Symbol, int]] = []
    unknown = 0
    for a, n in img.exports:
        s = parse(n)
        if s is None or s.kind != "function":
            continue
        got = popped(img, a)
        if got is None:
            unknown += 1
        else:
            todo.append((a, s, got))
    agree, differ = 0, []
    # classes by value: the bytes the other parameters don't account for
    votes: dict[str, Counter[int]] = defaultdict(Counter)
    for a, s, got in todo:
        f = s.func
        if f.cc == "__cdecl" or f.variadic:
            continue
        known = [size_of(t, sizes) for t in f.params]
        miss = [t for t, k in zip(f.params, known) if k is None]
        if len({spell_tag(t) for t in miss}) == 1:
            left = got - sum(k or 0 for k in known) - 4 * hidden_result(s)
            votes[spell_tag(miss[0])][left // len(miss)] += 1
    for n, v in votes.items():
        if len(v) == 1:
            sizes[n] = next(iter(v))
    for a, s, got in todo:
        f = s.func
        ks = [size_of(t, sizes) for t in f.params]
        if f.cc == "__cdecl" or f.variadic:
            want = 0
        elif None in ks:
            unknown += 1
            continue
        else:
            want = sum(k or 0 for k in ks) + 4 * hidden_result(s)
        if want == got:
            agree += 1
        else:
            differ.append((a, s.mangled, want, got))
    return Popped(agree, differ, unknown, sizes)


def class_size(c: Class) -> list[tuple[str, int]]:
    """[(name, size)] of the class as its deleting destructor gives it, or []."""
    for i in c.deleting:
        n = element_size(c.img, c.slots[i])
        if n is not None:
            return [(c.name, n)]
    return []


def spell_tag(t: Type) -> str:
    assert isinstance(t, Tag)
    return t.name.spell()


# --- writing -------------------------------------------------------------------------

def plain_type(n: str) -> str:
    """A class's name as C++ writes it, from undname's spelling."""
    return re.sub(r">(?=>)", "> ", re.sub(r"\b(class|struct|union|enum) ", "", n))


def class_text(h: Hierarchy, c: Class) -> str:
    lines: list[str] = []
    bases = ", ".join(f"public {plain_type(n)}" + (f" /* +{o:#x} */" if o else "") for n, o in c.bases)
    lines += [f"{c.key} {plain_type(c.name)}{' : ' + bases if bases else ''}", "{"]

    def one(a: int, s: Symbol, note: str = "") -> str:
        n = len(h.at[c.img.mod.name, a])
        shared = f", shared by {n} names" if n > 1 else ""
        return f"    {demangle.declaration(s, tags=False, member=True)};  // {a:08x}{shared}{note}"

    base = h.base(c)
    base_slots = base.slots if base else []
    done: set[str] = set()
    size = h.sizes.get(c.name)
    if size is not None:
        lines.append(f"    // {size:#x} bytes")
    if c.slots:
        lines.append(f"    // vtable {c.vtable:08x}, {len(c.slots)} slots" +
                     (f", the first {len(base_slots)} from {plain_type(base.name)}" if base else ""))
    access = ""
    own = {s.signature: (a, s) for a, s in c.members if s.virtual}

    def under(a: str) -> None:
        nonlocal access
        if a != access:
            access = a
            lines.append(f"{a}:")

    for i, t in enumerate(c.slots):
        sigs = h.slot(c, i)
        sig = next(iter(sigs)) if len(sigs) == 1 else ""
        if sig in own:
            a, s = own[sig]
            under(s.access)
            lines.append(one(a, s, f", slot {i}" + (f": {t:08x} deletes too" if sig == "~" else "")))
            done.add(s.mangled)
        elif i >= len(base_slots) or c.img is not (base.img if base else None) or base_slots[i] != t:
            d = h.declared(c, i, sig) if sig else None
            if is_purecall(c.img, t):
                if d is not None:
                    under(d.access)
                    lines.append(f"    {demangle.declaration(d, tags=False, member=True)} = 0;"
                                 f"  // slot {i}, as {plain_type(str(d.cls))} declares it")
                else:
                    lines.append(f"    // slot {i}: pure{': ' + ' or '.join(sorted(sigs)) if sigs else ''}")
            elif not (sig == "~" and base):
                lines.append(f"    // slot {i}: {t:08x} {' or '.join(sorted(sigs)) or 'not exported'}")
    order = {"public": 0, "protected": 1, "private": 2}
    rest = sorted((m for m in c.members if m[1].kind != "vftable" and m[1].mangled not in done),
                  key=lambda m: (order[m[1].access], m[1].kind == "data", m[0]))
    group = ("", "")
    for a, s in rest:
        g = (s.access, s.kind)
        if g != group:
            group = g
            lines += ["", f"{s.access}:"]
        lines.append(one(a, s, ", slot not known" if s.virtual else ""))
    lines.append("};")
    return "\n".join(lines) + "\n"


def is_purecall(img: Image, a: int) -> bool:
    """Whether a is the jump to the CRT's _purecall."""
    o = a - img.mod.base
    if img.mem[o:o + 2] != b"\xff\x25":
        return False
    slot = struct.unpack_from("<I", img.mem, o + 2)[0]
    return any(i.slot == slot and i.name == "_purecall" for i in img.imports)


def import_thunks(img: Image) -> dict[int, int]:
    """The linker's `jmp [slot]` thunks for imports that the code calls
    directly or that a vtable holds: address, slot. The same instruction ends
    a function that tail calls an import, so only one that a call goes to or a
    pointer in the data points at counts; and a member function's only in a
    row of thunks, as the linker lays them out: alone, or two together, it's a function of the
    module's own that does nothing but call the member of its base."""
    slots = {i.slot: i.name for i in img.imports}
    lo, hi = (x - img.mod.base for x in img.mod.text)
    at: dict[int, int] = {}
    for m in re.finditer(rb"\xff\x25", img.mem[lo:hi]):
        o = lo + m.start()
        slot = struct.unpack_from("<I", img.mem, o + 2)[0]
        if slot in slots:
            at[img.mod.base + o] = slot
    called = {img.mod.base + o + 5 + struct.unpack_from("<i", img.mem, o + 1)[0]
              for o in (lo + m.start() for m in re.finditer(rb"\xe8", img.mem[lo:hi]))}
    data = img.mem[(hi + 3) & ~3:len(img.mem) & ~3]
    used = (called | {v for (v,) in struct.iter_unpack("<I", data)}) & at.keys()

    def alone(a: int) -> bool:
        s = parse(slots[at[a]])
        lo = hi = a
        while lo - 6 in used:
            lo -= 6
        while hi + 6 in used:
            hi += 6
        return s is not None and bool(s.access) and hi - lo < 12
    return {a: s for a, s in at.items() if a in used and not alone(a)}


def uses(img: Image) -> dict[int, int]:
    """How often .text has each import slot's address in it."""
    slots = {i.slot for i in img.imports}
    lo, hi = min(slots, default=0), max(slots, default=0)
    a, b = (x - img.mod.base for x in img.mod.text)
    n: Counter[int] = Counter()
    for k in range(4):
        body = img.mem[a + k:b]
        for (v,) in struct.iter_unpack("<I", body[:len(body) // 4 * 4]):
            if lo <= v <= hi and v in slots:
                n[v] += 1
    return n


def write(mod: modules.Module) -> None:
    img = Image(mod)
    out = mod.map
    out.mkdir(parents=True, exist_ok=True)
    (out / "exports.tsv").write_text("address\tmangled\tdeclaration\n" + "".join(
        f"{a:08x}\t{n}\t{declaration(n)}\n" for a, n in img.exports))
    count = uses(img)
    (out / "imports.tsv").write_text("slot\tdll\tname\tdeclaration\tuses\n" + "".join(
        f"{i.slot:08x}\t{i.dll}\t{i.name}\t{declaration(i.name)}\t{count[i.slot]}\n" for i in img.imports))
    print(f"exports: {mod.name}: {len(img.exports)} names at {len({e.address for e in img.exports})} addresses, "
          f"{len(img.imports)} imports")
    if not any(demangle.is_mangled(e.name) for e in img.exports):
        return
    others = [Image(m) for m in modules.load().values()
              if m.name in EXPORT_CLASSES and m.name != mod.name and m.path.exists()]
    h = Hierarchy(img, others)
    d = out / "classes"
    d.mkdir(exist_ok=True)
    for old in d.glob("*.h"):
        old.unlink()
    for c in h.classes.values():
        (d / (re.sub(r"[^A-Za-z0-9_]+", "_", plain_type(c.name)).strip("_") + ".h")).write_text(class_text(h, c))
    if h.loose:
        (d / "_globals.h").write_text("".join(f"{declaration(n)};  // {a:08x}\n" for a, n in h.loose))
    rows: list[str] = []
    known = total = 0
    for c in sorted(h.classes.values(), key=lambda c: c.name):
        for i, t in enumerate(c.slots):
            sigs = h.slot(c, i)
            total += 1
            known += len(sigs) == 1
            rows.append(f"{plain_type(c.name)}\t{i}\t{t:08x}\t{' | '.join(sorted(sigs))}\n")
    (out / "slots.tsv").write_text("class\tslot\taddress\tname\n" + "".join(rows))
    print(f"exports: {len(h.classes)} classes, {sum(bool(c.slots) for c in h.classes.values())} with a vtable, "
          f"{known} of {total} slots named")
    p = check_popped(img)
    sizes = h.sizes | p.sizes
    (out / "sizes.tsv").write_text("class\tbytes\n" + "".join(f"{plain_type(n)}\t{v}\n" for n, v in sorted(sizes.items())))
    print(f"exports: {p.agree} functions pop what their names say, {len(p.differ)} don't, {p.unknown} not known")
    for a, n, want, got in p.differ:
        print(f"    {a:08x} {n}: says {want}, pops {got}")


if __name__ == "__main__":
    write(modules.current())
