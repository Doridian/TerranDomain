#!/usr/bin/env python3
"""A recording's orders (docs/REPLAY.md) to read and to write by hand.

  orders.py show REC            the recording with each order's fields
  orders.py make TEXT -o REC    and back: a recording from such a text
  orders.py check               every recording comes out the same that way (in selftest)

In the text an order is a line of words, `do` for `order`:

  do 1000 SelectUnit 0x01000003
  do 1000 AttackUnit 0x02000005 0
  do 1200 from=1 +force PathTo 0.0 24.5 30.0 0 1 0 1

the tick; `from=SLOT` if it isn't the person at this machine; `+force` or `-force` if the
order isn't what its kind usually is; the class of EEMessages.h without its EEM; and
its fields as config/ee/messages.tsv has them (docs/NETWORK.md names them), but the
selection serial, which is counted here. A number with a point in it is a float.
`serial=N` sets the serial that isn't the count's. A text is a word, with ~ for a space;
where a list is, the rest of the line are its elements, its count first (a civilization's bonuses: and then its name). Lines that don't
start with `do` are kept.
"""
from __future__ import annotations

import argparse
import re
import struct
from pathlib import Path
from typing import NamedTuple

ROOT = Path(__file__).resolve().parent.parent
MESSAGES = ROOT / "config" / "ee" / "messages.tsv"
OWN = 0xfe          # the slot of the person who plays at this machine
# what executes whatever the selection is, and what the player's serial is from then on (004b18c5)
FORCED = {"AddUnitToSelectedGroup", "GameRestarting", "InGameChat", "LagStatus", "LoadMainScreen",
          "LoadMainScreenResponse", "LoadOrSaveGame", "LoadOrSaveGameResponse", "PlayerSlotInfo",
          "RemoveUnitFromSelectedGroup", "Resign", "SavedGroupAddSelection", "SavedGroupSelect", "SelectTheseUnits",
          "SelectUnit", "SelectUnits", "AddUnitsToSelectedGroup", "AddAndRemoveUnitsFromSelectedGroup",
          "AlwaysAddUnitToSelectedGroup", "StartLoadingResponse", "UnselectAllUnits"}
SELECTS = {"AddUnitToSelectedGroup", "RemoveUnitFromSelectedGroup", "SavedGroupAddSelection", "SavedGroupSelect",
           "SelectTheseUnits", "SelectUnit", "SelectUnits", "AddUnitsToSelectedGroup",
           "AddAndRemoveUnitsFromSelectedGroup", "AlwaysAddUnitToSelectedGroup",
           "UnselectAllUnits"}


class OrderError(Exception):
    pass


class Kind(NamedTuple):
    type: int
    name: str           # AttackUnit
    fields: list[str]   # after the serial: bytes, str, or list and its elements' bytes

    @property
    def label(self) -> str:         # as the recording's: for reading only
        return re.sub(r"(?<=[a-z])(?=[A-Z])|(?<=[A-Z])(?=[A-Z][a-z])", " ", self.name)


def kinds() -> list[Kind]:
    out = []
    for line in MESSAGES.read_text().splitlines():
        if not line.startswith("0x"):
            continue
        c = line.split("\t")
        fields: list[str] = []
        for word in c[6].split()[1:]:
            size = word.partition(":")[2]
            if word.startswith("n:"):
                fields.append("n" + size)
            elif word.startswith("list:"):
                fields.append("list" + size.partition("*")[0])
            elif size == "str":
                fields.append("str")
            else:           # a point is two or three floats
                fields += [size] if int(size) <= 4 else ["4"] * (int(size) // 4)
        out.append(Kind(int(c[0], 16), c[1].removeprefix("EEM"), fields))
    return out


def number(word: str, size: int) -> bytes:
    if "." in word and size == 4:
        return struct.pack("<f", float(word))
    return (int(word, 0) & ((1 << 8 * size) - 1)).to_bytes(size, "little")


def text(data: bytes) -> str:
    """A field, as number reads it."""
    v = int.from_bytes(data, "little")
    if len(data) == 4 and v:
        f = float(struct.unpack("<f", data)[0])
        if 1e-4 < abs(f) < 1e6:
            return shortest(f, data)
        return str(v) if v < 0x10000 else "-1" if v == 0xffffffff else f"{v:#010x}"
    return str(v)


def shortest(f: float, data: bytes) -> str:
    for digits in range(1, 18):
        s = f"{f:.{digits}f}"
        if struct.pack("<f", float(s)) == data:
            return s
    return repr(f)


def after(kind: Kind) -> int:
    """How many fields come after the list: none, or a civilization's name."""
    return len(kind.fields) - 1 - next(i for i, f in enumerate(kind.fields) if f.startswith("list"))


def encode(kind: Kind, words: list[str], slot: int, serial: int) -> bytes:
    out = bytes([0, kind.type, 0xff, slot, serial])
    at = 0
    for field in kind.fields:
        if field.startswith("list"):
            end = len(words) - after(kind)
            out += b"".join(number(w, int(field[4:])) for w in words[at:end])
            at = end
            continue
        if at == len(words):
            raise OrderError(f"{kind.name} has {len(kind.fields)} fields: {' '.join(kind.fields)}")
        if field == "str":
            s = b"" if words[at] == "~~" else words[at].replace("~", " ").encode("latin-1")
            out += struct.pack("<I", len(s) + 2) + s + b"\0\0"
        else:
            out += number(words[at], int(field.removeprefix("n")))
        at += 1
    if at != len(words):
        raise OrderError(f"{kind.name} has only {len(kind.fields)} fields: {' '.join(kind.fields)}")
    return out


def decode(kind: Kind, data: bytes) -> list[str]:
    words: list[str] = []
    at = 5
    for field in kind.fields:
        if field == "str":
            n = struct.unpack_from("<I", data, at)[0]
            words.append(data[at + 4:at + 2 + n].decode("latin-1").replace(" ", "~") or "~~")
            at += n + 4
        elif field.startswith("list"):
            size = int(field[4:])
            end = at + size * int(words[-1]) if after(kind) else len(data)
            words += [text(data[i:i + size]) for i in range(at, end, size)]
            at = end
        else:
            size = int(field.removeprefix("n"))
            words.append(text(data[at:at + size]))
            at += size
    return words


def make(lines: list[str]) -> list[str]:
    named = {k.name: k for k in kinds()}
    serials: dict[int, int] = {}
    out = []
    for n, line in enumerate(lines, 1):
        if not line.startswith("do "):
            out.append(line)
            continue
        words = line.split("#")[0].split()[1:]
        try:
            tick, words = int(words[0]), words[1:]
            slot, force, fixed = OWN, None, None
            while "=" in words[0] or words[0][0] in "+-":
                if words[0].startswith("from="):
                    slot = int(words[0][5:])
                elif words[0].startswith("serial="):
                    fixed = int(words[0][7:])
                else:
                    force = words[0] == "+force"
                words = words[1:]
            kind = named[words[0]]
            serial = serials.get(slot, 0) if fixed is None else fixed
            if kind.name in SELECTS:
                serial = serial % 255 + 1 if fixed is None else fixed
                serials[slot] = serial
            data = encode(kind, words[1:], slot, serial)
        except (ValueError, IndexError, KeyError, struct.error, OrderError) as e:
            raise OrderError(f"line {n}: {line}: {e!r}")
        force = kind.name in FORCED if force is None else force
        out.append(f"order\t{tick}\t{int(force)}\t{kind.label}\t{data.hex()}")
    return out


def show(lines: list[str]) -> list[str]:
    by_type = {k.type: k for k in kinds()}
    serials: dict[int, int] = {}
    out = []
    for line in lines:
        if not line.startswith("order\t"):
            out.append(line)
            continue
        _, tick, forced, _, data = line.split("\t")
        raw = bytes.fromhex(data)
        kind = by_type[raw[1]]
        slot, serial = raw[3], raw[4]
        expected = serials.get(slot, 0)
        words = ["do", tick] + ([f"from={slot}"] if slot != OWN else [])
        if kind.name in SELECTS:
            expected = expected % 255 + 1
            serials[slot] = serial
        words += [f"serial={serial}"] if serial != expected else []
        if int(forced) != (kind.name in FORCED):
            words.append("+force" if int(forced) else "-force")
        out.append(" ".join([*words, kind.name, *decode(kind, raw)]))
    return out


def relabel(line: str) -> str:
    """An order's line with the name that make gives it: the game's own labels have a few of their own."""
    c = line.split("\t")
    if c[0] == "order":
        c[3] = next(k.label for k in kinds() if k.type == int(c[4][2:4], 16))
    return "\t".join(c)


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    s = sub.add_parser("show")
    s.add_argument("recording", type=Path)
    s = sub.add_parser("make")
    s.add_argument("text", type=Path)
    s.add_argument("-o", dest="out", type=Path, required=True)
    sub.add_parser("check")
    args = ap.parse_args()
    try:
        if args.cmd == "check":
            recordings = sorted((ROOT / "config" / "ee" / "replay").glob("*.tsv"))
            for path in recordings:
                lines = path.read_text().splitlines()
                if make(show(lines)) != [relabel(line) for line in lines]:
                    raise OrderError(f"{path}: not the same after show and make")
            print(f"orders: {len(recordings)} recordings, ok")
        elif args.cmd == "show":
            print("\n".join(show(args.recording.read_text().splitlines())))
        else:
            args.out.write_text("\n".join(make(args.text.read_text().splitlines())) + "\n")
    except OrderError as e:
        raise SystemExit(f"orders: {e}")


if __name__ == "__main__":
    main()
