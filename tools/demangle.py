#!/usr/bin/env python3
"""MSVC 6's mangled C++ names, taken apart into types (used by exports.py,
analyze.py and fcompare.py).

  tools/demangle.py NAME...     the declaration of each name
  tools/demangle.py             the same, names from stdin

A mangled name holds a member's class, access, constness, whether it's
virtual or static, the calling convention, the return and the parameter
types: demangle() returns all of it as a Symbol. Only what VC6 writes for
i386 is understood; anything else raises Error.
"""
from __future__ import annotations

import re
import sys
from collections.abc import Iterator
from dataclasses import dataclass, field, replace
from functools import cache


class Error(ValueError):
    """Not a name this demangler understands."""


# --- types --------------------------------------------------------------------

@dataclass(frozen=True)
class Type:
    const: bool = field(default=False, kw_only=True)
    volatile: bool = field(default=False, kw_only=True)


@dataclass(frozen=True)
class Prim(Type):
    name: str


@dataclass(frozen=True)
class Tag(Type):
    key: str                    # class, struct, union or enum
    name: Name


@dataclass(frozen=True)
class Ptr(Type):
    to: Type
    sigil: str = "*"            # or &
    member_of: Name | None = None


@dataclass(frozen=True)
class Array(Type):
    of: Type
    dims: tuple[int, ...]


@dataclass(frozen=True)
class Func(Type):
    cc: str                     # __cdecl, __thiscall, __stdcall, __fastcall
    ret: Type | None            # None: a constructor or destructor
    params: tuple[Type, ...]
    variadic: bool = False
    this_const: bool = False
    this_volatile: bool = False


# --- names ----------------------------------------------------------------------

@dataclass(frozen=True)
class Part:
    """One component of a qualified name."""
    text: str
    args: tuple[Type | int, ...] | None = None      # a template's
    special: str = ""       # ctor, dtor, conversion, operator, compiler ('vftable', ...), scope

    def spell(self, tags: bool = True) -> str:
        if self.args is None:
            return self.text
        a = ", ".join(str(x) if isinstance(x, int) else spell(x, tags=tags) for x in self.args)
        return f"{self.text}<{a}{' ' if a.endswith('>') and not tags else ''}>"


@dataclass(frozen=True)
class Name:
    parts: tuple[Part, ...]     # outermost first

    def spell(self, tags: bool = True) -> str:
        return "::".join(p.spell(tags) for p in self.parts)

    def __str__(self) -> str:
        return self.spell()

    @property
    def scope(self) -> Name | None:
        return Name(self.parts[:-1]) if len(self.parts) > 1 else None

    @property
    def last(self) -> Part:
        return self.parts[-1]


@dataclass(frozen=True)
class Symbol:
    mangled: str
    name: Name
    kind: str                   # function, data, vftable, string
    access: str = ""            # public, protected, private; "" for a non-member
    static: bool = False
    virtual: bool = False
    adjust: int | None = None   # an adjustor thunk's displacement of this
    type: Type | None = None    # a Func for functions
    base: tuple[Name, ...] = () # a vftable's, for a class that has several

    def __str__(self) -> str:
        return declaration(self)

    @property
    def func(self) -> Func:
        assert isinstance(self.type, Func)
        return self.type

    @property
    def cls(self) -> Name | None:
        """The class a member belongs to (None: a global, or in a namespace)."""
        return self.name.scope if self.access or self.kind == "vftable" else None

    @property
    def has_this(self) -> bool:
        return self.kind == "function" and bool(self.access) and not self.static

    @property
    def signature(self) -> str:
        """What an override shares with the function it overrides: the name,
        the parameters and the constness, without the class."""
        f = self.func
        if self.name.last.special == "dtor":
            return "~"
        p = ", ".join([spell(t) for t in f.params] + (["..."] if f.variadic else []))
        return f"{self.name.last.spell()}({p}){' const' if f.this_const else ''}"


# --- parsing --------------------------------------------------------------------

PRIMS = {"X": "void", "C": "signed char", "D": "char", "E": "unsigned char", "F": "short",
         "G": "unsigned short", "H": "int", "I": "unsigned int", "J": "long", "K": "unsigned long",
         "M": "float", "N": "double", "O": "long double"}
PRIMS_ = {"N": "bool", "J": "__int64", "K": "unsigned __int64", "W": "wchar_t"}
TAGS = {"T": "union", "U": "struct", "V": "class"}
CV = {"A": (False, False), "B": (True, False), "C": (False, True), "D": (True, True)}
CONV = {"A": "__cdecl", "C": "__pascal", "E": "__thiscall", "G": "__stdcall", "I": "__fastcall"}
OPS = {"2": "new", "3": "delete", "4": "=", "5": ">>", "6": "<<", "7": "!", "8": "==", "9": "!=",
       "A": "[]", "C": "->", "D": "*", "E": "++", "F": "--", "G": "-", "H": "+", "I": "&", "J": "->*",
       "K": "/", "L": "%", "M": "<", "N": "<=", "O": ">", "P": ">=", "Q": ",", "R": "()", "S": "~",
       "T": "^", "U": "|", "V": "&&", "W": "||", "X": "*=", "Y": "+=", "Z": "-=", "_0": "/=", "_1": "%=",
       "_2": ">>=", "_3": "<<=", "_4": "&=", "_5": "|=", "_6": "^=", "_U": "new[]", "_V": "delete[]"}
COMPILER = {"_7": "vftable", "_8": "vbtable", "_9": "vcall", "_B": "local static guard",
            "_D": "vbase dtor", "_E": "vector deleting dtor", "_F": "default ctor closure",
            "_G": "scalar deleting dtor", "_H": "vector ctor iterator", "_I": "vector dtor iterator",
            "_L": "eh vector ctor iterator", "_M": "eh vector dtor iterator", "_S": "local vftable"}


def named(op: str) -> str:
    return "operator" + (" " if op[0].isalpha() else "") + op


class Parser:
    def __init__(self, s: str) -> None:
        self.s = s
        self.i = 0
        self.names: list[Part] = []
        self.types: list[Type] = []

    # the text
    def fail(self, why: str) -> Error:
        return Error(f"{self.s!r} at {self.i}: {why}")

    def peek(self, n: int = 1) -> str:
        return self.s[self.i:self.i + n]

    def take(self, n: int = 1) -> str:
        t = self.s[self.i:self.i + n]
        if len(t) < n:
            raise self.fail("ends early")
        self.i += n
        return t

    def eat(self, t: str) -> bool:
        if self.s.startswith(t, self.i):
            self.i += len(t)
            return True
        return False

    def number(self) -> int:
        neg = self.eat("?")
        c = self.take()
        if c.isdigit():
            v = int(c) + 1
        else:
            v = 0
            while c != "@":
                if not "A" <= c <= "P":
                    raise self.fail("not a number")
                v = v * 16 + ord(c) - 65
                c = self.take()
        return -v if neg else v

    # names
    def remember(self, p: Part) -> Part:
        if len(self.names) < 10 and p not in self.names:
            self.names.append(p)
        return p

    def ident(self) -> str:
        e = self.s.find("@", self.i)
        if e <= self.i:
            raise self.fail("no identifier")
        t = self.s[self.i:e]
        if not re.fullmatch(r"[A-Za-z0-9_$.<>\-]+", t):
            raise self.fail(f"identifier {t!r}")
        self.i = e + 1
        return t

    def template(self) -> Part:
        """After ?$: the name and arguments, with back references of their own."""
        keep = self.names, self.types
        self.names, self.types = [], []
        name = self.remember(Part(self.ident())).text
        args: list[Type | int] = []
        while not self.eat("@"):
            if self.eat("$0"):
                args.append(self.number())
            else:
                args.append(self.type())
        self.names, self.types = keep
        return Part(name, tuple(args))

    def part(self) -> Part:
        """A scope's or a type's name component."""
        c = self.peek()
        if c.isdigit():
            self.take()
            if int(c) >= len(self.names):
                raise self.fail(f"no name {c}")
            return self.names[int(c)]
        if self.eat("?$"):
            return self.remember(self.template())
        if self.eat("?A"):
            self.i = self.s.index("@", self.i) + 1
            return Part("`anonymous namespace'", special="scope")
        if c == "?":        # inside a function: ?<block number>?<the function's mangled name>
            self.take()
            n = self.number()
            if self.take() != "?":
                raise self.fail("a scope that isn't a function's")
            inner = self.symbol()
            return Part(f"`{inner}'::`{n}'", special="scope")
        return self.remember(Part(self.ident()))

    def scopes(self) -> list[Part]:
        out: list[Part] = []
        while not self.eat("@"):
            out.append(self.part())
        return out[::-1]

    def qualified(self) -> Name:
        first = self.part()
        return Name((*self.scopes(), first))

    # types
    def type(self, param: bool = False) -> Type:
        start = self.i
        c = self.take()
        if param and c.isdigit():
            if int(c) >= len(self.types):
                raise self.fail(f"no type {c}")
            return self.types[int(c)]
        t = self._type(c)
        if param and self.i - start > 1 and len(self.types) < 10:
            self.types.append(t)
        return t

    def _type(self, c: str) -> Type:
        if c in PRIMS:
            return Prim(PRIMS[c])
        if c == "_":
            d = self.take()
            if d in PRIMS_:
                return Prim(PRIMS_[d])
        if c in TAGS:
            return Tag(TAGS[c], self.qualified())
        if c == "W" and self.eat("4"):
            return Tag("enum", self.qualified())
        if c in "PQRS":
            return replace(self.pointee("*"), const=c in "QS", volatile=c in "RS")
        if c in "AB":
            return replace(self.pointee("&"), volatile=c == "B")
        if c == "Y":
            dims = tuple(self.number() for _ in range(self.number()))
            return Array(self.type(), dims)
        if c == "?":        # a value with its own cv: class returned or thrown
            const, vol = CV[self.take()]
            return replace(self.type(), const=const, volatile=vol)
        if c == "$":
            if self.eat("$C"):
                const, vol = CV[self.take()]
                return replace(self.type(), const=const, volatile=vol)
            if self.eat("$A6"):
                return self.function(False)
        raise self.fail(f"type {c!r}")

    def pointee(self, sigil: str) -> Ptr:
        c = self.take()
        if c == "6":
            return Ptr(self.function(False), sigil)
        if c == "8":
            cls = self.qualified()
            return Ptr(self.function(True), sigil, cls)
        if c in "QRST":
            const, vol = CV[chr(ord(c) - 16)]
            cls = self.qualified()
            return Ptr(replace(self.type(), const=const, volatile=vol), sigil, cls)
        if c not in CV:
            raise self.fail(f"pointee {c!r}")
        const, vol = CV[c]
        to = self.type()
        return Ptr(replace(to, const=const or to.const, volatile=vol or to.volatile), sigil)

    def function(self, this: bool) -> Func:
        const, vol = CV[self.take()] if this else (False, False)
        cc = CONV.get(self.take())
        if cc is None:
            raise self.fail("calling convention")
        ret = None if self.eat("@") else self.type()
        params: list[Type] = []
        variadic = False
        if not self.eat("X"):
            while not self.eat("@"):
                if self.eat("Z"):
                    variadic = True
                    break
                params.append(self.type(param=True))
        if not self.eat("Z"):
            raise self.fail("exception specification")
        return Func(cc, ret, tuple(params), variadic, const, vol)

    # symbols
    def symbol(self) -> Symbol:
        start = self.i
        if not self.eat("?"):
            raise self.fail("not mangled")
        if self.peek(4) == "?_C@":
            return Symbol(self.s, Name((Part("`string'", special="compiler"),)), "string", type=self.string())
        special = ""
        if self.eat("?$"):
            last = self.template()
        elif self.eat("?"):
            code = self.take()
            if code == "_":
                code += self.take()
            if code in "01":
                last, special = Part(""), "ctor" if code == "0" else "dtor"
            elif code == "B":
                last, special = Part(""), "conversion"
            elif code in OPS:
                last = Part(named(OPS[code]), special="operator")
            elif code in COMPILER:
                last = Part(f"`{COMPILER[code]}'", special="compiler")
            else:
                raise self.fail(f"operator {code!r}")
        else:
            last = self.remember(Part(self.ident()))
        scope = self.scopes()
        if special in ("ctor", "dtor"):
            last = replace(scope[-1], text=("~" if special == "dtor" else "") + scope[-1].text, special=special)

        def done(kind: str, **kw: object) -> Symbol:
            return replace(Symbol(self.s[start:self.i], Name((*scope, last)), kind), **kw)

        c = self.take()
        if c in "01234":
            t = self.type()
            if (cv := self.take()) in "QRST":   # a pointer to a member: its class again
                const, vol = CV["ABCD"["QRST".index(cv)]]
                self.qualified()
            else:
                const, vol = CV[cv]
            if isinstance(t, Ptr):      # the letter repeats the pointee's
                t = replace(t, to=replace(t.to, const=t.to.const or const, volatile=t.to.volatile or vol))
            else:
                t = replace(t, const=const, volatile=vol)
            return done("data", access=("private", "protected", "public", "", "")[int(c)], static=c in "012", type=t)
        if c in "67":
            self.take()
            bases: list[Name] = []
            while not self.eat("@"):
                bases.append(self.qualified())
            return done("vftable", base=tuple(bases))
        if not "A" <= c <= "Z":
            raise self.fail(f"kind {c!r}")
        if c in "YZ":
            f = self.function(False)
            return done("function", type=f)
        k = ord(c) - 65
        access, what = ("private", "protected", "public")[k // 8], k % 8 // 2
        adjust = self.number() if what == 3 else None
        f = self.function(what != 1)
        if special == "conversion":
            assert f.ret is not None
            last = Part(f"operator {spell(f.ret)}", special=special)
        return done("function", access=access, static=what == 1, virtual=what in (2, 3), adjust=adjust, type=f)

    def string(self) -> Type:
        """??_C@_<wide><length><hash>@<text>@: only its type; the text isn't kept."""
        self.take(5)
        wide = self.take() == "1"
        n = self.number()
        self.i = len(self.s)
        return Array(Prim("unsigned short" if wide else "char", const=True), (n // 2 if wide else n,))


@cache
def demangle(mangled: str) -> Symbol:
    p = Parser(mangled)
    s = p.symbol()
    if p.i != len(mangled):
        raise p.fail("text after the end")
    return s


def is_mangled(name: str) -> bool:
    return name.startswith("?")


# --- spelling ---------------------------------------------------------------------

def spell(t: Type, inner: str = "", tags: bool = True) -> str:
    """The type around the declarator `inner`. tags: as undname does, `class`
    and `struct` spelled out and const after what it qualifies; otherwise as
    one writes C++."""
    cv = [w for w, on in (("const", t.const), ("volatile", t.volatile)) if on]
    if isinstance(t, (Prim, Tag)):
        n = t.name if isinstance(t, Prim) else t.name.spell(tags)
        if isinstance(t, Tag) and tags:
            n = f"{t.key} {n}"
        words = [n, *cv] if tags else [*cv, n]
        return " ".join(words) + (f" {inner}" if inner and inner[0] != "[" else inner)
    if isinstance(t, Ptr):
        own = t.sigil + " ".join(cv)
        if t.member_of is not None:
            own = f"{t.member_of.spell(tags)}::{own}"
        if inner and own[-1].isalpha() and (inner[0].isalnum() or inner[0] in "_~"):
            own += " "
        if isinstance(t.to, Func):
            return spell(t.to, f"({t.to.cc} {own}{inner})", tags)
        if isinstance(t.to, Array):
            return spell(t.to, f"({own}{inner})", tags)
        return spell(t.to, own + inner, tags)
    if isinstance(t, Array):
        return spell(replace(t.of, const=t.of.const or t.const), inner + "".join(f"[{d}]" for d in t.dims), tags)
    if isinstance(t, Func):
        d = inner + params(t, tags=tags) + (" const" if t.this_const else "") + (" volatile" if t.this_volatile else "")
        return d if t.ret is None else spell(t.ret, d, tags)
    raise TypeError(t)


def params(f: Func, names: Iterator[str] | None = None, tags: bool = True) -> str:
    ps = [spell(p, next(names) if names else "", tags) for p in f.params]
    if f.variadic:
        ps.append("...")
    return f"({', '.join(ps) or 'void'})"


def declaration(s: Symbol, tags: bool = True, member: bool = False) -> str:
    """The whole declaration, as undname writes it. member: as inside the
    class's braces, where the class's name and the access aren't repeated."""
    name = s.name.last.spell(tags) if member else s.name.spell(tags)
    if s.name.last.special in ("ctor", "dtor") and not tags:
        name = (name[:-len(s.name.last.spell(tags))]) + s.name.last.text
    elif s.name.last.special == "conversion" and not tags and isinstance(s.type, Func) and s.type.ret is not None:
        name = name[:-len(s.name.last.text)] + "operator " + spell(s.type.ret, tags=tags)
    if s.kind == "string":
        assert s.type is not None
        return spell(s.type, "`string'", tags)
    if s.kind == "vftable":
        return f"const {name}" + (f"{{for `{'::'.join(b.spell(tags) for b in s.base)}'}}" if s.base else "")
    head = "" if member or not s.access else f"{s.access}: "
    head += "static " if s.static else "virtual " if s.virtual else ""
    if s.kind == "data":
        assert s.type is not None
        return head + spell(s.type, name, tags)
    f = s.func
    usual = "__thiscall" if s.has_this else "__cdecl"
    cc = "" if member and f.cc == usual else f"{f.cc} "
    if s.name.last.special == "conversion":
        f = replace(f, ret=None)
    return head + spell(f, cc + name, tags)


def main() -> int:
    bad = 0
    for n in sys.argv[1:] or sys.stdin.read().split():
        try:
            print(f"{n}\t{declaration(demangle(n))}")
        except Error as e:
            print(f"{n}\t{e}")
            bad += 1
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
