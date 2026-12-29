#!/bin/bash
# SPDX-License-Identifier: MIT
set -euo pipefail
ulimit -c 0
cd "$(dirname "$0")/../.."
d=experiments/run002
t=tests/run002-iris
echo "b4174571f1b2c70421dea3fdf0a0344766e44f4d54da23f92f7c893e582a4497  $t/cold-layout.txt" | sha256sum -c --quiet
w=$(mktemp -d)
trap 'rm -rf "$w"' EXIT
cxx=("${CXX:-g++}" -std=c++17 -Wall -Wextra -Werror -O2 -fsanitize="${SANITIZE:-undefined}"
	-fno-sanitize-recover=all -fno-omit-frame-pointer -no-pie -I"$d/kernel" -I"$d" -I"$d/rcs"
	-Itests/run002-buffer-lab -Itests/run002-mock)
if (( $# )); then
	test "$#" = 2
	while read -r hash path; do test "$(git hash-object "$1/$path")" = "$hash"; done < "$t/libdrm.git"
	test "$(git hash-object "$2/i915_drm.h")" = 1de0433f9a2d226d9ddaaea54ef8649928f3cb55
	"${cxx[@]}" -isystem "$1" -isystem "$2" -D__HAIKU__ -U__linux__ -fsyntax-only "$t/file-abi.cpp"
	echo 'PASS Haiku libdrm 9f0c5d5f i915 UAPI and receipt'
fi
"${cxx[@]}" "$t/file.cpp" -o "$w/file"
"$w/file"
"${cxx[@]}" "$t/vm.cpp" -o "$w/vm"
"$w/vm"
"${cxx[@]}" -DN150_DESKTOP_IRIS -Wframe-larger-than=4096 "$t/context.cpp" "$d/rcs/RcsContext.cpp" "$d/kernel/NativeCache.cpp" -o "$w/context"
"$w/context"
"${cxx[@]}" -DN150_DESKTOP_IRIS "$t/backing.cpp" "$d/rcs/RcsContext.cpp" "$d/kernel/NativeCache.cpp" -o "$w/backing"
"$w/backing"
"${cxx[0]}" -Itests/run002-vtd-native "${cxx[@]:1}" -DN150_DESKTOP_SESSION -DN150_DESKTOP_RCS \
	-I"$d/boot" -I"$d/owner" -I"$d/acpi" -I"$d/pci" \
	"$t/restricted.cpp" "$d/kernel/NativeCache.cpp" "$d/rcs/RcsStage.cpp" -o "$w/restricted"
"$w/restricted"
