# TerranDomain: a port of Empire Earth built from its decompilation.

PY := .env/bin/python -I
# the module a target works on (config/modules.tsv): make analyze MOD=lle
MOD ?= ee
export TD_MODULE := $(MOD)
MODULES := ee lle dx7 dx7tnl rmap tcp mss

.PHONY: all setup import check guard selftest analyze analyze-all map regions-check symbols-check export-names compare classes classes-check ssa-check ssa-extract match libs-check dat-check typecheck objects objects-check sst-check cem-check

all: check

# once: the commit hook that keeps the game out of the repo, and the tools' venv
# (pyproject.toml, uv.lock; uv lock after changing a dependency)
setup:
	git config core.hooksPath tools/hooks
	chmod +x tools/hooks/pre-commit tools/*.sh tools/*.py
	@if command -v uv >/dev/null; then UV_PROJECT_ENVIRONMENT=.env uv sync -q --locked; \
	else python3 -m venv .env && .env/bin/pip install -q 'pip>=25.1' && .env/bin/pip install -q --group tools --group dev; fi
	@$(PY) -c 'import sys; sys.path.insert(0, "tools"); import genv; g = genv.ghidra_dir(); print("setup: Ghidra", g); print("setup: JDK", genv.java_home(g))'

# the GOG installer (or GAME=/path/to/installer-or-install) into orig/, checked
import:
	tools/import.sh $(if $(GAME),"$(GAME)")

# orig/ is there and matches game.sha1
check:
	@test -f orig/.ok || { echo "no orig/: run make import" >&2; exit 1; }
	@cd orig && grep -v '^#' ../game.sha1 | sha1sum -c --quiet && echo "orig/: every file matches game.sha1"

# a module in the Ghidra project from orig/ and config/, and its map in build/map/ (FRESH=1 re-imports)
analyze:
	$(PY) tools/analyze.py $(if $(FRESH),--fresh)

analyze-all:
	for m in $(MODULES); do $(MAKE) --no-print-directory analyze MOD=$$m || exit 1; done

map:
	$(PY) tools/map.py

# config/<module>/regions.tsv holds up against the call graph
regions-check:
	$(PY) tools/regions.py

# every module's config/ is well-formed
symbols-check:
	@for m in $(MODULES); do printf "%s: " $$m; TD_MODULE=$$m python3 -I tools/symbols.py || exit 1; done

# names given in the Ghidra GUI, into config/<module>/symbols.tsv (evidence TODO until written)
export-names:
	$(PY) tools/export_names.py

# config/<module>/classes.tsv and virtuals.tsv from the module's RTTI and code (docs/CLASSES.md),
# and build/classes/<module>/ (the hierarchy as a tree, every slot of every vtable)
classes:
	$(PY) tools/classes.py

classes-check:
	$(PY) tools/classes.py --check

# which source file each function is from: the evidence, and config/<module>/objects.tsv against it
objects:
	$(PY) tools/objects.py

# every module's objects.tsv is well-formed
objects-check:
	python3 -I tools/objects.py --check

# our compiled functions against the original's: make compare OBJ=build/obj/foo.obj
compare:
	$(PY) tools/fcompare.py $(OBJ) $(if $(V),-v)

# every .ssa archive in orig/ parsed to the last byte and rebuilt by tools/ssa.py, byte for byte (docs/FORMATS.md)
ssa-check:
	$(PY) tools/ssa.py check

# every .ssa archive's members into dump/ssa/ (ignored), with a manifest each for tools/ssa.py build
ssa-extract:
	$(PY) tools/ssa.py extract

# src/<module>/ compiled with the game's flags (docs/DECOMPILING.md), every function compared
CFLAGS := /nologo /c /W3 /O1 /G6 /MD /GR $(if $(filter lle,$(MOD)),/DLLE_BUILD)
match:
	@mkdir -p build/obj/$(MOD)
	@for f in $(notdir $(basename $(wildcard src/$(MOD)/*.cpp))); do \
		(cd src/$(MOD) && nice -n 10 ../../tools/vc6.sh $(CFLAGS) /Fo../../build/obj/$(MOD)/$$f.obj $$f.cpp) || exit 1; \
		$(PY) tools/fcompare.py build/obj/$(MOD)/$$f.obj $(if $(V),-v) || true; done

# the open-source libraries in ee and lle built with VC6, against the module's copies
libs-check:
	$(PY) tools/libs_check.py $(if $(V),-v)

# every table of the game's database taken apart field by field and written back by tools/dat.py, byte for byte
dat-check:
	$(PY) tools/dat.py check

# every texture (.sst) and model (.cem) in orig/'s archives parsed to the last byte and written back
# byte for byte; the models' levels, ranges and boxes agree with their vertices (docs/FORMATS.md)
sst-check:
	$(PY) tools/sst.py check

cem-check:
	$(PY) tools/cem.py check

# the tools' type annotations, checked by ty (pyproject.toml, [tool.ty])
typecheck:
	.env/bin/ty check

# every tracked file passes tools/guard.py
guard:
	python3 -I tools/guard.py --tracked

# the checks CI runs (no game files needed)
selftest: guard symbols-check objects-check
	for f in tools/*.sh; do sh -n $$f; done
	python3 -I -m py_compile tools/*.py
	python3 -I tools/dat.py schema
