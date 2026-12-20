#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Run from repo root. Only test headers are generated in the scratch area.
set -euo pipefail
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
base=experiments/run002
h=tests/run002-vtd-native
( cd "$tmp" && git apply --include=headers/private/kernel/boot/n150_efi_reservations.h - ) < "$base/boot/renku-efi-inventory.patch"
test -s "$tmp/headers/private/kernel/boot/n150_efi_reservations.h"
"${CXX:-g++}" -std=c++17 -O2 -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all \
    -I"$tmp/headers/private/kernel" -I"$h" -Itests/run002-mock -I"$base" \
    -I"$base/kernel" -I"$base/owner" -I"$base/acpi" \
    "$h/flow.cpp" "$base/kernel/"{NativeTranslatedDma,NativeVtdImage,NativeIdentityBackend,NativeEnginePark,Platform46d4}.cpp \
    "$base/"{VtdRegisterLease,VtdPredecessor,PinnedCopyMemory,CopyJob,BcsDispatch,BcsContext,GgttReservation}.cpp -o "$tmp/flow"
"$tmp/flow"
