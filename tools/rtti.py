"""MSVC 6's RTTI, read from a module's file, and its mangled names.

Every polymorphic class compiled with /GR has, in the module's data:

  vtable[-1] -> complete object locator: signature 0, the vtable's offset in
                the object, the constructor displacement's offset, the type
                descriptor, the class hierarchy descriptor
  type descriptor: type_info's vtable, 0, the mangled name (".?AVEEUnit@@")
  class hierarchy descriptor: signature 0, attributes (1: several bases,
                2: virtual ones, 4: ambiguous), the count and the array of
                base class descriptors, the class itself first
  base class descriptor: the base's type descriptor, how many of the
                descriptors after it are its own bases, its offset in the
                object (mdisp; pdisp and vdisp for virtual bases)

So the names, the bases and their offsets are facts. Read() finds all of
them with no help from Ghidra.
"""
from __future__ import annotations

import os
import re
import struct
import sys
from functools import cache
from typing import Any, NamedTuple

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import modules  # noqa: E402


# --- mangled names

PRIMITIVE = {"C": "signed char", "D": "char", "E": "unsigned char", "F": "short", "G": "unsigned short",
             "H": "int", "I": "unsigned int", "J": "long", "K": "unsigned long", "M": "float", "N": "double",
             "O": "long double", "X": "void"}
PRIMITIVE2 = {"N": "bool", "J": "__int64", "K": "unsigned __int64", "W": "wchar_t"}
CV = {"A": "", "B": "const ", "C": "volatile ", "D": "const volatile "}


class Demangler:
    """The part of MSVC's scheme that type names and qualified names need."""

    def __init__(self, text: str) -> None:
        self.s = text
        self.i = 0
        self.names: list[str] = []
        self.types: list[str] = []

    def take(self) -> str:
        c = self.s[self.i]
        self.i += 1
        return c

    def skip(self, c: str) -> bool:
        if self.s[self.i:self.i + 1] == c:
            self.i += 1
            return True
        return False

    def remember(self, name: str) -> str:
        if name not in self.names and len(self.names) < 10:
            self.names.append(name)
        return name

    def fragment(self) -> str:
        c = self.s[self.i]
        if c.isdigit():
            self.i += 1
            return self.names[int(c)]
        if self.s.startswith("?$", self.i):
            self.i += 2
            return self.remember(self.template())
        if self.s.startswith("?%", self.i):
            # an anonymous namespace: VC6 names it after the source file's path
            end = self.s.index("@", self.i)
            path = self.s[self.i + 2:end]
            self.i = end + 1
            return self.remember("`" + re.sub(r"\d+$", "", path.split("\\")[-1]) + "'")
        if c == "?":
            raise ValueError(f"a scope this doesn't read, in {self.s}")
        end = self.s.index("@", self.i)
        name = self.s[self.i:end]
        self.i = end + 1
        return self.remember(name)

    def template(self) -> str:
        # a template's name and arguments have back-references of their own
        outer = self.names, self.types
        self.names, self.types = [], []
        name = self.fragment()
        args: list[str] = []
        while not self.skip("@"):
            if self.s.startswith("$0", self.i):
                self.i += 2
                args.append(str(self.number()))
            elif self.s[self.i].isdigit():
                args.append(self.types[int(self.take())])
            else:
                start = self.i
                t = self.type()
                if self.i - start > 1 and len(self.types) < 10:
                    self.types.append(t)
                args.append(t)
        self.names, self.types = outer
        inner = ",".join(args)
        return f"{name}<{inner}>"

    def number(self) -> int:
        sign = -1 if self.skip("?") else 1
        c = self.take()
        if c.isdigit():
            return sign * (int(c) + 1)
        v = 0
        while c != "@":
            v = v * 16 + ord(c) - ord("A")
            c = self.take()
        return sign * v

    def qualified(self) -> str:
        parts = [self.fragment()]
        while not self.skip("@"):
            parts.append(self.fragment())
        return "::".join(reversed(parts))

    def type(self) -> str:
        c = self.take()
        if c in PRIMITIVE:
            return PRIMITIVE[c]
        if c == "_":
            return PRIMITIVE2[self.take()]
        if c in "UVT":
            return self.qualified()
        if c == "W":
            self.take()  # the enum's underlying type
            return self.qualified()
        if c in "PQA":
            cv = CV[self.take()]
            return cv + self.type() + ("&" if c == "A" else "*") + ("const" if c == "Q" else "")
        raise ValueError(f"a type this doesn't read ({c}), in {self.s}")


@cache
def type_name(mangled: str) -> str:
    """The class's name from its type descriptor's: .?AVEEUnit@@ -> EEUnit."""
    if not mangled.startswith((".?AV", ".?AU", ".?AT")):
        raise ValueError(f"not a class's type descriptor: {mangled}")
    return Demangler(mangled[4:]).qualified()


class Member(NamedTuple):
    """A mangled function of a class, as far as classes need it."""
    cls: str
    name: str  # the class's own name for a constructor, ~ and it for a destructor
    kind: str  # ctor, dtor, method, other (compiler-made: closures, deleting destructors)
    virtual: bool
    signature: str  # what follows the qualified name, still mangled


# operators that can be virtual, by code
OPERATORS = {"2": "new", "3": "delete", "4": "=", "5": ">>", "6": "<<", "7": "!", "8": "==", "9": "!=", "A": "[]",
             "C": "->", "D": "*", "E": "++", "F": "--", "G": "-", "H": "+", "I": "&", "J": "->*", "K": "/", "L": "%",
             "M": "<", "N": "<=", "O": ">", "P": ">=", "Q": ",", "R": "()", "S": "~", "T": "^", "U": "|", "V": "&&",
             "W": "||", "X": "*=", "Y": "+=", "Z": "-="}


@cache
def member(mangled: str) -> Member | None:
    """A member function's class and name; None for anything else."""
    if not mangled.startswith("?"):
        return None
    d = Demangler(mangled)
    d.i = 1
    kind, name = "method", ""
    try:
        if d.s.startswith("?$", 1):
            return None  # a member template: never virtual
        if d.skip("?"):
            c = d.take()
            if c == "0":
                kind = "ctor"
            elif c == "1":
                kind = "dtor"
            elif c == "_":
                kind, name = "other", "_" + d.take()
            elif c in OPERATORS:
                name = "operator" + OPERATORS[c]
            else:
                return None
        else:
            name = d.fragment()
        if d.skip("@"):
            return None  # not a class's
        cls = d.qualified()
    except (ValueError, IndexError, KeyError):
        return None
    sig = d.s[d.i:]
    if not sig or not "A" <= sig[0] <= "X":
        return None
    own = re.sub(r"<.*", "", cls).split("::")[-1] if "<" not in cls else re.split(r"::(?![^<]*>)", cls)[-1].split("<")[0]
    if kind == "ctor":
        name = own
    elif kind == "dtor":
        name = "~" + own
    return Member(cls, name, kind, sig[0] in "EFMNUV", sig)


# --- the module's file

class Base(NamedTuple):
    name: str
    offset: int
    direct: bool


class VTable(NamedTuple):
    address: int
    cls: str
    offset: int  # of this vtable's pointer in the object
    slots: tuple[int, ...]


class Image:
    """A module's file as loaded, and what its RTTI says."""

    def __init__(self, module: modules.Module) -> None:
        import pefile
        self.module = module
        pe = pefile.PE(str(module.path), fast_load=True)
        self.im: bytes = pe.get_memory_mapped_image()
        self.base = module.base
        sections: list[Any] = list(pe.sections)
        self.data = [(self.base + s.VirtualAddress, self.base + s.VirtualAddress + s.Misc_VirtualSize)
                     for s in sections if s.Name.rstrip(b"\0") in (b".rdata", b".data")]
        pe.parse_data_directories(directories=[pefile.DIRECTORY_ENTRY["IMAGE_DIRECTORY_ENTRY_EXPORT"],
                                               pefile.DIRECTORY_ENTRY["IMAGE_DIRECTORY_ENTRY_IMPORT"]])
        self.exports: dict[int, list[str]] = {}
        exp = getattr(pe, "DIRECTORY_ENTRY_EXPORT", None)
        for e in exp.symbols if exp else ():
            if e.name and e.address:
                self.exports.setdefault(self.base + e.address, []).append(e.name.decode("latin-1"))
        # the import table's entries, by address: a function's or a datum's mangled name
        self.imports: dict[int, str] = {}
        for lib in getattr(pe, "DIRECTORY_ENTRY_IMPORT", ()):
            for i in lib.imports:
                if i.name:
                    self.imports[i.address] = i.name.decode("latin-1")
        self._read()

    def u32(self, a: int) -> int:
        return struct.unpack_from("<I", self.im, a - self.base)[0]

    def inside(self, a: int) -> bool:
        return self.base <= a < self.base + len(self.im) - 24

    def text(self, a: int) -> bool:
        lo, hi = self.module.text
        return lo <= a < hi

    def import_of(self, a: int) -> str | None:
        """What a function that is only `jmp [import]` goes to."""
        if self.text(a) and self.im[a - self.base:a - self.base + 2] == b"\xff\x25":
            return self.imports.get(self.u32(a + 2))
        return None

    def _read(self) -> None:
        im = self.im
        self.types: dict[int, str] = {}  # type descriptor -> mangled name
        for m in re.finditer(rb"\.\?A[UVT][^\0]+\0", im):
            a = self.base + m.start() - 8
            if any(lo <= a < hi for lo, hi in self.data):
                self.types[a] = m.group()[:-1].decode("latin-1")
        locators: dict[int, tuple[int, int, int]] = {}  # address -> offset, type, hierarchy
        for lo, hi in self.data:
            for a in range(lo, hi - 19, 4):
                if self.u32(a) == 0 and self.u32(a + 12) in self.types and self.inside(self.u32(a + 16)) \
                        and self.u32(self.u32(a + 16)) == 0:
                    locators[a] = (self.u32(a + 4), self.u32(a + 12), self.u32(a + 16))
        self.locators = locators
        # each class's bases, all of them, in the descriptors' order (depth first)
        self.bases: dict[str, list[Base]] = {}
        self.mangled: dict[str, str] = {type_name(t): t for t in self.types.values()}
        for _, td, chd in locators.values():
            name = type_name(self.types[td])
            attrs, n, arr = self.u32(chd + 4), self.u32(chd + 8), self.u32(chd + 12)
            if attrs & 2:
                raise ValueError(f"{name}: a virtual base, which this doesn't read")
            desc = []
            for k in range(n):
                b = self.u32(arr + 4 * k)
                desc.append((type_name(self.types[self.u32(b)]), self.u32(b + 4), self.u32(b + 8)))
            # the descriptors of a base's own bases follow it: every class seen
            # here gets its bases, also one without a vtable of its own
            for k, (cls, contained, at) in enumerate(desc):
                out: list[Base] = []
                nxt = k + 1
                for j in range(k + 1, k + 1 + contained):
                    out.append(Base(desc[j][0], desc[j][2] - at, j == nxt))
                    if j == nxt:
                        nxt = j + 1 + desc[j][1]
                old = self.bases.setdefault(cls, out)
                if old != out:
                    raise ValueError(f"{self.module.name}: two hierarchies of {cls}")
        # the vtables: what a pointer to a locator precedes
        starts = {a + 4: locators[self.u32(a)] for lo, hi in self.data for a in range(lo, hi - 7, 4)
                  if self.u32(a) in locators and self.text(self.u32(a + 4))}
        self.vtables: list[VTable] = []
        for a, (offset, td, _) in sorted(starts.items()):
            slots = []
            p = a
            while self.text(self.u32(p)):
                slots.append(self.u32(p))
                p += 4
            self.vtables.append(VTable(a, type_name(self.types[td]), offset, tuple(slots)))


@cache
def read(name: str) -> Image:
    return Image(modules.load()[name])
