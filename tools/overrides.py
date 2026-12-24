"""Where a class's virtual functions and destructors are, from config/<module>/classes.tsv.

A virtual function without a real name has the address name of one
implementation, and C++ has every class that overrides it use that name: the
address in EEUnit::FUN_00628b8e is RTSUnit's, not EEUnit's. The vtables tell
which is meant: the slot where some class of the same hierarchy has that
function, in the class's own vtable. So a virtual function may be called after
the implementation of any class of the hierarchy, as long as that one is in no
other slot there. One whose implementations are all shared (an empty function,
which the linker folds with every other) is called Slot<offset in the vtable>.
The deleting destructor (??_G, ??_E) and a class's only
constructor and destructor come from the table's columns. learn() has the rest from
an object of ours: a class's vtable in it lists the names, the original's the addresses.

A line in symbols.tsv or an export goes before these.
"""
from __future__ import annotations

import re
import struct
from collections.abc import Callable
from pathlib import Path
from typing import NamedTuple


class Row(NamedTuple):
    vtable: int
    base: str
    slots: int
    ctors: list[int]
    dtors: list[int]
    deleting: list[int]


def _addresses(column: str) -> list[int]:
    return [int(a, 16) for a in re.findall(r"\b[0-9a-f]{8}\b", column)]


class Overrides:
    def __init__(self, classes: Path, read: Callable[[int, int], bytes]) -> None:
        self.rows: dict[str, Row] = {}
        self.families: dict[str, dict[int, set[int]]] = {}  # by root: a function's slots
        self.slots: dict[str, list[int]] = {}
        self.learned: dict[str, int] = {}               # by mangled name, see learn()
        for line in classes.read_text().splitlines() if classes.exists() else []:
            c = line.split("\t")
            if not re.fullmatch(r"[0-9a-f]{8}", c[0]) or c[2] != "0":
                continue
            vtable = int(c[0], 16)
            first = c[6].split(",")[0]
            self.rows[c[1]] = Row(vtable, "" if first == "-" or "@" in first else first, int(c[3]),
                                  _addresses(c[8]), _addresses(c[9]), _addresses(c[10]))
            self.slots[c[1]] = list(struct.unpack(f"<{c[3]}I", read(vtable, 4 * int(c[3]))))
        for name in self.rows:
            family = self.families.setdefault(self._root(name), {})
            for i, a in enumerate(self.slots[name]):
                family.setdefault(a, set()).add(i)

    def _root(self, name: str) -> str:
        while (base := self.rows[name].base) in self.rows:
            name = base
        return name

    def learn(self, vtable: str, slots: dict[int, str]) -> None:
        """Where the virtual functions are that our vtable (??_7Class@@6B@) has, by slot."""
        m = re.fullmatch(r"\?\?_7(\w+)@@6B@", vtable)
        for i, name in slots.items() if m else ():
            if i < len(own := self.slots.get(m.group(1), [])) and not name.startswith(("__imp_", "??_E", "__purecall")):
                self.learned.setdefault(name, own[i])

    def address(self, plain: str, mangled: str = "") -> int | None:
        """Of a function by its Class::name (fcompare.plain) and mangled name, or None."""
        if m := re.match(r"\?\?_[GE](\w+)@@", mangled):
            row = self.rows.get(m.group(1))
            return row.deleting[0] if row and len(row.deleting) == 1 else None
        if mangled in self.learned:
            return self.learned[mangled]
        cls, _, name = plain.rpartition("::")
        row = self.rows.get(cls)
        if row is None:
            return None
        if name in (cls, "~" + cls):
            known = row.ctors if name == cls else row.dtors
            return known[0] if len(known) == 1 else None
        if m := re.fullmatch(r"Slot([0-9a-f]+)", name):
            i = int(m.group(1), 16) // 4
            return self.slots[cls][i] if i < row.slots else None
        m = re.fullmatch(r"FUN_([0-9a-f]{8})", name)
        if m is None:
            return None
        a = int(m.group(1), 16)
        if a in self.slots[cls]:
            return a
        slots = self.families[self._root(cls)].get(a, set())
        if len(slots) != 1 or min(slots) >= row.slots:
            return None
        return self.slots[cls][min(slots)]
