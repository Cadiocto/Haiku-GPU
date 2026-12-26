#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Run from repo root. Only test headers are generated in the scratch area.
set -euo pipefail
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
base=experiments/run002
h=tests/run002-vtd-native
bash tests/run002-panel/run.sh --bridge "$tmp/panel.so"
( cd "$tmp" && git apply --include=headers/private/kernel/boot/n150_efi_reservations.h - ) < "$base/boot/renku-efi-inventory.patch"
test -s "$tmp/headers/private/kernel/boot/n150_efi_reservations.h"
cxx=("${CXX:-g++}" -std=c++17 -O2 -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all \
    -I"$tmp/headers/private/kernel" -I"$h" -Itests/run002-mock -I"$base" \
    -I"$base/boot" -I"$base/kernel" -I"$base/owner" -I"$base/acpi" \
    -I"$base/pci")
"${cxx[@]}" -Dmain=candidate_main -c "$base/kernel/n150-candidate-report.cpp" -o "$tmp/cli.o"
"${cxx[@]}" "$h/flow.cpp" "$h/report-host.cpp" "$tmp/cli.o" \
    "$base/kernel/"{NativeTranslatedDma,NativeVtdImage,NativeIdentityBackend,NativeEnginePark,Platform46d4}.cpp \
    "$base/kernel/"{CandidateBootExercise,CandidateEngineOwner,NativeVtdOwner,CandidateVendorProfile,NativeCopySession,NativeCopyController,NativeCopyStage,NativeGpuMmio,NativeForcewake,NativeEngineTopology,NativeCachePolicy,Run002ReportDriver}.cpp \
    "$base/"{VtdRegisterLease,VtdPredecessor,PinnedCopyMemory,CopyJob,BcsDispatch,BcsContext,GgttReservation,BcsPollingBinding}.cpp \
    "$tmp/panel.so" -Wl,--wrap=open,--wrap=close,--wrap=ioctl,--wrap=geteuid -o "$tmp/flow"
unset TL04_JOIN_ONLY TL05_WINDOW_ONLY
if [[ ${1:-} == --with-joined ]]; then
    shift
    "$tmp/flow" "$@"
    TL04_JOIN_ONLY=1 "$tmp/flow" >"$tmp/joined.log" || { cat "$tmp/joined.log"; exit 1; }
    python3 -B "$h/check-joined.py" "$tmp/joined.log" || { cat "$tmp/joined.log"; exit 1; }
    if [[ -n ${N150_TL04_LOG:-} ]]; then cp "$tmp/joined.log" "$N150_TL04_LOG"; fi
    TL05_WINDOW_ONLY=1 "$tmp/flow" >"$tmp/windows.log" || { cat "$tmp/windows.log"; exit 1; }
    python3 -B "$h/check-windows.py" "$tmp/windows.log" || { cat "$tmp/windows.log"; exit 1; }
    if [[ -n ${N150_TL05_LOG:-} ]]; then cp "$tmp/windows.log" "$N150_TL05_LOG"; fi
else
    "$tmp/flow" "$@"
fi
