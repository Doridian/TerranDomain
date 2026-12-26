#!/bin/sh
# Run VC6's cl (or `vc6.sh link ...`, `vc6.sh lib ...`) under Wine, in its
# own prefix, headless.
#
#   tools/vc6.sh /c /O2 /Fofoo.obj foo.cpp     # cl
#   tools/vc6.sh link ...                      # another tool from vc98/bin
#   tools/vc6.sh -version                      # cl's banner and the files' versions
#   tools/vc6.sh -start                        # only sees to it that the prefix's Wine runs
#
# $VC6_DIR (default ~/.local/share/terrandomain/vc6), from tools/get_vc6.sh.
# The Wine prefix is $VC6_DIR/prefix, made on first use.
set -eu

dir=${VC6_DIR:-${XDG_DATA_HOME:-$HOME/.local/share}/terrandomain/vc6}
vc=$dir/vc98
[ -f "$vc/bin/cl.exe" ] || { echo "vc6: no $vc/bin/cl.exe: run tools/get_vc6.sh with your Visual Studio 6 disc" >&2; exit 1; }

# No desktop and no devices: a compiler needs neither. Wine opens every serial port as it
# starts its devices, and closing one can take Linux half a minute
export WINEPREFIX="$dir/prefix" WINEDEBUG=-all WINEDLLOVERRIDES="mscoree,mshtml,winedevice.exe,explorer.exe="
export DISPLAY= WAYLAND_DISPLAY=
if [ ! -f "$WINEPREFIX/system.reg" ]; then
	# a 32-bit prefix where Wine can make one; WoW64 builds (Wine 9 on)
	# refuse win32 and run 32-bit programs in their default prefix
	if ! WINEARCH=win32 wineboot -i >/dev/null 2>&1 || [ ! -f "$WINEPREFIX/system.reg" ]; then
		rm -rf "$WINEPREFIX"
		wineboot -i >/dev/null 2>&1 || true
	fi
fi

# Wine stays for two minutes after the last program, so that the next one starts at once.
# Its services start here, with no output of their own: they'd keep the compiler's open, and
# whoever reads that would wait for them. (It fails if there's a server already.)
(
	! command -v flock >/dev/null || flock 9        # one of several that start at the same time
	if wineserver -p120 </dev/null >/dev/null 2>&1 9>&-; then
		wine "$vc/bin/cl.exe" </dev/null >/dev/null 2>&1 9>&- || true
	fi
) 9>"$dir/start.lock"
# Z: is / unless somebody changed the prefix; asking Wine takes longer than compiling
if [ "$(readlink "$WINEPREFIX/dosdevices/z:")" = / ]; then
	winpath() { printf 'Z:%s' "$1" | tr / '\\'; }
else
	winpath() { winepath -w "$1" 2>/dev/null; }
fi
export INCLUDE="$(winpath "$vc/include");$(winpath "$vc/atl/include");$(winpath "$vc/mfc/include")"
export LIB="$(winpath "$vc/lib");$(winpath "$vc/mfc/lib")"
export WINEPATH="$(winpath "$vc/bin")"

[ "${1:-}" != "-start" ] || exit 0
if [ "${1:-}" = "-version" ]; then
	wine "$vc/bin/cl.exe" 2>&1 | tr -d '\r' | head -n 2
	exit 0
fi
case "${1:-}" in
	link|lib|dumpbin|editbin|nmake|ml|rc|cvtres)
		tool=$1; shift
		exec wine "$vc/bin/$tool.exe" "$@" ;;
esac
exec wine "$vc/bin/cl.exe" "$@"
