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
    in
    {
      devShells.x86_64-linux.default = (pkgs.mkShell.override { stdenv = llvm.stdenv; }) {
        packages = [ pkgs.cmake pkgs.ninja pkgs.pkg-config ];
        buildInputs = [ pkgs.ffmpeg-headless pkgs.freetype pkgs.libGL pkgs.libjpeg_turbo pkgs.mpg123 pkgs.sdl3 ];
        # The flags are port/flags.txt's, with none of Nix's own
        hardeningDisable = [ "all" ];
      };
    };
}
