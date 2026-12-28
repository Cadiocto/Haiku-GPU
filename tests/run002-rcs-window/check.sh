#!/bin/bash
# SPDX-License-Identifier: MIT
# Reuse the Linux VT-d lab's kernel service fixtures. No GPU, Live or device file.
set -euo pipefail
cd "$(dirname "$0")/../.."
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
base=experiments/run002
h=tests/run002-vtd-native
rcs=tests/run002-rcs-window
# Keep all DMA regressions. Give the fixture entry a temporary name and
# make main's implicit successful return explicit in the private include.
sed -e 's/^int main()$/int dma_fixture_main()/' -e '$s/^}$/return 0;}/' \
    tests/run002-rcs-dma/main.cpp > "$tmp/fixture.inc"
grep -Fxq 'int dma_fixture_main()' "$tmp/fixture.inc"
cxx=("${CXX:-g++}" -std=c++17 -O2 -Wall -Wextra -Werror -fsanitize=undefined
    -fno-sanitize-recover=all -I"$tmp" -Itests/run002-rcs-dma -I"$tmp/headers/private/kernel" -I"$h" -Itests/run002-mock
    -I"$base" -I"$base/boot" -I"$base/kernel" -I"$base/owner" -I"$base/acpi" -I"$base/pci"
    '-DN150_TRACE_BUILD="0123456789abcdef0123456789abcdef01234567"')
bash tests/run002-panel/run.sh --bridge "$tmp/panel.so"
( cd "$tmp" && git apply --include=headers/private/kernel/boot/n150_efi_reservations.h - ) < "$base/boot/renku-efi-inventory.patch"
"${cxx[@]}" -D__HAIKU__ -fsyntax-only "$base/kernel/"{NativeRcsDma,NativeRcsWindow}.cpp
"${cxx[@]}" -Dmain=candidate_main -c "$base/kernel/n150-candidate-report.cpp" -o "$tmp/cli.o"
"${cxx[@]}" -DdispatchBcs=realDispatchBcs -c "$base/BcsDispatch.cpp" -o "$tmp/dispatch.o"
# Keep the fixture's table sync hook for VT-d fault injection. HWSP uses the
# production CPU page synchronization routine.
"${cxx[@]}" -DsyncPinnedVtdTables=unusedTableSync -c "$base/kernel/NativeCache.cpp" -o "$tmp/cache.o"
"${cxx[@]}" "$rcs/main.cpp" "$h/report-host.cpp" "$tmp/"*.o \
    "$base/kernel/"{NativeTranslatedDma,NativeVtdImage,NativeIdentityBackend,NativeEnginePark,Platform46d4}.cpp \
    "$base/kernel/"{CandidateBootExercise,CandidateEngineOwner,NativeVtdOwner,NativeCopySession,NativeCopyController,NativeCopyStage,NativeGpuMmio,NativeForcewake,NativeEngineTopology,NativeCachePolicy,Run002ReportDriver,CandidateVendorProfile}.cpp \
    "$base/"{VtdRegisterLease,VtdPredecessor,PinnedCopyMemory,CopyJob,BcsContext,GgttReservation,BcsPollingBinding}.cpp \
    "$base/"{PinnedRcsMemory,rcs/RcsContext,rcs/RcsStage,kernel/NativeRcsDma,kernel/NativeRcsGgtt,kernel/NativeRcsWindow}.cpp \
    "$tmp/panel.so" -Wl,--wrap=open,--wrap=close,--wrap=ioctl,--wrap=geteuid -o "$tmp/check"
"$tmp/check"
