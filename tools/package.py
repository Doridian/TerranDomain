#!/usr/bin/env python3
"""The packages for players (docs/PORT.md, "Packages"): the port with its libraries, from pinned sources.

  tools/package.py linux|windows|macos [--release TAG] [--out DIR]

  linux     an AppImage for this computer's processor. It needs the C library of the system it is made on, or a
            newer one: CI makes it on the oldest Ubuntu that is supported
  windows   a zip with the program and its DLLs, made on Linux by llvm-mingw
  macos     an app in a dmg, made on a Mac

Everything is made in build/package/PLATFORM/ and goes to build/package/ (or DIR). The libraries are only made again
when SOURCES or this platform's options change. Needs cmake, ninja, pkg-config, and clang but for Windows; nasm makes JPEGs
faster. TD_JOBS: how many compilers at a time (all processors).
"""
from __future__ import annotations

import argparse
import hashlib
import os
import platform
import shutil
import subprocess
import sys
import tarfile
import urllib.request
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
PACKAGE = ROOT / "build" / "package"
RES = ROOT / "port" / "res"
JOBS = os.environ.get("TD_JOBS") or str(os.cpu_count() or 4)

GITHUB = "https://github.com"
OPENGL = "https://raw.githubusercontent.com/KhronosGroup/OpenGL-Registry/6af574a14089ccfee87efe230ebcdd8742859813/api/GLES3"
EGL = "https://raw.githubusercontent.com/KhronosGroup/EGL-Registry/aa39a34729e6d20b0b982e279c351976a5c91075/api/KHR"
# The libraries' versions are flake.nix's, with which the tests are run
SOURCES = {
    "sdl": (f"{GITHUB}/libsdl-org/SDL/releases/download/release-3.4.22/SDL3-3.4.22.tar.gz",
            "60311d7eb782ba4db8dcf29c01c25e04071973a464a31dd96016dcdbe3ec9427"),
    "freetype": ("https://download.savannah.gnu.org/releases/freetype/freetype-2.15.0.tar.xz",
                 "93cd47eb719c325107f2d3cf087d06299e944c3b48a40b55537302304dea1dd5"),
    "jpeg": (f"{GITHUB}/libjpeg-turbo/libjpeg-turbo/releases/download/3.2.1/libjpeg-turbo-3.2.1.tar.gz",
             "c27ad72a68da151177929aa969ae773a2da5ac2af9ce946079314fdac8cece7f"),
    "mpg123": ("https://www.mpg123.de/download/mpg123-1.33.7.tar.bz2",
               "31d0e35a4ca567ec9b5ebda6c3062bb4435d6d3eacd6ef0d95cadd7854dc03ee"),
    "ffmpeg": ("https://ffmpeg.org/releases/ffmpeg-9.1.tar.xz",
               "1a4d394ae63d190a526cd052eb4415c156b5c5e2df37efab41a7de0b8fde2433"),
    "liberation": (f"{GITHUB}/liberationfonts/liberation-fonts/files/7261482/liberation-fonts-ttf-2.1.5.tar.gz",
                   "7191c669bf38899f73a2094ed00f7b800553364f90e2637010a69c0e268f25d0"),
    "dejavu": (f"{GITHUB}/dejavu-fonts/dejavu-fonts/releases/download/version_2_37/dejavu-fonts-ttf-2.37.tar.bz2",
               "fa9ca4d13871dd122f61258a80d01751d603b4d3ee14095d65453b4e846e17d7"),
    "gl3.h": (f"{OPENGL}/gl3.h", "a0e4880142bd059bd4d7446f257920b5020b8bbb0a86eb0149cbd1ea2fcf8cb0"),
    "gl3platform.h": (f"{OPENGL}/gl3platform.h", "a9e060dae5a2b11c5a889b679692b7089a10a7e03ebfbb6cf28217f6e322fb08"),
    "khrplatform.h": (f"{EGL}/khrplatform.h", "7b1e01aaa7ad8f6fc34b5c7bdf79ebf5189bb09e2c4d2e79fc5d350623d11e83"),
    "mingw": (f"{GITHUB}/mstorsjo/llvm-mingw/releases/download/20261202/llvm-mingw-20261202-ucrt-ubuntu-22.04-x86_64.tar.xz",
              "a6e2251b0e80035795726afe6b8f5be7c095826ff28434188ce18c4b82f0802b"),
    "linuxdeploy-x86_64": (f"{GITHUB}/linuxdeploy/linuxdeploy/releases/download/1-alpha-20251107-1/linuxdeploy-x86_64.AppImage",
                           "c20cd71e3a4e3b80c3483cef793cda3f4e990aca14014d23c544ca3ce1270b4d"),
    "linuxdeploy-aarch64": (f"{GITHUB}/linuxdeploy/linuxdeploy/releases/download/1-alpha-20251107-1/linuxdeploy-aarch64.AppImage",
                            "620095110d693282b8ebeb244a95b5e911cf8f65f76c88b4b47d16ae6346fcff"),
}
LICENSES = {"sdl": ["LICENSE.txt"], "freetype": ["LICENSE.TXT", "docs/FTL.TXT"], "jpeg": ["LICENSE.md", "README.ijg"],
            "mpg123": ["COPYING"], "ffmpeg": ["LICENSE.md", "COPYING.LGPLv2.1"], "liberation": ["LICENSE"], "dejavu": ["LICENSE"]}
# as flake.nix's: what the films need, and no more
ONLY_BINK = ["--disable-programs", "--disable-doc", "--disable-everything", "--disable-autodetect", "--disable-avdevice", "--disable-avfilter",
             "--disable-network", "--enable-demuxer=bink", "--enable-decoder=bink,binkaudio_dct,binkaudio_rdft", "--enable-protocol=file"]
FONTS = {"liberation": ["LiberationSans-*.ttf", "LiberationSerif-*.ttf", "LiberationMono-*.ttf"],
         "dejavu": ["ttf/DejaVuSans.ttf", "ttf/DejaVuSans-Bold.ttf", "ttf/DejaVuSans-Oblique.ttf", "ttf/DejaVuSans-BoldOblique.ttf",
                    "ttf/DejaVuSansCondensed.ttf", "ttf/DejaVuSansCondensed-Bold.ttf", "ttf/DejaVuSansCondensed-Oblique.ttf",
                    "ttf/DejaVuSansCondensed-BoldOblique.ttf"]}
MACOS = "11.0"                  # the oldest it's made for, as Info.plist says


def run(command: list[str | Path], at: Path = ROOT, **more: str) -> None:
    done = subprocess.run([str(part) for part in command], cwd=at, env={**os.environ, **more}, capture_output=True, text=True)
    if done.returncode:
        raise SystemExit(f"package: {' '.join(map(str, command))}:\n{done.stdout[-6000:]}{done.stderr[-4000:]}")


def fetch(name: str) -> Path:
    """One of SOURCES, as it is, if its hash is right."""
    url, wanted = SOURCES[name]
    path = PACKAGE / "sources" / url.rsplit("/", 1)[1]
    if not path.exists():
        path.parent.mkdir(parents=True, exist_ok=True)
        part = path.with_name(path.name + ".part")
        with urllib.request.urlopen(url, timeout=120) as answer, part.open("wb") as file:
            shutil.copyfileobj(answer, file)
        part.replace(path)
    if hashlib.sha256(path.read_bytes()).hexdigest() != wanted:
        raise SystemExit(f"package: {path} isn't what SOURCES says: delete it, or look what has changed")
    return path


def unpack(name: str, work: Path) -> Path:
    """The folder that one of the archives has in it."""
    at = work / "sources" / name
    if not at.exists():
        part = at.with_name(name + ".part")
        shutil.rmtree(part, ignore_errors=True)
        part.mkdir(parents=True)
        with tarfile.open(fetch(name)) as archive:
            archive.extractall(part, filter="tar")
        part.replace(at)
    return next(p for p in at.iterdir() if p.is_dir())


class Target:
    def __init__(self, name: str) -> None:
        self.name = name
        self.work = PACKAGE / name
        self.libraries = self.work / "libraries"
        self.cc, self.cxx, self.strip = os.environ.get("CC", "clang"), os.environ.get("CXX", "clang++"), "strip"
        self.cmake: list[str] = []
        self.ffmpeg: list[str] = []
        self.shared = name == "windows"                 # port/CMakeLists.txt says why
        if name == "windows":
            prefix = unpack("mingw", self.work) / "bin" / "x86_64-w64-mingw32-"
            self.cc, self.cxx, self.strip = f"{prefix}clang", f"{prefix}clang++", f"{prefix}strip"
            self.cmake = ["-DCMAKE_SYSTEM_NAME=Windows", "-DCMAKE_SYSTEM_PROCESSOR=AMD64", f"-DCMAKE_RC_COMPILER={prefix}windres",
                          f"-DCMAKE_FIND_ROOT_PATH={self.libraries}", "-DCMAKE_FIND_ROOT_PATH_MODE_LIBRARY=ONLY",
                          "-DCMAKE_FIND_ROOT_PATH_MODE_INCLUDE=ONLY"]
            self.ffmpeg = ["--enable-cross-compile", "--arch=x86_64", "--target-os=mingw32", f"--cross-prefix={prefix}", "--host-cc=cc"]
        elif name == "macos":
            self.cmake = [f"-DCMAKE_OSX_DEPLOYMENT_TARGET={MACOS}"]
            self.ffmpeg = [f"--extra-cflags=-mmacosx-version-min={MACOS}", f"--extra-ldflags=-mmacosx-version-min={MACOS}"]

    def build(self, source: Path, at: Path, *options: str) -> None:
        run(["cmake", "-S", source, "-B", at, "-G", "Ninja", f"-DCMAKE_C_COMPILER={self.cc}", f"-DCMAKE_CXX_COMPILER={self.cxx}",
             f"-DCMAKE_PREFIX_PATH={self.libraries}", *self.cmake, *options], PKG_CONFIG_LIBDIR=str(self.libraries / "lib" / "pkgconfig"))
        run(["ninja", "-C", at, "-j", JOBS, "-k", "0", *(["terrandomain", "packets"] if source.name == "port" else ["install"])])

    def make_libraries(self) -> None:
        made = self.libraries / "made.txt"
        wanted = hashlib.sha256(repr((SOURCES, self.shared, ONLY_BINK, MACOS, self.cmake, self.ffmpeg, self.cc)).encode()).hexdigest()
        if made.exists() and made.read_text() == wanted:
            return
        shutil.rmtree(self.libraries, ignore_errors=True)
        shutil.rmtree(self.work / "make", ignore_errors=True)
        shutil.rmtree(self.work / "port", ignore_errors=True)        # CMake keeps where it found them
        static, shared = ("OFF", "ON") if self.shared else ("ON", "OFF")
        options = ["-DCMAKE_BUILD_TYPE=Release", f"-DBUILD_SHARED_LIBS={shared}", f"-DCMAKE_INSTALL_PREFIX={self.libraries}", "-DCMAKE_INSTALL_LIBDIR=lib"]
        # mpg123 asks the processor for what ARM doesn't tell, and then takes decoders that don't go together
        lists = unpack("mpg123", self.work) / "ports/cmake/src/CMakeLists.txt"
        lists.write_text(lists.read_text().replace("(ARCH_IS_ARM64 AND APPLE)", "ARCH_IS_ARM64"))
        for name, folder, more in (
                ("sdl", ".", [f"-DSDL_SHARED={shared}", f"-DSDL_STATIC={static}", "-DSDL_TESTS=OFF"]),
                ("freetype", ".", [f"-DFT_DISABLE_{other}=ON" for other in ("BZIP2", "BROTLI", "HARFBUZZ", "HVF", "PNG", "ZLIB")]),
                ("jpeg", ".", [f"-DENABLE_SHARED={shared}", f"-DENABLE_STATIC={static}", "-DWITH_TURBOJPEG=OFF"]),
                ("mpg123", "ports/cmake", ["-DBUILD_PROGRAMS=OFF", "-DBUILD_LIBOUT123=OFF"])):
            self.build(unpack(name, self.work) / folder, self.work / "make" / name, *options, *more)
        at = self.work / "make" / "ffmpeg"
        at.mkdir(parents=True)
        run([unpack("ffmpeg", self.work) / "configure", f"--prefix={self.libraries}", f"--cc={self.cc}", *(["--enable-shared", "--disable-static"] if self.shared else ["--enable-static", "--disable-shared"]),
             "--enable-pic", "--disable-x86asm", "--pkg-config=pkg-config", *self.ffmpeg, *ONLY_BINK], at)
        run(["make", "-j", JOBS, "install"], at)
        for name, folder in (("gl3.h", "GLES3"), ("gl3platform.h", "GLES3"), ("khrplatform.h", "KHR")):
            (self.libraries / "include" / folder).mkdir(exist_ok=True)
            shutil.copyfile(fetch(name), self.libraries / "include" / folder / name)
        made.write_text(wanted)

    def make_program(self, release: str) -> Path:
        at = self.work / "port"
        self.build(ROOT / "port", at, *([] if self.shared else ["-DPKG_CONFIG_ARGN=--static"]), f"-DTD_RELEASE={release}",
                   f"-DCMAKE_C_FLAGS=-isystem {self.libraries / 'include'}", f"-DCMAKE_CXX_FLAGS=-isystem {self.libraries / 'include'}")
        commands = (at / "compile_commands.json").read_text() if (at / "compile_commands.json").exists() else (at / "build.ninja").read_text()
        for needed, why in (("TD_HAS_PICTURE", "SDL"), ("TD_HAS_FILM", "FFmpeg"), ("-fno-strict-bool=nonzero", "a recent clang")):
            if needed not in commands:
                raise SystemExit(f"package: made without {why}")
        end = ".exe" if self.name == "windows" else ""
        program = self.work / f"terrandomain{end}"
        shutil.copy2(at / f"terrandomain{end}", program)
        run([self.strip, *(["-x"] if self.name == "macos" else []), program])
        return program

    def add_papers(self, folder: Path) -> None:
        """What goes with the program: our license, the libraries', and how to start it."""
        folder.mkdir(parents=True, exist_ok=True)
        for file in (ROOT / "LICENSE", ROOT / "NOTICES.md", RES / "README.txt"):
            shutil.copy(file, folder)
        parts = ["TerranDomain is made with these. Its own license is the GNU AGPL, version 3 or later.\n"]
        texts = [(name, unpack(name, self.work) / file) for name, files in LICENSES.items() for file in files]
        if self.name == "windows":
            texts.append(("LLVM's and MinGW's libraries", unpack("mingw", self.work) / "LICENSE.TXT"))
        for name, file in texts:
            parts.append(f"\n\n======== {name}: {file.name}\n\n{file.read_text(encoding='utf-8', errors='replace')}")
        (folder / "licenses.txt").write_text("".join(parts), encoding="utf-8")

    def add_fonts(self, folder: Path) -> None:
        folder.mkdir(parents=True, exist_ok=True)
        for name, patterns in FONTS.items():
            for pattern in patterns:
                files = sorted(unpack(name, self.work).glob(pattern))
                if not files:
                    raise SystemExit(f"package: {name} has no {pattern}")
                for file in files:
                    shutil.copy(file, folder)


def says_version(command: list[str | Path], release: str) -> None:
    done = subprocess.run([str(part) for part in command] + ["--version"], capture_output=True, text=True, timeout=120,
                          env={**os.environ, "APPIMAGE_EXTRACT_AND_RUN": "1"})
    if f"TerranDomain {release}" not in done.stdout:
        raise SystemExit(f"package: {command[0]} doesn't start: {done.returncode}\n{done.stdout}{done.stderr}")


def package_linux(target: Target, program: Path, out: Path, release: str) -> Path:
    arch = platform.machine()
    package = out / f"terrandomain-linux-{arch}.AppImage"
    appdir = target.work / "AppDir"
    shutil.rmtree(appdir, ignore_errors=True)
    target.add_papers(appdir / "usr/share/doc/terrandomain")
    target.add_fonts(appdir / "usr/share/terrandomain/fonts")
    linuxdeploy = target.work / "linuxdeploy"
    # without the mark of an AppImage, as some systems start those in a way that a container can't
    tool = fetch(f"linuxdeploy-{arch}").read_bytes()
    linuxdeploy.write_bytes(tool[:8] + bytes(3) + tool[11:])
    linuxdeploy.chmod(0o755)
    package.unlink(missing_ok=True)
    run([linuxdeploy, "--appdir", appdir, "-e", program, "-d", RES / "terrandomain.desktop", "-i", RES / "terrandomain.png", "--output", "appimage"],
        target.work, APPIMAGE_EXTRACT_AND_RUN="1", LDAI_OUTPUT=str(package), ARCH=arch)
    libraries = appdir / "usr/lib"
    print("package: libraries beside it:", *sorted(p.name for p in libraries.iterdir()) if libraries.is_dir() else ["none"])
    says_version([appdir / "AppRun"], release)
    return package


def package_windows(target: Target, program: Path, out: Path, release: str) -> Path:
    package = out / "terrandomain-windows-x86_64.zip"
    folder = target.work / "TerranDomain"
    shutil.rmtree(folder, ignore_errors=True)
    target.add_papers(folder)
    shutil.copy(program, folder)
    # the DLLs that it needs and Windows hasn't
    mingw = unpack("mingw", target.work)
    waiting, seen = [program], set()
    while waiting:
        listed = subprocess.run([str(mingw / "bin" / "x86_64-w64-mingw32-objdump"), "-p", str(waiting.pop())], capture_output=True, text=True, check=True)
        for name in {line.split()[-1] for line in listed.stdout.splitlines() if "DLL Name:" in line} - seen:
            seen.add(name)
            for place in (target.libraries / "bin", mingw / "x86_64-w64-mingw32" / "bin"):
                if (place / name).exists():
                    shutil.copy(place / name, folder)
                    run([target.strip, folder / name])
                    waiting.append(place / name)
                    break
    print("package: DLLs beside it:", *sorted(p.name for p in folder.glob("*.dll")))
    with zipfile.ZipFile(package, "w", zipfile.ZIP_DEFLATED) as archive:
        for file in sorted(folder.iterdir()):
            archive.write(file, f"TerranDomain/{file.name}")
    return package                  # CI starts it on Windows


def package_macos(target: Target, program: Path, out: Path, release: str) -> Path:
    package = out / f"terrandomain-macos-{platform.machine()}.dmg"
    image = target.work / "dmg"
    shutil.rmtree(image, ignore_errors=True)
    contents = image / "TerranDomain.app" / "Contents"
    resources = contents / "Resources"
    (contents / "MacOS").mkdir(parents=True)
    shutil.copy2(program, contents / "MacOS")
    target.add_papers(resources)
    target.add_fonts(resources / "fonts")
    version = release[1:] if release.startswith("v") else "0.0.0"
    (contents / "Info.plist").write_text((RES / "Info.plist").read_text().replace("@VERSION@", version))
    icons = target.work / "terrandomain.iconset"
    icons.mkdir(exist_ok=True)
    for size in (16, 32, 128, 256):
        for scale, mark in ((1, ""), (2, "@2x")):
            run(["sips", "-z", str(size * scale), str(size * scale), RES / "terrandomain.png", "--out", icons / f"icon_{size}x{size}{mark}.png"])
    run(["iconutil", "-c", "icns", icons, "-o", resources / "terrandomain.icns"])
    needs = subprocess.run(["otool", "-L", str(contents / "MacOS" / "terrandomain")], capture_output=True, text=True, check=True).stdout
    others = [line for line in needs.splitlines()[1:] if not line.strip().startswith(("/usr/lib/", "/System/"))]
    if others:
        raise SystemExit("package: it needs what a Mac hasn't:\n" + "\n".join(others))
    app = contents.parent
    run(["codesign", "--force", "--deep", "-s", "-", app])
    run(["codesign", "--verify", "--strict", app])
    says_version([contents / "MacOS" / "terrandomain"], release)
    (image / "Applications").symlink_to("/Applications")
    package.unlink(missing_ok=True)
    run(["hdiutil", "create", "-volname", "TerranDomain", "-srcfolder", image, "-ov", "-format", "UDZO", package])
    return package


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("platform", choices=("linux", "windows", "macos"))
    parser.add_argument("--release", default="development", help="the tag, which --version says")
    parser.add_argument("--out", type=Path, default=PACKAGE)
    args = parser.parse_args()
    target = Target(args.platform)
    target.make_libraries()
    program = target.make_program(args.release)
    out = args.out.resolve()
    out.mkdir(parents=True, exist_ok=True)
    make = {"linux": package_linux, "windows": package_windows, "macos": package_macos}[args.platform]
    package = make(target, program, out, args.release)
    print(f"package: {package} ({package.stat().st_size >> 20} MB)")


if __name__ == "__main__":
    sys.exit(main())
