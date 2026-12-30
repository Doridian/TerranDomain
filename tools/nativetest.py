#!/usr/bin/env python3
"""The tests of a module's functions in the native build (docs/DECOMPILING.md, "The same tests natively").

  tools/nativetest.py [--sanitize] [-v] [NAME...]   default every test of tests/lle

A test Puts what the original's function does under Wine and what ours, built by clang, does here: the same bytes.
`make difftest MOD=lle` writes the original's down (build/difftest/lle/record/), and what they come to is in
tests/lle/native.tsv: with that alone, as in CI, it's known that a test differs, with the records also where.

tools/port.py test runs this, too (make porttest NAME=functions). TD_JOBS: how many tests at a time (4).
"""
from __future__ import annotations

import argparse
import os
import re
import struct
import subprocess
import sys
from collections import defaultdict
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from typing import NamedTuple

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import demangle  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
MODULE = "lle"
LIST = ROOT / "tests" / MODULE / "native.tsv"
RECORDS = ROOT / "build" / "difftest" / MODULE / "record"
HEADER = "# test\tcases\tthe record's hash, or - and why the test is only for Wine (tools/nativetest.py)\n"
TIMEOUT = 120


class Expected(NamedTuple):
    cases: int
    hash: str                   # "-": it doesn't run natively
    why: str = ""


def read_list() -> dict[str, Expected]:
    out: dict[str, Expected] = {}
    if LIST.exists():
        for line in LIST.read_text().splitlines():
            if line and not line.startswith("# "):
                name, cases, value, *why = line.split("\t")
                out[name] = Expected(int(cases), value, *why)
    return out


def record_path(name: str) -> Path:
    """Where the original's record of a test is. A mangled name can be no file's."""
    return RECORDS / re.sub(r"[^\w.-]", "_", name)


def check_list(tests: list[str], is_all: bool, write: bool) -> bool:
    """Whether the list has what the original's records come to; or write it (tools/difftest.py)."""
    known = read_list()
    new = dict(known) if not is_all else {t: e for t, e in known.items() if t in tests}
    for name in tests:
        if record_path(name).exists() and not (name in known and known[name].hash == "-"):
            low, high, cases, _ = struct.unpack("<4I", record_path(name).open("rb").read(16))
            new[name] = Expected(cases, f"{high:08x}{low:08x}")
    changed = sorted(t for t in known.keys() | new.keys() if known.get(t) != new.get(t))
    if not changed:
        return True
    if write:
        LIST.write_text(HEADER + "".join("\t".join([t, str(e.cases), e.hash, *([e.why] if e.why else [])]) + "\n"
                                         for t, e in sorted(new.items())))
        print(f"difftest: {len(changed)} lines of {LIST.relative_to(ROOT)} are new")
        return True
    print(f"difftest: {LIST.relative_to(ROOT)} is out of date (make difftest MOD={MODULE} RECORD=1): {', '.join(changed)}")
    return False


# --- the names --------------------------------------------------------------------

def key(name: str) -> str:
    """A declaration without what the two compilers' names say differently."""
    name = re.sub(r",\s*std::(?:less|allocator)<", ", @<", name)
    while "@<" in name:                         # the containers' last arguments
        at = name.index(", @<")
        end, depth = at + 4, 1
        while depth:
            depth += {"<": 1, ">": -1}.get(name[end], 0)
            end += 1
        name = name[:at] + name[end:]
    name = name.replace("DrawTextA", "DrawText")        # windows.h has a macro there
    name = re.sub(r"\bconst\b|\b__\w+(?=[ *])|\(void\)$", lambda m: "()" if m[0] == "(void)" else "", name)
    return re.sub(r"\s", "", name)


def vc6_key(mangled: str) -> tuple[str, str]:
    """A VC6 name's plain one, and with its parameters."""
    symbol = demangle.demangle(mangled)
    name = symbol.name.spell(tags=False)
    if symbol.name.last.special in ("ctor", "dtor"):
        name = re.sub(r"<[^:]*>$", "", name)    # a class template's, which is its class's
    if symbol.kind != "function":
        return key(name), key(name)
    parameters = ", ".join(demangle.spell(p, tags=False) for p in symbol.func.params)
    parameters = re.sub(r"\blong\b", "int", parameters)
    return key(re.sub(r"\blong\b", "int", name)), key(f"{re.sub(r'\blong\b', 'int', name)}({parameters})")


def symbols(program: Path) -> dict[str, dict[str, int]]:
    """The program's functions and variables: by key, with and without the parameters, each one's address."""
    raw, plain = ([line.split(" ", 2) for line in subprocess.run(
        ["nm", "-p", "--defined-only", *option, str(program)], check=True, capture_output=True, text=True).stdout.splitlines()]
        for option in ([], ["-C"]))
    out: dict[str, dict[str, int]] = defaultdict(dict)
    for (address, _, mangled), (_, _, name) in zip(raw, plain):
        if re.search(r"D0Ev$", mangled) or name.startswith(("guard variable", "typeinfo", "VTT", "non-virtual")):
            continue
        at = int(address, 16)
        name = re.sub(r"\[abi:\w+\]| \[clone .*\]", "", name).replace("(anonymous namespace)::", "")
        if name.startswith("vtable for "):
            out[key(name[11:] + "::vftable")][mangled] = at + 16    # behind the offset and the type
            continue
        whole = key(name)
        out[whole][mangled] = at
        if "(" in name:
            depth, end = 0, len(whole)
            while end:                          # the parameters' brackets, from behind
                end -= 1
                depth += {")": 1, "(": -1}.get(whole[end], 0)
                if depth == 0:
                    break
            out[whole[:end]][mangled] = at
    return out


def write_table(program: Path) -> Path:
    """Every name that the tests have in quotes and the program knows, once: where it is, from main on."""
    known = symbols(program)
    main = known["main"]["main"]
    lines: list[str] = []
    names: set[str] = set()
    for path in sorted((ROOT / "tests" / MODULE).glob("*.cpp")):
        names |= set(re.findall(r'"((?:[^"\\\n]|\\.)+)"', path.read_text()))
    for name in sorted(names):
        if name.startswith("?"):
            try:
                found = known.get(vc6_key(name)[1], {})
            except demangle.Error:
                continue
        else:
            found = known.get(key(name), {})
        # a constructor or destructor can be there twice, the second one for the classes on top of it
        found = {m: at for m, at in found.items()
                 if not any(m.replace(f"{kind}2E", f"{kind}1E") in found.keys() - {m} for kind in "CD")}
        if len(set(found.values())) == 1:
            lines.append(f"{name}\t{next(iter(found.values())) - main}\n")
    out = program.with_suffix(".tsv")
    out.write_text("".join(lines))
    return out


# --- running ----------------------------------------------------------------------

class Result(NamedTuple):
    name: str
    said: str                   # agrees, DIFFERS, ...
    cases: int
    lines: list[str]

    @property
    def is_good(self) -> bool:
        return self.said == "agrees"


def run_one(program: Path, table: Path, name: str, expected: Expected | None) -> Result:
    record = record_path(name)
    command = ["nice", "-n", "10", str(program), str(table), "run", name, *([str(record)] if record.exists() else [])]
    try:
        done = subprocess.run(command, capture_output=True, text=True, errors="replace", timeout=TIMEOUT,
                              env={**os.environ, "ASAN_OPTIONS": "detect_leaks=0:alloc_dealloc_mismatch=0:max_malloc_fill_size=1000000000:"
                                   "malloc_fill_byte=205:" + os.environ.get("ASAN_OPTIONS", ""),
                                   "UBSAN_OPTIONS": "print_stacktrace=1"})
    except subprocess.TimeoutExpired:
        return Result(name, "too long", 0, [])
    lines = (done.stdout + done.stderr).splitlines()
    ended = [m for line in lines if (m := re.fullmatch(r"(\d+) cases ([0-9a-f]{16})", line))]
    lines = [line for line in lines if not re.fullmatch(r"\d+ cases [0-9a-f]{16}", line)]
    cases = int(ended[0][1]) if ended else 0
    said = {0: "agrees", 1: "DIFFERS", 2: "can't run", 4: "CRASHES", 5: "too long"}.get(done.returncode, "FAILS")
    if said == "agrees" and expected is not None and ended and (cases, ended[0][2]) != (expected.cases, expected.hash):
        said = "DIFFERS"
        lines.append("from what native.tsv says" + ("" if record.exists() else
                                                   "; where, `make difftest MOD=lle` finds out, with the game"))
    elif said == "agrees" and lines:
        said = "FAILS"                          # a sanitizer, or a block's end
    return Result(name, said, cases, lines)


def run(program: Path, names: list[str], verbose: bool = False) -> tuple[bool, str]:
    """The tests, with what they say printed; and the result in a line."""
    table = write_table(program)
    listed = subprocess.run([str(program), str(table), "list"], check=True, capture_output=True, text=True)
    tests = sorted(listed.stdout.split("\n")[:-1])
    expected = read_list()
    wanted = [t for t in tests if t in names] if names else [t for t in tests if t not in expected or expected[t].hash != "-"]
    if set(names) - set(wanted):
        raise SystemExit(f"nativetest: no test {', '.join(sorted(set(names) - set(wanted)))}")
    good = 0
    with ThreadPoolExecutor(int(os.environ.get("TD_JOBS", "4"))) as pool:
        for r in pool.map(lambda t: run_one(program, table, t, expected.get(t)), wanted):
            good += r.is_good
            if verbose or not r.is_good:
                print(f"{r.said:>10}  {r.name}  ({r.cases} cases)")
                print("".join(f"            {line}\n" for line in r.lines[:None if verbose else 12]), end="", flush=True)
    new = [t for t in wanted if t not in expected]
    if new and not names:
        print(f"nativetest: not in {LIST.relative_to(ROOT)}: {', '.join(new)}")
    left = sum(e.hash == "-" for e in expected.values())
    return good == len(wanted) and (not new or bool(names)), \
        f"{good} of {len(wanted)} tests of {MODULE}'s functions do as the original's; {left} are only for Wine"


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("names", nargs="*")
    ap.add_argument("--sanitize", action="store_true")
    ap.add_argument("-v", "--verbose", action="store_true")
    args = ap.parse_args()
    program = ROOT / "build" / "port" / ("sanitize" if args.sanitize else "make") / f"difftest-{MODULE}"
    if not program.exists():
        raise SystemExit("nativetest: not built: make port")
    good, said = run(program, args.names, args.verbose)
    print(f"nativetest: {said}")
    return 0 if good else 1


if __name__ == "__main__":
    sys.exit(main())
