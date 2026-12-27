"""Where the original has what src/ uses and no table names: the members of
containers, operators new[], a file's static variables (docs/HOOK.md, "Binding
to the original"). tools/hook.py and tools/difftest.py ask.

The original's bytes say it, at the place of each relocation of ours:

1. in a function that matches, place for place;
2. in a function of ours found that way, if it matches there: resize() calls
   insert();
3. in an equivalent, which isn't the same length everywhere, where a run of
   instructions is the same on both sides. That pairs the wrong ones now and
   then, so what it says has to be confirmed (Learner.confirm).

The names that 1 and 2 or a table know are the check on 3: it's asked for them,
too, and a name for which it says something else isn't used at all.
"""
from __future__ import annotations

import difflib
import functools
import re
import struct
from pathlib import Path
from typing import NamedTuple

import fcompare
import modules
from fcompare import Coff, Exe, Function

REL32, DIR32 = 0x14, 0x06
ALIKE = 0.7         # how much of two instances of one template's member has to be


def static_scope(path: str | Path) -> str:
    """What sets a static name of one object apart from another's."""
    return Path(path).stem + "|"


class Pair(NamedTuple):
    name: str           # as Learner.learned has it: a static's with its scope
    symbol: str
    value: int          # the original's address
    type: int


class Body(NamedTuple):
    obj: Coff
    fn: Function
    scope: str


class Variable(NamedTuple):
    obj: Coff
    sec: int            # 0: not initialised, and the linker's to place
    value: int          # its offset, or then its size


@functools.cache
def same_name(symbol: str) -> str | None:
    """What instances of one template's member have in common: the member and
    the template, without the arguments."""
    m = re.match(r"(\?\?[0-9A-Z_]|\?\w+@)(\w+@)?\?\$(\w+)@", symbol)
    return "".join(x or "" for x in m.groups()) if m else None


class Learner:
    def __init__(self, exe: Exe) -> None:
        self.exe = exe
        self.learned: dict[str, int] = {}
        self.conflicts: list[str] = []
        self.right = 0                          # how often 3 agrees with what is certain
        self.ambiguous: set[str] = set()        # names of two things that do different things
        self.known: dict[str, int] = {}         # what tables say, by symbol: for the check
        self.bodies: dict[str, Body] = {}       # our functions, by name
        self.variables: dict[str, Variable] = {}
        self.equivalents: list[tuple[Body, int]] = []
        self._calls: dict[int, list[int]] = {}

    def add_object(self, obj: Coff, path: str | Path) -> None:
        scope = static_scope(path)
        for fn in obj.functions():
            static = obj.is_static(fn)
            self.bodies.setdefault(scope * static + fn.name, Body(obj, fn, scope))
        for s in obj.symbols.values():
            if s.cls not in (2, 3) or s.name.startswith((".", "$")):
                continue
            if (s.sec > 0 and not obj.sections[s.sec - 1].code) or (s.sec == 0 and s.value):
                self.variables.setdefault(scope * (s.cls == 3) + s.name, Variable(obj, s.sec, s.value))

    # --- what is certain

    def pairs(self, body: Body, places: dict[int, int]) -> list[Pair]:
        """Our relocations and what the original has there. places: an offset in
        our function to the original's address."""
        obj, fn, scope = body
        sec = obj.sections[fn.sec - 1]
        out: list[Pair] = []
        for at, (i, typ) in sec.relocs.items():
            s = obj.symbols.get(i)
            place = places.get(at - fn.start)
            if not s or place is None or typ not in (REL32, DIR32) or s.cls not in (2, 3, 105) \
                    or re.match(r"\$|\.|\?\?_C@|__real@", s.name) or (s.sec == fn.sec and s.cls == 3):
                continue
            value = struct.unpack("<I", self.exe.read(place, 4))[0]
            if typ == REL32:
                value += place + 4
            else:
                value -= struct.unpack_from("<I", sec.data, at)[0]
            out.append(Pair(scope + s.name if s.cls == 3 else s.name, s.name, value & 0xFFFFFFFF, typ))
        return out

    def matching(self, body: Body, address: int, named: bool = True) -> None:
        """From a function that matches; one that is named, or where it was found.
        What a named one says goes first."""
        places = {o: address + o for o in range(body.fn.end - body.fn.start)}
        for p in self.pairs(body, places):
            known = self.learned.setdefault(p.name, p.value)
            # two copies that the linker kept (vector<unsigned long>::push_back in ee) are both right
            if known != p.value and not self.same_code(p.value, known):
                self.conflicts.append(f"{p.symbol} is {p.value:08x} in {body.fn.name}, "
                                      f"{self.learned[p.name]:08x} elsewhere")
                if named:
                    self.ambiguous.add(p.name)

    def matches(self, name: str, address: int) -> bool:
        body = self.bodies[name]
        return address in self.exe.sizes and fcompare.compare(body.obj, body.fn, self.exe, address)[0] == "match"

    def spread(self, done: set[str]) -> None:
        """From our functions that the original has where they have been found."""
        while todo := [n for n in self.learned if n in self.bodies and n not in done]:
            for name in todo:
                done.add(name)
                if self.matches(name, self.learned[name]):
                    self.matching(self.bodies[name], self.learned[name], named=False)

    # --- what an equivalent suggests

    def code(self, address: int) -> bytes:
        size = self.exe.sizes.get(address)
        if size is None:
            raise SystemExit(f"learn: {address:08x} isn't in build/map/{modules.current().name}/functions.tsv, "
                             f"which is older than config/: make analyze MOD={modules.current().name}")
        return self.exe.read(address, size)

    def calls(self, address: int) -> list[int]:
        """What the original's function calls directly, in its order."""
        if address in self._calls:
            return self._calls[address]
        code = self.code(address)
        self._calls[address] = [(address + i.offset + 5 + struct.unpack_from("<i", code, i.offset + 1)[0]) & 0xFFFFFFFF
                for i in instructions(code, address) if code[i.offset] == 0xE8]
        return self._calls[address]

    def same_code(self, a: int, b: int) -> bool:
        """Two copies of one function, which the linker might have folded."""
        return a in self.exe.sizes and b in self.exe.sizes and self.calls(a) == self.calls(b) \
            and [i.shape for i in instructions(self.code(a), a)] == [i.shape for i in instructions(self.code(b), b)]

    def is_one(self, address: int, twins: set[int]) -> bool:
        """Whether that's the same member of the same template as twins, by its code."""
        return address in twins or address in self.exe.sizes and any(
            alike(self.code(address), self.code(t)) for t in twins if t in self.exe.sizes)

    def in_order(self, pair: Pair, twins: set[int]) -> bool:
        """Whether every equivalent that calls it calls the original's in turn: as
        many of that member, and this one of them wherever ours is. Two instances
        of one member look the same, so only this tells them apart."""
        kind = same_name(pair.symbol)
        for (obj, fn, scope), address in self.equivalents:
            relocs = obj.sections[fn.sec - 1].relocs
            ours = [obj.symbols[i].name for at, (i, typ) in sorted(relocs.items())
                    if fn.start <= at < fn.end and typ == REL32 and same_name(obj.symbols[i].name) == kind]
            if pair.symbol not in ours:
                continue
            theirs = [a for a in self.calls(address) if self.is_one(a, twins)]
            if len(theirs) != len(ours) or any(a != pair.value for n, a in zip(ours, theirs) if n == pair.symbol):
                return False
        return True

    def as_often(self, pair: Pair, size: int) -> bool:
        """Whether every equivalent that uses the variable has as many addresses in it."""
        for body, address in self.equivalents:
            obj, fn, scope = body
            n = sum(p.name == pair.name for p in self.pairs(body, {o: address for o in range(fn.end - fn.start)}))
            code = self.code(address)
            if n and n != sum(pair.value <= a < pair.value + size
                              for i in instructions(code, address) for a in i.addresses):
                return False
        return True

    def aligned(self, body: Body, address: int) -> list[Pair]:
        """The pairs of an equivalent, wherever instructions in a row are alike."""
        sec = body.obj.sections[body.fn.sec - 1]
        ours, original = sec.data[body.fn.start:body.fn.end], self.code(address)
        a, b = instructions(ours, 0), instructions(original, address)
        places: dict[int, int] = {}
        runs = difflib.SequenceMatcher(None, [x.shape for x in a], [x.shape for x in b], autojunk=False)
        for i, j, n in runs.get_matching_blocks():
            for x, y in zip(a[i:i + n], b[j:j + n]):
                places |= {x.offset + k: y.offset + k + address for k in range(x.size)}
        return self.pairs(body, places)

    def confirm(self, pair: Pair, others: dict[str, set[int]]) -> bool:
        """Is that right? A function that we have too has to match there. One that
        is only declared, a container's: the calls agree in their order, and it's
        folded into another instance of it that is known (others), has much the same
        code as one, or isn't known as something else (an overload is like none).
        A variable starts with the same bytes, and is used as often."""
        if pair.type == REL32:
            if pair.value not in self.exe.sizes:
                return False
            if pair.name in self.bodies:
                return self.matches(pair.name, pair.value)
            kind = same_name(pair.symbol)
            twins = others.get(kind, set()) if kind else set()
            if self.is_one(pair.value, twins) and self.in_order(pair, twins | {pair.value}):
                return True
            return kind is not None and self.in_order(pair, {pair.value}) \
                and not any(pair.value in addresses for k, addresses in others.items() if k != kind)
        variable = self.variables.get(pair.name)
        if variable is None or pair.symbol.startswith("??_"):
            return False
        obj, sec, value = variable
        if sec == 0:
            data = b"\0" * value
        else:
            if any(value <= at for at in obj.sections[sec - 1].relocs):
                return False
            end = min((s.value for s in obj.symbols.values() if s.sec == sec and s.value > value),
                      default=len(obj.sections[sec - 1].data))
            data = obj.sections[sec - 1].data[value:end]
        taken = {a for n, a in (self.known | self.learned).items() if n != pair.name}
        low, high = fcompare.IMAGE
        return low <= pair.value < high - len(data) and self.exe.read(pair.value, len(data)) == data \
            and not any(pair.value <= a < pair.value + len(data) for a in taken) \
            and self.as_often(pair, len(data))

    def suggest(self) -> None:
        """From the equivalents, what none of the certain ways says."""
        done: set[str] = set()
        self.spread(done)
        found: dict[str, set[Pair]] = {}
        for body, address in self.equivalents:
            for p in self.aligned(body, address):
                found.setdefault(p.name, set()).add(p)
        certain = self.known | self.learned
        for name, pairs in found.items():
            if len(pairs) > 1 or name.startswith("__imp_"):
                continue
            pair = next(iter(pairs))
            others: dict[str, set[int]] = {}
            for n, a in certain.items():
                kind = same_name(n) if n != name else None
                if kind:
                    others.setdefault(kind, set()).add(a)
            for n, q in found.items():          # those that are suggested only: each other's witnesses
                kind = same_name(n) if n != name and n not in certain and len(q) == 1 else None
                if kind:
                    others.setdefault(kind, set()).add(next(iter(q)).value)
            if self.confirm(pair, others):
                if name not in certain:
                    self.learned[name] = pair.value
                elif certain[name] == pair.value:
                    self.right += 1
                elif not self.same_code(certain[name], pair.value):
                    self.conflicts.append(f"{pair.symbol} is {pair.value:08x} by the equivalents, "
                                          f"{certain[name]:08x} for certain")
                    self.ambiguous.add(name)
        self.spread(done)
        for name in self.ambiguous:
            self.learned.pop(name, None)


class Instruction(NamedTuple):
    offset: int
    size: int
    shape: bytes        # without the four-byte operands, which may be addresses, and branches' targets
    addresses: list[int]    # those operands


@functools.cache
def instructions(code: bytes, base: int) -> tuple[Instruction, ...]:
    import capstone
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    md.detail = True
    out: list[Instruction] = []
    for ins in md.disasm(code, base):
        b = bytearray(ins.bytes)
        addresses: list[int] = []
        for at, size in ((ins.imm_offset, ins.imm_size), (ins.disp_offset, ins.disp_size)):
            if size == 4:
                addresses.append(struct.unpack_from("<I", b, at)[0])
                b[at:at + 4] = b"\0\0\0\0"
        if ins.group(capstone.CS_GRP_BRANCH_RELATIVE):
            b = b[:ins.imm_offset]
        out.append(Instruction(ins.address - base, ins.size, bytes(b), addresses))
    return tuple(out)


@functools.cache
def alike(a: bytes, b: bytes) -> bool:
    x, y = ([i.shape for i in instructions(code, 0)] for code in (a, b))
    match = difflib.SequenceMatcher(None, x, y, autojunk=False)
    # the quick ones are never less than the real one
    return match.real_quick_ratio() >= ALIKE and match.quick_ratio() >= ALIKE and match.ratio() >= ALIKE
