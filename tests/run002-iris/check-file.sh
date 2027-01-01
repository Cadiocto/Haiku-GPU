#!/bin/bash
# SPDX-License-Identifier: MIT
set -euo pipefail
ulimit -c 0
cd "$(dirname "$0")/../.."
d=experiments/run002
t=tests/run002-iris
# CPU Iris #12, Core 4.3 without a default framebuffer, both initial seeds.
echo "7d0a1b7eb6de8f1930f0debf0cacfa06cd570a89f7565ed71cc699d6a906c152  $t/cold-layout.txt" | sha256sum -c --quiet
# The three additional resource records must leave every #9 field unchanged.
grep -vE '^(AUX_OBJECT |PROGRAM_OBJECT |STATE_HASH 7 )' "$t/cold-layout.txt" |
	sha256sum | grep -q '^b4174571f1b2c70421dea3fdf0a0344766e44f4d54da23f92f7c893e582a4497  -$'
grep -Fxq 'AUX_OBJECT 0x7effe00000 2097152 nonzero_bytes 0' "$t/cold-layout.txt"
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
( cd "$w" && git apply --include=headers/private/kernel/boot/n150_efi_reservations.h - ) < "$d/boot/renku-efi-inventory.patch"
"${cxx[0]}" -Itests/run002-vtd-native "${cxx[@]:1}" -DN150_DESKTOP_SESSION -DN150_DESKTOP_RCS \
	-DN150_DESKTOP_IRIS -I"$d/boot" -I"$d/owner" -I"$d/acpi" -I"$d/pci" -I"$w/headers/private/kernel" \
	-Wframe-larger-than=4096 -ffunction-sections -fdata-sections "$t/context.cpp" \
	"$d/rcs/"{RcsContext,RcsStage}.cpp "$d/kernel/"{NativeCache,NativeRcsWindow,NativeRcsGgtt}.cpp \
	"$d/PinnedRcsMemory.cpp" "$d/GgttReservation.cpp" -Wl,--gc-sections -o "$w/context"
"$w/context"
"${cxx[@]}" -DN150_DESKTOP_IRIS "$t/backing.cpp" "$d/rcs/RcsContext.cpp" "$d/kernel/NativeCache.cpp" -o "$w/backing"
"$w/backing"
"${cxx[0]}" -Itests/run002-vtd-native "${cxx[@]:1}" -DN150_DESKTOP_SESSION -DN150_DESKTOP_RCS \
	-I"$d/boot" -I"$d/owner" -I"$d/acpi" -I"$d/pci" \
	"$t/restricted.cpp" "$d/kernel/NativeCache.cpp" "$d/rcs/RcsStage.cpp" -o "$w/restricted"
"$w/restricted"
bash "$t/check-shared-series.sh"
