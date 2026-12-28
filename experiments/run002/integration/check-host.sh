#!/bin/bash
# SPDX-License-Identifier: MIT
# Exercise the exact staged sources, including the user-mode CPU check.
# Kernel interfaces and app_server headers are host fixtures in this run.
set -euo pipefail
player_os=
if (( $# > 1 )); then echo "usage: $0 [PINNED_OS]" >&2; exit 2; fi
if (( $# )); then player_os=$(realpath -e "$1"); fi
cd "$(dirname "$0")"
repo=$(cd ../../.. && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
python3 -B - "$work" <<'PY'
from pathlib import Path
import sys
import stage
stage.copy_sources(Path(sys.argv[1]), stage.sources())
PY
comp="$work/src/add-ons/kernel/generic/n150_components"
drawing="$work/src/servers/app/drawing"
cxx=("${CXX:-g++}" -std=c++17 -O2 -Wall -Wextra -Werror -fsanitize=undefined
	-fno-sanitize-recover=all -I"$comp" -I"$drawing")
# Compile the static archive from its Jam source list. This does not link a
# kernel module. Check the same seventeen object names and symbols as the cross build.
mapfile -t units < <(awk '/^KernelStaticLibrary /{active=1; next}
	active && /;/{exit} active && /\.cpp$/{print $1}' "$comp/Jamfile")
for unit in "${units[@]}"; do
	"${cxx[@]}" -I"$repo/tests/run002-vtd-native" -I"$repo/tests/run002-mock" \
		-c "$comp/$unit" -o "$work/${unit%.cpp}.o"
done
ar rcs "$work/libn150_components.a" "$work"/*.o
python3 -B - "$work" <<'PY'
from pathlib import Path
import sys
import verify
work = Path(sys.argv[1])
count, _ = verify.archive(work / verify.KERNEL, work)
print(f"PASS host kernel interfaces: {count} objects, OS mocks")
PY
"${cxx[@]}" -I"$repo/tests/run002-mock" RcsLifecycleCheck.cpp \
	"$work/libn150_components.a" -o "$work/rcs-lifecycle"
"$work/rcs-lifecycle"
for mode in default scalar; do
	options=()
	if [[ $mode == scalar ]]; then options+=(-U__SSE2__); fi
	"${cxx[@]}" "${options[@]}" "$comp"/{NativeSurfaceCheck,UserRcsImage}.cpp \
		"$drawing"/{N150TiledRenderer,N150ScreenDamage}.cpp -o "$work/check"
	"$work/check"
	"${cxx[@]}" "${options[@]}" GuardedDesktopCheck.cpp \
		"$drawing"/{N150TiledRenderer,N150ScreenDamage}.cpp -o "$work/guarded-desktop"
	"$work/guarded-desktop"
done
if [[ -n $player_os ]]; then
	bash ../media/test-player.sh "$player_os" --methods-only
fi
