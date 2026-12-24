#!/usr/bin/env python3
"""The unit AI scripts, unit ai scripts\\*.tai (docs/UNITAI.md): check, describe, lint.

  tai.py check                 every script in orig/'s archives parsed, each word known to its
                               game, read as the original's reader would with the same result,
                               and written back byte for byte (make tai-check)
  tai.py show [-g GAME] NAME...   the machine the game builds from a script, its includes merged
  tai.py lint [-g GAME]        what can't work: triggers after one that always decides, triggers
                               the unit's class never finds true (ee only), states not defined
  tai.py words                 how often each word is used in the scripts, by game
  tai.py selftest              the table of words and the two readers, without game files

The words are config/ee/unitai.tsv. The grammar is stricter than the
original's reader (ee:619b9d), which skips what it doesn't understand:

  script  = (include | state)*
  include = '#include("' NAME '.tai")'
  state   = NAME '{' trigger* '}'
  trigger = (NAME | ('anyof' | 'allof') '(' NAME (',' NAME)* ')') outcome+
  outcome = 'true(' NAME ')' | 'false(' NAME ')' | 'remove()'

with white space and // comments between the tokens. The scripts' text is the
game's: nothing this prints goes in the repository.
"""
from __future__ import annotations

import argparse
import os
import re
import sys
from collections import Counter
from collections.abc import Iterator
from dataclasses import dataclass, field
from pathlib import Path

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import sst  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
WORDS = ROOT / "config" / "ee" / "unitai.tsv"
CLASSES = ROOT / "config" / "ee" / "classes.tsv"
GAMES = ("ee", "aoc")
DIRECTORY = "unit ai scripts\\"
IDLE = "Idle"
# States that need no triggers: Idle waits for orders, and entering the others removes the unit or
# puts it in its next state (ee:61ad41, ee:620687, ee:5edf00, ee:5fbba0)
LEFT_BY_CODE = {IDLE, "Dead", "Kill", "FleeDanger", "PostCalamityFlee", "EmergencyTakeoff"}

# dbobjects' class_type to the class the game makes for it (ee:62188d)
UNIT_CLASSES = {
    0: "EEUCAmbient", 1: "EEUCResource", 2: "EEUCBuilding", 3: "EEUCAirplane", 4: "EEUCNaval", 5: "EEUCLand",
    6: "EEUCLandCitizen", 7: "EEUCHelicopter", 8: "EEUCLand", 9: "EEUCProjectile", 10: "EEUCSubmergedNaval",
    11: "EEUCBomb", 12: "EEUCMissile", 13: "EEUCLandPriest", 14: "EEUCNavalPriest", 15: "EEUCLand",
    16: "EEUCLandTransport", 17: "EEUCHelicopterTransport", 18: "EEUCNavalTransport", 19: "EEUCBuilding",
    20: "EEUCTorpedo", 21: "EEUCNavalBuilding", 22: "EEUCNavalCitizen", 23: "EEUCLandMilitaryHero",
    24: "EEUCMiningBuilding", 25: "EEUCGate", 26: "EEUCHelicopterPriest", 27: "EEUCSeaAnimal",
    28: "EEUCAirAnimal", 29: "EEUCFortress",
}


class FormatError(Exception):
    pass


# --- the words --------------------------------------------------------------

@dataclass(frozen=True)
class Word:
    kind: str                   # trigger or state
    id: int
    name: str
    games: tuple[str, ...]
    by: tuple[str, ...]         # the classes that test it, or act when it's entered
    each_tick: tuple[str, ...]  # states: the classes that look for it every tick


def load_words(path: Path = WORDS) -> dict[tuple[str, str], Word]:
    """(kind, name) to the word. Raises ValueError if the table isn't well-formed."""
    out: dict[tuple[str, str], Word] = {}
    last = ("", -1, "")
    for n, line in enumerate(path.read_text().splitlines(), 1):
        if not line or line.startswith("#"):
            continue
        cells = line.split("\t")
        if len(cells) != 6 or cells[0] not in ("state", "trigger"):
            raise ValueError(f"{path.name}:{n}: not a row")
        kind, number, name, games = cells[0], int(cells[1]), cells[2], tuple(cells[3].split(","))
        if not re.fullmatch(r"[A-Za-z]+", name) or not set(games) <= set(GAMES) or (kind, name) in out:
            raise ValueError(f"{path.name}:{n}: a bad name or game, or a name twice")
        if (kind, number, name) <= last:
            raise ValueError(f"{path.name}:{n}: not sorted")
        last = (kind, number, name)
        by, tick = (tuple(c.split("@")[0].split(":")[-1] for c in cell.split()) for cell in cells[4:6])
        out[kind, name] = Word(kind, number, name, games, by, tick)
    return out


# --- the strict parse ---------------------------------------------------------

@dataclass(frozen=True)
class Token:
    before: str         # white space and comments
    text: str


@dataclass
class Condition:
    name: str
    tokens: list[Token]


@dataclass
class Outcome:
    kind: str           # true, false or remove
    target: str         # the state; empty for remove
    tokens: list[Token]


@dataclass
class Trigger:
    op: str             # anyof, allof, or empty for a single condition without either
    head: list[Token]
    conditions: list[Condition]
    close: list[Token]
    outcomes: list[Outcome]

    def target(self, kind: str) -> str:
        """The last one given wins, as each overwrites the field (ee:619d55, ee:619d9c)."""
        return next((o.target for o in reversed(self.outcomes) if o.kind == kind), "")

    def tokens(self) -> Iterator[Token]:
        yield from self.head
        for c in self.conditions:
            yield from c.tokens
        yield from self.close
        for o in self.outcomes:
            yield from o.tokens


@dataclass
class State:
    name: str
    head: list[Token]
    triggers: list[Trigger]
    close: list[Token]


@dataclass
class Include:
    name: str           # without the extension
    tokens: list[Token]


@dataclass
class Script:
    items: list[State | Include] = field(default_factory=list)
    end: str = ""       # what follows the last token

    def pack(self) -> bytes:
        out: list[Token] = []
        for item in self.items:
            if isinstance(item, Include):
                out += item.tokens
            else:
                out += item.head
                for t in item.triggers:
                    out += t.tokens()
                out += item.close
        return ("".join(t.before + t.text for t in out) + self.end).encode("latin-1")


SPACE = re.compile(r"(?:[ \t\r\n]|//[^\n]*)*")
TOKEN = re.compile(r'#include|"[^"\r\n]*"|[A-Za-z]+|[(){},;]')


class Parser:
    def __init__(self, text: str, what: str) -> None:
        self.text, self.what, self.at = text, what, 0
        self.script = Script()

    def error(self, message: str) -> FormatError:
        return FormatError(f"{self.what}:{self.text.count(chr(10), 0, self.at) + 1}: {message}")

    def peek(self) -> Token | None:
        space = SPACE.match(self.text, self.at)
        assert space
        if space.end() == len(self.text):
            return None
        m = TOKEN.match(self.text, space.end())
        if not m:
            self.at = space.end()
            raise self.error("not a token")
        return Token(space[0], m[0])

    def take(self, want: str = "") -> Token:
        """The next token: want itself, or a name."""
        t = self.peek()
        if t is None:
            raise self.error(f"ends where {want or 'a name'} belongs")
        if t.text != want if want else not t.text.isalpha():
            raise self.error(f"{t.text!r} where {want or 'a name'} belongs")
        self.at += len(t.before) + len(t.text)
        return t

    def parse(self) -> Script:
        while (t := self.peek()) is not None:
            self.script.items.append(self.include() if t.text == "#include" else self.state())
        self.script.end = self.text[self.at:]
        return self.script

    def include(self) -> Include:
        tokens = [self.take("#include"), self.take("(")]
        t = self.peek()
        if t is None or not re.fullmatch(r'"[^"]+\.tai"', t.text, re.I):
            raise self.error("no script's name in quotes")
        tokens += [self.take(t.text), self.take(")")]
        if (semicolon := self.peek()) and semicolon.text == ";":
            tokens.append(self.take(";"))
        return Include(t.text[1:-5], tokens)

    def state(self) -> State:
        name = self.take()
        head, triggers = [name, self.take("{")], []
        while (t := self.peek()) and t.text != "}":
            triggers.append(self.trigger())
        return State(name.text, head, triggers, [self.take("}")])

    def trigger(self) -> Trigger:
        first = self.take()
        trigger = Trigger("", [], [Condition(first.text, [first])], [], [])
        if first.text in ("anyof", "allof"):
            trigger = Trigger(first.text, [first, self.take("(")], [], [], [])
            while True:
                t = self.take()
                trigger.conditions.append(Condition(t.text, [t]))
                if (comma := self.peek()) is None or comma.text != ",":
                    break
                trigger.conditions[-1].tokens.append(self.take(","))
            trigger.close.append(self.take(")"))
        while (t := self.peek()) and t.text in ("true", "false", "remove"):
            tokens, target = [self.take(t.text), self.take("(")], ""
            if t.text != "remove":
                tokens.append(self.take())
                target = tokens[-1].text
            trigger.outcomes.append(Outcome(t.text, target, [*tokens, self.take(")")]))
        if not trigger.outcomes:
            raise self.error("a trigger without an outcome")
        return trigger


def parse(data: bytes, what: str = "script") -> Script:
    return Parser(data.decode("latin-1"), what).parse()


def check_words(script: Script, game: str, words: dict[tuple[str, str], Word], what: str) -> None:
    def known(kind: str, name: str) -> None:
        w = words.get((kind, name))
        if w is None or game not in w.games:
            only = f", only to {w.games[0]}" if w else ""
            raise FormatError(f"{what}: {kind} {name} isn't known to {game}{only}")
    for item in script.items:
        if isinstance(item, State):
            known("state", item.name)
            for t in item.triggers:
                for c in t.conditions:
                    known("trigger", c.name)
                for o in t.outcomes:
                    if o.target:
                        known("state", o.target)


# --- as the original reads it -------------------------------------------------

@dataclass(frozen=True)
class Rule:
    """An EEUnitTrigger: its two flags, its conditions, and the states it leads to."""
    any: bool
    all: bool
    conditions: tuple[str, ...]
    true: str
    false: str


# ("include", name) or ("state", name) or a rule of the last state
Event = tuple[str, str] | Rule


def squeeze(text: str) -> str:
    """ee:617b42. One '/' starts a comment, and its line's end leaves no space behind."""
    out: list[str] = []
    comment = space = listing = False
    for i, c in enumerate(text):
        if comment:
            comment = c != "\n"
        elif c == "/":
            comment = True
        elif c in "\r\n \t":
            if not space and out:
                out.append(" ")
                space = True
        else:
            listing = listing or text.startswith(("anyof(", "allof("), i)
            if c == ")" and listing:
                out.append(",")
                listing = False
            out.append(c)
            space = False
    return "".join(out)


def original(data: bytes) -> list[Event]:
    """ee:619b9d, state by state, up to where it stops reading."""
    text, at = squeeze(data.decode("latin-1").partition("\0")[0]), 0
    events: list[Event] = []
    delimiters, mode, pushed, token = " ", 0, "", ""
    flags, conditions, targets = (True, False), [], ["", ""]

    def condition() -> None:
        conditions.append(token)

    while True:
        if pushed:
            token, pushed = pushed, ""
        else:                       # ee:617ad1
            start, quoted = at, False
            while at < len(text) and (quoted or text[at] not in delimiters):
                quoted ^= text[at] == '"'
                at += 1
            token = text[start:at]
            at += at < len(text)
            if not token:
                return events
        if mode == 0:
            if "#include(" in token:
                events.append(("include", token[10:10 + max(len(token) - 16, 0)]))
            else:
                events.append(("state", token))
                mode = 1
        elif mode == 1:
            if token[0] == "{":
                flags, conditions, targets, mode = (True, False), [], ["", ""], 2
        elif mode == 2:
            flags = ("anyof(" in token, "allof(" in token)
            if any(flags):
                delimiters = ", "
                at += 5 - len(token)
                mode = 3
            else:
                flags = (True, False)
                condition()
                mode = 4
        elif mode == 3:
            if token[0] == ")":
                delimiters, mode = " ", 4
            else:
                condition()
        elif (i := token.find("true(")) >= 0:
            targets[0] = token[i + 5:i + 5 + max(len(token) - 6, 0)]
        elif (i := token.find("false(")) >= 0:
            targets[1] = token[i + 6:i + 6 + max(len(token) - 7, 0)]
        elif "remove()" not in token:
            events.append(Rule(*flags, tuple(conditions), *targets))
            mode = 0
            if token[0] != "}":
                flags, conditions, targets, mode = (True, False), [], ["", ""], 2
                pushed = token


def meant(script: Script) -> list[Event]:
    """What original() should make of it."""
    out: list[Event] = []
    for item in script.items:
        if isinstance(item, Include):
            out.append(("include", item.name))
            continue
        out.append(("state", item.name))
        for t in item.triggers:
            out.append(Rule(t.op != "allof", t.op == "allof", tuple(c.name for c in t.conditions),
                            t.target("true"), t.target("false")))
    return out


# --- the machine --------------------------------------------------------------

Machine = dict[str, list[Rule]]


def add(rules: list[Rule], rule: Rule) -> None:
    """EEUnitAction::AddTrigger, ee:618ed9: one on a single condition takes the place of an earlier one
    on the same condition, and removes it if it leads nowhere (what remove() makes)."""
    if rule.any and len(rule.conditions) == 1:
        same = [i for i, r in enumerate(rules) if r.any and r.conditions == rule.conditions]
        if same:
            if rule.true or rule.false:
                rules[same[0]] = rule
            else:
                del rules[same[0]]
            return
    rules.append(rule)


@dataclass
class Loader:
    """ee:619ac0 over one game's scripts."""
    scripts: dict[str, bytes]
    missing: set[str] = field(default_factory=set)

    def read(self, name: str, machine: Machine, inside: tuple[str, ...] = ()) -> None:
        data = self.scripts.get(name.lower())
        if data is None:
            self.missing.add(name)
            return
        if name.lower() in inside:
            raise FormatError(f"{name} includes itself")
        state = ""
        for e in original(data):
            if isinstance(e, Rule):
                add(machine[state], e)
            elif e[0] == "include":
                self.read(e[1], machine, (*inside, name.lower()))
            else:
                state = e[1]
                machine.setdefault(state, [])

    def machine(self, name: str) -> tuple[Machine, set[str]]:
        """The states, and which of them no script defines: the game makes those empty (ee:618be0)."""
        m: Machine = {}
        self.read(name, m)
        bare = {s for rules in m.values() for r in rules for s in (r.true, r.false) if s} - m.keys()
        m.update((s, []) for s in sorted(bare))
        if IDLE not in m:
            m[IDLE] = []
            bare.add(IDLE)
        return m, bare


def scripts() -> dict[str, dict[str, bytes]]:
    """By game, then by name in lower case without the extension."""
    out: dict[str, dict[str, bytes]] = {}
    for what, data in sst.members(".tai"):
        archive, _, member = what.partition(":")
        if not member.startswith(DIRECTORY):
            raise FormatError(f"{what}: not in {DIRECTORY}")
        game = out.setdefault(archive.split("/")[0], {})
        name = member[len(DIRECTORY):-4]
        if name in game:
            raise FormatError(f"{what}: twice in one game")
        game[name] = data
    return out


# --- commands -----------------------------------------------------------------

def cmd_check(args: argparse.Namespace) -> None:
    words = load_words()
    bad = 0
    for game, found in scripts().items():
        counts: Counter[str] = Counter()
        loader = Loader(found)
        for name, data in sorted(found.items()):
            what = f"{game}:{name}.tai"
            try:
                script = parse(data, what)
                if script.pack() != data:
                    raise FormatError(f"{what}: doesn't write back byte for byte")
                check_words(script, game, words, what)
                wanted, got = meant(script), original(data)
                for i, e in enumerate(wanted):
                    if i < len(got) and got[i] == e:
                        continue
                    other = got[i] if i < len(got) else None
                    if isinstance(e, tuple) and isinstance(other, tuple) and e[0] == other[0] == "include":
                        print(f"note {what}: the game looks for {other[1]!r} where the script includes {e[1]!r}")
                        continue
                    raise FormatError(f"{what}: the original reads {got[i:i + 1]}, not {e}")
                if len(got) != len(wanted):
                    raise FormatError(f"{what}: the original reads more: {got[len(wanted):][:1]}")
                loader.machine(name)
            except FormatError as e:
                print(f"BAD  {e}")
                bad += 1
                continue
            for item in script.items:
                counts["include" if isinstance(item, Include) else "state"] += 1
                if isinstance(item, State):
                    counts["trigger"] += len(item.triggers)
        for name in sorted(loader.missing):
            print(f"note {game}: {name}.tai is included and isn't there")
        print(f"tai-check: {game}: {len(found)} scripts, {counts['include']} includes, {counts['state']} states,"
              f" {counts['trigger']} triggers")
    if bad:
        raise SystemExit(f"tai-check: {bad} scripts are wrong")
    print("tai-check: all parse, the original's reader would read the same, and they write back byte for byte")


def describe(r: Rule) -> str:
    what = r.conditions[0] if r.any and len(r.conditions) == 1 else \
        f"{'allof' if r.all else 'anyof'}({', '.join(r.conditions)})"
    return what + (f" -> {r.true}" if r.true else "") + (f"  else -> {r.false}" if r.false else "")


def cmd_show(args: argparse.Namespace) -> None:
    loader = Loader(scripts()[args.game])
    for name in args.names:
        machine, bare = loader.machine(name.lower().removesuffix(".tai"))
        print(f"{name}:")
        for state, rules in machine.items():
            print(f"  {state}{'  (not defined)' if state in bare else ''}")
            for r in rules:
                print(f"    {describe(r)}")


def bases() -> dict[str, str]:
    """Each class's direct base (config/ee/classes.tsv)."""
    rows = (line.split("\t") for line in CLASSES.read_text().splitlines() if not line.startswith("#"))
    return {r[1]: r[6].split("@")[0].split(",")[0] for r in rows if len(r) > 6 and r[2] == "0"}


def users(game: str) -> dict[str, set[str]]:
    """Which unit classes each script is given to, by the objects' table. The Art of Conquest's classes
    aren't in config/, so there it's only which scripts are used."""
    import dat
    schema = dat.load_schema()
    out: dict[str, set[str]] = {}
    for _, label, found in dat.tables([], None):
        if label != game or "dbobjects" not in found:
            continue
        table = dat.Codec(schema, schema.tables["dbobjects"], game).read(found["dbobjects"])
        for _, row in dat.live_rows(table["rows"]):
            script = row["script"] if isinstance(row["script"], str) else row["script"]["text"]
            if script:
                out.setdefault(script.lower(), set())
                if game == "ee":
                    out[script.lower()].add(UNIT_CLASSES[row["class_type"]])
    return out


def lint(name: str, machine: Machine, bare: set[str], classes: set[str],
         words: dict[tuple[str, str], Word]) -> Iterator[str]:
    base = bases()
    lines: dict[str, set[str]] = {c: set() for c in classes}
    for c, line in lines.items():
        at = c
        while at:
            line.add(at)
            at = base.get(at, "")

    def deaf(kind: str, word: str) -> list[str]:
        """The classes for which neither they nor any goal know the word."""
        w = words[kind, word]
        if any(b.startswith("EEUG") or b == "EEUnitGoal" for b in (*w.by, *w.each_tick)):
            return []
        return sorted(c for c in classes if not lines[c] & {*w.by, *w.each_tick})

    for state, rules in machine.items():
        if state in bare and state not in LEFT_BY_CODE:
            yield f"{state}: led to, not defined: no trigger ends it, so only the code can"
        for i, r in enumerate(rules):
            single = len(r.conditions) == 1
            if i + 1 < len(rules) and (r.true and r.false or r.true and single and r.conditions[0] == "AlwaysTrue"):
                yield f"{state}: {describe(r)}: always decides, so {len(rules) - i - 1} after it never run"
                break
        for r in rules:
            for c in r.conditions:
                if who := deaf("trigger", c):
                    all_of_them = "" if len(who) < len(classes) else "any class of its: "
                    yield f"{state}: {c} is never true for {all_of_them}{', '.join(who)}"


def cmd_lint(args: argparse.Namespace) -> None:
    words = load_words()
    loader = Loader(scripts()[args.game])
    given = users(args.game)
    for name in sorted(loader.scripts):
        if name not in given:
            print(f"{name}: no object uses it{'' if not any_includes(loader, name) else ' but by an include'}")
    for name, classes in sorted(given.items()):
        machine, bare = loader.machine(name)
        for line in dict.fromkeys(lint(name, machine, bare, classes, words)):
            print(f"{name}: {line}")
    for name in sorted(loader.missing):
        print(f"{name}: isn't there")


def any_includes(loader: Loader, name: str) -> bool:
    return any(e[0] == "include" and e[1].lower() == name for data in loader.scripts.values()
               for e in original(data) if not isinstance(e, Rule))


def cmd_words(args: argparse.Namespace) -> None:
    used: dict[str, Counter[tuple[str, str]]] = {}
    for game, found in scripts().items():
        count = used.setdefault(game, Counter())
        for data in found.values():
            for item in parse(data).items:
                if isinstance(item, State):
                    count["state", item.name] += 1
                    for t in item.triggers:
                        count.update(("trigger", c.name) for c in t.conditions)
                        count.update(("state", o.target) for o in t.outcomes if o.target)
    for key, w in load_words().items():
        print(f"{w.kind:8}{w.id:6} {w.name:40}" + "".join(
            f"{used[g][key] if g in w.games else '-':>5}" for g in GAMES if g in used))


SAMPLE = b"""// ours, not the game's
#include("Some Other.tai")
Idle
{
\tAlwaysTrue true(Advance)
\tanyof(Reloaded) true(Idle) false(Advance)\t// one condition, so later ones like it replace it
\tallof(Reloaded,AlwaysTrue) true(Idle)
}
Idle { Reloaded false(Idle) AlwaysTrue remove() }"""


def cmd_selftest(args: argparse.Namespace) -> None:
    words = load_words()
    script = parse(SAMPLE)
    assert script.pack() == SAMPLE
    check_words(script, "ee", words, "sample")
    assert original(SAMPLE) == meant(script)
    machine, bare = Loader({"sample": SAMPLE, "some other": b"Advance { AlwaysTrue true(Idle) }"}).machine("sample")
    assert not bare and [describe(r) for r in machine["Idle"]] == [
        "Reloaded  else -> Idle", "allof(Reloaded, AlwaysTrue) -> Idle"]
    # what only the original accepts, or reads otherwise
    assert original(b"A/ comment\nB { }")[0] == ("state", "AB")
    assert original(b'#include("X.tai");') == [("include", "X.")]
    for wrong in (b"Idle { Reloaded }", b"Idle { anyof() true(Idle) }", b"Idle { Reloaded true(Idle)", b"Idle ?"):
        try:
            parse(wrong)
        except FormatError:
            continue
        raise SystemExit(f"tai: {wrong!r} should be refused")
    try:
        check_words(parse(b"Idle { Reloded true(Idle) }"), "ee", words, "sample")
    except FormatError:
        print(f"tai: {len(words)} words and the readers are fine")
    else:
        raise SystemExit("tai: an unknown word should be refused")


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    sub.add_parser("check")
    s = sub.add_parser("show")
    s.add_argument("names", nargs="+")
    s.add_argument("-g", "--game", choices=GAMES, default="ee")
    s = sub.add_parser("lint")
    s.add_argument("-g", "--game", choices=GAMES, default="ee")
    sub.add_parser("words")
    sub.add_parser("selftest")
    args = ap.parse_args()
    try:
        {"check": cmd_check, "show": cmd_show, "lint": cmd_lint, "words": cmd_words,
         "selftest": cmd_selftest}[args.cmd](args)
    except FormatError as e:
        raise SystemExit(f"tai: {e}") from None


if __name__ == "__main__":
    main()
