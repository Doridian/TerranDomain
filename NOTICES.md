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
