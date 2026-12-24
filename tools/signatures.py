"""The types that mangled names carry, applied to the Ghidra project (a step
of tools/analyze.py).

- Each exported function gets its return type, parameters, calling convention
  and class (`this`). Where the linker folded several functions into one, only
  what all its names agree on is applied, and the name is theirs if they agree,
  or `shared_<address>`; a comment lists them.
- Each class gets a structure of its size (exports.sizes) with its vtable
  pointer, and its vtable a structure of typed function pointers.
- Each import by a mangled name gets an external function with its signature.
  Ghidra leaves out the ones from "Low-Level Engine.dll" (it takes no library
  name with a space), so these are made here; and the `jmp [slot]` in .text
  that stands for one becomes its thunk.
- A class on top of one of lle's has its virtual functions in the same slots:
  what it overrides gets the name and signature its base's slot has.
"""
from __future__ import annotations

import os
import re
import sys
from collections import defaultdict
from typing import TYPE_CHECKING

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import demangle  # noqa: E402
import exports  # noqa: E402
import modules  # noqa: E402
import rtti  # noqa: E402
from demangle import Array, Func, Name, Prim, Ptr, Symbol, Tag, Type  # noqa: E402

if TYPE_CHECKING:
    from ghidra.program.model.address import Address
    from ghidra.program.model.data import CategoryPath, DataType, Structure
    from ghidra.program.model.listing import Function, Program
    from ghidra.program.model.symbol import Namespace

COMPILER = {"`default ctor closure'": "default_constructor_closure", "`vftable'": "vftable"}


def label(text: str) -> str:
    """A name part as Ghidra's demangler spells it: no spaces, no tags."""
    t = re.sub(r"\b(class|struct|union|enum) ", "", text)
    t = t.replace(" *", "*").replace(" &", "&").replace("*const", "*_const").replace(", ", ",")
    return COMPILER.get(t, re.sub(r">(?=>)", ">_", t).replace(" ", "_"))


def parts(n: Name) -> list[str]:
    return [label(p.spell()) for p in n.parts]


class Types:
    """Demangled types as the program's data types."""

    def __init__(self, prog: Program, h: exports.Hierarchy) -> None:
        from ghidra.program.model import data as d
        self.d = d
        self.prog = prog
        self.dtm = prog.getDataTypeManager()
        self.h = h
        self.prims: dict[str, DataType] = {
            "void": d.VoidDataType.dataType, "bool": d.BooleanDataType.dataType,
            "char": d.CharDataType.dataType, "signed char": d.SignedCharDataType.dataType,
            "unsigned char": d.UnsignedCharDataType.dataType, "short": d.ShortDataType.dataType,
            "unsigned short": d.UnsignedShortDataType.dataType, "int": d.IntegerDataType.dataType,
            "unsigned int": d.UnsignedIntegerDataType.dataType, "long": d.LongDataType.dataType,
            "unsigned long": d.UnsignedLongDataType.dataType, "float": d.FloatDataType.dataType,
            "double": d.DoubleDataType.dataType, "long double": d.DoubleDataType.dataType,
            "__int64": d.LongLongDataType.dataType, "unsigned __int64": d.UnsignedLongLongDataType.dataType,
            "wchar_t": d.WideCharDataType.dataType}
        self.made: dict[str, DataType] = {}

    def category(self, root: str, names: list[str]) -> CategoryPath:
        c = self.d.CategoryPath(root)
        for n in names:
            c = self.d.CategoryPath(c, n)
        return c

    def tag(self, n: Name, enum: bool = False) -> DataType:
        """The class's structure, or the enum. Ghidra looks for the type of
        `this` in the category named as the class's namespace, so it's there;
        its demangler's placeholders elsewhere are replaced by it."""
        d = self.d
        ps = parts(n)
        key = "/".join(ps)
        if key in self.made:
            return self.made[key]
        old = self.dtm.getDataType(self.category("/Demangler", ps[:-1]), ps[-1])
        # Windows' own structures, which Ghidra has from its headers
        from java.util import ArrayList
        found = ArrayList()
        self.dtm.findDataTypes(ps[-1], found)
        known = [t for t in found if str(t.getCategoryPath()).endswith(".h")] if len(ps) == 1 else []
        cat = self.category("/", ps[:-1])
        if known:
            t = known[0]
        elif enum:
            t = self.dtm.getDataType(cat, ps[-1]) or self.dtm.addDataType(
                d.TypedefDataType(cat, ps[-1], d.IntegerDataType.dataType), d.DataTypeConflictHandler.KEEP_HANDLER)
        else:
            t = self.dtm.getDataType(cat, ps[-1]) or self.dtm.addDataType(
                d.StructureDataType(cat, ps[-1], 0), d.DataTypeConflictHandler.KEEP_HANDLER)
        if old is not None:
            self.dtm.replaceDataType(old, t, False)
        self.made[key] = t
        size = self.h.sizes.get(n.spell(), 0)
        if size and isinstance(t, d.Structure) and t.isNotYetDefined():
            t.growStructure(size)
            c = self.h.classes.get(n.spell())
            if c is not None and c.slots:
                t.replaceAtOffset(0, d.PointerDataType(self.vtable(c), 4, self.dtm), 4, "vftable", None)
        return t

    def vtable(self, c: exports.Class) -> Structure:
        """The class's vtable: a pointer per slot, typed where it's named."""
        d = self.d
        cat = d.CategoryPath("/vtables")
        name = label(c.name) + "_vftable"
        s = d.StructureDataType(cat, name, 0, self.dtm)
        used: set[str] = set()
        for i in range(len(c.slots)):
            sigs = self.h.slot(c, i)
            sym = self.h.declared(c, i, next(iter(sigs))) if len(sigs) == 1 else None
            if sym is None:
                s.add(d.PointerDataType(self.dtm), 4, f"slot_{i}", None)
                continue
            fname = label(sym.name.last.spell()) if "~" not in sigs else "deleting_destructor"
            if fname in used:
                fname += f"_slot{i}"
            used.add(fname)
            fd = d.FunctionDefinitionDataType(d.CategoryPath(cat, name), f"{i}_{fname}", self.dtm)
            this = d.PointerDataType(d.VoidDataType.dataType, 4, self.dtm)
            args = [d.ParameterDefinitionImpl("this", this, None)]
            if "~" in sigs:
                args.append(d.ParameterDefinitionImpl("flags", self.prims["unsigned int"], None))
                fd.setReturnType(this)
            else:
                ret, ps = self.signature(sym)
                args += [d.ParameterDefinitionImpl(n or f"param_{k}", t, None) for k, (n, t) in enumerate(ps, 1)]
                fd.setReturnType(ret)
            fd.setArguments(args)
            fd.setCallingConvention(sym.func.cc)
            s.add(d.PointerDataType(fd, 4, self.dtm), 4, fname, None)
        return self.dtm.addDataType(s, d.DataTypeConflictHandler.REPLACE_HANDLER)

    def type(self, t: Type) -> DataType:
        d = self.d
        if isinstance(t, Prim):
            return self.prims[t.name]
        if isinstance(t, Tag):
            return self.tag(t.name, t.key == "enum")
        if isinstance(t, Array):
            out = self.type(t.of)
            for n in reversed(t.dims):
                out = d.ArrayDataType(out, n, out.getLength())
            return out
        if isinstance(t, Ptr):
            to = d.VoidDataType.dataType if isinstance(t.to, Func) else self.type(t.to)
            if isinstance(t.to, Array):     # pointer to array: to its elements
                to = self.type(t.to.of)
            return self.dtm.getPointer(to, 4)
        raise TypeError(t)

    def param(self, t: Type) -> DataType:
        """A class by value whose size isn't known can't be a parameter."""
        out = self.type(t)
        return out if out.getLength() > 0 and not out.isNotYetDefined() else self.d.Undefined4DataType.dataType

    def signature(self, s: Symbol) -> tuple[DataType, list[tuple[str, DataType]]]:
        """The return type and (name, type) of the parameters after `this`."""
        f = s.func
        ps = [("", self.param(t)) for t in f.params]
        if s.name.last.special == "ctor":
            assert s.cls is not None
            ret = self.dtm.getPointer(self.tag(s.cls), 4)
        elif f.ret is None:
            ret = self.prims["void"]
        elif exports.hidden_result(s):
            # a class by value: the caller passes where to put it, and gets that back
            ret = self.dtm.getPointer(self.type(f.ret), 4)
            ps.insert(0, ("result", ret))
        else:
            ret = self.type(f.ret)
        if s.has_this and f.cc != "__thiscall":
            assert s.cls is not None
            ps.insert(0, ("self", self.dtm.getPointer(self.tag(s.cls), 4)))
        return ret, ps


class Applier:
    def __init__(self, prog: Program, h: exports.Hierarchy, img: exports.Image) -> None:
        from ghidra.program.model.symbol import SourceType
        self.prog = prog
        self.h = h
        self.img = img
        self.types = Types(prog, h)
        self.st = prog.getSymbolTable()
        self.src = SourceType.IMPORTED
        self.space = prog.getAddressFactory().getDefaultAddressSpace()

    def addr(self, a: int) -> Address:
        return self.space.getAddress(a)

    def namespace(self, n: Name | None, cls: bool, root: Namespace) -> Namespace:
        from ghidra.program.model.listing import GhidraClass
        ns = root
        ps = parts(n) if n else []
        for i, p in enumerate(ps):
            sub = self.st.getNamespace(p, ns)
            last = cls and i == len(ps) - 1
            if sub is None:
                sub = self.st.createClass(ns, p, self.src) if last else self.st.createNameSpace(ns, p, self.src)
            elif last and not isinstance(sub, GhidraClass):
                sub = self.st.convertNamespaceToClass(sub)
            ns = sub
        return ns

    def update(self, f: Function, cc: str, ret: DataType, ps: list[tuple[str, DataType]], variadic: bool) -> None:
        from ghidra.program.model.listing import Function as F
        from ghidra.program.model.listing import ParameterImpl, ReturnParameterImpl
        f.updateFunction(cc, ReturnParameterImpl(ret, self.prog),
                         F.FunctionUpdateType.DYNAMIC_STORAGE_FORMAL_PARAMS, True, self.src,
                         *[ParameterImpl(n or None, t, self.prog) for n, t in ps])
        f.setVarArgs(variadic)

    def function_at(self, a: int) -> Function | None:
        """The function that starts there, made if there's none."""
        from ghidra.app.cmd.function import CreateFunctionCmd
        from ghidra.util.task import TaskMonitor
        fm = self.prog.getFunctionManager()
        if fm.getFunctionAt(self.addr(a)) is None:
            CreateFunctionCmd(self.addr(a)).applyTo(self.prog, TaskMonitor.DUMMY)
        return fm.getFunctionAt(self.addr(a))

    def rename(self, f: Function, name: str, ns: Namespace) -> None:
        s = f.getSymbol()
        if s.getName() != name or s.getParentNamespace() != ns:
            s.setNameAndNamespace(name, ns, self.src)

    def function(self, f: Function, s: Symbol, root: Namespace) -> None:
        if s.cls is not None:
            self.types.tag(s.cls)
        self.rename(f, label(s.name.last.spell()), self.namespace(s.name.scope, s.cls is not None, root))
        ret, ps = self.types.signature(s)
        self.update(f, s.func.cc, ret, ps, s.func.variadic)

    def folded(self, f: Function, syms: list[Symbol]) -> None:
        """One function under several names: what they agree on."""
        d = self.types.d
        glob = self.prog.getGlobalNamespace()
        classes = {s.cls for s in syms}
        lasts = {label(s.name.last.spell()) for s in syms}
        cls = next(iter(classes)) if len(classes) == 1 else None
        name = next(iter(lasts)) if len(lasts) == 1 else f"shared_{f.getEntryPoint().getOffset():08x}"
        self.rename(f, name, self.namespace(cls, cls is not None, glob))
        f.setComment("Folded by the linker from:\n" + "\n".join(sorted(demangle.declaration(s, tags=False) for s in syms)))
        sigs = [self.types.signature(s) for s in syms]
        ccs = {s.func.cc for s in syms}
        cc = next(iter(ccs)) if len(ccs) == 1 else "__cdecl"

        def agreed(ts: list[DataType]) -> DataType:
            if all(t.isEquivalent(ts[0]) for t in ts):
                return ts[0]
            n = max(t.getLength() for t in ts)
            return d.Undefined.getUndefinedDataType(n if n in (1, 2, 4, 8) else 4)
        n = min(len(p) for _, p in sigs) if len(ccs) == 1 else 0
        self.update(f, cc, agreed([r for r, _ in sigs]), [("", agreed([p[i][1] for _, p in sigs])) for i in range(n)], False)

    def exported(self) -> tuple[int, int]:
        at: dict[int, list[Symbol]] = defaultdict(list)
        for a, n in self.img.exports:
            s = exports.parse(n)
            if s is not None:
                at[a].append(s)
        single = folded = 0
        for a, syms in sorted(at.items()):
            if any(s.kind != "function" for s in syms):
                self.data(a, syms[0])
                continue
            f = self.function_at(a)
            if f is None:
                print(f"analyze: no function can start at {a:08x} ({syms[0].mangled})", file=sys.stderr)
                continue
            if len(syms) == 1:
                self.function(f, syms[0], self.prog.getGlobalNamespace())
                single += 1
            else:
                self.folded(f, syms)
                folded += 1
        return single, folded

    def data(self, a: int, s: Symbol) -> None:
        """A vtable's structure, or a datum's type where its size is known."""
        t: DataType | None = None
        if s.kind == "vftable" and s.cls is not None and s.cls.spell() in self.h.classes:
            t = self.types.vtable(self.h.classes[s.cls.spell()])
        elif s.kind == "data" and s.type is not None:
            t = self.types.type(s.type)
        if t is None or t.getLength() <= 0 or t.isNotYetDefined():
            return
        self.place(self.addr(a), t)

    def place(self, a: Address, t: DataType) -> None:
        lst = self.prog.getListing()
        lst.clearCodeUnits(a, a.add(t.getLength() - 1), False)
        lst.createData(a, t)

    def imported(self) -> tuple[int, int]:
        """(external functions typed, thunks to them)"""
        from ghidra.program.model.symbol import RefType
        em = self.prog.getExternalManager()
        rm = self.prog.getReferenceManager()
        typed = 0
        by_slot: dict[int, Function] = {}
        for i in self.img.imports:
            s = exports.parse(i.name)
            if s is None:
                continue
            slot = self.addr(i.slot)
            loc = next((r.getExternalLocation() for r in rm.getReferencesFrom(slot) if r.isExternalReference()), None)
            if loc is None:
                libname = re.sub(r"\s", "_", i.dll).upper()
                lib = em.getExternalLibrary(libname) or em.addExternalLibraryName(libname, self.src)
                ns = self.namespace(s.name.scope, s.cls is not None, lib)
                nm = label(s.name.last.spell())
                if s.kind == "function":
                    loc = em.addExtFunction(ns, nm, None, self.src, False)
                else:
                    loc = em.addExtLocation(ns, nm, None, self.src, False)
                self.place(slot, self.types.d.PointerDataType(self.types.dtm))
                rm.addExternalReference(slot, 0, loc, self.src, RefType.DATA)
            if s.kind == "function":
                f = loc.getFunction() or loc.createFunction()
                self.function(f, s, em.getExternalLibrary(loc.getLibraryName()))
                by_slot[i.slot] = f
                typed += 1
        thunks = 0
        for a, slot in exports.import_thunks(self.img).items():
            if slot not in by_slot:
                continue
            f = self.function_at(a)
            if f is not None:
                f.setThunkedFunction(by_slot[slot])
                thunks += 1
        return typed, thunks


    def overriding(self) -> tuple[int, int]:
        """(functions named and typed, folded ones that are only typed)"""
        from ghidra.program.model.symbol import SourceType
        d = self.types.d
        im = rtti.read(self.img.mod.name)
        tables = {v.cls: v.slots for v in im.vtables if v.offset == 0}
        owners: dict[int, set[str]] = defaultdict(set)
        for cls, slots in tables.items():
            parent = next((tables[b] for b in exports.primary_bases(im, cls) if b in tables), ())
            for i, t in enumerate(slots):
                if parent[i:i + 1] != (t,):
                    owners[t].add(cls)
        whats: dict[int, dict[str, Symbol | None]] = defaultdict(dict)
        for c in exports.derived(self.h, self.img.mod.name):
            for i, t in enumerate(c.slots[:len(c.base.slots)]):
                if c.parent[i:i + 1] != (t,):
                    for sig in self.h.slot(c.base, i) or {""}:
                        whats[t][sig] = self.h.declared(c.base, i, sig)
        exported = {e.address for e in self.img.exports}
        single = folded = 0
        for t, sigs in sorted(whats.items()):
            if len(sigs) != 1 or "" in sigs or t in exported:
                continue
            f = self.function_at(t)
            if f is None or f.isThunk() or f.getSymbol().getSource() == SourceType.USER_DEFINED:
                continue
            (sig, s), = sigs.items()
            if len(owners[t]) == 1:
                cls, = owners[t]
                name = demangle.Parser(im.mangled[cls][4:]).qualified()
                self.types.tag(name)
                ns = self.namespace(name, True, self.prog.getGlobalNamespace())
                self.rename(f, "deleting_destructor" if s is None or sig == "~" else label(s.name.last.spell()), ns)
                single += 1
            else:
                folded += 1
            if sig == "~":
                self.update(f, "__thiscall", self.types.dtm.getPointer(d.VoidDataType.dataType, 4),
                            [("flags", self.types.prims["unsigned int"])], False)
            elif s is not None:
                self.update(f, s.func.cc, *self.types.signature(s), s.func.variadic)
        return single, folded

    def named(self, f: Function, name: str) -> None:
        """A function that config/symbols.tsv names by a mangled name."""
        s = demangle.demangle(name)
        self.function(f, s, self.prog.getGlobalNamespace())

    def run(self) -> str:
        """Everything above; what it did, in words."""
        single, folded = self.exported()
        typed, thunks = self.imported()
        over, shared = self.overriding()
        return (f"{single} exported functions typed, {folded} folded ones; {typed} imported ones, {thunks} thunks to "
                f"them; {over} overriding functions, {shared} folded ones")


def applier(prog: Program) -> Applier:
    """For $TD_MODULE."""
    mods = modules.load()
    img = exports.Image(modules.current())
    lle = img if img.mod.name == "lle" else exports.Image(mods["lle"])
    others = [exports.Image(mods[m]) for m in exports.EXPORT_CLASSES if m not in ("lle", img.mod.name)]
    if img.mod.name in exports.EXPORT_CLASSES and img is not lle:
        h = exports.Hierarchy(img, [lle, *others])
        ext = {n: c for (m, n), c in h.all.items() if m == "lle"}
        h.sizes = {n: s for c in ext.values() for n, s in exports.class_size(c)} | h.sizes
        h.classes = ext | h.classes
    else:
        h = exports.Hierarchy(lle, others)
    h.sizes = exports.check_popped(lle).sizes | h.sizes
    return Applier(prog, h, img)
