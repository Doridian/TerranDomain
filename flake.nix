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
          "--pkg-config=pkg-config" "--host-cc=cc" "--enable-shared" "--disable-static" "--disable-programs" "--disable-doc"
          "--disable-everything" "--disable-autodetect" "--disable-avdevice" "--disable-avfilter" "--disable-network"
          "--enable-demuxer=bink" "--enable-decoder=bink,binkaudio_dct,binkaudio_rdft" "--enable-protocol=file"
        ];
        enableParallelBuilding = true;
      };
      # A library for the browser, by its cmake files, with the threads and exceptions of port/CMakeLists.txt
      web = package: flags: pkgs.stdenvNoCC.mkDerivation {
        pname = "${package.pname}-web";
        inherit (package) version src;
        nativeBuildInputs = [ pkgs.cmake pkgs.emscripten pkgs.ninja pkgs.pkg-config ];
        dontConfigure = true;
        dontStrip = true;
        dontFixup = true;
        buildPhase = ''
          export HOME=$TMPDIR EM_CACHE=$TMPDIR/cache
          cp -r ${pkgs.emscripten}/share/emscripten/cache $EM_CACHE
          chmod -R u+w $EM_CACHE
          emcmake cmake -S . -B web -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=$out -DCMAKE_INSTALL_LIBDIR=lib \
            -DBUILD_SHARED_LIBS=OFF -DCMAKE_C_FLAGS="-pthread -fwasm-exceptions -sSUPPORT_LONGJMP=wasm" ${flags}
          ninja -C web -j $NIX_BUILD_CORES
        '';
        installPhase = "ninja -C web install";
      };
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
          (web pkgs.freetype "-DFT_DISABLE_BZIP2=ON -DFT_DISABLE_BROTLI=ON -DFT_DISABLE_HARFBUZZ=ON -DFT_DISABLE_PNG=ON -DFT_DISABLE_ZLIB=ON")
          (web pkgs.libjpeg_turbo "-DENABLE_SHARED=OFF -DWITH_SIMD=OFF -DWITH_TURBOJPEG=OFF")
        ];
        EM_CACHE_OF = "${pkgs.emscripten}/share/emscripten/cache";
      };
    };
}
