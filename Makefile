# TerranDomain: a port of Empire Earth built from its decompilation.

PY := .env/bin/python -I
# the module a target works on (config/modules.tsv): make analyze MOD=lle
MOD ?= ee
export TD_MODULE := $(MOD)
MODULES := ee lle dx7 dx7tnl rmap tcp mss

.PHONY: all setup import check guard selftest analyze analyze-all map regions-check symbols-check export-names exports compare classes classes-check ssa-check ssa-extract match instances statics jumps jumps-check difftest emutest libs-check dat-check typecheck audit-check objects objects-check sst-check cem-check scn-check tai-check

all: check

# once: the commit hook that keeps the game out of the repo, and the tools' venv
# (pyproject.toml, uv.lock; uv lock after changing a dependency)
setup:
	git config core.hooksPath tools/hooks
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

# a module's exports and imports with the types their names carry, and a declaration
# listing per exported class, into build/map/<module>/
exports:
	$(PY) tools/exports.py

# our compiled functions against the original's: make compare OBJ=build/obj/foo.obj
compare:
	$(PY) tools/fcompare.py $(OBJ) $(if $(V),-v)

# every .ssa archive in orig/ parsed to the last byte and rebuilt by tools/ssa.py, byte for byte (docs/FORMATS.md)
ssa-check:
	$(PY) tools/ssa.py check

# every .ssa archive's members into dump/ssa/ (ignored), with a manifest each for tools/ssa.py build
ssa-extract:
	$(PY) tools/ssa.py extract

# src/<module>/ compiled with the game's flags (docs/DECOMPILING.md), every function compared:
# each matches, or is in config/<module>/equiv.tsv with the reason (SRC="UString" for some files); so do
# the helpers they call that have no name, or they are in helpers.tsv. For a whole module also hints which
# equivalents ask something else than the original (tools/jumps.py), which don't make it fail, and checks what the
# variables start with that config/ has no address for (tools/values.py). Only what has
# changed is compiled and compared; AGAIN=1: everything
match:
	$(PY) tools/match.py $(SRC) $(if $(V),-v) $(if $(AGAIN),--again)
	$(if $(SRC),,$(PY) tools/values.py)
	$(if $(SRC),,$(PY) tools/jumps.py --hints)

# whether the equivalents go the original's way at every jump, on symbols (docs/DECOMPILING.md): NAME="0044b30d"
# for some, V=1 for the questions; jumps-check turns the jumps of four functions round, to see that it notices
jumps:
	$(PY) tools/jumps.py $(NAME) $(if $(V),-v)
jumps-check:
	$(PY) tools/jumps.py --check

# after make match: names for the original's copies of the templates' instances and helpers that our functions call,
# into config/<module>/instances/ (WRITE=1; GUESSED=1: also what is only paired by likeness)
instances:
	$(PY) tools/instances.py $(if $(WRITE),--write) $(if $(GUESSED),--guessed)

# after make match: what the compiler makes for our variables with a constructor against the original's
# (docs/DECOMPILING.md; NAME=EEWorld for some sources, V=1; WRITE=1 writes config/<module>/statics.tsv)
statics:
	$(PY) tools/statics.py $(NAME) $(if $(V),-v) $(if $(WRITE),--write)

# our functions run against the original's with the same inputs (tests/, docs/DECOMPILING.md); PROVE=1 changes
# our code to see that the tests notice (NAME="UMArcCos" for some functions, V=1 to list what lives)
difftest:
	$(PY) tools/difftest.py $(NAME) $(if $(PROVE),--prove) $(if $(V),-v) $(if $(RECORD),--record)

# our equivalents run against the original's in an emulator, on memory that is made up (docs/DECOMPILING.md):
# the inputs in tests/<module>/emulated/, or SEARCH=30 seconds for new ones; PROVE, NAME (addresses), V as above
emutest:
	$(PY) tools/emutest.py $(NAME) $(if $(SEARCH),--search $(SEARCH)) $(if $(PROVE),--prove) $(if $(V),-v)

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

# every scenario (.scn), civilization (.civ) and campaign's list (.txt) in orig/'s archives taken apart field by
# field, its objects, terrain and triggers' references followed, and written back byte for byte (docs/FORMATS.md)
scn-check:
	$(PY) tools/scn.py check

# every unit AI script (.tai) in orig/'s archives parsed, its words known, read as the original's reader
# would, and written back byte for byte (docs/UNITAI.md)
tai-check:
	$(PY) tools/tai.py check

# src/ in the original game: config/<module>/hooks.tsv written from what matches, then the hook DLL
# and its loader in build/hook/ (docs/HOOK.md; V=1 says more)
.PHONY: hook hooks-check
hook:
	$(PY) tools/hook.py build $(if $(V),-v)

# every hooks.tsv is well-formed and agrees with equiv.tsv
hooks-check:
	python3 -I tools/hook.py check

# the game to play yourself, in a window, with our functions in it (docs/RUNNING.md; tools/run.py play --help)
.PHONY: play
play: hook
	$(PY) tools/run.py play

# the tools are as fast as they were: after a large batch of work, and after any change to the build or
# the tests (docs/DECOMPILING.md; TESTS=1: every test on its own, too)
.PHONY: speed
speed:
	$(PY) tools/speed.py $(if $(TESTS),--tests)

# the recorded games played with our functions and without, compared tick for tick, and
# the function to blame if they differ (docs/REPLAY.md; REC=file for one, JOBS=n at a time)
.PHONY: replay
replay: hook
	$(PY) tools/replay.py check --bisect $(if $(JOBS),--jobs $(JOBS)) $(REC)

# the game's forms and the scenario editor by lists of steps, with our functions and with the original's: what the
# forms show has to be the same after each step (docs/INTERFACE.md; STEPS="config/ee/interface/setup.steps", JOBS=4)
.PHONY: interface
interface: hook
	$(PY) tools/drive.py check $(if $(JOBS),--jobs $(JOBS)) $(STEPS)

# whether src/ is C++ for a native build, too: clang reads it for x86-64 Linux (docs/PORT.md; NAME="EETown" for
# some sources, V=1 for each error, WARNINGS=1 for what clang warns of; SURVEY=1: what a port has to replace)
.PHONY: portcheck
portcheck:
	$(PY) tools/portcheck.py $(NAME) $(if $(V),-v) $(if $(WARNINGS),--warnings) $(if $(SURVEY),--survey)

# whether src/ is a whole program for a native build: every name that a source uses is in src/, in the compiler's
# library, or in port/unlinked.tsv with what the port has in its place (V=1 lists those; AGAIN=1: everything compiled anew)
.PHONY: portlink
portlink:
	$(PY) tools/portlink.py $(if $(V),-v) $(if $(AGAIN),--again)

# the native build: src/ by clang over port/platform/, into build/port/make/ (SANITIZE=1: with clang's sanitizers;
# WINDOWS=1: for Windows, by Nix, into build/port/windows/. porttest and portplay take it, too, by a 64-bit Wine;
# WEB=1: WebAssembly, into build/port/web/, likewise, by Node)
.PHONY: port
ifdef WINDOWS
export TD_WINDOWS = 1
endif
ifdef WEB
export TD_WEB_BUILD = 1
endif
port:
	$(PY) tools/port.py build $(if $(SANITIZE),--sanitize) $(if $(WINDOWS),--windows) $(if $(WEB),--web)

# its programs against our tools, on the player's files (NAME="archives" for some; SANITIZE=1)
.PHONY: porttest
porttest: port
	$(PY) tools/port.py test $(NAME) $(if $(SANITIZE),--sanitize)

# the recorded games played by the native build, compared with the original's hashes that `make replay` keeps
# (docs/REPLAY.md, "Natively"; REC=file, JOBS=n, SANITIZE=1); SAVES=1: saved games, too, written by both and compared
.PHONY: portplay
portplay: port
	$(PY) tools/nativeplay.py $(if $(JOBS),--jobs $(JOBS)) $(if $(SANITIZE),--sanitize) $(REC)
	$(if $(SAVES),$(PY) tools/nativesaves.py $(if $(JOBS),--jobs $(JOBS)) $(REC))

# the port's fixes of the original's bugs, each by a recording that meets its bug (docs/PORT.md, "Fixes that can be
# switched"; NAME=fix, JOBS=n)
.PHONY: fixtest
fixtest: port
	$(PY) tools/fixtest.py $(NAME) $(if $(JOBS),--jobs $(JOBS))

# The Art of Conquest in the native build: random games and its scenarios, played, saved and loaded (docs/PORT.md, "The Art
# of Conquest"; NAME=part of a name, JOBS=n; nothing without orig/aoc)
.PHONY: conquesttest
conquesttest: port
	$(PY) tools/conquesttest.py $(NAME) $(if $(JOBS),--jobs $(JOBS))

# a network game of several native copies on this machine, compared tick for tick, with orders at random (docs/NETWORK.md,
# "A game of several copies"; REC=recordings, COPIES="native windows", LOSS=10, SEND=1, SERVER=direct or through, JOBS=n)
.PHONY: nettest
nettest: port
	$(PY) tools/nativenet.py --random 7:20 --ticks 4000 $(if $(SERVER),--server $(SERVER)) $(if $(COPIES),--copies "$(COPIES)") $(if $(LOSS),--loss $(LOSS)) \
	  $(if $(SEND),--send) $(if $(JOBS),--jobs $(JOBS)) $(REC)

# the server that brings players together over the internet, in build/server/, and its tests (docs/NETWORK.md, "Over the internet")
.PHONY: server server-check
server:
	cd server && go build -trimpath -o ../build/server/terrandomain-server .
server-check:
	cd server && go vet ./... && go test -race ./...

# made-up packets for the messages' import functions, with the sanitizers (docs/NETWORK.md, "What a port has to check"; SEED=n)
.PHONY: packets
packets:
	$(MAKE) port SANITIZE=1
	ASAN_OPTIONS=detect_leaks=0 build/port/sanitize/packets $(or $(SEED),1) 100000

# the native game, in a window (docs/RUNNING.md, "The port"; ARGS="--fullscreen")
.PHONY: terrandomain
terrandomain: port
	build/port/make/terrandomain --game orig/ee $(ARGS)

# the native build's picture beside the original's, into build/pictures/ (docs/PORT.md, "The picture";
# REC=skirmish:248, JOBS=n, OURS=1: the original's is kept from before)
.PHONY: pictures
pictures: port
	$(PY) tools/pictures.py $(REC) $(if $(JOBS),--jobs $(JOBS)) $(if $(OURS),--ours)

# the same with games made up from their numbers, with orders at random (N=1-20; TICKS=n, 20000 if not given)
.PHONY: replay-random
replay-random: hook
	$(PY) tools/replay.py random $(or $(N),1-20) $(if $(TICKS),--ticks $(TICKS)) $(if $(JOBS),--jobs $(JOBS))

# a network game of two copies on this machine, ours and the original, compared the same way (docs/REPLAY.md,
# "Several copies"): COPIES="ours original ours", REC=file, TICKS=n
.PHONY: netgame
netgame: hook
	$(PY) tools/netgame.py play $(or $(REC),config/ee/replay/modern.tsv) $(if $(COPIES),--copies "$(COPIES)") $(if $(TICKS),--ticks $(TICKS))

# the tools' type annotations, checked by ty (pyproject.toml, [tool.ty])
typecheck: audit-check
	.env/bin/ty check
	@test -d node_modules || npm ci --ignore-scripts --no-audit --no-fund
	npm run --silent typecheck

# tools/audit.py, on objects made for it
audit-check:
	$(PY) tools/test_audit.py

# every tracked file passes tools/guard.py
guard:
	python3 -I tools/guard.py --tracked

# the checks CI runs (no game files needed)
selftest: guard symbols-check objects-check hooks-check
	for f in tools/*.sh; do sh -n $$f; done
	python3 -I -m py_compile tools/*.py
	python3 -I tools/dat.py schema
	python3 -I tools/dat.py rows --check
	python3 -I tools/tai.py selftest
	python3 -I tools/replay.py check-files
	python3 -I tools/orders.py check
	python3 -I tools/drive.py check-files
	python3 -I tools/test_names.py
