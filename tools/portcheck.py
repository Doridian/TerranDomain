#!/usr/bin/env python3
"""Whether src/ is C++ for a native build, too: clang reads every source for x86-64 Linux and says what
it doesn't take (make portcheck, docs/PORT.md). Nothing is made of it, and nothing of the game is needed.

What Windows and VC6 have and this doesn't is declared in port/include/, by us; the flags are
port/flags.txt. Sources that don't pass yet are in port/blocked.tsv with the reason: one that isn't there
has to pass, and one that is there and passes is to be taken out. A source is only read again when it, a file
it includes, the flags or clang have changed (build/port/check/).

  tools/portcheck.py [NAME...]     some sources by their name without .cpp; default all of them
      -v           each error
      --warnings   what clang warns of, by kind; with -v each one
      --again      everything anew
  tools/portcheck.py --survey      what src/ uses that a port has to replace: Windows by area, VC6's own things

Whether a program can be made of them is tools/portlink.py's (make portlink).

clang is $TD_CLANG or clang++ in the PATH (nix shell nixpkgs#clang has one). TD_JOBS: how many at a time.
"""
from __future__ import annotations

import argparse
import functools
import hashlib
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
from collections import Counter, defaultdict
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from typing import NamedTuple

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import modules  # noqa: E402

ROOT = modules.ROOT
PORT = ROOT / "port"
INCLUDE = PORT / "include"
KEPT = ROOT / "build" / "port" / "check"
TARGET = "--target=x86_64-unknown-linux-gnu"
# git gives files new times: what is in them counts
SAME = ["-fpch-validate-input-files-content"]
WARNINGS = ["-Wall", "-Wextra"]
EXTRA = {"dx7tnl": ["-DDX7_TNL"]}       # as tools/match.py has it
WITH_LIBRARY = {"Fonts.cpp"}
DIAGNOSTIC = re.compile(r"^(.+?):(\d+):\d+: (?:fatal )?(error|warning): (.*?)(?: \[(-W[^\]]*)\])?$")

# what the errors are, by clang's words; the first that fits
KINDS = [
    ("a temporary for a reference that isn't const", r"cannot bind to a temporary|expects an lvalue|no known conversion from .* to .*& for"),
    ("a loop's variable used after it", r"use of undeclared identifier '(i|j|k|x|y|at|each)'"),
    ("a name that isn't declared", r"undeclared identifier|unknown type name|no member named|no type named"),
    ("typename is missing", r"missing 'typename'"),
    ("a header that isn't there", r"file not found"),
    ("no function for the call (often a temporary)", r"no matching"),
    ("a class with something left abstract", r"abstract class"),
    ("types that don't fit", r"cannot initialize|no viable|incompatible|ordered comparison|cannot be|invalid operands"),
]


class Unit(NamedTuple):
    module: str
    source: Path

    @property
    def name(self) -> str:
        return str(self.source.relative_to(ROOT))


class Said(NamedTuple):
    """One error or warning, once however many sources include its file."""
    file: str
    line: int
    level: str
    text: str
    option: str


def flags() -> list[str]:
    lines = (PORT / "flags.txt").read_text().splitlines()
    return [f.strip() for f in lines if f.strip() and not f.startswith("#")] + [TARGET, f"-I{INCLUDE}", *SAME]


def clang() -> str:
    found = os.environ.get("TD_CLANG") or shutil.which("clang++")
    if not found:
        raise SystemExit("portcheck: no clang++ in the PATH: install clang, or nix shell nixpkgs#clang -c make portcheck")
    return found


@functools.cache
def digest(path: str) -> str:
    try:
        return hashlib.sha256(Path(path).read_bytes()).hexdigest()
    except OSError:
        return "-"


def run(command: list[str]) -> subprocess.CompletedProcess[str]:
    return subprocess.run(command, cwd=ROOT, capture_output=True, text=True, errors="replace",
                          env={**os.environ, "LC_ALL": "C"})


class Checker:
    def __init__(self, warnings: bool, again: bool) -> None:
        self.clang = clang()
        version = run([self.clang, "--version"])
        if version.returncode:
            raise SystemExit(f"portcheck: {self.clang}: {version.stderr.strip()}")
        self.flags = flags() + (WARNINGS if warnings else ["-w"])
        self.again = again
        self.base = hashlib.sha256("\n".join([version.stdout, *self.flags]).encode()).hexdigest()
        KEPT.mkdir(parents=True, exist_ok=True)
        # the standard library, read once
        header = INCLUDE / "msvc.h"
        made = hashlib.sha256((self.base + digest(str(header))).encode()).hexdigest()[:16]
        self.header = KEPT / f"msvc-{made}.pch"
        if not self.header.exists():
            for old in KEPT.glob(f"msvc-*.{'w.' if warnings else ''}pch"):
                if old.stat().st_mtime < header.stat().st_mtime:
                    old.unlink()
            part = self.header.with_suffix(f".{os.getpid()}")
            done = run([self.clang, *self.flags, "-x", "c++-header", str(header), "-o", str(part)])
            if done.returncode:
                raise SystemExit(f"portcheck: {header.relative_to(ROOT)}:\n{done.stderr}")
            part.rename(self.header)

    def check(self, unit: Unit) -> list[Said]:
        key = hashlib.sha256(f"{self.base}\n{digest(str(INCLUDE / 'msvc.h'))}\n{unit.module}\n{unit.name}".encode()).hexdigest()
        kept = KEPT / f"{key[:24]}.json"
        if not self.again and kept.exists():
            old = json.loads(kept.read_text())
            if all(digest(str(ROOT / f)) == d for f, d in old["files"].items()):
                return [Said(*s) for s in old["said"]]
        with tempfile.TemporaryDirectory() as folder:
            rule = Path(folder) / "rule.d"
            done = run([self.clang, *self.flags, *EXTRA.get(unit.module, []), "-fsyntax-only", "-include-pch", str(self.header),
                        "-ferror-limit=0", "-fno-caret-diagnostics", "-MMD", "-MF", str(rule), unit.name])
            # clang takes the file away if a header isn't there
            rules = rule.read_text() if rule.exists() else ""
            files = rules.replace("\\\n", " ").split()[1:]
        said: list[Said] = []
        for line in done.stderr.splitlines():
            if m := DIAGNOSTIC.match(line):
                file = os.path.relpath(os.path.join(ROOT, m[1]), ROOT)
                said.append(Said(file, int(m[2]), m[3], m[4], m[5] or ""))
        if done.returncode and not any(s.level == "error" for s in said):
            raise SystemExit(f"portcheck: clang failed on {unit.name}:\n{done.stderr[-2000:]}")
        names = {os.path.relpath(os.path.join(ROOT, f), ROOT) for f in [unit.name, *files] if not f.endswith(".pch")}
        part = kept.with_suffix(f".{os.getpid()}")
        part.write_text(json.dumps({"files": {f: digest(str(ROOT / f)) for f in sorted(names)}, "said": said}))
        part.rename(kept)
        return said


def sources() -> list[Unit]:
    """src/'s, and port/'s but for the programs and what needs a library's headers (FreeType, SDL): make port has those."""
    return [Unit(m.name, s) for m in modules.load().values() for s in m.sources] \
        + [Unit("port", s) for s in sorted([*PORT.glob("*.cpp"), *PORT.glob("platform/*.cpp"), *PORT.glob("render/*.cpp"), *(ROOT / "src" / "aoc").glob("*.cpp")])
           if s.name not in WITH_LIBRARY]


def kind(text: str) -> str:
    return next((name for name, words in KINDS if re.search(words, text)), "other")


def blocked() -> dict[str, str]:
    out: dict[str, str] = {}
    for line in (PORT / "blocked.tsv").read_text().splitlines():
        if line.strip() and not line.startswith("#"):
            file, _, reason = line.partition("\t")
            if not reason or file in out:
                raise SystemExit(f"portcheck: port/blocked.tsv: {file}: {'twice' if reason else 'no reason'}")
            out[file] = reason
    return out


def check(names: list[str], verbose: bool, warnings: bool, again: bool) -> int:
    units = [u for u in sources() if not names or u.source.stem in names]
    if missing := set(names) - {u.source.stem for u in units}:
        raise SystemExit(f"portcheck: no source {', '.join(sorted(missing))}")
    checker = Checker(warnings, again)
    with ThreadPoolExecutor(int(os.environ.get("TD_JOBS") or os.cpu_count() or 1)) as pool:
        results = list(zip(units, pool.map(checker.check, units)))

    failed: dict[str, list[Said]] = defaultdict(list)
    passes: Counter[str] = Counter()
    for unit, said in results:
        errors = [s for s in said if s.level == "error"]
        if errors:
            failed[unit.name] += errors
        else:
            passes[unit.module] += 1
    everything = {s for _, said in results for s in said}
    errors = {s for s in everything if s.level == "error"}
    if verbose:
        for s in sorted(errors):
            print(f"{s.file}:{s.line}: {s.text}")
    if warnings:
        warned = {s for s in everything if s.level == "warning"}
        if verbose:
            for s in sorted(warned, key=lambda s: (s.option, s)):
                print(f"{s.file}:{s.line}: {s.text} [{s.option}]")
        for option, n in Counter(s.option for s in warned).most_common():
            print(f"  {n:5}  {option}")
    for name, n in Counter(u.module for u in units).items():
        print(f"  {name:7} {passes[name]:4} of {n:4} sources pass")
    for what, n in Counter(kind(s.text) for s in errors).most_common():
        print(f"  {n:5}  {what}")

    known = blocked()
    good = True
    for unit in dict.fromkeys(u.name for u in units):
        if unit in failed and unit not in known:
            first = failed[unit][0]
            print(f"portcheck: {unit} doesn't pass: {first.file}:{first.line}: {first.text}")
            good = False
        elif unit not in failed and unit in known:
            print(f"portcheck: {unit} passes: take it out of port/blocked.tsv")
            good = False
    if not names:
        for gone in known.keys() - {u.name for u in units}:
            print(f"portcheck: port/blocked.tsv: no {gone}")
            good = False
    print(f"portcheck: {sum(passes.values())} of {len(units)} sources pass, {len(failed)} don't, "
          + ("as port/blocked.tsv says" if good else "which port/blocked.tsv doesn't say"))
    return 0 if good else 1


# --- what there is to replace

TEXT = re.compile(r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'', re.S)
OWN = {     # VC6's, and what is only for its sake
    "inline assembly (__asm)": r"__asm\b",
    "#pragma optimize, inline_depth, auto_inline": r"#\s*pragma\s+(?:optimize|inline_depth|auto_inline)\b",
    "#ifdef PORT, #ifndef PORT": r"#\s*(?:ifn?def\s+PORT\b|if\s+!?defined\(PORT\))",
    "UNCHANGED (a reference the port has const)": r"\bUNCHANGED\b(?!\n)",
    "exceptions (try, throw, catch, __try)": r"\b(?:try|throw|catch|__try)\b",
    "dynamic_cast, typeid": r"\b(?:dynamic_cast|typeid)\b",
    "_controlfp": r"\b_controlfp\b",
    "_ftol, fistp by name": r"\b(?:_ftol|fistp)\b",
}


def areas() -> dict[str, str]:
    """Windows' functions by area: what port/include/ declares below each heading, and its constants not."""
    out: dict[str, str] = {}
    for header in sorted(INCLUDE.glob("*.h")):
        area = ""
        for line in TEXT.sub(lambda m: m[0] if m[0].startswith("//:") else "", header.read_text()).splitlines():
            if line.startswith("//:"):
                area = line[3:].strip()
            elif line.startswith("// ---"):
                area = ""
            elif area and (m := re.search(r"\b([A-Za-z_]\w*)\(", line)) and not line.startswith(("struct", "typedef", " ")):
                out[m[1]] = area
    return out


def survey() -> int:
    where = areas()
    calls: dict[str, Counter[str]] = defaultdict(Counter)
    files: dict[str, set[str]] = defaultdict(set)
    own: Counter[str] = Counter()
    for source in sorted((ROOT / "src").rglob("*")):
        if source.suffix not in (".cpp", ".h", ".inl"):
            continue
        name = str(source.relative_to(ROOT / "src"))
        text = TEXT.sub(" ", source.read_text())
        for word in re.findall(r"(?<![\w.>~])(?<!\w::)\b([A-Za-z_]\w*)\(", text):
            if word in where and not word.isupper():       # no macros
                calls[where[word]][word] += 1
                files[where[word]].add(name)
        for what, words in OWN.items():
            own[what] += len(re.findall(words, text))
    print("Windows' functions, by area: calls, functions, files")
    for area, words in sorted(calls.items(), key=lambda a: -a[1].total()):
        most = ", ".join(f"{w} {n}" for w, n in words.most_common(4))
        print(f"  {words.total():5} {len(words):4} {len(files[area]):4}  {area}: {most}")
    print("VC6's own, and for its sake")
    for what, n in own.most_common():
        print(f"  {n:5}  {what}")
    return 0


def main() -> int:
    ap = argparse.ArgumentParser(description="Whether src/ is C++ for a native build, too.")
    ap.add_argument("names", nargs="*", metavar="NAME")
    ap.add_argument("-v", action="store_true", dest="verbose")
    ap.add_argument("--warnings", action="store_true")
    ap.add_argument("--again", action="store_true")
    ap.add_argument("--survey", action="store_true")
    args = ap.parse_args()
    return survey() if args.survey else check(args.names, args.verbose, args.warnings, args.again)


if __name__ == "__main__":
    sys.exit(main())
