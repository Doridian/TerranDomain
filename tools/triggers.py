"""A recording's triggers (docs/REPLAY.md): lines that describe a scenario's areas, objects,
triggers, conditions and effects, made into what the game loads, EEScenarioManager's part of a
scenario (tools/scn.py). A module of replay.py's.

  triggers TICK                         when they're loaded; the lines below follow it
  area NAME FIELD=VALUE ...
  object NAME FIELD=VALUE ...
  trigger NAME FIELD=VALUE ...          what follows is its own:
  condition FIELD=VALUE ...             with negated, and connective (1 and, 2 or) before the next
  effect SECONDS FIELD=VALUE ...

The fields are scn.py's, 0 or empty unless given. A field that names an area, an object or a
trigger may have its name. A trigger without conditions always goes off.
"""
from __future__ import annotations

from collections.abc import Callable

import scn

KINDS = ("triggers", "area", "object", "trigger", "condition", "effect")
VERSION = 231                   # what the game writes itself


class Blank(scn.Coder):
    """Reads a record of nothing but zeros and empty texts."""

    def __init__(self) -> None:
        super().__init__(b"", "blank", VERSION)

    def take(self, n: int) -> bytes:
        return bytes(n)

    def string(self, d: scn.Record, name: str) -> None:
        d[name] = ""


def blank(item: Callable[[scn.Coder, scn.Record], None]) -> scn.Record:
    d: scn.Record = {}
    item(Blank(), d)
    return d


def table(field: str) -> str:
    """The kind of line that a field of a condition, an effect or an object refers to, if it does."""
    return "object" if field.endswith("_object") else field.split("_")[0].rstrip("s")


def value(field: str, old: object, text: str, names: dict[str, int]) -> object:
    if isinstance(old, str):
        return text
    kind = table(field)
    if isinstance(old, list):
        return [names[f"{kind} {t}"] if f"{kind} {t}" in names else int(t) for t in text.split(",")]
    if f"{kind} {text}" in names:
        return names[f"{kind} {text}"]
    return float(text) if isinstance(old, float) else int(text)


def fill(d: scn.Record, words: list[str], names: dict[str, int]) -> scn.Record:
    for w in words:
        k, _, v = w.partition("=")
        if k not in d:
            raise ValueError(f"no field {k}")
        d[k] = value(k, d[k], v, names)
    return d


def pack(rows: list[list[str]]) -> bytes:
    """The bytes for the lines, each split at its tabs. ValueError for what isn't right in them."""
    m = blank(scn.manager)
    names: dict[str, int] = {}
    # what each list has at its start isn't in the file: "always", everything, "off the map" and "anywhere"
    first = {"area": 2, "object": 1, "trigger": 0}
    count = dict.fromkeys(first, 0)
    for r in rows:
        if r[0] in first:
            if f"{r[0]} {r[1]}" in names or r[1].isdigit():
                raise ValueError(f"{r[0]} {r[1]}: a number, or there already")
            names[f"{r[0]} {r[1]}"] = first[r[0]] + count[r[0]]
            count[r[0]] += 1
    for r in rows:
        if r[0] in first:
            item = {"area": scn.area, "object": scn.sm_object, "trigger": scn.trigger}[r[0]]
            d = blank(item)
            if r[0] == "trigger":
                d["enabled"] = 1
            fill(d, r[2:], names)
            m[r[0] + "s"].append(d | {"name": r[1], "id": first[r[0]] + len(m[r[0] + "s"])})
        elif not m["triggers"]:
            raise ValueError(f"{r[0]} before the first trigger")
        elif r[0] == "condition":
            d = fill(blank(scn.condition) | {"negated": 0, "connective": 1}, r[1:], names)
            m["conditions"].append({**{k: v for k, v in d.items() if k not in ("negated", "connective")},
                                    "id": len(m["conditions"]) + 1})
            m["triggers"][-1]["conditions"].append(
                {"negated": d["negated"], "connective": d["connective"], "condition": len(m["conditions"])})
        else:
            m["effects"].append(fill(blank(scn.sm_effect), r[2:], names) | {"id": len(m["effects"]) + 1})
            m["triggers"][-1]["effects"].append(
                {"delay_seconds": int(r[1]), "connective": 1, "effect": len(m["effects"])})
    for t in m["triggers"]:
        if not t["effects"]:
            raise ValueError(f"trigger {t['name']} has no effect")
        t["conditions"] = t["conditions"] or [{"negated": 0, "connective": 0, "condition": 0}]
        # the last has nothing after it: with anything else the game crashes while it loads
        t["conditions"][-1]["connective"] = t["effects"][-1]["connective"] = 0
    m["last_ids"] = [len(m[k]) + n for k, n in (("triggers", 0), ("conditions", 1), ("effects", 1), ("objects", 1), ("areas", 2))]
    c = scn.Coder(None, "triggers", VERSION)
    scn.manager(c, m)
    return b"".join(c.out)
