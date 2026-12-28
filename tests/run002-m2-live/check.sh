#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Simulated hardware, real offscreen owner, driver ioctl, client and shell.
set -euo pipefail
cd "$(dirname "$0")/../.."
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
base=experiments/run002
h=tests/run002-vtd-native
live=tests/run002-m2-live
cxx=("${CXX:-g++}" -std=c++17 -O2 -Wall -Wextra -Werror -fsanitize=undefined
    -fno-sanitize-recover=all -I"$work/headers/private/kernel" -I"$h" -Itests/run002-mock
    -I"$base" -I"$base/boot" -I"$base/kernel" -I"$base/owner" -I"$base/acpi" -I"$base/pci"
    -Itests/run002-m2 -I"$live" -DN150_M2_LIVE
    '-DN150_TRACE_BUILD="0123456789abcdef0123456789abcdef01234567"')
service=()
if [[ ${1:-} == --joined ]]; then
    cxx+=(-DN150_JOINED_LIVE -I"$base/render")
    service=("$base/kernel/NativeRenderService.cpp")
    set -- --tl17
fi
case "${1:-}" in
    --tl17) cxx+=(-DN150_TL17_LIVE -I"$base/media" -I"$base/app_server") ;;
    "") ;;
    *) exit 2 ;;
esac
bash tests/run002-panel/run.sh --bridge "$work/panel.so"
( cd "$work" && git apply --include=headers/private/kernel/boot/n150_efi_reservations.h - ) < "$base/boot/renku-efi-inventory.patch"
python3 -B "$live/fixture.py" "$work" "${#service[@]}"
"${cxx[@]}" -Dmain=candidate_main -c "$base/kernel/n150-candidate-report.cpp" -o "$work/cli.o"
"${cxx[@]}" -DdispatchBcs=realDispatchBcs -c "$base/BcsDispatch.cpp" -o "$work/dispatch.o"
"${cxx[@]}" "$work/model.cpp" "$work/cli-hooks.cpp" "$work/cli.o" "$work/dispatch.o" \
    "$base/kernel/"{NativeTranslatedDma,NativeVtdImage,NativeIdentityBackend,NativeEnginePark,Platform46d4}.cpp \
    "$base/kernel/"{CandidateBootExercise,CandidateM2,CandidateEngineOwner,NativeVtdOwner,NativeCopySession,NativeCopyController,NativeCopyStage,NativeGpuMmio,NativeForcewake,NativeEngineTopology,NativeCachePolicy,Run002ReportDriver,CandidateVendorProfile}.cpp \
    "$base/"{VtdRegisterLease,VtdPredecessor,PinnedCopyMemory,CopyJob,BcsContext,GgttReservation,BcsPollingBinding}.cpp \
    "${service[@]}" "$work/panel.so" -Wl,--wrap=open,--wrap=close,--wrap=ioctl,--wrap=geteuid -o "$work/flow"
"$work/flow" 2>&1 | tee "$work/live.log"
if ((${#service[@]})); then
    test "$(grep -c 'tl17_service .* bound=1 verified=4 rc=0 retained=0 desktop=BLOCKED end' "$work/live.log")" -eq 4
    test "$(grep -c 'tl17_service .* bound=1 verified=[0-3] rc=-.* retained=0 desktop=BLOCKED end' "$work/live.log")" -eq 4
fi
python3 -B "$live/capture.py" "$work/live.log" "$@"
