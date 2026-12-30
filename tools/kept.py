#!/usr/bin/env python3
"""Which floats VC6 kept in a register of the FPU, unrounded (docs/PORT.md, "Floating point").

  tools/kept.py [--apply] SOURCE...               sources of the module $TD_MODULE
  tools/kept.py [--apply] --by SOURCE HEADER...    headers' inline functions, as that source has them
  tools/kept.py --show FUNCTION SOURCE             what the FPU computes in a function: in which order, and what's stored
  tools/kept.py --used SOURCE...                   values that were stored, and so rounded, but are used on from the
                                                   register as they were: the port has to have them in a KEPT, too
  tools/kept.py --aside SOURCE...                  values without a name that VC6 put in memory, as a float, while it
                                                   called something or was out of registers: `(float)` in the port

VC6's own listing of a source that matches the original says so: a local variable with a place in memory has a name
there, and is rounded when it's stored; one without never is. The port's has to be a double then: KEPT (Types.h).
Reports, and with --apply writes into the source:

  a local float that no function's listing has a place for     float x = ...;       KEPT x = ...;
  what a function returns, which is always in the register     float Name(...)      KEPT Name(...)
  a cast, which doesn't round what is in the register          (float)(a / b)       (KEPT)(a / b)
  a parameter that is changed and never stored                 float x              PASSED x

(the headers' declarations are changed by hand), and only reports what needs a look: a name declared more than once in a
function, of which some have a place; a variable that is stored and used on from the register (fst). An inline function's parameters are looked at by hand,
in the listing (build/kept/): a $T with a number is the place of one.
"""
from __future__ import annotations

import argparse
import os
import re
import subprocess
import sys
from collections import Counter
from pathlib import Path

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import match  # noqa: E402
import modules  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
DECLARED = re.compile(r"^(\s*(?:for \()?(?:const )?)float (\w+(?: = [^;]*)?(?:, \w+(?: = [^;,]*)?)*;|\w+ = [^;]*$)")
RETURNS = re.compile(r"^((?:static |inline |virtual |    )*)float ((?:\w+::)?\w+\([^;]*)$")


def listing(mod: modules.Module, cpp: Path) -> str:
    out = ROOT / "build" / "kept" / mod.name
    out.mkdir(parents=True, exist_ok=True)
    to = os.path.relpath(out / cpp.stem, cpp.parent).replace("/", "\\")
    done = subprocess.run([str(ROOT / "tools" / "vc6.sh"), *match.flags(mod, cpp), "/FAs", f"/Fa{to}.asm", f"/Fo{to}.obj", cpp.name],
                          cwd=cpp.parent, capture_output=True, text=True, errors="replace")
    if done.returncode:
        raise SystemExit(f"kept: {cpp.name}: {done.stdout}{done.stderr}")
    return (out / f"{cpp.stem}.asm").read_text("latin-1")


def end_of(lines: list[str], start: int) -> int:
    """Where the braces opened from a line (0-based) on are closed."""
    depth = 0
    for i in range(start, len(lines)):
        code = re.sub(r"//.*|\"(?:\\.|[^\"\\])*\"|'(?:\\.|[^'\\])*'", "", lines[i])
        depth += code.count("{") - code.count("}")
        if depth <= 0 and i > start:
            return i
    return len(lines) - 1


def look(mod: modules.Module, cpp: Path, apply: bool, by: Path | None = None) -> int:
    before = cpp.read_text().split("\n")
    lines = list(before)
    kept: set[int] = set()
    seen: set[int] = set()
    for segment in re.split(r"^_TEXT\tSEGMENT|^;\tCOMDAT", listing(mod, by or cpp), flags=re.M):
        proc = re.search(r"^(\S+)\s+PROC NEAR", segment, re.M)
        first = re.search(r"^; (\d+) +: (.*)", segment, re.M)
        if proc is None or first is None:
            continue
        start = int(first.group(1)) - 1
        # a template's or another file's function has other lines
        if start >= len(lines) or lines[start].strip() != first.group(2).strip():
            continue
        places = Counter(re.findall(r"^_(\w+)\$\d* = ", segment[:proc.start()], re.M))
        both = set(re.findall(r"\tfst\tDWORD PTR _(\w+)\$\d*\[", segment))
        stop = end_of(lines, start)
        stored = set(re.findall(r"\tfstp?\tDWORD PTR _(\w+)\$\d*\[", segment))
        head = next((i for i in range(start, -1, -1) if re.match(r"\S.*\(", lines[i])), start)
        body = "\n".join(lines[start:stop + 1])
        for i in range(head, start + 1):
            for name in re.findall(r"\bfloat (\w+)(?=[,)])", lines[i]):
                if re.search(rf"(?<![\w.>]){name} ?(?:[-+*/]?=[^=]|\+\+|--)", body):
                    if name in stored:
                        print(f"{cpp.relative_to(ROOT)}:{i + 1}: {name}: a parameter that is changed and stored: look")
                    else:
                        print(f"{cpp.relative_to(ROOT)}:{i + 1}: {name}: a parameter that is changed in the register")
                        lines[i] = re.sub(rf"\bfloat {name}(?=[,)])", f"PASSED {name}", lines[i])
        found: dict[str, list[int]] = {}
        for i in range(start, stop + 1):
            if declared := DECLARED.match(lines[i]):
                # one that goes on in the next lines declares nothing else
                text = declared.group(2) if declared.group(2).endswith(";") else declared.group(2).split(" =")[0]
                for name in re.findall(r"(?:^|, )(\w+)", re.sub(r"\([^()]*\)", "", text)):
                    found.setdefault(name, []).append(i)
        for name, where in found.items():
            label = f"{cpp.relative_to(ROOT)}:{where[0] + 1}: {name}"
            if places[name] == 0:
                kept.update(where)
            elif places[name] < len(where):
                print(f"{label}: declared {len(where)} times, {places[name]} have a place: look")
            stores = len(re.findall(rf"\t(?:fstp?|mov|and)\tDWORD PTR _{name}\$\d*\[ebp\](?:, |$)", segment, re.M))
            assigned = [i for i in range(start, stop + 1) if re.search(rf"(?<![\w.>]){name} (?:[-+*/]?=) ", lines[i].split("//")[0])]
            if places[name] and stores < len(assigned) and any(re.search(rf"(?<![\w.>]){name} [-+*/]= |(?<![\w.>]){name} = .*(?<![\w.>]){name}\b", lines[i]) for i in assigned):
                print(f"{label}: assigned {len(assigned)} times, stored {stores}: look")
            if name in both and places[name]:
                print(f"{label}: stored and used on unrounded: look")
            seen.update(w for w in where if places[name])
    kept_returns = [i for i, line in enumerate(lines) if RETURNS.match(line)]
    for i in sorted(kept & seen):
        print(f"{cpp.relative_to(ROOT)}:{i + 1}: several in a line, not all have a place: look")
    kept -= seen
    for i in sorted(kept):
        print(f"{cpp.relative_to(ROOT)}:{i + 1}: kept: {lines[i].strip()}")
        lines[i] = DECLARED.sub(r"\1KEPT \2", lines[i])
    for i in kept_returns:
        lines[i] = RETURNS.sub(r"\1KEPT \2", lines[i])
    lines = [re.sub(r"(?<!\w)\(float\)", "(KEPT)", line) for line in lines]
    # what is only for the port says itself what it rounds
    is_port = False
    for i, line in enumerate(before):
        is_port = line.startswith("#ifdef PORT") or (is_port and not line.startswith(("#else", "#endif")))
        if is_port:
            lines[i] = line
    if apply:
        cpp.write_text("\n".join(lines))
    return len(kept) + len(kept_returns)


# --- --show

X87 = {"add": "+", "sub": "-", "mul": "*", "div": "/"}


class Value(str):
    """A formula, and where its value was last stored: all copies in the registers are the same one."""

    stored = ("", "")
    made = ""

    def is_rounded_by_storing(self) -> bool:
        return " " in self or "sqrt(" in self or "(..)" in self


class Fpu:
    """Goes through a function's listing with formulas for the values. Of code that is reached from several places it
    knows the FPU's stack as the first of them left it."""

    def __init__(self) -> None:
        self.stack: list[str] = []
        self.registers: dict[str, str] = {"ecx": "this"}
        self.pushed = ""                                # what was stored for the next call
        self.at: dict[str, list[str]] = {}
        self.line = "?"
        self.is_reached = True
        self.is_silent = False
        self.used: dict[tuple[str, str, str], None] = {}    # what was stored, in which line, and the line of the use

    def say(self, text: str) -> None:
        if not self.is_silent:
            print(f"  {self.line:>5}  {text}")

    def use(self, *values: str) -> None:
        for value in values:
            if isinstance(value, Value) and value.stored[0] and value.is_rounded_by_storing():
                self.used[(*value.stored, self.line)] = None

    def arrive(self, label: str) -> None:
        """At a place that several ways lead to: a variable that is in memory on the one, and on the other was never stored."""
        first = self.at.setdefault(label, list(self.stack))
        for one, other in zip(reversed(first), reversed(self.stack)):
            for value, name in ((one, other), (other, one)):
                if isinstance(value, Value) and value.is_rounded_by_storing() and re.fullmatch(r"[A-Za-z]\w*|\[ebp-\d+\]", name) \
                        and not re.match(r"e[a-ds][xip]$", name):
                    self.used[(name, value.made, f"another way to {self.line}")] = None

    def push(self, text: str) -> None:
        self.stack.append(text if isinstance(text, Value) else Value(text))

    def pop(self) -> str:
        return self.stack.pop() if self.stack else "?"

    def st(self, i: int) -> str:
        return self.stack[-1 - i] if i < len(self.stack) else "?"

    def name(self, operand: str) -> str:
        if real := re.search(r"__real@(\d)@(\w+)", operand):
            digits = real.group(2)
            power = int(digits[:4], 16)
            value = int(digits[4:].ljust(16, "0"), 16) / 2**63 * 2.0 ** ((power & 0x7fff) - 16383)
            return f"{-value if power & 0x8000 else value:.9g}"
        if local := re.search(r"_(\w+)\$\d*(?:\[\w+([+-]\d+)?[^\]]*\])?", operand):
            return local.group(1) + (local.group(2) or "" if "esp" not in operand else "")
        if temporary := re.search(r"\$T\d+(?:\[\w+([+-]\d+)?\])?", operand):
            return temporary.group(0).split("[")[0] + (temporary.group(1) or "")
        if temporary := re.search(r"(-?\d+)\+\[(e[bs]p)\]", operand):
            return f"[{temporary[2]}{int(temporary[1]):+}]"
        if place := re.search(r"\[(.*)\]", operand):
            return "[" + re.sub(r"\b(e[a-d]x|e[sd]i)\b", lambda m: self.registers.get(m[1], m[1]), place.group(1)) + "]"
        return operand.replace("DWORD PTR ", "")

    def step(self, code: str, operands: str) -> None:
        parts = [part.strip() for part in operands.split(",")] if operands else []
        registers = [int(i) for i in re.findall(r"ST\((\d)\)", operands)]
        if code in ("fldz", "fld1"):
            self.push(code[3:].replace("z", "0"))
        elif code in ("fld", "fild"):
            self.push(self.st(registers[0]) if registers else self.name(parts[0]))
        elif code in ("fst", "fstp", "fist", "fistp"):
            if registers:
                if registers[0] < len(self.stack):
                    self.stack[-1 - registers[0]] = self.st(0)
            else:
                how = "" if "QWORD" in operands else "round " if code[1] == "i" else "float "
                self.say(f"{self.name(parts[0])} = {how}{self.st(0)}")
                top = self.st(0)
                if how == "float " and isinstance(top, Value):
                    top.stored = (self.name(parts[0]), self.line)
                if "esp" in parts[0] and "$" not in parts[0]:
                    self.pushed = self.st(0)
            if code[-1] == "p":
                self.pop()
        elif code in ("fcom", "fcomp", "fcompp", "fucompp", "ftst", "ficom", "ficomp"):
            other = "0" if code == "ftst" else self.name(parts[0]) if parts and not registers else self.st((registers or [1])[0])
            self.say(f"compare {self.st(0)}  with  {other}")
            self.use(self.st(0), other)
            for _ in range(len(code) - len(code.rstrip("p"))):
                self.pop()
        elif code in ("fchs", "fabs", "fsqrt"):
            self.use(self.st(0))
            self.push({"fchs": "-", "fabs": "abs", "fsqrt": "sqrt"}[code] + f"({self.pop()})")
        elif code == "fxch" and len(self.stack) > (i := (registers or [1])[-1]):
            self.stack[-1], self.stack[-1 - i] = self.stack[-1 - i], self.stack[-1]
        elif match_ := re.fullmatch(r"fi?(add|sub|mul|div)(r?)(p?)", code):
            sign, is_reversed, pops = X87[match_[1]], bool(match_[2]), bool(match_[3])
            into = registers[0] if registers else 0
            first = self.st(into)
            second = self.st(registers[1]) if registers else self.name(parts[0])
            if is_reversed:
                first, second = second, first
            self.use(first, second)
            if into < len(self.stack):
                made = Value(f"({first} {sign} {second})")
                made.made = self.line
                self.stack[-1 - into] = made
            if pops:
                self.pop()
        elif code == "call":
            called = operands.replace("DWORD PTR ", "").replace("__imp_", "")
            short = re.match(r"\?*(\w+)", called)
            if called == "__ftol":              # a cast to an integer takes it as it is in the register
                self.use(self.st(0))
                self.say(f"integer {self.pop()}")
            elif called == "_sqrt":
                self.push(f"sqrt({self.pushed})")
            elif re.search(r"@@(?:Y[AG]|[A-Z]{1,2}[BA]?[EAI])[MN]", called):
                self.push(f"{short[1] if short else called}(..)")
            elif not called.startswith("?"):
                self.say(f"call {called}")
        elif code == "mov" and re.fullmatch(r"e[a-d]x|e[sd]i", parts[0]):
            self.registers[parts[0]] = self.registers.get(parts[1], self.name(parts[1]))
        elif code == "mov" and "DWORD PTR" in parts[0] and "$" in parts[0]:
            self.say(f"{self.name(parts[0])} = {self.registers.get(parts[1], parts[1])}")
        elif code[0] == "j" and operands:
            self.arrive(parts[0].replace("SHORT ", ""))
            self.is_reached = code != "jmp"
        elif code == "ret":
            if self.stack:
                self.say(f"return {self.st(0)}")
                self.use(self.st(0))
            self.is_reached = False


def show(mod: modules.Module, cpp: Path, wanted: str) -> int:
    """Or, with nothing wanted, all functions' values that are used on."""
    lines = cpp.read_text("latin-1").split("\n")
    shown = 0
    for name, body in re.findall(r"^(\S+) PROC NEAR.*?$(.*?)^\S+ ENDP", listing(mod, cpp), re.M | re.S):
        if wanted and not re.search(rf"\b{re.escape(wanted)}\b|\?{re.escape(wanted)}@", name):
            continue
        shown += 1
        fpu = Fpu()
        fpu.is_silent = not wanted
        if wanted:
            print(name)
        for text in body.split("\n"):
            if source := re.match(r"; (\d+) +: (.*)", text):
                at = int(source[1])
                fpu.line = source[1]
                is_here = at <= len(lines) and lines[at - 1].strip() == source[2].strip()
                if not is_here:
                    fpu.line = source[2].strip()                # a header's or a template's
                if wanted and is_here and source[2].strip():
                    print(f"{at:>5}: {source[2].strip()}")
            elif label := re.match(r"(\$\w+):", text):
                if label[1] in fpu.at and not fpu.is_reached:
                    fpu.stack = list(fpu.at[label[1]])
                if fpu.is_reached:
                    fpu.arrive(label[1])
                fpu.is_reached = True
                fpu.say(f"{label[1]}:")
            elif code := re.match(r"\t(\w+)(?:\t([^;]*))?", text):
                if code[1][0] == "j" and code[2]:
                    fpu.say(f"{code[1]} {code[2].strip()}")
                fpu.step(code[1], (code[2] or "").strip())
        if not wanted:
            for what, stored, used in fpu.used:
                text = lines[int(stored) - 1].strip() if stored.isdigit() else ""
                # done already: `KEPT a = ...; place = a;`, and a is what is used
                if alone := re.fullmatch(r"(?:float )?[^=]* = (\w+);", text):
                    above = "\n".join(lines[max(0, int(stored) - 60):int(stored)])
                    if re.search(rf"\b(?:KEPT|PASSED) (?:\w+(?: = [^;]*)?, )*{alone[1]}\b", above):
                        continue
                print(f"{cpp.relative_to(ROOT)}:{stored}: {what}, used in {used}: {text}")
    return shown


ASIDE = re.compile(r"DWORD PTR (\$T\d+\[e[bs]p(?:[+-]\d+)?\]|-?\d+\+\[e[bs]p\]|tv\d+\[e[bs]p\])")


def aside(mod: modules.Module, cpp: Path) -> None:
    lines = cpp.read_text("latin-1").split("\n")
    found: dict[tuple[str, str, str], bool] = {}
    for body in re.findall(r"^\S+ PROC NEAR.*?$(.*?)^\S+ ENDP", listing(mod, cpp), re.M | re.S):
        fpu, held, calls = Fpu(), {}, 0
        fpu.is_silent = True
        for text in body.split("\n"):
            if source := re.match(r"; (\d+) +: (.*)", text):
                at = int(source[1])
                is_here = at <= len(lines) and lines[at - 1].strip() == source[2].strip()
                fpu.line = f"{source[1] if is_here else 'header'}: {source[2].strip()}"
            elif label := re.match(r"(\$\w+):", text):
                if label[1] in fpu.at and not fpu.is_reached:
                    fpu.stack = list(fpu.at[label[1]])
                if fpu.is_reached:
                    fpu.arrive(label[1])
                fpu.is_reached = True
            elif code := re.match(r"\t(\w+)(?:\t([^;]*))?", text):
                name, operands = code[1], (code[2] or "").strip()
                calls += name == "call"
                if place := ASIDE.search(operands):
                    if name in ("fst", "fstp"):
                        held[place[1]] = (str(fpu.st(0)), fpu.line, calls)
                    elif name == "mov" and operands.startswith("DWORD PTR"):
                        held.pop(place[1], None)
                    elif name[0] == "f" and name[1] != "i" and place[1] in held:
                        value, stored, before = held[place[1]]
                        if re.search(r"\.\.\)|[-+*/] |sqrt", value):
                            found.setdefault((stored, value, fpu.line), calls > before)
                fpu.step(name, operands)
    for (stored, value, used), is_over_call in sorted(found.items(), key=lambda one: not one[1]):
        print(f"{cpp.relative_to(ROOT)}:{stored}: {value} is put aside{' over a call' if is_over_call else ''}"
              + ("" if used == stored else f", used in {used}"))


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("sources", nargs="+", type=Path)
    ap.add_argument("--apply", action="store_true")
    ap.add_argument("--by", type=Path)
    ap.add_argument("--show", metavar="FUNCTION")
    ap.add_argument("--used", action="store_true")
    ap.add_argument("--aside", action="store_true")
    args = ap.parse_args()
    mod = modules.current()
    if args.aside:
        for p in args.sources:
            aside(mod, p.resolve())
        return 0
    if args.used:
        for p in args.sources:
            show(mod, p.resolve(), "")
        return 0
    if args.show:
        return 0 if sum([show(mod, p.resolve(), args.show) for p in args.sources]) else 1
    print(f"kept: {sum(look(mod, p.resolve(), args.apply, args.by and args.by.resolve()) for p in args.sources)} to be doubles in the port")
    return 0


if __name__ == "__main__":
    sys.exit(main())
