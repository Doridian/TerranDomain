#!/usr/bin/env python3
"""Our functions run against the original's (make difftest).

  tools/difftest.py [NAME...]   every test in tests/<module>/ ($TD_MODULE), or
                                those of the functions named
  --prove                       change our machine code, one instruction at a
                                time, and see that the test notices: each
                                function's count, and with -v those that live
  -j N                          that many at a time (4)
  --keep                        the program as it's built already
  --record                      what the tests Put into tests/lle/native.tsv, for the native build

The program (tests/difftest/, docs/DECOMPILING.md) loads the player's module
from orig/ and has ours linked in, the same objects that match.py compares. The
executable goes to its own address, in room kept for it, and isn't started. It
runs under Wine without a display. Fails if a test does, and if an entry of
config/<module>/equiv.tsv says `tested` and no test passes for it, or `read`
or `emulated` though one does. One that says `differs` has to: with 24 bits, not with 53.
"""
from __future__ import annotations

import argparse
import os
import re
import shutil
import struct
import subprocess
import sys
import tempfile
from collections import Counter
from collections.abc import Iterable
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from typing import NamedTuple

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import fcompare  # noqa: E402
import hook  # noqa: E402
import match  # noqa: E402
import modules  # noqa: E402
import nativetest  # noqa: E402
import symbols  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
MOD = modules.current()
BUILD = ROOT / "build" / "difftest" / MOD.name
# its tests, and those of the module it shares its sources with
TESTS = [ROOT / "tests" / d for d in MOD.folders]
EXE = BUILD / "difftest.exe"
TABLE = BUILD / "table.tsv"
# the executable can only be at its own address, which is where ours would be: it gets a section
# in front of ours, the size of it
IS_PROGRAM = MOD.path.suffix.lower() == ".exe"
OURS = MOD.end if IS_PROGRAM else 0x400000      # where the program begins: the linker's default
LIBRARIES = ["kernel32.lib", "user32.lib", "advapi32.lib", "gdi32.lib", "ole32.lib", "winmm.lib"]
# what our sources import of Dinkumware's library, which comes with the game
DINKUM = "LIBRARY sxlrt233.dll\nEXPORTS\n ?gPointerToAssertFunction@std@@3P6AXPBDK0@ZA\n"
RESULTS = {0: "agree", 1: "DIFFER", 2: "can't run", 4: "CRASH", 5: "too long"}
TIMEOUT = 300
# Ours defines them, but both sides use the original's: large objects that the tests fill, and
# that the original's functions read as well: the world and the managers of EmpireEarth.cpp. Then
# the names without their types: what the program starts and points to, and single flags
ONE_FOR_BOTH = {"ee": ["?DAT_00918300@EEWorld@@2V1@A"] + [f"?DAT_{name}@@A" for name in (
    "00913b60@@3VEEDoppelgangerManager", "00913bd8@@3VEECivilizationManager", "009174e0@@3VEEAmbientSoundManager",
    "00917548@@3VEEAEManager", "00917570@@3VEEUnitSetManager", "00917588@@3VEEGameState",
    "00917bb0@@3VEEWorldTable", "00917bc8@@3VEEAIContinentManager", "00917d00@@3VEEPathManager",
    "00917de0@@3VEEToHitTable", "00917de8@@3VEETechTree", "009182e8@@3VEEDatabase",
    "00918ea8@@3VClass_0052aa81", "00919470@@3VGEViewport")]}
SHARED = {"ee": set(re.findall(r"^extern .*?(\w+);", (ROOT / "src" / "ee" / "EmpireEarth.h").read_text(), re.M)) | {
    "DAT_009128c9", "DAT_009128ca", "DAT_009128cc", "DAT_00912d60", "DAT_008abc80", "DAT_008abc84",
    "DAT_008cf538", "DAT_008cf760", "DAT_008cfa04", "DAT_00919e68", "DAT_00941444", "DAT_009428a8",
    "DAT_00943304", "DAT_00943308", "DAT_0094330c", "DAT_00943310", "DAT_00943314", "DAT_00943318",
    "?$USingleton@VEECalamityManager"}}


class Function(NamedTuple):
    original: int               # 0: only we have it
    ours: int                   # 0: only the original has it
    mangled: str
    plain: str


# --- building --------------------------------------------------------------------

def imports(names: set[str]) -> list[Path]:
    """Import libraries for what our objects take from the game's DLLs."""
    import pefile
    setattr(pefile, "MAX_SYMBOL_NAME_LENGTH", 4096)
    out: list[Path] = []
    if MOD.name == "lle":
        (BUILD / "sxlrt233.def").write_text(DINKUM)
        out.append(BUILD / "sxlrt233.lib")
    else:
        for dll in (MOD.path.parent / "sxlrt233.dll", modules.load()["lle"].path):
            pe = pefile.PE(str(dll), fast_load=True)
            pe.parse_data_directories(directories=[pefile.DIRECTORY_ENTRY["IMAGE_DIRECTORY_ENTRY_EXPORT"]])
            exported = {e.name.decode() for e in getattr(pe, "DIRECTORY_ENTRY_EXPORT").symbols if e.name}
            wanted = sorted(n for n in exported if n in names or "__imp_" + n in names)
            stem = dll.stem.replace(" ", "-")
            (BUILD / f"{stem}.def").write_text(f'LIBRARY "{dll.name}"\nEXPORTS\n' + "".join(f" {n}\n" for n in wanted))
            out.append(BUILD / f"{stem}.lib")
    for lib in out:
        subprocess.run([str(ROOT / "tools" / "vc6.sh"), "lib", "/nologo", "/machine:ix86", f"/def:{lib.stem}.def",
                        f"/out:{lib.name}"], cwd=BUILD, capture_output=True, check=True)
    return out


def undefined(objects: list[Path]) -> set[str]:
    """What the objects use and none of them has."""
    used: set[str] = set()
    defined: set[str] = set()
    for path in objects:
        for s in fcompare.Coff(path).symbols.values():
            if s.cls == 2:
                (defined if s.sec != 0 or s.value else used).add(s.name)
    return used - defined


def is_shared(name: str) -> bool:
    """Whether both sides use the original's of this variable."""
    if name in ONE_FOR_BOTH.get(MOD.name, []):
        return True
    m = re.match(r"\?(\w+)@(?:(\?\$\w+@V\w+|\w+)@)?.*@[23]", name)
    return m is not None and bool({m[1], m[2]} & SHARED.get(MOD.name, set()))


def without(path: Path) -> Path:
    """The object, or a copy that only declares these variables, if it defines one."""
    data = bytearray(path.read_bytes())
    table, count = struct.unpack_from("<II", data, 8)
    strings = table + 18 * count
    found = False
    i = 0
    while i < count:
        at = table + 18 * i
        zero, offset = struct.unpack_from("<II", data, at)
        name = data[strings + offset:data.index(0, strings + offset)] if zero == 0 else data[at:at + 8].rstrip(b"\0")
        if is_shared(name.decode()) and struct.unpack_from("<h", data, at + 12)[0] > 0:
            struct.pack_into("<Ih", data, at + 8, 0, 0)     # its value and section
            found = True
        i += 1 + data[at + 17]
    if not found:
        return path
    out = BUILD / f"{path.stem}-without.obj"
    out.write_bytes(data)
    return out


def originals(names: set[str], ours: list[Path]) -> dict[str, int]:
    """Where an executable has what nobody has written yet: it's always at the
    same address, so ours can use that."""
    module = hook.Module(MOD, ours)
    out: dict[str, int] = {}
    for name in names:
        # not the C library's, and not what the import library has with its __imp_
        if name.startswith("?") and name not in ("??2@YAPAXI@Z", "??3@YAXPAX@Z") and "__imp_" + name not in names:
            address = module.place(name) or module.learned(name)
            if address is not None:
                out[name] = address
    return out


def write_extra(places: dict[str, int], missing: list[str]) -> Path:
    """An object with originals(), and for what isn't anywhere something that says so."""
    obj = hook.NewObject()
    code, data = obj.add(".text", hook.NewObject.CODE), obj.add(".data", hook.NewObject.DATA)
    if IS_PROGRAM:
        # room for it, from the second page on: the linker puts code first, and this object is the first
        size = MOD.end - MOD.base - 0x1000
        room = obj.add(".game", 0xE00000A0, size)
        obj.define("_gOriginalEnd", room, size)
        for name, address in sorted(places.items()):
            obj.define(name, room, address - MOD.base - 0x1000)
    else:
        obj.define("_gOriginalEnd", data, 0)
    for i, name in enumerate(missing):
        obj.put(data, fcompare.plain(name).encode() + b"\0", f"missing!{i}")
        # push name; mov eax, MissingFunction; call eax
        obj.put(code, b"\x68" + bytes(4) + b"\xB8" + bytes(4) + b"\xFF\xD0", name, {1: f"missing!{i}", 6: "_MissingFunction"})
    path = BUILD / "extra.obj"
    obj.write(path)
    return path


def build() -> bool:
    BUILD.mkdir(parents=True, exist_ok=True)
    src = ROOT / "src"
    tests = ROOT / "tests"
    objects: list[Path] = []
    # ours first: the linker takes the first copy of an inline function
    jobs = [(cpp, match.object_path(MOD, cpp)) for cpp in MOD.sources]
    jobs += [(cpp, BUILD / f"{cpp.stem}.obj")
             for d in (tests / "difftest", *TESTS) for cpp in sorted(d.glob("*.cpp"))]

    def one(job: tuple[Path, Path]) -> str | None:
        return match.compile_source(MOD, *job)

    with ThreadPoolExecutor(match.JOBS) as pool:
        for (cpp, out), error in zip(jobs, pool.map(one, jobs)):
            objects.append(out)
            if error is not None:
                print(f"{error}\ndifftest: {cpp.relative_to(ROOT)} doesn't compile")
                return False
    objects = [without(p) for p in objects]
    vc6 = str(ROOT / "tools" / "vc6.sh")
    names = undefined(objects)
    libraries = imports(names)
    places = originals(names, [match.object_path(MOD, cpp) for cpp in MOD.sources]) \
        if IS_PROGRAM else {}

    def link(missing: list[str]) -> subprocess.CompletedProcess[str]:
        EXE.unlink(missing_ok=True)
        inputs = [os.path.relpath(o, BUILD) for o in [write_extra(places, missing), *objects, *libraries]]
        return subprocess.run([vc6, "link", "/nologo", "/subsystem:console", "/opt:noref", "/opt:noicf",
                               "/force:unresolved", "/map:difftest.map", "/out:difftest.exe",
                               *inputs, *LIBRARIES], cwd=BUILD, capture_output=True, text=True)

    r = link([])
    # what our sources call but nobody has written yet
    missing = sorted(set(re.findall(r'unresolved external symbol (?:".*" \()?([^\s")]+)', r.stdout)))
    if missing:
        (BUILD / "missing.txt").write_text("\n".join(missing) + "\n")
        print(f"difftest: {len(missing)} functions or containers' members aren't there "
              f"({(BUILD / 'missing.txt').relative_to(ROOT)}): a test that needs one stops there")
        r = link(missing)
    if not EXE.exists():
        print("\n".join(sorted(set(r.stdout.splitlines()))))
        print("difftest: the program doesn't link")
        return False
    write_table(places, objects)
    return True


def ours() -> dict[str, int]:
    """Every symbol of our program by its mangled name: its address."""
    out: dict[str, int] = {}
    for line in (BUILD / "difftest.map").read_text(errors="replace").splitlines():
        m = re.match(r"^ [0-9a-f]{4}:[0-9a-f]{8}\s+(\S+)\s+([0-9a-f]{8}) ", line)
        if m and int(m.group(2), 16) > OURS:
            out.setdefault(m.group(1), int(m.group(2), 16))
    return out


def write_table(places: dict[str, int], objects: list[Path]) -> None:
    """The functions and variables both sides have, for the program: found as the
    comparer finds them, by the export table, config/ and the vtables of our
    objects. places: what ours uses of the original's."""
    exe = fcompare.Exe()
    for path in objects:
        exe.learn(fcompare.Coff(path))
    named = {s.name: s.address for s in symbols.load()}
    # the vtables, by config/<module>/classes.tsv (Class::vftable)
    named |= {n: a for a, n in exe.names.items() if n.endswith("::vftable") and n not in named}
    rows: list[Function] = []
    done: set[str] = set()
    for name, address in [*ours().items(), *places.items()]:
        plain = fcompare.plain(name)
        original = exe.exported.get(fcompare.key(name), named.get(name, named.get(plain)))
        original = places.get(name, original)
        if original is None and name.startswith("?"):       # before the address in its name: an override's is another's
            original = exe.overrides.address(plain, name)
        if original is None and (m := re.search(r"(?:^|::)(?:FUN|DAT)_([0-9a-f]{8})$", plain)):
            original = int(m.group(1), 16)
        if original is not None:
            rows.append(Function(original, address, name, plain))
            done |= {name, plain}
    for name, address in [*exe.exported.items(), *named.items()]:
        if name not in done:
            rows.append(Function(address, 0, name, fcompare.plain(name)))
    TABLE.write_text(f"{MOD.base:08x}\n" + "".join(f"{r.original:08x}\t{r.ours:08x}\t{r.mangled}\t{r.plain}\n"
                                                    for r in rows))


def read_table() -> list[Function]:
    rows = [line.split("\t") for line in TABLE.read_text().splitlines()[1:]]
    return [Function(int(a, 16), int(b, 16), m, p) for a, b, m, p in rows]


# --- running ----------------------------------------------------------------------

def windows(path: Path) -> str:
    return "Z:" + str(path.absolute()).replace("/", "\\")


SHM = Path("/dev/shm")


def run(*args: str, record: Path | None = None) -> tuple[int, str]:
    data = Path(os.environ.get("XDG_DATA_HOME") or Path.home() / ".local/share")
    vc6 = Path(os.environ.get("VC6_DIR") or data / "terrandomain" / "vc6")
    env = {**os.environ, "WINEPREFIX": str(vc6 / "prefix"), "WINEDEBUG": "-all", "WINEDLLOVERRIDES": "mscoree,mshtml,winedevice.exe,explorer.exe=",
           "WINEPATH": windows(MOD.path.parent), "DISPLAY": "", "WAYLAND_DISPLAY": ""}
    # a test's files in memory, if there's a place: on a busy disk one test waited 20 s for them
    with tempfile.TemporaryDirectory(prefix="difftest-", dir=SHM if os.access(SHM, os.W_OK) else None) as d:
        env["TD_TEMP"] = windows(Path(d))
        if record is not None:
            env["TD_RECORD"] = windows(record)
        try:
            r = subprocess.run(["nice", "-n", "10", "wine", str(EXE), windows(MOD.path), windows(TABLE), *args], env=env,
                               cwd=BUILD, capture_output=True, text=True, errors="replace", timeout=TIMEOUT)
        except subprocess.TimeoutExpired:
            return 5, "no answer\n"
        return r.returncode, r.stdout


# with both of the FPU's precisions, a process each: see Difftest.cpp
MODES = ("run53", "run24") if IS_PROGRAM else ("run",)


def joined(answers: Iterable[tuple[int, str]]) -> tuple[int, str]:
    """The answers of a test's processes as one."""
    worst, cases = 0, 0
    lines: list[str] = []
    for code, text in answers:
        worst = max(worst, code)
        for line in text.splitlines():
            if m := re.fullmatch(r"(\d+) cases", line):
                cases += int(m.group(1))
            else:
                lines.append(line)
    return worst, "\n".join([*lines, *([f"{cases} cases"] if cases else [])])


def run_change(name: str, *change: str) -> tuple[int, str]:
    """A test of a changed function: it's over once one of the precisions notices."""
    answers: list[tuple[int, str]] = []
    for mode in MODES:
        answers.append(run(mode, name, *change))
        if answers[-1][0]:
            break
    return joined(answers)


def find(table: list[Function], name: str) -> Function:
    found = [f for f in table if name in (f.mangled, f.plain) and f.original and f.ours]
    if len({f.original for f in found}) != 1:
        raise SystemExit(f"difftest: {name}: {len(found)} functions have that name")
    return found[0]


# --- proving ----------------------------------------------------------------------

def mutants(code: bytes, address: int, relocated: set[int], frame: bool = False) -> list[tuple[int, bytes, str]]:
    """Changes of one instruction each that leave the others in place: a branch
    turned round or off by one, a constant or an offset off by one, a sum for a
    difference: (address, the new bytes, what). Not the stack's size, and which
    arguments and locals it takes only (frame) if there's nothing else."""
    import capstone
    from capstone import x86
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    md.detail = True
    out: list[tuple[int, bytes, str]] = []
    # jl and jle, jb and jbe, ...: with and without the equal case
    edges = {0x2: 0x6, 0x6: 0x2, 0x3: 0x7, 0x7: 0x3, 0xC: 0xE, 0xE: 0xC, 0xD: 0xF, 0xF: 0xD}

    def add(ins: capstone.CsInsn, new: bytes | bytearray) -> None:
        if bytes(new) != bytes(ins.bytes):
            text = next(md.disasm(bytes(new), ins.address), None)
            after = f"{text.mnemonic} {text.op_str}" if text else new.hex()
            out.append((ins.address, bytes(new), f"{ins.address:08x}: {ins.mnemonic} {ins.op_str} -> {after}"))

    for ins in md.disasm(code, address):
        b = bytearray(ins.bytes)
        op = b[0]
        at = ins.address - address
        if 0x70 <= op <= 0x7F or (op == 0x0F and 0x80 <= b[1] <= 0x8F):
            i = 0 if op != 0x0F else 1
            add(ins, b[:i] + bytes([b[i] ^ 1]) + b[i + 1:])
            low = b[i] & 0xF
            if low in edges:
                add(ins, b[:i] + bytes([b[i] & 0xF0 | edges[low]]) + b[i + 1:])
        elif op in (0x01, 0x03, 0x29, 0x2B):                        # add, sub
            add(ins, bytes([op ^ 0x28]) + b[1:])
        elif 0x40 <= op <= 0x4F:                                    # inc, dec
            add(ins, bytes([op ^ 8]) + b[1:])
        elif 0xD8 <= op <= 0xDF and op not in (0xDB, 0xDF, 0xD9, 0xDD):
            field = b[1] >> 3 & 7
            other = {0: 4, 4: 0, 1: 6, 6: 1}.get(field)             # fadd and fsub, fmul and fdiv
            if other is not None and op != 0xDA:
                add(ins, b[:1] + bytes([b[1] & 0xC7 | other << 3]) + b[2:])
        if ins.imm_size and ins.imm_offset and not ins.group(x86.X86_GRP_BRANCH_RELATIVE):
            if at + ins.imm_offset not in relocated and op != 0xC2 and b[:2] not in (b"\x83\xec", b"\x83\xc4"):
                o = ins.imm_offset
                add(ins, b[:o] + bytes([(b[o] + 1) & 0xFF]) + b[o + 1:])
        if ins.disp_size and ins.disp_offset and at + ins.disp_offset not in relocated:
            memory = [o.mem for o in ins.operands if o.type == x86.X86_OP_MEM]
            if memory and (frame or memory[0].base not in (x86.X86_REG_EBP, x86.X86_REG_ESP)):
                o = ins.disp_offset
                add(ins, b[:o] + bytes([(b[o] + 4) & 0xFF]) + b[o + 1:])
    return out if out or frame else mutants(code, address, relocated, True)


def our_code(f: Function) -> tuple[bytes, set[int]]:
    """Our function's bytes and where they're relocated, from its object."""
    for path in sorted((ROOT / "build" / "obj" / MOD.name).glob("*.obj")):
        obj = fcompare.Coff(path)
        for fn in obj.functions():
            if fn.name == f.mangled:
                section = obj.sections[fn.sec - 1]
                return section.data[fn.start:fn.end], {o - fn.start for o in section.relocs}
    raise SystemExit(f"difftest: {f.mangled} isn't in any object")


def prove(names: list[str], table: list[Function], jobs: int, verbose: bool) -> bool:
    ok = True
    known = match.equivalents(MOD.config / "equiv.tsv")
    for name in names:
        f = find(table, name)
        differs = f.original in known and known[f.original].sure == "differs"
        if not differs and run_change(name)[0]:         # it would notice every change, and mean nothing
            ok = False
            print(f"   0 caught  {f.original:08x}  {name}  <- fails without a change: make it agree first", flush=True)
            continue
        code, relocated = our_code(f)
        tried = mutants(code, f.ours, relocated)
        with ThreadPoolExecutor(jobs) as pool:
            answers = list(pool.map(lambda m: run_change(name, f"{m[0]:08x}", m[1].hex()), tried))
        # one that differs with 24 bits anyway has to with 53, too
        results = [0 if r == 1 and differs and "with 53 bits" not in text else r for r, text in answers]
        n = Counter(results)
        lives = [m[2] for m, r in zip(tried, results) if r == 0]
        caught = len(tried) - len(lives)
        broken = n[2] > 0 or (tried and not caught)
        ok &= not broken
        print(f"{caught:4} of {len(tried):3} caught  {f.original:08x}  {name}"
              f"  ({n[1]} differ, {n[4]} crash, {n[5]} hang)" + ("  <- the test is no good" if broken else ""), flush=True)
        if verbose:
            for text in lives:
                print(f"        lives: {text}")
    return ok


# --- the port's tables ------------------------------------------------------------

def port_tables() -> bool:
    """What a port computes for UMath's tables against the original's, bit for bit."""
    compiler = shutil.which(os.environ.get("CXX", "c++"))
    if compiler is None:
        print("difftest: no C++ compiler here (CXX): the port's tables aren't checked")
        return True
    out = BUILD / "port-tables"
    subprocess.run([compiler, "-std=c++17", "-O2", "-DPORT", "-o", str(out), str(ROOT / "tests/lle/PortTables.cc")], check=True)
    values = subprocess.run([str(out)], check=True, capture_output=True).stdout
    exe = fcompare.Exe()
    ok = True
    at = 0
    for name, count in (("sArcCosines", 32769), ("sCosines", 16385)):
        original = exe.read(exe.addresses[name], count * 4)
        a, b = struct.unpack(f"<{count}I", original), struct.unpack_from(f"<{count}I", values, at)
        at += count * 4
        wrong = sum(x != y for x, y in zip(a, b))
        ok &= wrong == 0
        print(f"   {'agree' if not wrong else 'DIFFER'}  {exe.addresses[name]:08x}  {name} as the port computes it"
              f"  ({count} values, {wrong} wrong)")
    return ok


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("names", nargs="*")
    ap.add_argument("--prove", action="store_true")
    ap.add_argument("--keep", action="store_true")
    ap.add_argument("--record", action="store_true")
    ap.add_argument("-j", "--jobs", type=int, default=4)
    ap.add_argument("-v", "--verbose", action="store_true")
    args = ap.parse_args()
    if not MOD.path.exists():
        raise SystemExit("difftest: no original module: run make import")
    if not any(d.is_dir() for d in TESTS):
        raise SystemExit(f"difftest: {MOD.name} has no tests")
    if not (args.keep and EXE.exists()) and not build():
        return 1
    # or the first test would start Wine's services, which keep its output open as long as they run
    subprocess.run([str(ROOT / "tools" / "vc6.sh"), "-start"], check=True)
    table = read_table()
    code, text = run("list")
    if code:
        print(text)
        raise SystemExit("difftest: the program doesn't start")
    tests = text.split("\n")
    tests = sorted((t.strip() for t in tests if t.strip()), key=lambda t: find(table, t).original)
    if args.names:
        wanted = [t for t in tests if t in args.names or find(table, t).plain in args.names]
        if not wanted:
            raise SystemExit(f"difftest: no test for {' '.join(args.names)}")
        tests = wanted
    if args.prove:
        return 0 if prove(tests, table, args.jobs, args.verbose) else 1

    ok = True
    known = match.equivalents(MOD.config / "equiv.tsv")
    passed: set[int] = set()
    agreeing = 0            # more than passed when two share an address
    differing: set[int] = set()
    with ThreadPoolExecutor(args.jobs) as pool:
        is_native = MOD.name == nativetest.MODULE       # its tests run in the native build, too
        if is_native:
            nativetest.RECORDS.mkdir(parents=True, exist_ok=True)
            for name in tests:
                nativetest.record_path(name).unlink(missing_ok=True)
        running = [[pool.submit(run, mode, name, record=nativetest.record_path(name) if is_native else None)
                    for mode in MODES] for name in tests]
        for name, parts in zip(tests, running):
            code, text = joined(p.result() for p in parts)
            f = find(table, name)
            lines = text.splitlines()
            cases = lines.pop() if lines and lines[-1].endswith(" cases") else "?"
            print(f"{RESULTS.get(code, f'exit {code}'):>8}  {f.original:08x}  {f.plain}  ({cases})")
            if code == 1 and f.original in known and known[f.original].sure == "differs" and "with 53 bits" not in text:
                differing.add(f.original)
                print("          only with 24 bits, as equiv.tsv says")
            elif code:
                ok = False
                print("\n".join("          " + line for line in lines))
            else:
                passed.add(f.original)
                agreeing += 1
    if is_native:
        ok &= nativetest.check_list(tests, not args.names, args.record)
    if not args.names:
        if MOD.name == "lle":
            ok &= port_tables()
        for address, e in known.items():
            found = "tested" if address in passed else "differs" if address in differing else "read"
            if e.sure != found and (e.sure, found) != ("emulated", "read"):      # make emutest looks after those
                ok = False
                print(f"difftest: {address:08x} {e.name} is `{e.sure}` in equiv.tsv, but its test, or that it "
                      f"has none, says `{found}`")
        n = Counter(e.sure for e in known.values())
        print(f"difftest: {MOD.name}: {agreeing} of {len(tests)} tests agree; of {len(known)} equivalents: "
              + ", ".join(f"{n[s]} {s}" for s in match.SURE))
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
