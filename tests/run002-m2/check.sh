#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Exercise the real render service, transaction, driver and user API on a model.
set -euo pipefail
cd "$(dirname "$0")/../.."
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
base=experiments/run002
h=tests/run002-vtd-native
m=tests/run002-m2
cxx=("${CXX:-g++}" -std=c++17 -O1 -Wall -Wextra -Werror -pthread -fsanitize=undefined
    -fno-sanitize-recover=all -I"$work/headers/private/kernel" -I"$h" -Itests/run002-mock
    -I"$base" -I"$base/boot" -I"$base/kernel" -I"$base/owner" -I"$base/acpi" -I"$base/pci"
    -I"$base/render" -I"$base/app_server" -I"$m" -Itests/run002-buffer-lab -Itests/run002-tiled
    '-DN150_TRACE_BUILD="0123456789abcdef0123456789abcdef01234567"')
bash tests/run002-panel/run.sh --bridge "$work/panel.so"
( cd "$work" && git apply --include=headers/private/kernel/boot/n150_efi_reservations.h - ) < "$base/boot/renku-efi-inventory.patch"
"${cxx[@]}" -DdispatchBcs=realDispatchBcs -c "$base/BcsDispatch.cpp" -o "$work/dispatch.o"
"${cxx[@]}" -Dcreate_area=create_surface_area -Ddelete_area=delete_surface_area \
    -include "$m/driver.h" -c "$base/kernel/NativeRenderDriver.cpp" -o "$work/driver.o"
sources=(
    "$base/kernel/"{NativeTranslatedDma,NativeVtdImage,NativeIdentityBackend,NativeEnginePark,Platform46d4}.cpp
    "$base/kernel/"{CandidateBootExercise,CandidateEngineOwner,NativeVtdOwner,NativeCopySession,NativeCopyController,NativeCopyStage,NativeGpuMmio,NativeForcewake,NativeEngineTopology,NativeCachePolicy,CandidateVendorProfile}.cpp
    "$base/"{VtdRegisterLease,VtdPredecessor,PinnedCopyMemory,CopyJob,BcsContext,GgttReservation,BcsPollingBinding}.cpp
)
for source in "${sources[@]}"; do
    "${cxx[@]}" -c "$source" -o "$work/$(basename "${source%.cpp}").o"
done
desktop=()
if [[ ${N150_PACKED_DESKTOP:-0} == 1 ]]; then
    desktop=(-DM2_SERVICE_DESKTOP -DM2_PACKED "$base/app_server/"{N150TiledRenderer,N150ScreenDamage}.cpp tests/run002-m2-packed/scene.cpp)
elif [[ ${1:-} == --desktop || ${1:-} == --all ]]; then
    python3 -B tests/run002-m2-desktop/emit.py "$work"
    desktop=(-I"$work" -DM2_SERVICE_DESKTOP "$base/app_server/"{N150TiledRenderer,N150ScreenDamage}.cpp tests/run002-m2-desktop/service.cpp)
fi
python3 -B "$m/model.py" "$work"
symbol=$(nm -u "$work/NativeCopyController.o" | awk '/NativeGpuMmio12chooseWindow/ {print $NF}')
[[ "$symbol" == _ZN* && $symbol != *$'\n'* ]]
"${cxx[@]}" -DM2_WINDOW_SYMBOL=\"$symbol\" "$m/observe.cpp" -Wl,--wrap="$symbol" "$work/model.cpp" "$m/client.cpp" "$base/kernel/NativeRenderService.cpp" "${desktop[@]}" \
    "$work"/*.o "$work/panel.so" -Wl,--wrap=open,--wrap=close,--wrap=ioctl -o "$work/m2"
case "${1:-}" in
    ""|--all)
        "$work/m2"
        "$work/m2" --late-profile
        "$work/m2" --client
        "$work/m2" --batch
        "$work/m2" --faults
        if [[ ${1:-} == --all ]]; then
            "$work/m2" --long
            "$work/m2" --series2
            "$work/m2" --desktop
        fi
        ;;
    --late-profile|--batch|--client|--faults|--long|--series2|--desktop|--before) "$work/m2" "$1" ;;
    *) echo "unsupported mode" >&2; exit 2 ;;
esac
