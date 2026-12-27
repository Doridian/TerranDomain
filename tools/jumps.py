#!/usr/bin/env python3
"""Whether an equivalent asks what the original asks, and goes the same way (make match).

  tools/jumps.py [ADDRESS...]     the module's equivalents ($TD_MODULE), or these
  -v                              every difference, with the questions that led there
  --hints                         as make match shows it: what isn't in config/<module>/jumps.tsv, which has the
                                  differences that were looked at and are none; results are kept in build/jumps/
  --prove [ADDRESS...]            each conditional jump of ours turned round: which of them it finds
  --check                         the same for a few functions, where it has to find so many (the self-test)

Both functions are run side by side on symbols instead of numbers: "the field at +8 of the
second argument", "what the third call of X gave". A conditional jump asks a question about them,
and both sides go on with the same answer, yes and no in turn. So every branch is reached,
which made-up inputs don't manage (tools/emutest.py), and it doesn't matter in which order,
in which registers or how often something is asked. Then they have to call the same functions
with the same arguments, leave the same in memory, and return the same.

What it says is a hint, not a verdict: two ways to compute one number can look like
two numbers. A question that only one side asks is named with its place; "the other way round"
means that the two agree if one answer is turned round, and that has always been a mistake.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import random
import re
import struct
import sys
import time
from collections import Counter, deque
from collections.abc import Callable, Iterable
from functools import lru_cache, partial
from pathlib import Path
from typing import Any, NamedTuple

sys.path.insert(0, str(Path(__file__).resolve().parent))
import demangle  # noqa: E402
import emutest  # noqa: E402
import fcompare  # noqa: E402
import match  # noqa: E402
from capstone import x86  # noqa: E402

M32 = 0xFFFFFFFF
Expr = Any              # an int, or a tuple: ("+", constant, ((term, factor), ...)), ("M", address, size), ...
# whose jumps --check turns round: 0044b30d had one so, which bytes, the emulator and 14 recordings let through
# (how many it has to find at least: some turned round change nothing)
CHECKED = {"ee": {0x0044b30d: 28, 0x00615e6a: 7, 0x005a00ed: 5, 0x0045dc5c: 34}}
SP: Expr = ("SP",)
STATES = 4000           # places looked at in one function
VISITS = 40             # and how often one place, with other answers behind it
JCC = {"je": "e", "jne": "ne", "jl": "l", "jge": "ge", "jle": "le", "jg": "g", "jb": "b", "jae": "ae", "jbe": "be",
       "ja": "a", "js": "s", "jns": "ns", "jp": "p", "jnp": "np", "jo": "o", "jno": "no"}
LOW = {"al": "eax", "bl": "ebx", "cl": "ecx", "dl": "edx"}
HIGH = {"ah": "eax", "bh": "ebx", "ch": "ecx", "dh": "edx"}
HALF = {"ax": "eax", "bx": "ebx", "cx": "ecx", "dx": "edx", "si": "esi", "di": "edi", "bp": "ebp"}


@lru_cache(maxsize=200000)
def spelled(e: Expr) -> str:
    return repr(e)


# --- expressions

MOST = 400                                              # of a number's parts; one with more is only a name
MEASURED: dict[int, tuple[Expr, int, int]] = {}         # by its id: itself, how many parts, and a hash of all


def measured(e: Expr) -> tuple[Expr, int, int]:
    """Looks at each part once, however often it occurs: a checksum has 2^n of them."""
    known = MEASURED.get(id(e))
    if known is None:
        parts = [measured(x)[1:] if isinstance(x, tuple) else (1, hash(x)) for x in e]
        known = MEASURED[id(e)] = e, sum(n for n, _ in parts), hash(tuple(h for _, h in parts))
    return known


def short(e: Expr) -> Expr:
    if isinstance(e, tuple):
        _, n, name = measured(e)
        if n > MOST:
            return "long", name
    return e


def lin(e: Expr) -> tuple[int, dict[Expr, int]]:
    if isinstance(e, int):
        return e & M32, {}
    if e[0] == "+":
        return e[1], dict(e[2])
    return 0, {e: 1}


def total(c: int, terms: dict[Expr, int]) -> Expr:
    c &= M32
    left = {t: k & M32 for t, k in terms.items() if k & M32}
    if not left:
        return c
    if c == 0 and len(left) == 1 and next(iter(left.values())) == 1:
        return next(iter(left))
    return "+", c, tuple(sorted(left.items(), key=lambda x: spelled(x[0])))


def add(a: Expr, b: Expr, k: int = 1) -> Expr:
    c, t = lin(a)
    d, u = lin(b)
    for e, n in u.items():
        t[e] = t.get(e, 0) + n * k
    return total(c + d * k, t)


def times(a: Expr, k: int) -> Expr:
    c, t = lin(a)
    return total(c * k, {e: n * k for e, n in t.items()})


def both(op: str, a: Expr, b: Expr) -> Expr:
    """An operation whose sides may change places."""
    return (op, *sorted((a, b), key=spelled))


def outcomes(e: Expr) -> tuple[Expr, int, int] | None:
    """For a sum with nothing in it but one yes or no: that, and the number for no and for yes."""
    c, terms = lin(e)
    if len(terms) == 1:
        (t, k), = terms.items()
        if t[0] == "bool":
            return t, c, (c + k) & M32
    return None


def of_bool(two: tuple[Expr, int, int], f: Callable[[int], int]) -> Expr:
    t, no, yes = two
    return total(f(no), {t: f(yes) - f(no)})


def low(e: Expr, n: int = 1, at: int = 0) -> Expr:
    """n bytes of a number, from the one at at."""
    if isinstance(e, int):
        return e >> 8 * at & (1 << 8 * n) - 1
    if e[0] == "M" and e[2] >= n + at:
        return "M", add(e[1], at), n
    if at == 0 and (two := outcomes(e)) is not None:
        return of_bool(two, lambda x: x & (1 << 8 * n) - 1)
    if e[0] == "low" and e[2] >= n + at:
        return low(e[1], n, e[3] + at)
    if e[0] == "bool" and at == 0:
        return e
    if e[0] in ("argument", "filled") and e[-1] >= n + at and (at == 0 or e[0] == "filled"):
        return (e[0], e[1], n) if e[0] == "argument" else (e[0], e[1], e[2] + at, n)
    if e[0] == "in" and at < e[3] <= at + n and at == 0:
        return e[1] if e[3] == n else ("low", e, n, at)
    if e[0] == "in" and at >= e[3]:
        return low(e[2], n, at)
    if e[0] == "&" and isinstance(e[1], int) and at == 0:
        return conj(low(e[2], n), e[1] & (1 << 8 * n) - 1)
    return "low", e, n, at


def put_low(old: Expr, new: Expr, n: int) -> Expr:
    """old with its lowest n bytes replaced."""
    if isinstance(old, int) and old >> 8 * n == 0:
        return new                      # as movzx would have it
    if isinstance(old, tuple) and old[0] == "in" and old[3] <= n:
        old = old[2]
    return "in", new, old, n


def chain(op: str, a: Expr, b: Expr) -> Expr:
    """A sum or a product of floats, in any order: the rounding isn't looked at."""
    parts: list[Expr] = []
    for e in (a, b):
        parts += e[1:] if isinstance(e, tuple) and e[0] == op else [e]
    return (op, *sorted(parts, key=spelled))


def conj(a: Expr, b: Expr) -> Expr:
    if isinstance(a, int) and isinstance(b, int):
        return a & b
    if isinstance(a, int):
        a, b = b, a
    if isinstance(b, int):
        if b == 0:
            return 0
        if b == M32:
            return a
        if (two := outcomes(a)) is not None:
            return of_bool(two, lambda x: x & b)
        if a[0] == "&" and isinstance(a[1], int):
            return conj(a[2], a[1] & b)
        if b == 0xFF:
            return low(a)
        if b == 0xFFFF:
            return low(a, 2)
        return "&", b, a
    return both("&", a, b) if a != b else a


def signed(c: int) -> int:
    return c - (1 << 32) if c >> 31 else c


class Atom(NamedTuple):
    """A question about numbers, with yes or no for an answer."""
    kind: str           # e: a is 0. l, b: a < b, signed or not. fl, fe, fu: a < b, a == b, not comparable
    a: Expr
    b: Expr = 0


Answer = tuple[Any, bool]       # an Atom, and whether it's meant so or denied; or (None, what it is)


def is_zero(e: Expr) -> Answer:
    for _ in range(16):
        if isinstance(e, int):
            return None, e == 0
        if e[0] == "low" and e[1][0] == "bool":
            e = e[1]
        if e[0] == "bool":
            return (e[1], not e[2]) if e[1] is not None else (None, not e[2])
        if e[0] == "&" and isinstance(e[1], int):
            mask, of = e[1], e[2]
            byte = next((n for n in range(4) if mask & ~(0xFF << 8 * n) & M32 == 0), None)
            if isinstance(of, tuple) and of[0] == "sar" and isinstance(of[2], int):
                e = conj(of[1], mask << of[2] & M32)
                continue
            if byte is not None and (byte or not (of[0] in ("M", "low") and of[2] == 1)):
                rest = low(of, 1, byte)
                smaller = mask >> 8 * byte
                e = rest if smaller == 0xFF else ("&", smaller, rest)
                if byte == 0 and rest[0] == "low" and rest[1] == of:
                    break
                continue
        if e[0] == "sar" and isinstance(e[2], int):
            e = conj(e[1], M32 << e[2] & M32)
            continue
        if e[0] == "neg":
            e = e[1]
            continue
        break
    c, terms = lin(e)
    if len(terms) == 1:
        (t, k), = terms.items()
        if t[0] == "bool":
            no, yes = c == 0, (c + k) & M32 == 0
            return (None, no) if no == yes else (t[1], t[2] == yes) if t[1] is not None else (None, yes if t[2] else no)
        if k & 1:           # odd factors have an inverse: x * k + c is 0 for one x
            return Atom("e", add(t, c * pow(k, -1, 1 << 32))), True
    first = min(terms, key=spelled)
    if terms[first] >> 31:
        e = times(e, -1)
    return Atom("e", e), True


def less(a: Expr, b: Expr, kind: str) -> Answer:
    """a < b."""
    if a == b:
        return None, False
    if isinstance(a, int) and isinstance(b, int):
        return None, (signed(a) < signed(b) if kind == "l" else a < b)
    if isinstance(a, int):          # c < b: not b < c + 1
        if a == (0x7FFFFFFF if kind == "l" else M32):
            return None, False
        atom, yes = less(b, (a + 1) & M32, kind)
        return atom, not yes
    if isinstance(b, int) and kind == "b":
        if b == 0:
            return None, False
        if b == 1:
            return is_zero(a)
        if a[0] == "bool":
            return None, True
    return Atom(kind, a, b), True


def float_question(a: Expr, b: Expr, kind: str) -> Answer:
    if kind != "fl" and spelled(b) < spelled(a):
        a, b = b, a
    return Atom(kind, a, b), True


def flip(q: Answer) -> Answer:
    return q[0], not q[1]


# --- what a function does

class End(Exception):
    pass


class Unknown(Exception):
    pass


class Frame(NamedTuple):
    back: int


# what it did, the last thing first: ("read", address, size), ("call", what, the how manyth of it, its name), ("way", jump, where to)
Log = Any


class Side:
    """One of the two functions on its way: where it is, and what everything is."""
    __slots__ = ("w", "pair", "pc", "regs", "stack", "heap", "flags", "fpu", "frames", "count", "calls", "asked", "given", "compared", "loose", "sizes",
                 "log")

    def __init__(self, pair: emutest.Pair, pc: int) -> None:
        self.w, self.pair, self.pc = pair.w, pair, pc
        self.regs: dict[str, Expr] = {r: ("start", r) for r in ("eax", "ebx", "ecx", "edx", "esi", "edi", "ebp")}
        self.regs["esp"] = SP
        self.stack: dict[int, tuple[Expr, int]] = {}
        self.heap: dict[Expr, Expr] = {}
        self.flags: tuple = ("none",)
        self.fpu: list[Expr] = []
        self.frames: tuple[int, ...] = ()
        self.count: dict[Any, int] = {}
        self.calls = 0
        self.loose = False      # it has called something that is inline in the other: its numbers are other ones from here on
        self.compared: tuple[Expr, Expr] | None = None      # by the FPU
        self.asked: tuple[tuple[Atom, int], ...] = ()
        self.given: dict[int, Expr] = {}        # where a call was given the place of a local: what it is now
        self.sizes: dict[int, int] = {}         # and how big that is, or 0
        self.log: Log = None

    def copy(self) -> Side:
        s = object.__new__(Side)
        for n in ("w", "pair", "pc", "flags", "frames", "calls", "asked", "compared", "loose", "log"):
            setattr(s, n, getattr(self, n))
        for n in ("regs", "stack", "heap", "count", "given", "sizes"):
            setattr(s, n, dict(getattr(self, n)))
        s.fpu = list(self.fpu)
        return s

    # numbers in and out

    def address(self, i: Any, o: Any) -> Expr:
        m = o.mem
        e: Expr = m.disp & M32
        if m.base:
            e = add(e, self.regs[i.reg_name(m.base)])
        if m.index:
            e = add(e, self.regs[i.reg_name(m.index)], m.scale)
        return e

    def constant(self, a: int, n: int) -> int | None:
        """What is at a place that nobody writes to."""
        w = self.w
        fixed = w.inside(a) and not w.is_data(a) and a not in w.slots or emutest.OURS <= a < w.next and a not in w.private \
            or w.in_engine(a)
        return int.from_bytes(w.read(a, n), "little") if fixed else None

    def load(self, at: Expr, n: int, real: bool = False) -> Expr:
        c, terms = lin(at)
        if terms == {SP: 1}:
            return self.local(signed(c), n)
        if not terms:
            if c in self.w.slots:
                t = self.w.imported_at(c)
                return "import", t
            known = self.constant(c, n)
            if known is not None:
                if real and n == 8:
                    v = struct.unpack("<d", known.to_bytes(8, "little"))[0]
                    try:
                        short = struct.pack("<f", v)
                    except OverflowError:
                        return "double", known
                    return int.from_bytes(short, "little") if struct.unpack("<f", short)[0] == v else ("double", known)
                return known
        if len(terms) == 1 and (t := next(iter(terms)))[0] == "result" and terms[t] == 1 and t in self.count \
                and (signed(c) in (0, 4) or self.returns_object(t[1])):
            return self.local(self.count[t] + signed(c), n)
        if (at, n) in self.heap:
            return self.heap[at, n]
        for wide in (4, 2):
            if wide > n and (at, wide) in self.heap:
                return low(self.heap[at, wide], n)
        self.log = self.log, ("read", at, n)
        return "M", at, n

    def returns_object(self, key: tuple) -> bool:
        f = emutest.Callee(self.w.name(key[1])).func if key[0] == "to" else None
        return f is not None and isinstance(f.ret, demangle.Tag) and f.ret.key != "enum"

    def local(self, at: int, n: int) -> Expr:
        for back in range(4):
            v = self.stack.get(at - back)
            if v is not None and v[1] >= back + n:
                return v[0] if v[1] == n else low(v[0], n, back)
        v = self.stack.get(at)
        if v is not None:
            return "in", v[0], ("rest",), v[1]
        near = max((p for p in self.given if p <= at), default=None)
        if at > 0 and near != at:
            return "argument", at, n
        if near is None or 0 < self.sizes.get(near, 0) <= at - near:
            return ("unset",)
        return "filled", self.given[near], at - near, n

    def store(self, at: Expr, n: int, v: Expr) -> None:
        v = short(v)
        c, terms = lin(at)
        if terms == {SP: 1}:
            self.stack[signed(c)] = v, n
        else:
            self.heap[at, n] = v

    def get(self, i: Any, o: Any) -> Expr:
        if o.type == x86.X86_OP_IMM:
            return o.imm & ((1 << 8 * o.size) - 1)
        if o.type == x86.X86_OP_MEM:
            if o.mem.segment:
                return "segment", o.mem.disp
            return self.load(self.address(i, o), o.size)
        r = i.reg_name(o.reg)
        if r in self.regs:
            return self.regs[r]
        if r in LOW:
            return low(self.regs[LOW[r]])
        if r in HIGH:
            return low(self.regs[HIGH[r]], 1, 1)
        if r in HALF:
            return low(self.regs[HALF[r]], 2)
        raise Unknown(f"register {r}")

    def put(self, i: Any, o: Any, v: Expr) -> None:
        v = short(v)
        if o.type == x86.X86_OP_MEM:
            if not o.mem.segment:
                self.store(self.address(i, o), o.size, v)
            return
        r = i.reg_name(o.reg)
        if r in self.regs:
            self.regs[r] = v
            if r == "esp":
                self.forget()
        elif r in LOW:
            self.regs[LOW[r]] = put_low(self.regs[LOW[r]], v, 1)
        elif r in HALF:
            self.regs[HALF[r]] = put_low(self.regs[HALF[r]], v, 2)
        elif r in HIGH:
            self.regs[HIGH[r]] = "high", self.regs[HIGH[r]], v
        else:
            raise Unknown(f"register {r}")

    def forget(self) -> None:
        """What is below the stack's end is gone."""
        c, terms = lin(self.regs["esp"])
        if terms != {SP: 1}:
            raise Unknown("the stack")
        for d in (self.stack, self.given):
            for at in [a for a in d if a < signed(c)]:
                del d[at]

    def move_stack(self, by: int) -> None:
        self.regs["esp"] = add(self.regs["esp"], by)
        if by > 0:
            self.forget()

    def push(self, v: Expr) -> None:
        self.move_stack(-4)
        self.store(self.regs["esp"], 4, v)

    # questions

    def question(self, cc: str) -> Answer:
        """What a condition asks of the flags."""
        f = self.flags
        if cc in ("ne", "ge", "g", "ae", "a", "ns", "np", "no"):
            return flip(self.question({"ne": "e", "ge": "l", "g": "le", "ae": "b", "a": "be", "ns": "s", "np": "p", "no": "o"}[cc]))
        if f[0] == "cmp":
            _, a, b, n = f
            if n < 4 and cc == "e":
                a, b = (v[1] if isinstance(v, tuple) and v[0] == "signed" and v[2] == n else v for v in (a, b))
            if cc == "e":
                return is_zero(add(a, b, -1)) if n == 4 or isinstance(a, int) and isinstance(b, int) else \
                    is_zero(a) if b == 0 else (Atom("e", both("=", a, b)), True) if not isinstance(b, int) else (Atom("e", add(a, b, -1)), True)
            if n < 4 and cc in ("l", "le", "s"):
                wide = [struct.unpack("<i", struct.pack("<i", (v ^ 1 << 8 * n - 1) - (1 << 8 * n - 1)))[0] & M32 if isinstance(v, int)
                        else ("signed", v, n) for v in (a, b)]
                a, b = wide
            if cc == "s":
                return less(add(a, b, -1), 0, "l")
            if cc in ("l", "le"):
                return less(a, b, "l") if cc == "l" else flip(less(b, a, "l"))
            if cc in ("b", "be"):
                return less(a, b, "b") if cc == "b" else flip(less(b, a, "b"))
        if f[0] == "is":            # a result: of and, or, dec ...
            _, v, n = f
            if cc == "e":
                return is_zero(v)
            if cc in ("s", "l"):
                return less(v if n == 4 else ("signed", v, n), 0, "l")
            if cc == "le":
                return flip(less(0, v if n == 4 else ("signed", v, n), "l"))
            if cc == "b":
                return None, False
            if cc == "be":
                return is_zero(v)
        if f[0] == "carry" and cc == "b":
            return f[1]
        if f[0] == "carry" and cc == "e":
            return is_zero(f[2])
        if f[0] == "real":          # fcom; fnstsw ax; sahf: the carry is "less or not comparable"
            _, a, b = f
            if cc == "b":
                return float_question(a, b, "fl")
            if cc == "be":
                return flip(float_question(b, a, "fl"))
            if cc == "e":
                return float_question(a, b, "fe")
            if cc == "p":
                return float_question(a, b, "fu")
        if f[0] == "word":          # test ah, N
            _, a, b, mask = f
            if cc == "e":
                if mask & 0x41 == 0x41:
                    return float_question(b, a, "fl")
                if mask & 0x41 == 1:
                    return flip(float_question(a, b, "fl"))
                if mask & 0x41 == 0x40:
                    return flip(float_question(a, b, "fe"))
        raise Unknown(f"a condition {cc} after {f[0]}")

    def boolean(self, q: Answer) -> Expr:
        return int(q[1]) if q[0] is None else ("bool", q[0], q[1])

    # one instruction

    def st(self, n: int = 0) -> Expr:
        return self.fpu[-1 - n] if n < len(self.fpu) else ("fpu", n - len(self.fpu))

    def real(self, i: Any, m: str) -> None:
        ops = i.operands
        o = ops[0] if ops else None

        def value(o: Any, whole: bool) -> Expr:
            if o.type == x86.X86_OP_MEM:
                v = self.load(self.address(i, o), o.size, not whole)
                return ("int", v) if whole else v
            return self.st(o.reg - x86.X86_REG_ST0)

        def pop() -> None:
            if self.fpu:
                self.fpu.pop()

        def replace(n: int, v: Expr) -> None:
            while len(self.fpu) <= n:
                self.fpu.insert(0, ("fpu", len(self.fpu)))
            self.fpu[-1 - n] = v

        if m in ("fnstcw", "fldcw", "fnclex", "wait", "fwait"):
            return
        if m in ("fldz", "fld1", "fldpi"):
            self.fpu.append({"fldz": 0, "fld1": 0x3F800000, "fldpi": ("pi",)}[m])
        elif m in ("fld", "fild"):
            self.fpu.append(value(o, m == "fild"))
        elif m in ("fst", "fstp", "fist", "fistp"):
            v = self.st()
            if m.startswith("fi"):
                v = ("round", v) if not (isinstance(v, tuple) and v[0] == "int") else v[1]
            assert o is not None
            if o.type == x86.X86_OP_MEM:
                self.store(self.address(i, o), o.size, v)
            else:
                replace(o.reg - x86.X86_REG_ST0, v)
            if m.endswith("p"):
                pop()
        elif m == "fxch":
            n = o.reg - x86.X86_REG_ST0 if o is not None and len(ops) == 1 else ops[-1].reg - x86.X86_REG_ST0 if ops else 1
            a, b = self.st(), self.st(n)
            replace(n, a)
            replace(0, b)
        elif m in ("fchs", "fabs", "fsqrt", "fcos", "fsin", "frndint"):
            v = self.st()
            replace(0, v ^ 0x80000000 if m == "fchs" and isinstance(v, int) else v[1] if m == "fchs" and v[0] == "fchs" else (m, v))
        elif m.startswith(("fcom", "fucom", "ficom", "ftst")):
            b = 0 if m == "ftst" else self.st(1) if not ops else value(ops[-1], m.startswith("fi"))
            self.compared = self.st(), b
            for _ in range(m.count("p", 4) if not m.startswith("ftst") else 0):
                pop()
        elif m in ("fnstsw", "fstsw"):
            if self.compared is None:
                raise Unknown("a status word")
            self.regs["eax"] = ("status", *self.compared)
        elif arithmetic := re.match(r"f(i?)(add|sub|mul|div)(r?)(p?)$", m):
            whole, op, back, popped = arithmetic.groups()
            to = 0
            if o is None:
                to, other = 1, self.st()
            elif o.type == x86.X86_OP_MEM:
                other = value(o, bool(whole))
            elif popped or len(ops) == 2 and ops[0].reg != x86.X86_REG_ST0:
                to, other = o.reg - x86.X86_REG_ST0, self.st()
            else:
                other = value(ops[-1], False)
            a, b = self.st(to), other
            if back:
                a, b = b, a
            replace(to, chain("f" + op, a, b) if op in ("add", "mul") else chain("fadd", a, minus(b)) if op == "sub" else ("fdiv", a, b))
            if popped or o is None:
                pop()
        else:
            raise Unknown(m)

    def step(self) -> tuple | None:
        """One instruction; what it means for the outside, if anything: ("ask", question, where to if so, else),
        ("call", ...), ("switch", number, table), ("return",)."""
        i = self.pair.ins.get(self.pc)
        if i is None:
            raise Unknown(f"no code at {self.pc:08x}")
        m = i.mnemonic
        ops = i.operands
        nxt = i.address + i.size
        self.pc = nxt
        regs = self.regs
        if m.startswith("rep"):
            m, _, what = m.partition(" ")
            m = "rep " + (what or i.op_str)
        if 0xD8 <= i.bytes[0] <= 0xDF or m in ("wait", "fwait"):
            self.real(i, m)
            if self.fpu:
                self.fpu[-1] = short(self.fpu[-1])
        elif m == "mov":
            self.put(i, ops[0], self.get(i, ops[1]))
        elif m == "push":
            v = self.get(i, ops[0])
            self.push(v if ops[0].size == 4 or not isinstance(v, int) else v)
        elif m == "pop":
            v = self.load(regs["esp"], 4)
            self.move_stack(4)
            self.put(i, ops[0], v)
        elif m == "lea":
            self.put(i, ops[0], self.address(i, ops[1]))
        elif m == "movzx":
            self.put(i, ops[0], self.get(i, ops[1]))
        elif m == "movsx":
            v = self.get(i, ops[1])
            half = 1 << 8 * ops[1].size - 1
            self.put(i, ops[0], ((v ^ half) - half) & M32 if isinstance(v, int) else ("signed", v, ops[1].size))
        elif m in ("add", "sub", "cmp"):
            a, b = self.get(i, ops[0]), self.get(i, ops[1])
            n = ops[0].size
            v = add(a, b, 1 if m == "add" else -1)
            if n < 4:
                v = low(v, n)
            self.flags = ("cmp", a, b, n) if m != "add" else ("is", v, n)
            if m != "cmp":
                self.put(i, ops[0], v)
        elif m in ("inc", "dec"):
            v = add(self.get(i, ops[0]), 1 if m == "inc" else -1)
            v = v if ops[0].size == 4 else low(v, ops[0].size)
            self.flags = ("is", v, ops[0].size)
            self.put(i, ops[0], v)
        elif m == "neg":
            v = self.get(i, ops[0])
            self.flags = ("carry", flip(is_zero(v)), v)
            self.put(i, ops[0], times(v, -1) if ops[0].size == 4 else low(times(v, -1), ops[0].size))
        elif m == "not":
            self.put(i, ops[0], add(times(self.get(i, ops[0]), -1), -1))
        elif m == "sbb":
            carry = self.question("b")
            v = add(add(self.get(i, ops[0]), self.get(i, ops[1]), -1), self.boolean(carry), -1)
            v = v if ops[0].size == 4 else low(v, ops[0].size)
            self.flags = ("carry", carry, v) if ops[0].reg == ops[1].reg else ("is", v, 4)
            self.put(i, ops[0], v)
        elif m == "adc":
            v = add(add(self.get(i, ops[0]), self.get(i, ops[1])), self.boolean(self.question("b")))
            self.flags = ("is", v, 4)
            self.put(i, ops[0], v)
        elif m in ("and", "test"):
            a, b = self.get(i, ops[0]), self.get(i, ops[1])
            if isinstance(a, tuple) and a[0] == "low" and a[1][0] == "status" and isinstance(b, int):
                self.flags = ("word", a[1][1], a[1][2], b)
            else:
                v = conj(a, b)
                self.flags = ("is", v, ops[0].size)
                if m == "and":
                    self.put(i, ops[0], v)
        elif m in ("or", "xor"):
            a, b = self.get(i, ops[0]), self.get(i, ops[1])
            if m == "xor" and a == b:
                v = 0
            elif isinstance(a, int) and isinstance(b, int):
                v = a | b if m == "or" else a ^ b
            elif m == "or" and any(isinstance(x, int) and x | -1 << 8 * ops[0].size == -1 for x in (a, b)):
                v = (1 << 8 * ops[0].size) - 1
            elif b == 0 or a == 0 or m == "or" and a == b:
                v = a if b == 0 or a == b else b
            else:
                v = both(m, a, b)
            self.flags = ("is", v, ops[0].size)
            self.put(i, ops[0], v)
        elif m in ("shl", "sar", "shr"):
            a = self.get(i, ops[0])
            b = self.get(i, ops[1]) if len(ops) > 1 else 1
            if m == "shl" and isinstance(b, int):
                v = times(a, 1 << (b & 31))
            elif isinstance(a, int) and isinstance(b, int):
                v = (signed(a) if m == "sar" else a) >> (b & 31) & M32
            else:
                v = (m, a, b)
            self.flags = ("is", v, ops[0].size)
            self.put(i, ops[0], v)
        elif m == "imul":
            if len(ops) == 1:
                regs["eax"], regs["edx"] = both("*", regs["eax"], self.get(i, ops[0])), both("*high", regs["eax"], self.get(i, ops[0]))
            else:
                a, b = self.get(i, ops[-2]), self.get(i, ops[-1])
                self.put(i, ops[0], times(a, b) if isinstance(b, int) else times(b, a) if isinstance(a, int) else both("*", a, b))
            self.flags = ("none",)
        elif m == "mul":
            regs["eax"], regs["edx"] = both("*", regs["eax"], self.get(i, ops[0])), both("*uhigh", regs["eax"], self.get(i, ops[0]))
            self.flags = ("none",)
        elif m == "cdq":
            regs["edx"] = "sign", regs["eax"]
        elif m in ("idiv", "div"):
            a, b = regs["eax"], self.get(i, ops[0])
            regs["eax"], regs["edx"] = (m, a, b), (m + "%", a, b)
            self.flags = ("none",)
        elif m == "sahf":
            v = low(regs["eax"], 1, 1)
            if not (isinstance(v, tuple) and v[0] == "low" and v[1][0] == "status"):
                raise Unknown("flags from ah")
            self.flags = ("real", v[1][1], v[1][2])
        elif m.startswith("set"):
            self.put(i, ops[0], self.boolean(self.question(JCC["j" + m[3:]])))
        elif m == "xchg":
            a, b = self.get(i, ops[0]), self.get(i, ops[1])
            self.put(i, ops[0], b)
            self.put(i, ops[1], a)
        elif m == "leave":
            regs["esp"] = regs["ebp"]
            self.forget()
            regs["ebp"] = self.load(regs["esp"], 4)
            self.move_stack(4)
        elif m in ("movsd", "movsb", "movsw", "stosd", "stosb", "stosw") or m.startswith("rep "):
            self.string(m)
        elif m in ("nop", "cld"):
            pass
        elif m == "jmp":
            o = ops[0]
            if o.type == x86.X86_OP_IMM:
                self.pc = o.imm & M32
                if self.pc not in self.pair.ins:
                    # a jump to another function: a call, and the end
                    at = self.w.through(self.pc)
                    self.pc = nxt
                    return "call", at, None, self.stack_pops(at), True
            elif o.type == x86.X86_OP_MEM and o.mem.scale == 4 and not o.mem.base:
                return "switch", regs[i.reg_name(o.mem.index)], o.mem.disp & M32
            else:
                t = self.get(i, o)
                if isinstance(t, tuple) and t[0] == "import":
                    return "call", t[1], None, 0, True
                return "call", None, t, 0, True
        elif m in JCC:
            q, to, on = self.question(JCC[m]), ops[0].imm & M32, nxt
            return ("ask", q, on, to) if i.address == TURNED else ("ask", q, to, on)
        elif m == "call":
            s = self.pair.sites[i.address]
            t = self.get(i, ops[0]) if ops[0].type != x86.X86_OP_IMM else None
            at = self.w.through(ops[0].imm & M32) if t is None else t[1] if isinstance(t, tuple) and t[0] == "import" else None
            if at is not None and (at in self.w.our_functions or at in self.pair.stepped) and at in self.pair.bodies and len(self.frames) < 12:
                self.push(("back",))
                self.frames += (nxt,)
                self.pc = at
                return None
            return "call", at, t, s.pops or 0, False, s.float_result
        elif m == "ret":
            if not self.frames:
                return ("return",)
            self.move_stack(4 + (ops[0].imm if ops else 0))
            self.pc = self.frames[-1]
            self.frames = self.frames[:-1]
        else:
            raise Unknown(f"{m} {i.op_str}")
        return None

    def stack_pops(self, at: int) -> int:
        return self.w.pops(at) or 0

    def string(self, m: str) -> None:
        r = self.regs
        n = {"d": 4, "w": 2, "b": 1}[m.rstrip()[-1] if not m.endswith("]") else "d"] if not m.startswith("rep") else \
            4 if "dword" in m or m.endswith("d") else 2 if m.endswith("w") or " word" in m else 1
        times_ = r["ecx"] if m.startswith("rep") else 1
        fill = "stos" in m or m.startswith("rep") and "eax" in m or ", al" in m
        if isinstance(times_, int) and times_ <= 64:
            for k in range(times_):
                self.store(add(r["edi"], k * n), n, low(r["eax"], n) if fill and n < 4 else r["eax"] if fill else self.load(add(r["esi"], k * n), n))
        else:
            self.store(r["edi"], n, "many", )
        by = times(times_, n)
        r["edi"] = add(r["edi"], by)
        if not fill:
            r["esi"] = add(r["esi"], by)
        if m.startswith("rep"):
            r["ecx"] = 0


def minus(e: Expr) -> Expr:
    if isinstance(e, tuple) and e[0] == "fadd":
        return chain("fadd", *(minus(x) for x in e[1:])) if len(e) == 3 else ("fadd", *sorted((minus(x) for x in e[1:]), key=spelled))
    return e ^ 0x80000000 if isinstance(e, int) and e else e[1] if isinstance(e, tuple) and e[0] == "fchs" else ("fchs", e)


# --- the two together

Ranges = tuple[tuple[int, int], ...]        # from, to and with, in order


def ring(first: int, last: int) -> Ranges:
    """The numbers from first on up to last, past 2^32 if need be."""
    first, last = first & M32, last & M32
    return ((first, last),) if first <= last else ((0, last), (first, M32))


def common(x: Ranges, y: Ranges) -> Ranges:
    return tuple((max(a, c), min(b, d)) for a, b in x for c, d in y if max(a, c) <= min(b, d))


def rest(x: Ranges) -> Ranges:
    out, at = [], 0
    for a, b in x:
        if a > at:
            out.append((at, a - 1))
        at = b + 1
    return (*out, *(((at, M32),) if at <= M32 else ()))


def within(a: Atom) -> tuple[Expr, Ranges] | None:
    """For a question about one unknown number: that, and what it is if the answer is yes."""
    if a.kind not in ("e", "l", "b") or not isinstance(a.b, int):
        return None
    c, terms = lin(a.a)
    if len(terms) != 1 or next(iter(terms.values())) != 1:
        return None
    first, last = {"e": (0, 0), "l": (1 << 31, a.b - 1), "b": (0, a.b - 1)}[a.kind]
    return next(iter(terms)), ring(first - c, last - c)


class Known:
    """The answers given so far on this way."""

    def __init__(self) -> None:
        self.ranges: dict[Expr, Ranges] = {}
        self.facts: dict[Atom, bool] = {}
        self.values: dict[Expr, int] = {}

    def copy(self) -> Known:
        k = Known()
        k.facts, k.values, k.ranges = dict(self.facts), dict(self.values), dict(self.ranges)
        return k

    def value(self, e: Expr) -> int | None:
        c, terms = lin(e)
        for t, k in terms.items():
            if t not in self.values:
                return None
            c += self.values[t] * k
        return c & M32

    def possible(self, t: Expr) -> Ranges:
        return self.ranges.get(t) or ((0, (1 << 8 * (t[2] if t[0] in ("M", "low") else 4)) - 1),)

    def simpler(self, q: Answer) -> Answer:
        """The question with what is known put in."""
        for _ in range(4):
            a, yes = q
            if a is None or a.kind not in ("e", "l", "b") or a in self.facts:
                return q
            if isinstance(a.a, tuple) and a.a[0] == "=":
                x, y = (self.settled(e) for e in a.a[1:])
                if not isinstance(x, int) and not isinstance(y, int):
                    return q
                r = is_zero(add(x, y, -1))
                q = r[0], r[1] == yes
                continue
            x, y = (self.known_parts(e) for e in (a.a, a.b))
            r = is_zero(x) if a.kind == "e" else less(x, y, a.kind)
            if r[0] is not None and r[0].kind in ("l", "b") and (one := within(r[0])) is not None:
                # where only one number is left, or all but one, it asks for that one
                left = common(self.possible(one[0]), one[1])
                other = common(self.possible(one[0]), rest(one[1]))
                for ways, meant in ((left, True), (other, False)):
                    if len(ways) == 1 and ways[0][0] == ways[0][1]:
                        r = Atom("e", add(one[0], -ways[0][0] & M32)), r[1] == meant
                        break
            r = r[0], r[1] == yes
            if r == q:
                break
            q = r
        return q

    def settled(self, e: Expr, depth: int = 0) -> Expr:
        """A number with the answers put in: of the yes or no in it, and what is known to be a number."""
        if isinstance(e, int) or depth > 3:
            return e
        if e in self.values:
            return self.values[e]
        if e[0] == "bool":
            said = self.answer(e[1]) if e[1] is not None else True
            return e if said is None else int(said == e[2])
        if e[0] == "&":
            return conj(*(self.settled(x, depth + 1) for x in e[1:]))
        if e[0] == "low":
            return low(self.settled(e[1], depth + 1), e[2], e[3])
        if e[0] == "M":
            return "M", self.settled(e[1], depth + 1), e[2]
        c, terms = lin(e)
        if e[0] != "+":
            return e
        out: Expr = c
        for t, k in terms.items():
            out = add(out, times(self.settled(t, depth + 1), k))
        return out

    def open_question(self, e: Expr) -> Atom | None:
        two = outcomes(self.settled(e))
        return two[0][1] if two is not None else None

    def known_parts(self, e: Expr) -> Expr:
        c, terms = lin(e)
        if not any(t in self.values for t in terms):
            return e
        left = {}
        for t, k in terms.items():
            if t in self.values:
                c += self.values[t] * k
            else:
                left[t] = k
        return total(c, left)

    @staticmethod
    def sides(e: Expr) -> list[tuple[Expr, Expr]]:
        """x and y, and the other way round, if e is x - y."""
        c, terms = lin(e)
        if c or sorted(terms.values()) != [1, M32]:
            return []
        x, y = sorted(terms, key=lambda t: terms[t])
        return [(x, y), (y, x)]

    def answer(self, a: Atom) -> bool | None:
        if a in self.facts:
            return self.facts[a]
        if a.kind in ("e", "l", "b"):
            x, y = self.value(a.a), self.value(a.b)
            if x is not None and y is not None:
                return x == 0 if a.kind == "e" else signed(x) < signed(y) if a.kind == "l" else x < y
            if a.kind != "e" and self.facts.get(Atom(a.kind, a.b, a.a)):
                return False
            if a.kind == "e" and any(self.facts.get(Atom(k, x, y)) for k in "lb" for x, y in self.sides(a.a)):
                return False
            if (one := within(a)) is not None:
                have = self.possible(one[0])
                if not common(have, one[1]):
                    return False
                if not common(have, rest(one[1])):
                    return True
        elif a.kind in ("fl", "fe"):
            # not a number is left out: less one way round means not less the other way round
            if a.kind == "fl" and (self.facts.get(Atom("fl", a.b, a.a)) or self.equal(a)):
                return False
            if a.kind == "fe" and (self.facts.get(Atom("fl", a.a, a.b)) or self.facts.get(Atom("fl", a.b, a.a))):
                return False
        elif a.kind == "fu":
            return False
        return None

    def equal(self, a: Atom) -> bool:
        return bool(self.facts.get(Atom("fe", *sorted((a.a, a.b), key=spelled))))

    def learn(self, a: Atom, yes: bool) -> None:
        self.facts[a] = yes
        if (one := within(a)) is not None:
            t, ways = one
            self.ranges[t] = left = common(self.possible(t), ways if yes else rest(ways))
            if len(left) == 1 and left[0][0] == left[0][1]:
                self.values[t] = left[0][0]


class Difference(NamedTuple):
    what: str           # calls, returns, memory, arguments, contents (of a local that is passed on), ends
    original: str
    ours: str
    at: tuple[int, int]         # where the two are
    only: tuple[tuple[Atom, int], ...]          # what only the original asked on the way there, and where
    only_ours: tuple[tuple[Atom, int], ...]
    last: tuple[Atom, bool] | None              # the last question both asked, and its answer


def extent(t: demangle.Type | None) -> int:
    return emutest.CONTAINERS.get(t.name.last.text) or emutest.width(t) if isinstance(t, demangle.Tag) else emutest.width(t) if t is not None else 0


@lru_cache(maxsize=None)
def written(native: str) -> tuple[int, ...]:
    """How many bytes a function may change where its object and each of its arguments point."""
    c = emutest.Callee(native)
    if c.func is None:
        return ()
    own = 0 if c.func.this_const else emutest.SIZES.get(c.cls) or emutest.CONTAINERS.get(c.cls.partition("<")[0].removeprefix("std::"), 0)
    out = [own if c.has_this else 0]
    if isinstance(c.func.ret, demangle.Tag) and c.func.ret.key != "enum":
        out.append(extent(c.func.ret))          # where the caller wants it
    for p in c.func.params:
        out.append(0 if not isinstance(p, demangle.Ptr) or p.to.const else extent(p.to))
        out += [0] * (max(emutest.width(p), 4) // 4 - 1)
    return tuple(out)


class Walk:
    def __init__(self, pair: emutest.Pair, states: int = STATES) -> None:
        self.p, self.w = pair, pair.w
        self.most = states
        self.any: random.Random | None = None           # to get to the ends of long ones as well: not one way after the other
        self.ends: list[tuple[Log, Known]] = []         # each way through the original to its end
        self.unfinished: list[tuple[Log, Known]] = []   # and those that were given up
        self.found: dict[tuple, Difference] = {}
        self.unknown: set[str] = set()
        self.states = 0
        self.loose = 0          # how often it went on without looking at the numbers
        self.ways: set[tuple[int, int]] = set()         # each jump and where it went
        # small functions of the engine's that one side calls more often: inline in the other. What they do isn't known here
        x, y = pair.calls
        self.here_and_there = {t for t in x.keys() | y.keys() if x[t] != y[t] and not self.w.inside(t) and t not in pair.stepped
                               and re.match(r"\?\?|\?(Get|Set|Is|Make|Copy|DistanceTo|Rotate|Translate)", self.w.name(t))}

    def unseen(self, first: int, end: int) -> list[int]:
        """The conditional jumps that went only one way, or none."""
        went = Counter(at for at, _ in self.ways)
        return [at for at in sorted(self.p.ins) if first <= at < end and self.p.ins[at].mnemonic in JCC and went[at] < 2]

    def callee(self, s: Side, at: int | None, t: Expr) -> tuple:
        if at is not None:
            return "to", at
        if isinstance(t, tuple) and t[0] == "M":
            c, terms = lin(t[1])
            if len(terms) == 1 and next(iter(terms))[0] == "M":
                return "slot", c
        return ("through",)

    @staticmethod
    def junk(e: Expr) -> bool:
        """What nobody has set: a register at the start, a part of a pointer (an empty allocator is copied as one byte)."""
        return isinstance(e, tuple) and (e[0] in ("unset", "lost") or e[0] == "start" and e[1] != "ecx"
                                         or e[0] == "low" and e[1][0] in ("start", "unset", "lost", "+") and e[2] == 1)

    def alike(self, a: int, b: int) -> bool:
        """Whether two functions of the original's are one but for what they call: two instances of a template
        that calls itself, which the linker can't fold."""
        n = self.w.exe.size(a) if self.w.inside(a) else None
        if not n or not self.w.inside(b) or self.w.exe.size(b) != n:
            return False
        x, y = ([(i.mnemonic, "" if i.mnemonic == "call" or i.mnemonic[0] == "j" else i.op_str)
                 for i in self.w.md.disasm(self.w.read(at, n), at)] for at in (a, b))
        return x == y

    def equal(self, a: Expr, b: Expr, depth: int = 0) -> bool:
        """The same number, as far as one can say: places on the stack and our own constants' are taken for the same."""
        if a == b or self.junk(a) or self.junk(b):
            return True
        if isinstance(a, tuple) and a[0] == "in" or isinstance(b, tuple) and b[0] == "in":
            n = min(e[3] for e in (a, b) if isinstance(e, tuple) and e[0] == "in")
            return self.equal(low(a, n), low(b, n), depth + 1)
        ca, ta = lin(a)
        cb, tb = lin(b)
        if ta.get(SP) == 1 and tb.get(SP) == 1:
            return True
        ours = emutest.OURS <= cb < self.w.next
        if ours and not tb and not ta:
            return self.w.inside(ca)
        if depth > 30 or isinstance(a, int) or isinstance(b, int) or a[0] != b[0] or len(a) != len(b):
            return False
        if a[0] == "filled":        # what a call left in a local: where it is depends on the locals around it,
            sizes = [self.room(e[1]) for e in (a, b)]           # unless it's known how much of it is the call's
            return a[1][2:] == b[1][2:] and a[2:] == b[2:] if all(sizes) else True
        if a[0] == "+":
            return len(a[2]) == len(b[2]) and a[1] == b[1] and all(x[1] == y[1] and self.equal(x[0], y[0], depth + 1) for x, y in zip(a[2], b[2]))
        return all(self.equal(x, y, depth + 1) if isinstance(x, tuple) and isinstance(y, tuple) else x == y for x, y in zip(a[1:], b[1:]))

    def room(self, given: tuple) -> int:
        """How much a call may have changed where this argument of it points; 0 if nobody knows."""
        _, key, _, k = given
        reach = written(self.w.name(key[1])) if key[0] == "to" else ()
        return reach[k] if k < len(reach) else 0

    def pointed_at(self, native: str, a: Side, b: Side, x: list[tuple[Expr, Expr]], known: Known) -> None:
        """What is in the locals whose places a function is given that only reads them."""
        c = emutest.Callee(native)
        if c.func is None:
            return
        reads = [(emutest.SIZES.get(c.cls, 0) if c.func.this_const else 0, "the object")]
        if isinstance(c.func.ret, demangle.Tag) and c.func.ret.key != "enum":
            reads.append((0, ""))
        for n, p in enumerate(c.func.params):
            reads.append((emutest.width(p.to) if isinstance(p, demangle.Ptr) and p.to.const else 0, f"argument {n + 1}"))
            reads += [(0, "")] * (max(emutest.width(p), 4) // 4 - 1)
        for (size, what), (u, v) in zip(reads, x):
            (cu, tu), (cv, tv) = lin(u), lin(v)
            if tu != {SP: 1} or tv != {SP: 1}:
                continue
            for q in range(0, size, 4):
                n = min(4, size - q)
                i, j = known.settled(a.local(signed(cu) + q, n)), known.settled(b.local(signed(cv) + q, n))
                if not self.equal(i, j) and (known.value(i) is None or known.value(i) != known.value(j)):
                    self.differ("contents", f"{fcompare.plain(native)}: {what} has {self.show(i)} at +{q:x}", self.show(j), a, b, known)
                    return

    def advance(self, s: Side, known: Known) -> tuple:
        """On to the next thing that isn't clear."""
        for _ in range(4000):
            before = s.pc
            r = s.step()
            if r is None:
                continue
            if r[0] == "ask":
                q, to, on = r[1:]
                atom, yes = known.simpler(q)
                if atom is None:
                    s.pc = to if yes else on
                    self.ways.add((before, s.pc))
                    s.log = s.log, ("way", before, s.pc)
                    continue
                if not any(a == atom for a, _ in s.asked):
                    s.asked += ((atom, before),)
                said = known.answer(atom)
                if said is None:
                    s.pc = before
                    return "ask", atom
                s.pc = to if said == yes else on
                self.ways.add((before, s.pc))
                s.log = s.log, ("way", before, s.pc)
                continue
            if r[0] == "switch":
                e, table = r[1:]
                v = known.value(e)
                small = None
                if v is None and isinstance(e, tuple) and e[0] == "M":
                    c, terms = lin(e[1])
                    if len(terms) == 1 and next(iter(terms.values())) == 1:
                        small, e = c, next(iter(terms))
                        v = known.value(e)
                elif v is None:
                    c, terms = lin(e)
                    if len(terms) == 1:
                        table, e = table + 4 * c, next(iter(terms)) if next(iter(terms.values())) == 1 else e
                        v = known.value(e)
                if v is None:
                    s.pc = before
                    ways = known.possible(e)
                    if sum(b - a + 1 for a, b in ways) > 400:
                        raise Unknown("a switch without an end")
                    numbers = [n for a, b in ways for n in range(a, b + 1)]
                    return "switch", e, numbers
                n = self.w.read((small + v) & M32, 1)[0] if small is not None else v
                s.pc = struct.unpack("<I", self.w.read((table + 4 * n) & M32, 4))[0]
                if s.pc not in self.p.ins:
                    raise Unknown("a switch's table")
                continue
            s.pc = before
            return r
        raise Unknown("a loop without questions")

    def apply(self, s: Side, r: tuple) -> tuple[tuple, list[Expr], Expr]:
        """A call: what is called, with what; and what it leaves."""
        at, t, pops, ends = r[1:5]
        key = self.callee(s, at, t)
        this = s.regs["ecx"]
        args = [s.load(add(s.regs["esp"], 4 * k), 4) for k in range(pops // 4)]
        if at is not None and pops == 0:
            f = emutest.Callee(self.w.name(at)).func
            if f is not None and f.cc == "__cdecl":
                args = [s.load(add(s.regs["esp"], 4 * k), 4) for k in range(sum(max(emutest.width(p), 4) for p in f.params) // 4)]
        n = s.count[key] = s.count.get(key, 0) + 1
        result = ("result", key, n)
        native = self.w.name(at) if at is not None else ""
        s.log = s.log, ("call", key, n, native)
        callee = emutest.Callee(native) if native.startswith(("??0", "??4")) else None
        size = emutest.SIZES.get(callee.cls, 0) if callee is not None else 0
        if size and lin(this)[1] == {SP: 1}:
            first = signed(lin(this)[0])
            for d in (s.stack, s.given):
                for q in [q for q in d if first <= q < first + size]:
                    del d[q]
        reach = written(native) if at is not None else ()
        if at is not None and not reach:
            reach = (self.p.of_container(at),)
        for k, a in enumerate((this, *args)):
            c, terms = lin(a)
            if terms == {SP: 1}:
                first = signed(c)
                size = reach[k] if k < len(reach) else 0
                for q in range(first, first + max(size, 1)):
                    s.stack.pop(q, None)
                    s.given.pop(q, None)
                s.given[first] = (*result, k)
                s.sizes[first] = size
        # an object that it returns is where the caller said, and a constructor returns its own
        if args and lin(args[0])[1] == {SP: 1}:
            s.count[result] = signed(lin(args[0])[0])
        if native == "_ftol":
            v = s.fpu.pop() if s.fpu else ("fpu", 0)
            s.regs["eax"] = v[1] if isinstance(v, tuple) and v[0] == "int" else ("cut", v)
            s.regs["edx"] = ("cut high", v)
            key = ("nothing",)
        elif native in ("_CIsqrt", "_CIcos", "_CIsin", "_CIfabs"):
            real_result(s, native)
            key = ("nothing",)
        else:
            s.regs["eax"], s.regs["ecx"], s.regs["edx"] = this if native.startswith("??0") else result, ("lost", "ecx"), ("result high", key, n)
            f = emutest.Callee(native).func
            if not ends and (r[5] or f is not None and getattr(f.ret, "name", "") in ("float", "double")):
                s.fpu.append(("real", *result))
        s.flags = ("none",)
        s.pc += self.p.ins[s.pc].size
        s.move_stack(pops)
        return key, args, this

    def show(self, e: Expr, depth: int = 0) -> str:
        if isinstance(e, int):
            return self.w.name(e) if self.w.inside(e) or e in self.w.our_functions else f"{e:#x}" if 9 < e < 0x80000000 else str(signed(e))
        if depth > 5:
            return "..."
        k = e[0]
        if k == "+":
            out = " + ".join(self.show(t, depth + 1) if f == 1 else f"{signed(f)}*{self.show(t, depth + 1)}" for t, f in e[2])
            return out + (f" + {self.show(e[1])}" if e[1] else "") if e[1] < 0x80000000 else f"{out} - {-signed(e[1]):#x}"
        if k == "M":
            return f"{ {1: 'byte ', 2: 'word '}.get(e[2], '') }[{self.show(e[1], depth + 1)}]"
        if k == "argument":
            return f"argument{(e[1] - 4) // 4 + 1}" + (f" ({e[2]} bytes)" if e[2] < 4 else "")
        if k == "start":
            return "this" if e[1] == "ecx" else e[1]
        if k == "result":
            return f"{self.called(e[1])}#{e[2]}()"
        if k == "bool":
            return ("" if e[2] else "not ") + self.asks(e[1], depth + 1)
        if k == "SP":
            return "local"
        return f"{k}({', '.join(self.show(x, depth + 1) if not isinstance(x, str) else x for x in e[1:])})"

    def called(self, key: tuple) -> str:
        return fcompare.plain(self.w.name(key[1])) if key[0] == "to" else f"slot {key[1]:#x}" if key[0] == "slot" else "?"

    def asks(self, a: Atom, depth: int = 0) -> str:
        op = {"e": "==", "l": "<", "b": "< (unsigned)", "fl": "< (float)", "fe": "== (float)", "fu": "?"}[a.kind]
        if a.kind == "e":
            c, terms = lin(a.a)
            return f"{self.show(total(0, terms), depth)} == {self.show(-c & M32)}"
        return f"{self.show(a.a, depth)} {op} {self.show(a.b, depth)}"

    def differ(self, what: str, x: str, y: str, a: Side, b: Side, known: Known) -> None:
        if what != "calls" and (a.loose or b.loose):
            self.loose += 1
            return
        ours, theirs = {q for q, _ in b.asked}, {q for q, _ in a.asked}
        last = next(((q, known.facts[q]) for q, _ in reversed(a.asked) if q in ours and q in known.facts), None)
        d = Difference(what, x, y, (a.pc, b.pc), tuple(q for q in a.asked if q[0] not in ours),
                       tuple(q for q in b.asked if q[0] not in theirs), last)
        old = self.found.get((what, a.pc, b.pc))
        if old is None or len(d.only) + len(d.only_ours) < len(old.only) + len(old.only_ours):
            self.found[what, a.pc, b.pc] = d

    def memory(self, a: Side, b: Side, known: Known) -> None:
        """What both have written so far."""
        x = {k: v for k, v in a.heap.items()}
        y = {k: v for k, v in b.heap.items()}
        for k in x.keys() | y.keys():
            if k in x and k in y and self.equal(x[k], y[k]):
                continue
            at: Expr = ("M", *k)
            if k not in x or k not in y:
                other = next((o for o in (y if k in x else x) if o[1] == k[1] and self.equal(k[0], o[0])), None)
                if other is not None:
                    continue
                v = x.get(k, y.get(k))
                if v == at:             # what was there anyway
                    continue
            if self.equal(known.settled(x.get(k, at)), known.settled(y.get(k, at))):
                continue
            self.differ("memory", f"{self.show(at)} = {self.show(x[k]) if k in x else 'nothing'}",
                        self.show(y[k]) if k in y else "nothing", a, b, known)
            return

    def run(self) -> None:
        MEASURED.clear()
        todo = deque([(Side(self.p, self.p.address), Side(self.p, self.p.entry), Known())])
        seen: set[tuple] = set()
        visits: Counter[tuple] = Counter()
        while todo and self.states < self.most:
            a, b, known = todo.popleft() if self.any is None or self.any.random() < 0.3 else todo.pop()
            self.states += 1
            try:
                x = self.advance(a, known)
            except Unknown as e:
                self.unknown.add(f"original at {a.pc:08x}: {e}")
                continue
            if x[0] not in ("ask", "switch"):
                before = b.pc
                try:
                    y = self.advance(b, known)
                except Unknown as e:
                    self.unknown.add(f"ours at {b.pc - self.p.entry:x}: {e} (from {before - self.p.entry:x})")
                    continue
            else:
                y = ("not yet", 0, 0, 0, 0)
            asked = x if x[0] in ("ask", "switch") else y
            place = a.pc, b.pc, a.frames, b.frames, asked[0]
            # how much was called so far, too: a loop with a fixed number of rounds asks nothing new
            key = *place, frozenset(known.facts.items()), sum(a.count.values()), sum(b.count.values())
            if key in seen:
                continue
            seen.add(key)
            visits[place] += 1
            if visits[place] > (VISITS if self.any is None else self.most // 20):
                self.unfinished.append((a.log, known))
                continue
            if asked[0] == "ask":
                self.fork(todo, a, b, known, asked[1])
                continue
            if asked[0] == "switch":
                _, e, numbers = asked
                for n in numbers:
                    k = known.copy()
                    k.learn(Atom("e", add(e, -n & M32)), True)
                    todo.append((a.copy(), b.copy(), k))
                continue
            if x[0] == "return" or y[0] == "return":
                if x[0] != y[0]:
                    if self.quiet(a, x) or self.quiet(b, y):
                        todo.append((a, b, known))
                        continue
                    x, y = (self.called(self.callee(s, r[1], r[2])) if r[0] == "call" else "returns" for s, r in ((a, x), (b, y)))
                    self.differ("calls", x, y, a, b, known)
                    continue
                self.memory(a, b, known)
                self.returned(a, b, known)
                self.ends.append((a.log, known))
                continue
            if self.quiet(a, x) | self.quiet(b, y):
                todo.append((a, b, known))
                continue
            ka, kb = self.callee(a, x[1], x[2]), self.callee(b, y[1], y[2])
            na, nb = (self.w.name(k[1]) if k[0] == "to" else "" for k in (ka, kb))
            if ka != kb and not (na and na == nb) and not (na and nb and self.alike(ka[1], kb[1])):
                self.differ("calls", self.called(ka), self.called(kb), a, b, known)
                continue
            before = a.copy(), b.copy()
            _, ga, ta = self.apply(a, x)
            _, gb, tb = self.apply(b, y)
            f = emutest.Callee(self.w.name(ka[1])) if ka[0] == "to" else None
            pairs = [(known.settled(u), known.settled(v)) for u, v in zip(ga, gb)]
            unsure = next((q for u, v in pairs if not self.equal(u, v) for q in (known.open_question(u), known.open_question(v)) if q), None)
            if unsure is not None and not (a.loose or b.loose):
                self.fork(todo, *before, known, unsure)
                continue
            self.memory(*before, known)
            if ka[0] == "to":
                self.pointed_at(self.w.name(ka[1]), *before, [(ta, tb), *pairs], known)
            for n, (u, v) in enumerate(pairs):
                if not self.equal(u, v) and not self.equal(low(u), low(v)) and (known.value(u) is None or known.value(u) != known.value(v)):
                    self.differ("arguments", f"{self.called(ka)}'s argument {n + 1} is {self.show(u)}", self.show(v), a, b, known)
                    break
            if (ka[0] == "slot" or f is not None and f.has_this) and not self.equal(ta, tb):
                self.differ("arguments", f"{self.called(ka)} is called for {self.show(ta)}", self.show(tb), a, b, known)
            if x[4] or y[4]:        # a jump to it at the end
                self.ends.append((a.log, known))
                continue
            todo.append((a, b, known))
        self.unfinished += [(a.log, known) for a, _, known in todo]

    @staticmethod
    def fork(todo: deque[tuple[Side, Side, Known]], a: Side, b: Side, known: Known, q: Atom) -> None:
        for yes in (False, True):
            k = known.copy()
            k.learn(q, yes)
            todo.append((a.copy(), b.copy(), k))

    def quiet(self, s: Side, r: tuple) -> bool:
        """Whether it's a call that is no more than arithmetic; then it's done, for this side alone."""
        if r[0] != "call" or r[1] is None or not (
                self.w.name(r[1]) in ("_ftol", "_CIsqrt", "_CIcos", "_CIsin", "_CIfabs") or r[1] in self.here_and_there):
            return False
        s.loose = s.loose or r[1] in self.here_and_there
        self.apply(s, r)
        return True

    def returned(self, a: Side, b: Side, known: Known) -> None:
        f = self.p.callee.func
        kind = f.ret if f is not None else None
        what = getattr(kind, "name", "")
        if kind is None or "void" == what or what in ("float", "double"):
            if what in ("float", "double") and not self.equal(a.st(), b.st()):
                self.differ("returns", self.show(a.st()), self.show(b.st()), a, b, known)
            return
        u, v = a.regs["eax"], b.regs["eax"]
        if emutest.width(kind) == 1:
            u, v = low(u), low(v)
        sides = []
        for e in (u, v):
            sides.append(known.settled(e))
        if not self.equal(*sides):
            self.differ("returns", self.show(sides[0]), self.show(sides[1]), a, b, known)


def real_result(self: Side, native: str) -> None:
    v = self.st()
    if self.fpu:
        self.fpu.pop()
    self.fpu.append(({"_CIsqrt": "fsqrt", "_CIcos": "fcos", "_CIsin": "fsin", "_CIfabs": "fabs"}[native], v))


WORLD: emutest.World | None = None
TURNED = 0              # a jump of ours that is the wrong way round, to see that it's found


class Looked(NamedTuple):
    how: str            # same, differ, part (a loop, or too much for this) or ERROR
    text: str


def look(a: int, known: dict[int, match.Equivalent], verbose: bool) -> Looked | None:
    """One function, and what there is to say of it."""
    assert WORLD is not None
    name = known[a].name if a in known else "?"
    t = time.time()
    try:
        if WORLD.matches(a):
            return None
        p = emutest.Pair(WORLD, a)
    except (Exception, SystemExit) as e:
        return Looked("ERROR", f"   ERROR  {a:08x}  {name}: {type(e).__name__}: {e}")
    walk = walked(p)
    p.close()
    if walk.found:
        # perhaps one of the engine's small functions is inline at one place here and at another there
        p = emutest.Pair(WORLD, a, deep=True)
        deeper = walked(p)
        p.close()
        if not deeper.found:
            walk = deeper
    left = walk.unseen(a, a + (WORLD.exe.size(a) or 0)), walk.unseen(p.entry, WORLD.our_functions[p.entry][0])
    how = "differ" if walk.found else "part" if any(left) or walk.loose or walk.unknown else "same"
    kinds = ", ".join(f"{n} {what}" for what, n in Counter(d.what for d in walk.found.values()).items())
    some = f"; {len(left[0])} and {len(left[1])} jumps not both ways" if any(left) else ""
    if walk.loose:
        some += f"; {walk.loose} numbers unlike, but not to be compared"
    out = [f"{how:>8}  {a:08x}  {name}  ({walk.states} states, {time.time() - t:.1f} s{some}{'; ' + kinds if kinds else ''})"]
    if verbose:
        for what, first, at in zip(("the original's", "ours"), (a, p.entry), left):
            if at:
                out.append(f"            not both ways: {what} at {', '.join(f'+{x - first:x}' for x in at[:20])}")
        out += [f"            unknown: {u}" for u in sorted(walk.unknown)[:5]]
        for d in sorted(walk.found.values(), key=lambda d: len(d.only) + len(d.only_ours))[:8]:
            out.append(f"            {d.what} at {d.at[0]:08x}/+{d.at[1] - p.entry:x}: the original: {d.original}; ours: {d.ours}")
            out += [f"                only the original asks at {at:08x}: {walk.asks(q)}" for q, at in d.only[-4:]]
            out += [f"                only ours asks at +{at - p.entry:x}: {walk.asks(q)}" for q, at in d.only_ours[-4:]]
            if d.last:
                out.append(f"                after: {walk.asks(d.last[0])}: {'yes' if d.last[1] else 'no'}")
    return Looked(how, "\n".join(out))


def walked(p: emutest.Pair, turned: int = 0, states: int = STATES, rng: random.Random | None = None) -> Walk:
    global TURNED
    TURNED = turned
    walk = Walk(p, states)
    walk.any = rng
    try:
        walk.run()
    except RecursionError as e:
        walk.unknown.add(str(e))
    return walk


def prove(a: int) -> tuple[int, int, str]:
    """Each conditional jump of ours turned round, one at a time: how many of them it finds, of how many."""
    assert WORLD is not None
    p = emutest.Pair(WORLD, a)
    if walked(p).found:
        p.close()
        return 0, 0, f"          {a:08x}  differs as it is"
    end = WORLD.our_functions[p.entry][0]
    jumps = [at for at in sorted(p.ins) if p.entry <= at < end and p.ins[at].mnemonic in JCC]
    missed = [at for at in jumps if not walked(p, at).found]
    p.close()
    return (len(jumps) - len(missed), len(jumps),
            f"          {a:08x}  finds {len(jumps) - len(missed)} of {len(jumps)} jumps turned round"
            + (f", not those at {', '.join(f'+{at - p.entry:x}' for at in missed)}" if missed else ""))


# --- what has been looked at, and what is kept from one time to the next

def judged(path: Path) -> dict[int, str]:
    """config/<module>/jumps.tsv: the functions where it sees a difference that is none."""
    out: dict[int, str] = {}
    for i, line in enumerate(path.read_text().splitlines() if path.exists() else [], 1):
        if line.strip() and not line.startswith("#"):
            c = line.split("\t")
            if len(c) != 3 or not c[2].strip():
                raise SystemExit(f"jumps: {path.name}:{i}: want address, name, reason")
            out[int(c[0], 16)] = c[2]
    return out


def keys(known: Iterable[int]) -> dict[int, str]:
    """What each result depends on: this program, the object with our function (without its date), and where
    the original has what the object names: a callee's new name in config/ can take a difference away."""
    assert WORLD is not None
    tools = b"".join((match.ROOT / "tools" / n).read_bytes() for n in ("jumps.py", "emutest.py"))
    objs = [match.object_path(emutest.MOD, cpp) for cpp in emutest.MOD.sources]     # as World has them
    objects: dict[int, str] = {}
    out: dict[int, str] = {}
    for f in WORLD.module.facts["functions"]:
        a, name = f["address"], f["symbol"].split("|")[-1]
        if a not in known or f["verdict"] == "match":
            continue
        k = WORLD.defined[name][0] if name in WORLD.defined else next(k for k, s in enumerate(WORLD.scopes) if f["symbol"].startswith(s))
        if k not in objects:
            data = objs[k].read_bytes()
            named = sorted({s.name for s in WORLD.coffs[k].symbols.values() if s.cls == 2})
            places = json.dumps([(n, WORLD.module.place(n)) for n in named]).encode()
            objects[k] = hashlib.sha256(tools + data[:4] + data[8:] + places).hexdigest()
        out[a] = objects[k]
    return out


def hints(jobs: int) -> str:
    """For make match: the equivalents that go another way than the original, but for those in jumps.tsv."""
    global WORLD
    WORLD = emutest.World()
    known = match.equivalents(emutest.MOD.config / "equiv.tsv")
    fine = judged(emutest.MOD.config / "jumps.tsv")
    want = keys(known)
    store = match.ROOT / "build" / "jumps" / f"{emutest.MOD.name}.json"
    kept: dict[str, list[str]] = json.loads(store.read_text()) if store.exists() else {}
    todo = [a for a in sorted(want) if kept.get(f"{a:08x}", [""])[0] != want[a]]
    for a, found in emutest.in_own_process(partial(look, known=known, verbose=False), todo, jobs):
        if found is not None:
            kept[f"{a:08x}"] = [want[a], *found]
    store.parent.mkdir(parents=True, exist_ok=True)
    store.write_text(json.dumps(kept, indent=0, sort_keys=True))
    now = {a: Looked(*kept[f"{a:08x}"][1:]) for a in sorted(want) if f"{a:08x}" in kept}
    out = [f"{f.text}   <- a mistake? tools/jumps.py -v {a:08x}" for a, f in now.items() if f.how == "differ" and a not in fine]
    new = len(out)
    out += [f"  jumps.tsv: {a:08x}: no difference (any more)" for a in fine if a not in now or now[a].how != "differ"]
    n = Counter(f.how for f in now.values())
    out.append(f"jumps: {emutest.MOD.name}: of {len(now)} equivalents {n['same']} go the original's way, {n['part']} as far as was looked, "
               f"{n['differ']} seem to differ ({new} of them not in jumps.tsv), {n['ERROR']} can't be loaded")
    return "\n".join(out)


def main() -> int:
    global WORLD
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("addresses", nargs="*")
    ap.add_argument("-v", "--verbose", action="store_true")
    ap.add_argument("--hints", action="store_true")
    ap.add_argument("--prove", action="store_true")
    ap.add_argument("--check", action="store_true")
    ap.add_argument("-j", "--jobs", type=int, default=match.JOBS)
    args = ap.parse_args()
    if args.hints:
        print(hints(args.jobs))
        return 0
    known = match.equivalents(emutest.MOD.config / "equiv.tsv")
    wanted = [int(x, 16) for x in args.addresses] or sorted(CHECKED.get(emutest.MOD.name, {}) if args.check else known)
    WORLD = emutest.World()
    if args.prove or args.check:
        results: dict[int, tuple[int, int, str]] = {}
        for a, r in emutest.in_own_process(prove, wanted, args.jobs):
            results[a] = r
            print(r[2], flush=True)
        noticed, of = sum(r[0] for r in results.values()), sum(r[1] for r in results.values())
        print(f"jumps: {noticed} of {of} jumps turned round are found")
        least = CHECKED.get(emutest.MOD.name, {}) if args.check else {}
        return 1 if any(r[0] < least.get(a, 0) for a, r in results.items()) else 0
    for _, found in emutest.in_own_process(partial(look, known=known, verbose=args.verbose), wanted, args.jobs):
        if found is not None:
            print(found.text, flush=True)
    return 0


if __name__ == "__main__":
    sys.exit(main())
