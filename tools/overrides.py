"""Where a class's virtual functions and destructors are, from config/<module>/classes.tsv.

A virtual function without a real name has the address name of one
implementation, and C++ has every class that overrides it use that name: the
address in EEUnit::FUN_00628b8e is RTSUnit's, not EEUnit's. The vtables tell
which is meant: the slot where some class of the same hierarchy has that
function, in the class's own vtable. So a virtual function may be called after
the implementation of any class of the hierarchy, as long as that one is in no
other slot there. One whose implementations are all shared (an empty function,
which the linker folds with every other) is called Slot<offset in the vtable>.
A class's only constructor and destructor come from the table's columns. learn() has
the rest from an object of ours, deleting destructors too: a class's vtable in it lists
the names, the original's the addresses.

A line in symbols.tsv or an export goes before these.
"""
from __future__ import annotations

import re
import struct
from collections.abc import Callable
from pathlib import Path
from typing import NamedTuple

import demangle


class Row(NamedTuple):
    vtable: int
    base: str
    slots: int
    ctors: list[int]
    dtors: list[int]


def spelled(name: str) -> str:
    """A class of classes.tsv as demangle spells it: RTTI's templates have no spaces between their arguments."""
    return re.sub(r",(?! )", ", ", name)


def _first(bases: str) -> str:
    """The first of the bases, which has commas of its own if it's a template."""
    found = re.match(r"(?:[^,<]|<(?:[^<>]|<[^<>]*>)*>)*", bases)
    return found.group(0) if found else ""


def _addresses(column: str) -> list[int]:
    return [int(a, 16) for a in re.findall(r"\b[0-9a-f]{8}\b", column)]


def _class(symbol: str) -> str:
    """A class's name without spaces, as RTTI and demangle agree on, from what a symbol has of it."""
    try:
        return demangle.demangle(f"??_7{symbol}6B@").name.spell(tags=False).removesuffix("::`vftable'").replace(" ", "")
    except demangle.Error:
        return ""


class Overrides:
    def __init__(self, classes: Path, read: Callable[[int, int], bytes]) -> None:
        self.rows: dict[str, Row] = {}
        self.families: dict[str, dict[int, set[int]]] = {}  # by root: a function's slots
        self.slots: dict[str, list[int]] = {}
        self.tables: dict[tuple[str, str], list[int]] = {}  # every vtable's slots, by class and base; "" if it has one
        self.learned: dict[str, int] = {}               # by mangled name, see learn()
        for line in classes.read_text().splitlines() if classes.exists() else []:
            c = line.split("\t")
            if not re.fullmatch(r"[0-9a-f]{8}", c[0]):
                continue
            vtable = int(c[0], 16)
            own = list(struct.unpack(f"<{c[3]}I", read(vtable, 4 * int(c[3]))))
            for base in re.findall(r"(?:[^,<]|<(?:[^<>]|<[^<>]*>)*>)+", c[6]):
                base, _, at = base.partition("@")
                if int(at or "0", 16) == int(c[2], 16):
                    self.tables[c[1].replace(" ", ""), base.replace(" ", "")] = own
            if c[2] != "0":
                continue
            self.tables[c[1].replace(" ", ""), ""] = own
            first, name = _first(c[6]), spelled(c[1])
            self.rows[name] = Row(vtable, "" if first == "-" or "@" in first else spelled(first), int(c[3]),
                                  _addresses(c[8]), _addresses(c[9]))
            self.slots[name] = own
        for name in self.rows:
            family = self.families.setdefault(self._root(name), {})
            for i, a in enumerate(self.slots[name]):
                family.setdefault(a, set()).add(i)

    def _root(self, name: str) -> str:
        while (base := self.rows[name].base) in self.rows:
            name = base
        return name

    def learn(self, vtable: str, slots: dict[int, str]) -> None:
        """Where the virtual functions are that our vtable (??_7Class@@6B@, or ??_7Class@@6BBase@@@ of a
        class with several) has, by slot."""
        m = re.fullmatch(r"\?\?_7(.+?@@)6B(.*)@", vtable)
        own = self.tables.get((_class(m[1]), _class(m[2]) if m[2] else ""), []) if m else []
        for i, name in slots.items():
            if i < len(own) and not name.startswith(("__imp_", "??_E", "__purecall")):
                self.learned.setdefault(name, own[i])

    def address(self, plain: str, mangled: str = "") -> int | None:
        """Of a function by its Class::name (fcompare.plain) and mangled name, or None."""
        if mangled in self.learned:
            return self.learned[mangled]
        if mangled.startswith(("??_G", "??_E")):
            return None         # which of the two a vtable has isn't in the table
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
