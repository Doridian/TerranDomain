# Notices

This project's own code is licensed under the GNU Affero General Public
License, version 3 or later: see [LICENSE](LICENSE).

Nothing of the game's code or data is in the repository or in a built port:
the player gives the port their own install (docs/LAYOUT.md). The compiler,
the runtimes, Miles and Bink stay on the player's or developer's machine.

Third-party code gets an entry here, with where it is and on what terms,
when it comes in.

| Component | Where it is | Terms |
| --- | --- | --- |
| SDL 3 | not here: the port is linked with the system's or `flake.nix`'s | zlib license |
| FreeType | the same | FreeType License (or GPL 2) |
| FFmpeg (its libraries, for the films) | the same | LGPL 2.1; some builds are GPL |
| mpg123 (the library) | the same | LGPL 2.1 |
| mcfgthread, and gcc's libstdc++ and libgcc (Windows only) | within the programs, from `flake.nix` | LGPL 3 or GPL 3, with the GCC Runtime Library Exception |
| libpng, zlib, bzip2, Brotli (Windows only) | DLLs beside the programs, from `flake.nix`; FreeType needs them | libpng, zlib, bzip2 (BSD-like) and MIT licenses |
| libjpeg-turbo | the same | IJG and BSD 3-clause licenses |
| Emscripten's runtime, musl, LLVM's libc++, libc++abi, libunwind and compiler-rt (the page only) | within the page's program, from `flake.nix` | MIT and University of Illinois licenses; MIT; Apache 2.0 with LLVM's exceptions |
| Liberation Sans and Serif, DejaVu Sans (the page only) | `terrandomain.data` beside the page, from `flake.nix` | SIL Open Font License 1.1; Bitstream Vera's license |
| TypeScript and Node's types | not here: `npm ci` fetches them to check and compile `port/web/` and `tools/*.mts`; nothing of them is in the page | Apache 2.0; MIT |
| LLVM's libc++, libunwind and compiler-rt, and MinGW-w64's runtime (the packages for Windows) | within the program and DLLs beside it, from llvm-mingw | Apache 2.0 with LLVM's exceptions; Zope Public License 2.1 and others |
| LZMA SDK 26.07: the decoders of LZMA and LZMA2, by Igor Pavlov | `port/installer/lzma/`, unchanged | public domain |
| innoextract, by Daniel Scharrer: what is known of Inno Setup's format | `port/installer/Installer.cpp` is written after it; none of its code is here | zlib license |
| Liberation Sans, Serif and Mono, DejaVu Sans (the packages for Linux and macOS) | files in the package | SIL Open Font License 1.1; Bitstream Vera's license |
| Khronos' headers of OpenGL ES 3 | not here: `tools/package.py` fetches them | MIT |

The packages (`tools/package.py`) have SDL 3, FreeType, FFmpeg (Bink alone), mpg123 and libjpeg-turbo in them, with their licenses in
`licenses.txt`. The page has SDL 3, FreeType, FFmpeg (Bink alone), mpg123 and libjpeg-turbo within its program. `flake.nix` puts the licenses of
all of it into `licenses.txt` beside the page.
