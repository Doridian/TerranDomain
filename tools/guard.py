#!/usr/bin/env python3
"""Keep the game out of the repository.

Checks every file git would commit (the index, or with --tracked every
tracked file) and fails if one is any of:

- a file of the game: its sha1 is in game.sha1;
- of a kind the game ships or the analysis produces (executables, archives,
  music, video, disassembly, Ghidra/IDA databases, ...), by extension;
- under a directory that holds the player's files or generated output;
- a decompiler's output, by the names that Ghidra gives (our tools, which
  look for them, aside);
- JavaScript, as a file, in C++ or in a page: ours is TypeScript, which is
  checked (CLAUDE.md);
- bigger than MAX_SIZE, unless listed in ALLOW_BIG (nothing of ours should
  be: the port reads the player's own files at run time).

Run by the pre-commit hook (tools/hooks/pre-commit, `make setup` installs
it) and by CI (`--tracked`).
"""
from __future__ import annotations

import hashlib
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
MAX_SIZE = 512 * 1024
ALLOW_BIG = {"LICENSE"}

BANNED_EXT = {
    # the game's own kinds
    ".exe", ".dll", ".wd", ".wd1", ".mp2", ".mp3", ".wav", ".ogg",
    ".ssa", ".sst", ".cem", ".bik", ".rmv", ".sgt", ".sty", ".dls", ".cfg", ".asi", ".flt", ".m3d", ".pcx", ".tga", ".jpg",
    ".jpeg", ".bmp", ".dds", ".avi", ".mpg", ".mpeg", ".vdf", ".acf",
    # the analysis' and the build's
    ".obj", ".lib", ".pdb", ".ilk", ".map", ".idb", ".i64", ".gzf", ".gpr",
    ".rep", ".bin", ".zip", ".7z", ".rar", ".cab", ".iso",
}
BANNED_DIRS = ("orig/", "empire_earth_gold_edition/", "build/", "scratch/", "ghidra/", "dump/")


# Ghidra's types, arguments, variables and pseudo-functions
DECOMPILED = re.compile(rb"\b(undefined[1248]|param_[0-9]+|[a-z]{1,3}Var[0-9]+|local_[0-9a-f]+|(CONCAT|SUB)[1-8]{2}"
                        rb"|(unaff|extraout)_[A-Z]\w*)\b")


JAVASCRIPT_EXT = {".js", ".mjs", ".cjs", ".jsx"}
JAVASCRIPT_IN = {
    # Emscripten's macros and functions that take a script's text
    (".c", ".cpp", ".h", ".hpp", ".inl"): re.compile(rb"\b((MAIN_THREAD_)?(ASYNC_)?EM_ASM\w*|EM_(ASYNC_)?JS(_DEPS)?|emscripten_(async_)?run_script\w*)\b"),
    # a script's text in a page, or in an element's attribute
    (".html", ".htm"): re.compile(rb"<script(?![^>]*\ssrc=)[^>]*>|<[^>]*\son[a-z]+\s*=", re.I),
}


def known_hashes() -> set[str]:
    sums: set[str] = set()
    for line in (ROOT / "game.sha1").read_text().splitlines():
        if line and not line.startswith("#"):
            sums.add(line.split()[0].lower())
    return sums


def git_files(tracked: bool) -> list[str]:
    if tracked:
        cmd = ["git", "ls-files", "-z"]
    else:
        cmd = ["git", "diff", "--cached", "--name-only", "--diff-filter=ACMR", "-z"]
    out = subprocess.run(cmd, cwd=ROOT, check=True, capture_output=True).stdout
    return [p for p in out.decode().split("\0") if p]


def blob(path: str, tracked: bool) -> bytes:
    # what would be committed: the index's copy, not the working tree's
    spec = f":{path}"
    return subprocess.run(["git", "show", spec], cwd=ROOT, check=True,
                          capture_output=True).stdout


def main() -> int:
    tracked = "--tracked" in sys.argv[1:]
    sums = known_hashes()
    bad: list[tuple[str, str]] = []
    for path in git_files(tracked):
        low = path.lower()
        if any(low.startswith(d) or f"/{d}" in low or low == d.rstrip("/") for d in BANNED_DIRS):
            bad.append((path, "in a directory that is never committed"))
            continue
        if Path(low).suffix in BANNED_EXT:
            bad.append((path, f"a {Path(low).suffix} file"))
            continue
        if Path(low).suffix in JAVASCRIPT_EXT:
            bad.append((path, "JavaScript: write it in TypeScript"))
            continue
        data = blob(path, tracked)
        for kinds, script in JAVASCRIPT_IN.items():
            if Path(low).suffix in kinds and (m := script.search(data)):
                line = data.count(b"\n", 0, m.start()) + 1
                bad.append((path, f"line {line}: {m.group().decode(errors='replace')}: JavaScript: write it in port/web's TypeScript"))
        if hashlib.sha1(data).hexdigest() in sums:
            bad.append((path, "a file of the game (its sha1 is in game.sha1)"))
        elif not low.startswith("tools/") and (m := DECOMPILED.search(data)):
            line = data.count(b"\n", 0, m.start()) + 1
            bad.append((path, f"line {line}: {m.group().decode()}: a decompiler's output?"))
        elif len(data) > MAX_SIZE and path not in ALLOW_BIG:
            bad.append((path, f"{len(data)} bytes, over {MAX_SIZE}"))
    for path, why in bad:
        print(f"guard: {path}: {why}", file=sys.stderr)
    if bad:
        print("guard: refusing: nothing of the game, and no JavaScript, may be committed (CLAUDE.md)",
              file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
