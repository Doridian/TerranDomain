# What the native port is built with (docs/PORT.md, "Building it"), for Nix: `nix develop`, then make as
# anywhere else. `make port` enters it by itself where the libraries aren't installed.
{
  description = "TerranDomain's build environment";

  # Unstable, for its glibc: the program loads the system's graphics drivers, which on NixOS need one at
  # least as new as the system's
  inputs.nixpkgs.url = "github:NixOS/nixpkgs/nixos-unstable";

  outputs = { nixpkgs, ... }:
    let
      pkgs = nixpkgs.legacyPackages.x86_64-linux;
      llvm = pkgs.llvmPackages_latest;
      windows = pkgs.pkgsCross.mingw-ucrt-x86_64;
      # Windows has OpenGL itself: nixpkgs looks for a library, and leaves it out
      sdl = windows.sdl3.overrideAttrs (old: {
        cmakeFlags = old.cmakeFlags ++ [ "-DSDL_OPENGL=ON" "-DSDL_OPENGLES=ON" ];
      });
      # OpenGL ES' headers, which MinGW hasn't
      gles = pkgs.runCommand "gles-headers" { } ''
        mkdir $out
        cp -r ${pkgs.libGL.dev}/include/{GLES3,KHR} $out
      '';
      # only what plays the game's films; nixpkgs' whole one isn't built for Windows
      films = windows.stdenv.mkDerivation {
        pname = "ffmpeg-bink";
        inherit (pkgs.ffmpeg-headless) version src;
        nativeBuildInputs = [ pkgs.nasm pkgs.perl pkgs.pkg-config ];
        depsBuildBuild = [ pkgs.stdenv.cc ];
        configurePlatforms = [ ];
        configureFlags = [
          "--enable-cross-compile" "--arch=x86_64" "--target-os=mingw32" "--cross-prefix=x86_64-w64-mingw32-"
          "--pkg-config=pkg-config" "--host-cc=cc" "--enable-shared" "--disable-static"
        ] ++ onlyBink;
        enableParallelBuilding = true;
      };
      # A library for the browser, with the threads and exceptions of port/CMakeLists.txt
      webFlags = "-pthread -fwasm-exceptions -sSUPPORT_LONGJMP=wasm";
      webBuilt = package: build: pkgs.stdenvNoCC.mkDerivation {
        pname = "${package.pname}-web";
        inherit (package) version src;
        nativeBuildInputs = [ pkgs.cmake pkgs.emscripten pkgs.ninja pkgs.perl pkgs.pkg-config pkgs.stdenv.cc ];
        dontConfigure = true;
        dontStrip = true;
        dontFixup = true;
        buildPhase = ''
          export HOME=$TMPDIR EM_CACHE=$TMPDIR/cache
          cp -r ${pkgs.emscripten}/share/emscripten/cache $EM_CACHE
          chmod -R u+w $EM_CACHE
          ${build}
        '';
        dontInstall = true;
      };
      # by its cmake files, which are in a folder of it
      web = package: folder: flags: webBuilt package ''
        emcmake cmake -S ${folder} -B web -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=$out -DCMAKE_INSTALL_LIBDIR=lib \
          -DBUILD_SHARED_LIBS=OFF -DCMAKE_C_FLAGS="${webFlags}" ${flags}
        ninja -C web -j $NIX_BUILD_CORES install
      '';
      # what the films need of FFmpeg, and no more
      onlyBink = [
        "--disable-programs" "--disable-doc" "--disable-everything" "--disable-autodetect" "--disable-avdevice"
        "--disable-avfilter" "--disable-network" "--enable-demuxer=bink"
        "--enable-decoder=bink,binkaudio_dct,binkaudio_rdft" "--enable-protocol=file"
      ];
      webFonts = pkgs.runCommand "web-fonts" { } ''
        mkdir $out
        cp ${pkgs.liberation_ttf}/share/fonts/truetype/Liberation{Sans,Serif}-*.ttf $out
        cp ${pkgs.dejavu_fonts}/share/fonts/truetype/DejaVuSans{,Condensed}{,-Bold,-Oblique,-BoldOblique}.ttf $out
      '';
      # The licenses of all that is within the page's program, in one file to go beside it
      webLicenses = pkgs.runCommand "web-licenses" { } (''
        add() { for file in "''${@:2}"; do printf '\n\n======== %s: %s\n\n' "$1" "$(basename "$file")"; cat "$file"; done >> $out; }
        echo "TerranDomain is made with these. Its own license is the GNU AGPL, version 3 or later." > $out
      '' + pkgs.lib.concatMapStrings ({ package, files }: ''
        mkdir ${package.pname}
        (cd ${package.pname}; unpackFile ${package.src})
        chmod -R u+w ${package.pname}
        add "${package.pname} ${package.version}" ${pkgs.lib.concatMapStringsSep " " (file: "${package.pname}/*/${file}") files}
        rm -r ${package.pname}
      '') [
        { package = pkgs.sdl3; files = [ "LICENSE.txt" ]; }
        { package = pkgs.freetype; files = [ "LICENSE.TXT" "docs/FTL.TXT" ]; }
        { package = pkgs.libjpeg_turbo; files = [ "LICENSE.md" "README.ijg" ]; }
        { package = pkgs.mpg123; files = [ "COPYING" ]; }
        { package = pkgs.ffmpeg-headless; files = [ "LICENSE.md" "COPYING.LGPLv2.1" ]; }
        { package = pkgs.dejavu_fonts.full-ttf; files = [ "LICENSE" ]; }
        { package = pkgs.liberation_ttf; files = [ "LICENSE" ]; }
      ] + ''
        cd ${pkgs.emscripten}/share/emscripten
        add "Emscripten" LICENSE
        add "Emscripten's C library, musl" system/lib/libc/musl/COPYRIGHT
        add "Emscripten's C++ library and runtime, LLVM's" system/lib/libcxx/LICENSE.TXT
      '');
    in
    {
      devShells.x86_64-linux.default = (pkgs.mkShell.override { stdenv = llvm.stdenv; }) {
        packages = [ pkgs.cmake pkgs.ninja pkgs.pkg-config ];
        buildInputs = [ pkgs.ffmpeg-headless pkgs.freetype pkgs.libGL pkgs.libjpeg_turbo pkgs.mpg123 pkgs.sdl3 ];
        # The flags are port/flags.txt's, with none of Nix's own
        hardeningDisable = [ "all" ];
      };
      # The same for Windows, on Linux (tools/port.py build --windows): clang with MinGW's libraries
      devShells.x86_64-linux.windows = (windows.mkShell.override { stdenv = windows.llvmPackages_latest.stdenv; }) {
        # Wine, as those that distributions have often run 32-bit programs only
        nativeBuildInputs = [ pkgs.cmake pkgs.ninja pkgs.pkg-config pkgs.wine64Packages.base ];
        buildInputs = [ films windows.freetype windows.libjpeg_turbo windows.mpg123 sdl windows.windows.mcfgthreads ];
        hardeningDisable = [ "all" ];
        # mcfgthread's headers include themselves by __FILE__, which Nix has the compiler change,
        # and clang writes with Windows' backslashes
        shellHook = ''
          export NIX_CFLAGS_COMPILE=$(printf '%s' "$NIX_CFLAGS_COMPILE" | sed 's/-fmacro-prefix-map=[^ ]*//g')" -fno-file-reproducible -isystem ${gles}"
          # gcc's C++ library, which clang's wrapper doesn't look for
          export NIX_LDFLAGS="$NIX_LDFLAGS -L${windows.stdenv.cc.cc}/x86_64-w64-mingw32/lib"
        '';
      };
      # The same for browsers (tools/port.py build --web): WebAssembly, by Emscripten
      devShells.x86_64-linux.web = pkgs.mkShellNoCC {
        packages = [ pkgs.cmake pkgs.emscripten pkgs.ninja pkgs.nodejs pkgs.pkg-config ];
        TD_WEB = pkgs.lib.concatStringsSep ";" [
          (web pkgs.freetype "." "-DFT_DISABLE_BZIP2=ON -DFT_DISABLE_BROTLI=ON -DFT_DISABLE_HARFBUZZ=ON -DFT_DISABLE_PNG=ON -DFT_DISABLE_ZLIB=ON")
          (web pkgs.libjpeg_turbo "." "-DENABLE_SHARED=OFF -DWITH_SIMD=OFF -DWITH_TURBOJPEG=OFF")
          (web pkgs.mpg123 "ports/cmake" "-DBUILD_PROGRAMS=OFF -DBUILD_LIBOUT123=OFF")
          # without SDL_PTHREADS its locks do nothing, and events from the page's thread are lost
          (web pkgs.sdl3 "." "-DSDL_PTHREADS=ON -DSDL_SHARED=OFF -DSDL_STATIC=ON -DSDL_TESTS=OFF")
          (webBuilt pkgs.ffmpeg-headless ''
            emconfigure ./configure --prefix=$out --cc=emcc --cxx=em++ --ar=emar --ranlib=emranlib --nm=emnm --host-cc=cc \
              --enable-cross-compile --target-os=none --arch=x86_32 --disable-asm --disable-x86asm --disable-stripping \
              --enable-pthreads --extra-cflags="${webFlags}" --extra-ldflags="${webFlags}" ${pkgs.lib.concatStringsSep " " onlyBink}
            emmake make -j $NIX_BUILD_CORES install
          '')
        ];
        TD_WEB_FONTS = webFonts;
        TD_WEB_LICENSES = webLicenses;
        EM_CACHE_OF = "${pkgs.emscripten}/share/emscripten/cache";
      };
    };
}
