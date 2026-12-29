#!/bin/bash
# SPDX-License-Identifier: MIT
set -euo pipefail
ulimit -c 0
cd "$(dirname "$0")/../.."
d=experiments/run002
t=tests/run002-rcs-owner
w=$(mktemp -d)
trap 'rm -rf "$w"' EXIT
cxx=("${CXX:-g++}" -std=c++17 -Wall -Wextra -Werror -O2 -fsanitize="${SANITIZE:-undefined}"
    -fno-sanitize-recover=all -fno-omit-frame-pointer -no-pie -ffunction-sections -fdata-sections
    -DN150_DESKTOP_SESSION -DN150_DESKTOP_RCS -I"$d/boot" -I"$d/owner" -I"$d/kernel" -I"$d" -I"$d/acpi" -I"$d/pci"
    -Itests/run002-vtd-native -Itests/run002-mock -I"$w/headers/private/kernel")
( cd "$w" && git apply --include=headers/private/kernel/boot/n150_efi_reservations.h - ) < "$d/boot/renku-efi-inventory.patch"
"${cxx[@]}" -pthread "$t/"{grant,desktop}.cpp "$d/"{GgttReservation,PinnedRcsMemory,rcs/RcsContext,rcs/RcsStage}.cpp \
    "$d/kernel/"{NativeRcsWindow,NativeRcsGgtt,NativeCache}.cpp -Wl,--gc-sections -o "$w/grant"
"$w/grant"
"$w/grant" inactive
echo 'PASS RCS GGTT v4 zero + nonzero originals, LM/GOP/stolen excluded, 18 returned'
"${cxx[@]}" "$t/platform.cpp" -Wl,--gc-sections -o "$w/platform"
"$w/platform"
