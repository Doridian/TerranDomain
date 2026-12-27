"""Inputs for the emulator from the walk on symbols (tools/emutest.py --search).

tools/jumps.py goes through the original with questions for answers: "the field at +8 of the
second argument is 3", yes. Each way through the function to its end is so many questions with
their answers. Here numbers are looked for that give these answers, so that the emulator goes
that way: a field that is read through is a pointer, two that have to be equal are set so. Not
all are found. That is no harm: an input that goes elsewhere is an input, too.
"""
from __future__ import annotations

import math
import random
import struct
import time
from typing import Any

import emutest
import jumps

M32 = 0xFFFFFFFF
Expr = Any
Way = tuple[int, int]


class Stuck(Exception):
    pass


def bits(v: float) -> int:
    try:
        return emutest.f2i(v)
    except OverflowError:
        return 0x7F000000


def real(v: int) -> float:
    f = struct.unpack("<f", struct.pack("<I", v & M32))[0]
    return f if f == f and abs(f) < 1e30 else 0.0


class Numbers:
    """What each unknown number is, so that the questions have the answers they had."""

    def __init__(self, p: emutest.Pair, log: Any, facts: dict[jumps.Atom, bool], rng: random.Random) -> None:
        self.p, self.rng, self.facts = p, rng, facts
        self.values: dict[Expr, int] = {}
        self.reads: list[tuple[Expr, int]] = []
        self.calls: dict[tuple, tuple[int, str]] = {}      # each call's number among those that the emulator notes, and its name
        entries = []
        while log is not None:
            log, e = log
            entries.append(e)
        self.news: dict[int, int] = {}
        self.cut: Expr = None
        for e in reversed(entries):
            if e[0] == "read":
                self.reads.append((e[1], e[2]))
            elif e[0] == "call" and e[3] not in p.w.natives:
                n = len(self.calls)
                self.calls[e[1], e[2]] = n, e[3]
                if e[3].startswith(("??2@", "??_U@")) or e[3] in ("malloc", "operator new"):
                    self.news[n] = emutest.NEW + 0x1000 * len(self.news)
        self.pointers: set[Expr] = set()
        for at, _ in self.reads:
            _, terms = jumps.lin(at)
            self.pointers.update(t for t, k in terms.items() if k == 1 and self.is_leaf(t) and (t[0] != "low"))

    @staticmethod
    def is_leaf(e: Expr) -> bool:
        return isinstance(e, tuple) and e[0] in ("argument", "M", "result", "filled", "real", "start")

    def fresh(self) -> int:
        return emutest.HEAP + self.rng.randrange(1, 0x10000) * 0x1000 + self.rng.choice((0, 0, 0x100, 0x400))

    def fixed(self, e: Expr) -> int | None:
        """What isn't for us to say."""
        if e[0] == "start":
            return emutest.HEAP if e[1] == "ecx" else 0x51510000
        if e[0] == "result" and tuple(e[1:3]) in self.calls:
            n, _ = self.calls[tuple(e[1:3])]
            return self.news.get(n)
        return None

    def leaf(self, e: Expr) -> int:
        v = self.fixed(e)
        if v is None:
            v = self.values.get(e)
        if v is None:
            if e in self.pointers:
                v = self.fresh()
            elif e[0] == "real":
                v = bits(self.rng.choice((0.0, 1.0, 0.5, 2.0, self.rng.uniform(-10, 10))))
            else:
                v = self.p.pick(self.rng) if self.rng.random() < 0.5 else self.rng.choice((0, 1, 2, 3, 5, 100))
                if e[0] == "M" and e[2] < 4:
                    v &= (1 << 8 * e[2]) - 1
            self.values[e] = v
        return v

    def number(self, e: Expr, depth: int = 0) -> int:
        if isinstance(e, int):
            return e
        if depth > 60:
            raise Stuck
        k = e[0]
        n = lambda x: self.number(x, depth + 1)
        if k == "+":
            return (e[1] + sum(n(t) * f for t, f in e[2])) & M32
        if self.is_leaf(e):
            return self.leaf(e)
        if k == "low":
            return n(e[1]) >> 8 * e[3] & (1 << 8 * e[2]) - 1
        if k == "&":
            return n(e[1]) & n(e[2])
        if k in ("or", "xor"):
            return n(e[1]) | n(e[2]) if k == "or" else n(e[1]) ^ n(e[2])
        if k == "bool":
            return int(e[1] is None and e[2] or e[1] is not None and self.answer(e[1]) == e[2])
        if k in ("sar", "shr", "shl"):
            a, b = n(e[1]), n(e[2]) & 31
            return (jumps.signed(a) >> b if k == "sar" else a >> b if k == "shr" else a << b) & M32
        if k == "signed":
            half = 1 << 8 * e[2] - 1
            return ((n(e[1]) & 2 * half - 1 ^ half) - half) & M32
        if k == "*":
            return n(e[1]) * n(e[2]) & M32
        if k == "in":
            m = (1 << 8 * e[3]) - 1
            return n(e[1]) & m | n(e[2]) & ~m & M32
        if k in ("idiv", "idiv%", "div", "div%"):
            a, b = n(e[1]), n(e[2])
            if k[0] == "i":
                a, b = jumps.signed(a), jumps.signed(b)
            if b == 0:
                raise Stuck
            q = abs(a) // abs(b) * (1 if a * b >= 0 else -1)
            return (q if k[-1] != "%" else a - b * q) & M32
        if k == "sign":
            return M32 if n(e[1]) >> 31 else 0
        if k == "cut":
            return int(self.real(e[1], depth + 1)) & M32
        if k == "round":
            return round(self.real(e[1], depth + 1)) & M32
        if k == "SP":
            return emutest.ENTRY
        if k in ("fadd", "fmul", "fdiv", "fchs", "fabs", "fsqrt", "int"):
            return bits(self.real(e, depth + 1))
        raise Stuck

    def real(self, e: Expr, depth: int = 0) -> float:
        if isinstance(e, int):
            return real(e)
        if depth > 60:
            raise Stuck
        k = e[0]
        r = lambda x: self.real(x, depth + 1)
        if k == "fadd":
            return math.fsum(r(x) for x in e[1:])
        if k == "fmul":
            return math.prod(r(x) for x in e[1:])
        if k == "fdiv":
            b = r(e[2])
            if b == 0:
                raise Stuck
            return r(e[1]) / b
        if k == "fchs":
            return -r(e[1])
        if k == "fabs":
            return abs(r(e[1]))
        if k == "fsqrt":
            return math.sqrt(max(r(e[1]), 0.0))
        if k in ("fcos", "fsin"):
            return (math.cos if k == "fcos" else math.sin)(r(e[1]))
        if k == "int":
            return float(jumps.signed(self.number(e[1], depth + 1)))
        if k == "double":
            return struct.unpack("<d", e[1].to_bytes(8, "little"))[0]
        if k == "pi":
            return math.pi
        return real(self.number(e, depth + 1))

    def answer(self, a: jumps.Atom) -> bool:
        if a.kind in ("fl", "fe", "fu"):
            x, y = self.real(a.a), self.real(a.b)
            return x < y if a.kind == "fl" else x == y if a.kind == "fe" else False
        if isinstance(a.a, tuple) and a.a[0] == "=":
            return self.number(a.a[1]) == self.number(a.a[2])
        x, y = self.number(a.a), self.number(a.b)
        return x == 0 if a.kind == "e" else x < y if a.kind == "b" else jumps.signed(x) < jumps.signed(y)

    # --- making it so

    def set(self, e: Expr, v: int, depth: int = 0) -> None:
        """Changes one of the numbers in e so that e is v."""
        if isinstance(e, int) or depth > 30:
            raise Stuck
        k = e[0]
        v &= M32
        if self.is_leaf(e):
            if self.fixed(e) is not None:
                raise Stuck
            self.values[e] = v & (1 << 8 * e[2]) - 1 if e[0] == "M" and e[2] < 4 else v
        elif k == "+":
            can = [(t, f) for t, f in e[2] if f & 1 and not (self.is_leaf(t) and self.fixed(t) is not None)]
            if not can:
                # a multiple: near is good enough
                can = [(t, f) for t, f in e[2] if not self.is_leaf(t) or self.fixed(t) is None]
                if not can:
                    raise Stuck
                t, f = self.rng.choice(can)
                left = jumps.signed(v - self.number(e) + self.number(t) * f & M32)
                self.set(t, left // jumps.signed(f), depth + 1)
                return
            plain = [x for x in can if x[0] not in self.pointers]
            t, f = self.rng.choice(plain if plain and self.rng.random() < 0.6 else can)
            left = v - self.number(e) + self.number(t) * f
            self.set(t, left * pow(f, -1, 1 << 32), depth + 1)
        elif k == "low":
            m = (1 << 8 * e[2]) - 1 << 8 * e[3]
            self.set(e[1], self.number(e[1]) & ~m & M32 | v << 8 * e[3] & m, depth + 1)
        elif k == "&" and isinstance(e[1], int):
            self.set(e[2], self.number(e[2]) & ~e[1] & M32 | v & e[1], depth + 1)
        elif k in ("sar", "shr") and isinstance(e[2], int):
            self.set(e[1], v << (e[2] & 31), depth + 1)
        elif k == "signed":
            self.set(e[1], v & (1 << 8 * e[2]) - 1, depth + 1)
        elif k == "in":
            self.set(e[1], v & (1 << 8 * e[3]) - 1, depth + 1)
        elif k == "bool" and e[1] is not None and v < 2:
            self.make(e[1], bool(v) == e[2], depth + 1)
        elif k == "cut":
            self.set_real(e[1], float(jumps.signed(v)) + 0.25, depth + 1)
        elif k == "round":
            self.set_real(e[1], float(jumps.signed(v)), depth + 1)
        elif k == "*":
            i = self.rng.choice((1, 2))
            other = jumps.signed(self.number(e[3 - i]))
            if other == 0:
                raise Stuck
            self.set(e[i], jumps.signed(v) // other, depth + 1)
        else:
            raise Stuck

    def set_real(self, e: Expr, v: float, depth: int = 0) -> None:
        if isinstance(e, int) or depth > 30:
            raise Stuck
        k = e[0]
        if k == "M" and e[2] == 8:
            raise Stuck
        if self.is_leaf(e):
            self.set(e, bits(v), depth + 1)
        elif k == "int":
            self.set(e[1], round(v), depth + 1)
        elif k == "fchs":
            self.set_real(e[1], -v, depth + 1)
        elif k == "fsqrt":
            self.set_real(e[1], v * v, depth + 1)
        elif k == "fadd":
            t = self.rng.choice([x for x in e[1:] if not isinstance(x, int)] or [0])
            self.set_real(t, v - self.real(e) + self.real(t), depth + 1)
        elif k == "fmul":
            t = self.rng.choice([x for x in e[1:] if not isinstance(x, int)] or [0])
            others = list(e[1:])
            others.remove(t)
            q = math.prod(self.real(x) for x in others)
            if q == 0:
                raise Stuck
            self.set_real(t, v / q, depth + 1)
        elif k == "fdiv":
            b = self.real(e[2])
            if isinstance(e[1], int):
                if v == 0:
                    raise Stuck
                self.set_real(e[2], self.real(e[1]) / v, depth + 1)
            else:
                self.set_real(e[1], v * b, depth + 1)
        else:
            raise Stuck

    def make(self, a: jumps.Atom, yes: bool, depth: int = 0) -> None:
        """Changes something so that the answer is yes, or no."""
        rng = self.rng
        if a.kind == "fu":
            return
        if a.kind in ("fl", "fe"):
            sides = [(a.a, a.b, -1), (a.b, a.a, 1)]
            one, other, way = rng.choice(sides)
            v = self.real(other)
            by = rng.choice((0.25, 1.0, 1.0, 10.0, abs(v) * 0.1 + 0.01))
            self.set_real(one, v if a.kind == "fe" and yes else v + way * by if yes else v if rng.random() < 0.2 else v - way * by, depth)
            return
        if isinstance(a.a, tuple) and a.a[0] == "=":
            one, other = rng.choice(((1, 2), (2, 1)))
            v = self.number(a.a[other])
            self.set(a.a[one], v if yes else v + rng.choice((1, 2, -1)), depth)
            return
        if a.kind == "e":
            if yes:
                self.set(a.a, 0, depth)
                return
            _, terms = jumps.lin(a.a)
            for t in terms:
                if t in self.pointers and self.fixed(t) is None:
                    self.values[t] = self.fresh()
                    return
            self.set(a.a, rng.choice((1, 1, 2, 3, 4, 8, M32)), depth)
            return
        by = rng.choice((0, 0, 0, 1, 4, 100))
        if isinstance(a.b, int) or rng.random() < 0.5:
            v = self.number(a.b)
            self.set(a.a, v - 1 - by if yes else v + by, depth)
        else:
            v = self.number(a.a)
            self.set(a.b, v + 1 + by if yes else v - by, depth)

    def solve(self, rounds: int = 400) -> bool:
        """The first answer that isn't right is made right, until they all are."""
        facts = list(self.facts.items())
        for n in range(rounds):
            wrong = [(a, yes) for a, yes in facts if self.said(a) is (not yes)]
            if not wrong:
                return True
            a, yes = wrong[0] if n % 3 else self.rng.choice(wrong)
            try:
                self.make(a, yes)
            except Stuck:
                pass
        return False

    def said(self, a: jumps.Atom) -> bool | None:
        try:
            return self.answer(a)
        except Stuck:
            return None

    def given(self) -> dict[tuple, int]:
        """As the emulator takes it."""
        out: dict[tuple, int] = {}
        memory: dict[int, int] = {}
        # each pointer that it goes through, and what is there; and what these are read through
        for e in [*(("M", at, n) for at, n in self.reads if n <= 4), *self.values]:
            try:
                self.number(e)
                self.number(e[1]) if e[0] == "M" else None
            except Stuck:
                pass

        def part(old: int, at: int, n: int, v: int) -> int:
            m = (1 << 8 * n) - 1 << 8 * at
            return old & ~m & M32 | v << 8 * at & m

        for e, v in list(self.values.items()):
            if e[0] == "argument":
                k = "arg", (e[1] - 4) // 4
                out[k] = part(out.get(k, 0), (e[1] - 4) % 4, min(e[2], 4), v)
            elif e[0] in ("result", "real"):
                key = tuple(e[1:3]) if e[0] == "result" else tuple(e[2:4])
                if key in self.calls and self.calls[key][0] not in self.news:
                    out["ret", self.calls[key][0]] = v
            elif e[0] == "filled":
                key = tuple(e[1][1:3])
                if key in self.calls:
                    k = "out", self.calls[key][0], e[2] & ~3
                    out[k] = part(out.get(k, 0), e[2] & 3, min(e[3], 4), v)
            elif e[0] == "M" and e[2] <= 4:
                try:
                    a = self.number(e[1])
                except Stuck:
                    continue
                if a < 0x10000 or a >= emutest.IMPORTS + 0x1000000 or emutest.STACK <= a < emutest.STACK + emutest.STACK_SIZE:
                    continue
                if self.p.w.inside(a) and not self.p.w.is_data(a):    # a switch's table, say
                    continue
                for i in range(e[2]):
                    memory.setdefault(a + i & M32, v >> 8 * i & 0xFF)
        for a in sorted({a & ~3 for a in memory}):
            out["mem", a] = sum(memory.get(a + i, 0) << 8 * i for i in range(4))
        return out


def inputs(p: emutest.Pair, seed: int = 1, states: int = 12000, most: int = 80, seconds: float = 20) -> list[emutest.Input]:
    """Inputs that between them go every way that the walk found through the original."""
    rng = random.Random(seed)
    walk = jumps.walked(p, states=states, rng=rng)
    ends = [*walk.ends, *rng.sample(walk.unfinished, min(len(walk.unfinished), 3000))]
    by: dict[tuple, list[int]] = {}         # a jump's way, alone and with the one before it: who goes there
    for k in rng.sample(range(len(ends)), len(ends)):
        at, last = ends[k][0], None
        while at is not None:
            at, e = at
            if e[0] == "way":
                way = e[1], e[2]
                for x in (way, (*way, last)):
                    those = by.setdefault(x, [])
                    if len(those) < 8 and k not in those:
                        those.append(k)
                last = way
    out: list[emutest.Input] = []
    alone = [x for x in by if len(x) == 2]
    pairs = [x for x in by if len(x) == 3]
    missing = set(by)
    began = time.monotonic()
    # each way of a jump first, then after each other one
    for rounds, wanted in ((8, alone), (3, pairs)):
        for turn in range(rounds):
            for x in wanted:
                if x not in missing or turn >= max(len(by[x]), 3) or len(out) >= most or time.monotonic() - began > seconds:
                    continue
                k = by[x][turn % len(by[x])]
                p.seed = rng.getrandbits(31)
                n = Numbers(p, ends[k][0], ends[k][1].facts, rng)
                n.solve()
                seed, given = p.seed, n.given()
                last = None
                new = set()
                for way in reversed(p.run(0, seed, given).order):       # by the one after it, as above
                    new |= {way, (*way, last)}
                    last = way
                if new & missing:
                    out.append((seed, given))
                missing -= new
    return out
