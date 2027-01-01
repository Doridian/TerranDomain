#!/usr/bin/env python3
"""The native build and its tests (make port, make porttest; docs/PORT.md).

  tools/port.py build [--sanitize | --threads | --windows | --web] [TARGET...]   port/ and src/ by clang, into build/port/make/
                                                 (--sanitize: build/port/sanitize/; --threads: build/port/threads/,
                                                 with the sanitizer for data that two threads use;
                                                 --windows: build/port/windows/, for Windows, by flake.nix's compiler;
                                                 --web: build/port/web/, WebAssembly, by its Emscripten)
  tools/port.py test [--sanitize] [NAME...]      what the programs in port/programs/ do with the player's
                                                 files against what our tools read; default all, at once

Without cmake or the libraries, the environment is flake.nix's, if there is Nix; it's asked for once and kept in
build/port/. TD_JOBS: how many compilers at a time (6).
"""
from __future__ import annotations

import argparse
import hashlib
import os
import re
import shutil
import struct
import subprocess
import sys
import tempfile
import zlib
from collections.abc import Callable
from concurrent.futures import ProcessPoolExecutor, ThreadPoolExecutor
from itertools import zip_longest
from pathlib import Path

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cem  # noqa: E402
import rmap_test  # noqa: E402
import ssa  # noqa: E402
import sst  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
BUILD = ROOT / "build" / "port"
GAME = ROOT / "orig" / "ee"


def environment(shell: str = "default") -> dict[str, str]:
    """This one, if it has what the build needs, else flake.nix's."""
    env = dict(os.environ)
    if shell == "default" and shutil.which("cmake") and shutil.which("pkg-config") and shutil.which("clang++") \
            and subprocess.run(["pkg-config", "--exists", "libjpeg", "freetype2", *(["sdl3", "libmpg123"] if shutil.which("nix") else [])]).returncode == 0:
        return env
    if not shutil.which("nix"):
        raise SystemExit("port: needs cmake, clang, and libjpeg-turbo and FreeType with their headers (or Nix, for flake.nix)")
    wanted = hashlib.sha256((ROOT / "flake.nix").read_bytes() + (ROOT / "flake.lock").read_bytes()).hexdigest()[:16]
    kept = BUILD / f"environment-{'' if shell == 'default' else shell + '-'}{wanted}.sh"
    # Nix removes what nothing refers to: the profile beside it does, and what is gone is fetched again
    if not kept.exists() or any(not Path(at).exists() for line in re.findall(r"^PATH='(.*)'$", kept.read_text(), re.M)
                                for at in line.split(":") if at.startswith("/nix/store/")):
        BUILD.mkdir(parents=True, exist_ok=True)
        done = subprocess.run(["nix", "--extra-experimental-features", "nix-command flakes", "print-dev-env", "--profile", str(kept.with_suffix("")),
                               f".#{shell}"], cwd=ROOT, capture_output=True, text=True)
        if done.returncode:
            raise SystemExit(f"port: nix print-dev-env:\n{done.stderr}")
        kept.write_text(done.stdout)
    out = subprocess.run(["bash", "-c", '. "$1" >/dev/null 2>&1; export HOST_PATH; env -0', "bash", str(kept)], capture_output=True, check=True)
    return dict(e.split("=", 1) for e in out.stdout.decode(errors="surrogateescape").split("\0") if "=" in e)


def folder(sanitize: bool, threads: bool = False, other: str = "") -> Path:
    return BUILD / (other or ("threads" if threads else "sanitize" if sanitize else "make"))


def build(sanitize: bool, targets: list[str], threads: bool = False, other: str = "") -> None:
    env = environment(other or "default")
    at = folder(sanitize, threads, other)
    compiler = {"windows": "x86_64-w64-mingw32-clang", "web": "emcc"}.get(other, "clang")
    more = {"windows": ["-DCMAKE_SYSTEM_NAME=Windows"]}.get(other, [])
    if other == "web":
        env = web_environment(env)
        compile_scripts(env)
        tools = Path(env["EM_CACHE_OF"]).parent
        more = [f"-DCMAKE_TOOLCHAIN_FILE={tools}/cmake/Modules/Platform/Emscripten.cmake", f"-DCMAKE_FIND_ROOT_PATH={env['TD_WEB']}"]
    # CMake keeps where it found the libraries, so others than last time start it afresh
    libraries, known = "\n".join(f"{k}={v}" for k, v in sorted(env.items()) if k.startswith("PKG_CONFIG_PATH")), at / "libraries.txt"
    if not (at / "build.ninja").exists() or not known.exists() or known.read_text() != libraries:
        done = subprocess.run(["cmake", "--fresh", "-S", str(ROOT / "port"), "-B", str(at), "-G", "Ninja", f"-DCMAKE_CXX_COMPILER={'em++' if other == 'web' else compiler + '++'}",
                               f"-DCMAKE_C_COMPILER={compiler}", *more,
                               f"-DTD_SANITIZE={'thread' if threads else 'address,undefined' if sanitize else ''}"], env=env,
                              capture_output=True, text=True)
        if done.returncode:
            raise SystemExit(f"port: cmake:\n{done.stdout}{done.stderr}")
        known.write_text(libraries)
    done = subprocess.run(["nice", "-n", "10", "ninja", "-C", str(at), "-j", os.environ.get("TD_JOBS", "6"), "-k", "0", *targets],
                          env=env, capture_output=True, text=True)
    if done.returncode:
        raise SystemExit(f"port: {done.stdout[-6000:]}{done.stderr[-2000:]}")
    if other == "windows":
        copy_libraries(at, env)
    print(f"port: built in {at.relative_to(ROOT)}: {[line for line in done.stdout.splitlines() if line.startswith(('[', 'ninja:'))][-1]}")


def compile_scripts(env: dict[str, str]) -> None:
    """port/web's TypeScript, into build/port/web-js/, by the compiler that package-lock.json names."""
    tsc = ROOT / "node_modules" / ".bin" / "tsc"
    if not tsc.exists():
        subprocess.run(["npm", "ci", "--ignore-scripts"], cwd=ROOT, env=env, capture_output=True, check=True)
    for config in ("tsconfig.json", "tsconfig.worker.json", "tsconfig.library.json"):
        done = subprocess.run([str(tsc), "-p", str(ROOT / "port" / "web" / config)], env=env, capture_output=True, text=True)
        if done.returncode:
            raise SystemExit(f"port: {done.stdout}{done.stderr}")


def web_environment(env: dict[str, str]) -> dict[str, str]:
    """With a copy of Emscripten's cache that it may write into: it builds its C library as it needs it."""
    cache = BUILD / f"emscripten-{Path(env['EM_CACHE_OF']).parents[2].name[:12]}"
    if not cache.exists():
        subprocess.run(["cp", "-r", "--no-preserve=mode", env["EM_CACHE_OF"], str(cache)], check=True)
    libraries = [f"{at}/lib/pkgconfig" for at in env["TD_WEB"].split(";")]
    return {**env, "EM_CACHE": str(cache), "PKG_CONFIG_PATH": ":".join(libraries)}


def copy_libraries(at: Path, env: dict[str, str]) -> None:
    """The DLLs that the programs need and Windows hasn't, beside them."""
    places = [Path(p) for p in env.get("HOST_PATH", "").split(":") if p]
    waiting, seen = sorted(at.glob("*.exe")), set()
    while waiting:
        listed = subprocess.run(["x86_64-w64-mingw32-objdump", "-p", str(waiting.pop())], env=env, capture_output=True, text=True, check=True)
        for name in {line.split()[-1] for line in listed.stdout.splitlines() if "DLL Name:" in line} - seen:
            seen.add(name)
            found = next((p / name for p in places if (p / name).exists()), None)
            if found:
                shutil.copyfile(found, at / name)
                waiting.append(at / name)


def command(program: str, sanitize: bool = False) -> tuple[list[str], dict[str, str]]:
    """How to start one of the native build's programs, and in what environment. With $TD_WINDOWS set, it's the build for
    Windows, by a 64-bit Wine in a prefix of its own; with $TD_WEB_BUILD, that for browsers, by Node."""
    if os.environ.get("TD_WEB_BUILD"):
        return ["node", "--stack-size=4000", str(folder(False, other="web") / f"{program}.js")], environment("web")
    if not os.environ.get("TD_WINDOWS"):
        return [str(folder(sanitize) / program)], {**os.environ, "ASAN_OPTIONS": "detect_leaks=0:alloc_dealloc_mismatch=0:" + os.environ.get("ASAN_OPTIONS", ""),
                                                               "UBSAN_OPTIONS": "print_stacktrace=1"}
    env = environment("windows")
    prefix = Path(env.get("XDG_DATA_HOME", str(Path.home() / ".local/share"))) / "terrandomain" / "wine-port"
    env |= {"WINEPREFIX": str(prefix), "WINEDEBUG": "-all", "WINEDLLOVERRIDES": "mscoree,mshtml,winevulkan,vulkan-1="}
    for display in ("DISPLAY", "WAYLAND_DISPLAY"):
        env.pop(display, None)
    if not prefix.exists():
        subprocess.run(["wineboot", "--init"], env=env, capture_output=True, check=True)
    return ["wine", str(folder(False, other="windows") / f"{program}.exe")], env


def run(sanitize: bool, program: str, *arguments: str, timeout: int = 300) -> list[str]:
    """What a program says, by lines; it has to end well. Leaks aren't looked for: the original has its own."""
    start, env = command(program, sanitize)
    done = subprocess.run([*start, *arguments], cwd=ROOT, capture_output=True, timeout=timeout, env=env)
    # but for what the graphics driver says as Wine starts
    said = "\n".join(line for line in done.stderr.decode("latin-1").splitlines() if not line.startswith("MESA: "))
    if done.returncode or said.strip():
        raise AssertionError(f"{program} ended with {done.returncode}: {said[-3000:]}")
    return done.stdout.decode("latin-1").splitlines()


# --- the tests: each says what it saw, or raises

def _members(path: Path) -> dict[str, tuple[int, str]]:
    dcl = ssa.Dcl()
    archive = ssa.parse(path.read_bytes(), path.name)
    out = {}
    for m in archive.members:
        data = dcl.unpack(archive.stored(m), path.name)
        out[m.name.decode("latin-1")] = len(data), f"{zlib.crc32(data):08x}"
    return out


def test_archives(sanitize: bool) -> str:
    """Every member of every archive, by the engine's FSArchive and by tools/ssa.py."""
    paths = sorted(p for p in GAME.rglob("*") if p.suffix.lower() == ".ssa")
    ours: dict[str, dict[str, tuple[int, str]]] = {}
    for line in run(sanitize, "archives", str(GAME)):
        archive, name, size, checksum = line.split("\t")
        ours.setdefault(archive.lower(), {})[name] = int(size), checksum
    with ProcessPoolExecutor(4) as pool:
        theirs = dict(zip([f"c:\\{p.relative_to(GAME)}".replace("/", "\\").lower() for p in paths], pool.map(_members, paths)))
    assert ours.keys() == theirs.keys(), f"archives: {sorted(ours.keys() ^ theirs.keys())}"
    for archive, members in theirs.items():
        wrong = [n for n in members.keys() | ours[archive].keys() if members.get(n) != ours[archive].get(n)]
        assert not wrong, f"{archive}: {len(wrong)} of {len(members)} members differ: {sorted(wrong)[:5]}"
    return f"{sum(map(len, theirs.values()))} members of {len(theirs)} archives are the same"


def _game_members(suffix: str) -> dict[str, bytes]:
    """The game's files of a kind, by archive and name as the programs write them."""
    out = {}
    for label, data in sst.members(suffix):
        game, _, rest = label.partition("/")
        if game == GAME.name:
            archive, _, name = rest.partition(":")
            out[f"c:\\{archive}\t{name}".replace("/", "\\").lower()] = data
    return out


def _corners(m: cem.Model, frame: int) -> list[list[tuple[float, ...]]]:
    """Each material's triangles in one frame as vertices: whatever order those are kept in."""
    at = m.frames[frame].vertices
    size = cem.VERTEX.size
    return [[cem.VERTEX.unpack_from(at, (mat.first_vertex + i) * size) for t in cem.material_triangles(m, mat, 0) for i in t]
            for mat in m.materials]


def _same_model(ours: cem.AnyModel, theirs: cem.AnyModel) -> bool:
    """A model of version 1.3, converted by the engine and by tools/cem.py, which orders the vertices its own way."""
    a, b = ours.convert(), theirs.convert()
    if (a.name, a.centre, a.tags, len(a.materials), len(a.frames), len(a.children)) != \
            (b.name, b.centre, b.tags, len(b.materials), len(b.frames), len(b.children)):
        return False
    for i, (f, g) in enumerate(zip(a.frames, b.frames)):
        if (f.radius, f.tags, f.transform, f.box) != (g.radius, g.tags, g.transform, g.box):
            return False
        for p, q in zip(_corners(a, i), _corners(b, i)):
            if len(p) != len(q) or any(abs(x - y) > 1e-6 for v, w in zip(p, q) for x, y in zip(v, w)):
                return False
    return all(_same_model(x, y) for x, y in zip(a.children, b.children))


def test_models(sanitize: bool) -> str:
    """Every .cem, read by GEModel and written again: the file's bytes, or for the old version the same model."""
    files = _game_members(".cem")
    with tempfile.TemporaryDirectory(dir=BUILD) as at:
        output = Path(at) / "models"
        lines = run(sanitize, "media", "models", str(GAME), str(output))
        blob = output.read_bytes()
    seen, position, old, wrong = set(), 0, 0, []
    for line in lines:
        what, _, size = line.rpartition("\t")
        ours = blob[position:position + int(size)]
        position += int(size)
        seen.add(what.lower())
        data = files[what.lower()]
        theirs = cem.parse(data, what)
        if struct.unpack_from("<HH", data, 4) == cem.CURRENT:
            good = ours == data[:len(data) - len(theirs.rest)]
        else:
            old += 1
            good = _same_model(cem.parse(ours, what).model, theirs.model)
        if not good:
            wrong.append(what)
    assert seen == files.keys(), f"not the same files: {sorted(seen ^ files.keys())[:5]}"
    assert not wrong, f"{len(wrong)} of {len(files)} models differ: {wrong[:5]}"
    return f"{len(files) - old} models are written back byte for byte, {old} of the old version are converted the same"


def test_textures(sanitize: bool) -> str:
    """Every .sst: the pixels that the renderer gets are those that tools/sst.py reads."""
    files = _game_members(".sst")
    seen, images, wrong = set(), 0, []
    for line in run(sanitize, "media", "textures", str(GAME)):
        archive, name, *ours = line.split("\t")
        what = f"{archive}\t{name}".lower()
        seen.add(what)
        theirs = []
        for image in sst.parse(files[what], name).images:
            pixels = bytearray(image[0].rgba())
            pixels[0::4], pixels[2::4] = pixels[2::4], pixels[0::4]
            theirs.append(f"{image[0].width} {image[0].height} {zlib.crc32(pixels):08x}")
        images += len(theirs)
        if ours != theirs:
            wrong.append(name)
    assert seen == files.keys(), f"not the same files: {sorted(seen ^ files.keys())[:5]}"
    assert not wrong, f"{len(wrong)} of {len(files)} textures differ: {wrong[:5]}"
    return f"{images} images of {len(files)} textures are the same"


RATES = [44100, 48000, 32000]
KILOBITS = {1: [0, 32, 40, 48, 56, 64, 80, 96, 112, 128, 160, 192, 224, 256, 320], 2: [0, 8, 16, 24, 32, 40, 48, 56, 64, 80, 96, 112, 128, 144, 160]}


def _sound(data: bytes) -> tuple[int, int, int, str]:
    """A wave file's or an MP3's rate, channels, frames, and the checksum of a wave file's values in 16 bits."""
    if data[:4] == b"RIFF":
        at, kind = 12, (0, 0, 0, 0, 0, 0)
        while at + 8 <= len(data):
            size = struct.unpack_from("<I", data, at + 4)[0]
            if data[at:at + 4] == b"fmt ":
                kind = struct.unpack_from("<HHIIHH", data, at + 8)
            if data[at:at + 4] == b"data":
                values = data[at + 8:at + 8 + size]
                if kind[5] == 8:
                    values = b"".join(struct.pack("<h", (v - 128) * 256) for v in values)
                return kind[2], kind[1], len(values) // 2 // kind[1], f"{zlib.crc32(values):08x}"
            at += 8 + size + size % 2
        raise ValueError("no data")
    at = 0
    if data[:3] == b"ID3":
        at = 10 + sum((b & 127) << 7 * (3 - i) for i, b in enumerate(data[6:10]))
    found, rate, channels = 0, 0, 0
    while at + 4 <= len(data):
        head = int.from_bytes(data[at:at + 4])
        version = {3: 1, 2: 2, 0: 4}.get(head >> 19 & 3)
        if head >> 21 != 0x7ff or version is None or head >> 17 & 3 != 1 or head >> 12 & 15 in (0, 15) or head >> 10 & 3 == 3:
            at += 1
            continue
        rate, channels = RATES[head >> 10 & 3] // version, 1 if head >> 6 & 3 == 3 else 2
        frames = 1152 if version == 1 else 576
        found += frames
        at += frames // 8 * KILOBITS[min(version, 2)][head >> 12 & 15] * 1000 // rate + (head >> 9 & 1)
    return rate, channels, found, ""


def test_sounds(sanitize: bool) -> str:
    """Every sound, as the port's mixer reads it: a wave file's values, an MP3's rate and length."""
    files = {**_game_members(".wav"), **_game_members(".mp3")}
    seen, wrong, speech = set(), [], 0
    for line in run(sanitize, "sounds", str(GAME)):
        archive, name, *said = line.split("\t")
        what = f"{archive}\t{name}".lower()
        seen.add(what)
        rate, channels, frames, checksum = _sound(files[what])
        good = said[:2] == [str(rate), str(channels)]
        if checksum:
            good = good and said[2:] == [str(frames), checksum]
        else:           # but for the silence that an encoder adds, and a part of a frame at the end
            speech += 1
            good = good and -3000 <= int(said[2]) - frames <= 1152 and 0 < float(said[3]) <= 1
        if not good:
            wrong.append(f"{name}: {said}, {(rate, channels, frames, checksum)}")
    assert seen == files.keys(), f"not the same files: {sorted(seen ^ files.keys())[:5]}"
    assert not wrong, f"{len(wrong)} of {len(files)} sounds differ: {wrong[:5]}"
    return f"{len(files) - speech} wave files are the same, {speech} MP3s are as long as they should be"


def test_music(sanitize: bool) -> str:
    """Every piece at the four levels of excitement: it plays, as loudly as DirectMusic plays them."""
    lines = [line.split("\t") for line in run(sanitize, "tunes", str(GAME))]
    pieces = {path.name for path in (GAME / "Data" / "Music").glob("*.sgt")}
    assert {(name, int(level)) for name, level, *_ in lines} == {(name, level) for name in pieces for level in range(4)}
    wrong = [line for line in lines if int(line[2]) < 3 or int(line[3]) < 250 or not 0.05 < float(line[4]) < 0.35]
    assert not wrong, f"these don't sound right: {wrong}"
    return f"{len(pieces)} pieces play, {sum(int(line[3]) for line in lines)} notes in {len(lines) * 2} minutes of music"


def test_maps(sanitize: bool) -> str:
    """Random maps, by src/rmap and by the original's machine code (Wine): the same after every step. TD_SEEDS: how
    many seeds (20), each with three maps."""
    seeds = list(range(1, int(os.environ.get("TD_SEEDS", "20")) + 1))
    with ThreadPoolExecutor(4) as pool:
        theirs = rmap_test.original_maps(seeds)
        ours = dict(zip(seeds, pool.map(lambda s: run(sanitize, "maps", str(rmap_test.OUT), "1", str(s)), seeds)))
    wrong, steps = [], 0
    for seed in seeds:
        steps += len(theirs[seed])
        for a, b in zip_longest(ours[seed], theirs[seed], fillvalue=""):
            if a != b:
                parts = [x.split(":")[0] for x, y in zip_longest(a.split(), b.split(), fillvalue="") if x != y]
                wrong.append(f"{' '.join((b or a).split()[:3])}: {', '.join(parts)}")
                break
    assert not wrong, f"{len(wrong)} of {len(seeds)} seeds differ, first at " + "; ".join(wrong[:12])
    return f"{len(seeds) * 3} random maps are the same after each of {steps} steps"


def test_installer(sanitize: bool) -> str:
    """GOG's installer, if it's there, unpacked as the port does, against game.sha1."""
    installers = sorted(((ROOT / "orig").resolve().parent / "empire_earth_gold_edition").glob("setup_empire_earth_gold_2.0.0.3466*.exe"))
    if not installers:
        return "no installer in empire_earth_gold_edition/, nothing compared"
    sums = [line.split(maxsplit=1) for line in (ROOT / "game.sha1").read_text().splitlines() if line and not line.startswith("#")]
    for folder_name, part in (("Empire Earth", "ee/"), ("Empire Earth - The Art of Conquest", "aoc/")):
        with tempfile.TemporaryDirectory(dir=BUILD) as at:
            run(sanitize, "unpack", str(installers[0]), folder_name, at)
            for wanted, name in sums:
                name = name.strip().lstrip("*").removeprefix("./")
                if name.startswith(part) and hashlib.sha1((Path(at) / name[len(part):]).read_bytes()).hexdigest() != wanted:
                    raise AssertionError(f"{name} isn't as game.sha1 has it")
    return f"{len(sums)} files of the installer, as game.sha1 has them"


TESTS: dict[str, Callable[[bool], str]] = {name[5:]: f for name, f in list(globals().items()) if name.startswith("test_")}


def test(sanitize: bool, names: list[str]) -> int:
    if unknown := set(names) - TESTS.keys():
        raise SystemExit(f"port: no test {', '.join(sorted(unknown))}: there are {', '.join(TESTS)}")
    good = True

    def one(name: str) -> tuple[bool, str]:
        try:
            return True, TESTS[name](sanitize)
        except (AssertionError, subprocess.TimeoutExpired) as e:
            return False, str(e)

    wanted = names or list(TESTS)
    with ThreadPoolExecutor(4) as pool:
        for name, (passed, said) in zip(wanted, pool.map(one, wanted)):
            print(f"porttest: {name}: {'' if passed else 'FAILS: '}{said}")
            good = good and passed
    return 0 if good else 1


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("what", choices=["build", "test"])
    ap.add_argument("names", nargs="*")
    ap.add_argument("--sanitize", action="store_true")
    ap.add_argument("--threads", action="store_true")
    ap.add_argument("--windows", action="store_true")
    ap.add_argument("--web", action="store_true")
    args = ap.parse_args()
    if args.what == "build":
        build(args.sanitize, args.names, args.threads, "windows" if args.windows else "web" if args.web else "")
        return 0
    return test(args.sanitize, args.names)


if __name__ == "__main__":
    sys.exit(main())
