#!/usr/bin/env python3
"""The Ghidra project, rebuilt from the executable and config/ (make analyze).

1. Import the module ($TD_MODULE, or make analyze MOD=...) into the project ghidra/ee and run Ghidra's analysis
   (headless, ~3 minutes), unless the project exists (--fresh redoes it).
2. Functions at every pointer into .text that has none: the hand-written
   asm's table and the game's callbacks (--no-pointers skips it).
3. Function ID's names inside the game region dropped (false positives),
   then config/<module>/symbols.tsv applied: functions created, our names set.
4. Each vtable in config/<module>/classes.tsv labelled `<class>::vftable`.
5. The map written to build/map/ (tools/map.py).

ghidra/ and build/ are ignored by git: anyone with the game rebuilds them,
and only config/ (our names, with evidence) is shared.
"""
from __future__ import annotations

import argparse
import os
import sys
from pathlib import Path
from typing import TYPE_CHECKING, Any

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import genv  # noqa: E402
import symbols  # noqa: E402

if TYPE_CHECKING:
    from ghidra.program.model.listing import Program


# what a linker gives these sections; anything else is writable data
SECTION_FLAGS = {".text": 0x60000020, ".rdata": 0x40000040, ".idata": 0x40000040, ".rsrc": 0x40000040}


def import_file() -> Path:
    """The file Ghidra imports: the module, or, where its .text isn't marked
    executable, a copy in build/import/ whose section flags are. GOG's Empire
    Earth.exe was rewritten with every section plain data, and Ghidra's
    analysis takes code for data there."""
    import pefile
    pe = pefile.PE(str(genv.ORIG_EXE), fast_load=True)
    sections: list[Any] = pe.sections   # pefile sets the fields at run time
    named = [(s, s.Name.rstrip(b"\0").decode("latin-1")) for s in sections]
    if any(n == ".text" and s.Characteristics & 0x20000000 for s, n in named):
        return genv.ORIG_EXE
    for s, n in named:
        s.Characteristics = SECTION_FLAGS.get(n, 0xC0000040)
    out = genv.ROOT / "build" / "import" / genv.ORIG_EXE.name
    out.parent.mkdir(parents=True, exist_ok=True)
    pe.write(str(out))
    return out


def import_and_analyze() -> None:
    if not genv.ORIG_EXE.exists():
        genv.die(f"no {genv.MODULE.file} in orig/: run make import")
    genv.PROJECT_DIR.mkdir(parents=True, exist_ok=True)
    log = genv.ROOT / "build" / f"ghidra-import-{genv.MODULE.name}.log"
    log.parent.mkdir(parents=True, exist_ok=True)
    cpus = os.environ.get("TD_CPUS") or str(max(1, (os.cpu_count() or 2) // 2))
    with open(log, "w") as f:
        genv.run(["nice", "-n", "10", genv.headless(), str(genv.PROJECT_DIR), genv.PROJECT_NAME,
                  "-import", str(import_file()), "-overwrite", "-max-cpu", cpus],
                 stdout=f, stderr=f)
    # analyzeHeadless exits 0 even when an import fails
    if "REPORT: Import succeeded" not in log.read_text(errors="replace"):
        genv.die(f"the import failed: see {log}")
    (genv.PROJECT_DIR / f"{genv.MODULE.name}.imported").touch()
    print(f"analyze: imported and analysed (log: {log.relative_to(genv.ROOT)})")


def pointer_functions(prog: Program) -> int:
    """A function at each pointer into .text (a 4-byte value in data, or an
    instruction's operand used as data) that lands on an instruction no
    function covers."""
    from ghidra.app.cmd.function import CreateFunctionCmd
    from ghidra.util.task import TaskMonitor
    mem = prog.getMemory()
    fm = prog.getFunctionManager()
    lst = prog.getListing()
    text = mem.getBlock(".text")
    lo, hi = text.getStart().getOffset(), text.getEnd().getOffset()
    made = 0
    for blk in mem.getBlocks():
        if blk.isExecute() or not blk.isInitialized():
            continue
        a = blk.getStart()
        end = blk.getEnd().getOffset() - 3
        while a.getOffset() <= end:
            v = mem.getInt(a) & 0xFFFFFFFF
            if lo <= v <= hi:
                t = a.getNewAddress(v)
                if lst.getInstructionAt(t) is not None and fm.getFunctionContaining(t) is None:
                    if CreateFunctionCmd(t).applyTo(prog, TaskMonitor.DUMMY):
                        made += 1
            a = a.add(4)
    # and addresses in .text that instructions use as data (stored into tables
    # or passed as callbacks), not as call or jump targets
    rm = prog.getReferenceManager()
    for src in rm.getReferenceSourceIterator(text.getStart(), True):
        if src.getOffset() > hi:
            break
        for r in rm.getReferencesFrom(src):
            t = r.getToAddress()
            if r.getReferenceType().isFlow() or not lo <= t.getOffset() <= hi:
                continue
            if lst.getInstructionAt(t) is not None and fm.getFunctionContaining(t) is None:
                if CreateFunctionCmd(t).applyTo(prog, TaskMonitor.DUMMY):
                    made += 1
    return made


def drop_fid_in_game(prog: Program) -> int:
    """Function ID's library names inside the game's own code are false
    positives (its MFC/WIA names on game functions): back to default names.
    Exported functions keep theirs: the demangler's names have the same source."""
    from ghidra.program.model.symbol import SourceType
    regions = symbols.load_regions()
    st = prog.getSymbolTable()
    n = 0
    for f in prog.getFunctionManager().getFunctions(True):
        sym = f.getSymbol()
        if sym.getSource() != SourceType.ANALYSIS or f.getName().startswith(("caseD_", "Catch@")):
            continue
        if st.isExternalEntryPoint(f.getEntryPoint()):
            continue
        e = f.getEntryPoint().getOffset()
        if symbols.region_of(regions, e) == "game":
            f.setParentNamespace(prog.getGlobalNamespace())
            f.setName(f"FUN_{e:08x}", SourceType.DEFAULT)
            n += 1
    return n


def apply_symbols(prog: Program) -> int:
    from ghidra.app.cmd.function import CreateFunctionCmd
    from ghidra.program.model.symbol import SourceType
    from ghidra.util.task import TaskMonitor
    sp = prog.getAddressFactory().getDefaultAddressSpace()
    fm = prog.getFunctionManager()
    st = prog.getSymbolTable()
    n = 0
    for s in symbols.load():
        a = sp.getAddress(s.address)
        if s.kind == "func":
            f = fm.getFunctionAt(a)
            if f is None:
                CreateFunctionCmd(a).applyTo(prog, TaskMonitor.DUMMY)
                f = fm.getFunctionAt(a)
            if f is None:
                print(f"analyze: no function can start at {s.address:08x} ({s.name})", file=sys.stderr)
                continue
            f.setName(s.name, SourceType.USER_DEFINED)
        else:
            st.createLabel(a, s.name, SourceType.USER_DEFINED).setPrimary()
        n += 1
    return n


def apply_classes(prog: Program) -> int:
    """Each vtable in config/<module>/classes.tsv labelled `<name>::vftable`. These are
    analysis labels, not ours: export-names leaves them alone, and the
    classes' names travel in config/classes.tsv."""
    path = genv.CONFIG / "classes.tsv"
    if not path.exists():
        return 0
    from ghidra.program.model.symbol import SourceType
    sp = prog.getAddressFactory().getDefaultAddressSpace()
    st = prog.getSymbolTable()
    n = 0
    for line in path.read_text().splitlines():
        if not line or line.startswith("#") or line.startswith("vtable\t"):
            continue
        c = line.split("\t")
        a = sp.getAddress(int(c[0], 16))
        if st.getPrimarySymbol(a) is not None and st.getPrimarySymbol(a).getSource() == SourceType.USER_DEFINED:
            continue  # named in config/symbols.tsv: that wins
        st.createLabel(a, f"{c[1]}::vftable", SourceType.ANALYSIS).setPrimary()
        n += 1
    return n


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--fresh", action="store_true", help="import and analyse again from scratch")
    ap.add_argument("--no-pointers", action="store_true")
    args = ap.parse_args()

    symbols.check(fatal=True)
    if args.fresh or not genv.imported():
        import_and_analyze()

    with genv.Program(write=True) as prog:
        if not args.no_pointers:
            print(f"analyze: {pointer_functions(prog)} functions made at pointers into .text")
        print(f"analyze: {drop_fid_in_game(prog)} Function ID names dropped from the game's code")
        print(f"analyze: {apply_symbols(prog)} names from config/symbols.tsv")
        print(f"analyze: {apply_classes(prog)} vtables labelled from config/classes.tsv")
        from ghidra.app.script import GhidraScriptUtil  # noqa: F401  (keeps the classpath warm)
        from ghidra.program.flatapi import FlatProgramAPI
        FlatProgramAPI(prog).analyzeChanges(prog)

    import map as mapmod
    mapmod.main([])


if __name__ == "__main__":
    main()
