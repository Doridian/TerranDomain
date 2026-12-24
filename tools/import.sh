#!/bin/sh
# The player's own Empire Earth Gold Edition into orig/ (ignored by git),
# every file checked against game.sha1: orig/ee is Empire Earth, orig/aoc
# The Art of Conquest.
#
#   tools/import.sh                  # the GOG installer in empire_earth_gold_edition/
#   tools/import.sh SETUP.exe        # another copy of it (needs innoextract)
#   tools/import.sh /path/to/dir     # an install: the directory with "Empire Earth/" in it
#
# Nothing copied here may ever be committed: tools/guard.py refuses it.
set -eu

root=$(cd "$(dirname "$0")/.." && pwd)
dest="$root/orig"
src=${1:-}
if [ -z "$src" ]; then
	src=$(ls "$root"/empire_earth_gold_edition/setup_empire_earth_gold_2.0.0.3466*.exe 2>/dev/null | head -n 1)
	[ -n "$src" ] || { echo "import: no installer in empire_earth_gold_edition/: pass its path, or an install's" >&2; exit 1; }
fi

tmp=
trap '[ -z "$tmp" ] || rm -rf "$tmp"' EXIT
if [ -f "$src" ]; then
	tmp=$(mktemp -d "$root/build-import.XXXXXX")
	if command -v innoextract >/dev/null; then set -- innoextract
	elif command -v nix >/dev/null; then set -- nix shell nixpkgs#innoextract -c innoextract
	else echo "import: innoextract is needed to unpack the installer" >&2; exit 1; fi
	echo "import: unpacking $src"
	"$@" -s --gog -d "$tmp" "$src"
	src=$tmp
fi
[ -f "$src/Empire Earth/Empire Earth.exe" ] || { echo "import: no 'Empire Earth/Empire Earth.exe' in $src" >&2; exit 1; }

mkdir -p "$dest"
for p in "ee:Empire Earth" "aoc:Empire Earth - The Art of Conquest"; do
	rm -rf "$dest/${p%%:*}"
	cp -r "$src/${p#*:}" "$dest/${p%%:*}"
done
cd "$dest"
if grep -v '^#' "$root/game.sha1" | sha1sum -c --quiet; then
	echo "import: all $(grep -vc '^#' "$root/game.sha1") files match game.sha1"
	touch "$dest/.ok"
else
	echo "import: files differ from game.sha1 (another version, or a damaged install)" >&2
	exit 1
fi
