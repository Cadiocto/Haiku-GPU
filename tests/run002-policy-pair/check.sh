#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Linux-only. Real session, queue, register access and cleanup, simulated OS/device.
set -euo pipefail
ulimit -c 0
cd "$(dirname "$0")/../.."
d=$(mktemp -d)
trap 'rm -rf "$d"' EXIT
base=experiments/run002
"${CXX:-g++}" -std=c++17 -O2 -Wall -Wextra -Werror -pthread \
    -fsanitize=undefined -fno-sanitize-recover=all \
    -Itests/run002-vtd-native -Itests/run002-mock -I"$base" \
    -I"$base/kernel" -I"$base/owner" tests/run002-policy-pair/pair.cpp \
    "$base/kernel/"{NativeCopySession,NativeCopyController,NativeCopyStage,NativeGpuMmio,NativeForcewake,NativeEngineTopology,NativeCachePolicy}.cpp \
    "$base/"{PinnedCopyMemory,CopyJob,BcsDispatch,BcsContext,GgttReservation,BcsPollingBinding}.cpp \
    -o "$d/pair"
"$d/pair" "$@"
# Isolate the production one-shot loop from unrelated kernel dependencies.
( cd "$d" && git apply --include=headers/private/kernel/boot/n150_efi_reservations.h - ) < "$base/boot/renku-efi-inventory.patch"
"${CXX:-g++}" -std=c++17 -O2 -Wall -Wextra -Werror -pthread \
    -ffunction-sections -fdata-sections -fsanitize=undefined -fno-sanitize-recover=all \
    -I"$d/headers/private/kernel" -Itests/run002-vtd-native -Itests/run002-mock -I"$base" \
    -I"$base/boot" -I"$base/kernel" -I"$base/owner" -I"$base/acpi" -I"$base/pci" \
    tests/run002-policy-pair/clock.cpp -Wl,--gc-sections -o "$d/clock"
"$d/clock"
