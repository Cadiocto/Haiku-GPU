#!/bin/bash
# SPDX-License-Identifier: MIT
# Linux compilation of the actual flat Live stage with existing OS fixtures.
# No project source include paths, execution of target code or hardware.
set -euo pipefail
mod=$(cd "${1:?pass staged module directory}" && pwd -P)
root=$(cd "$(dirname "$0")/../.." && pwd -P)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"
bash "$root/tests/run002-probe-stack/prepare-probe-mock.sh" "$root"
git apply --include=headers/private/kernel/boot/n150_efi_reservations.h - \
    <"$root/experiments/run002/boot/renku-efi-inventory.patch"
flags=(-std=c++17 -O2 -Wall -Wextra -Werror -fPIC -fno-exceptions -fno-rtti
    -fno-strict-aliasing -mno-red-zone -I"$mod")
cxx=${CXX:-g++}
if [[ ${2:-} == --desktop ]]; then
    cp "$root/tests/run002-tl18/dpc.h" headers/private/kernel/
    cat >>mock/KernelExport.h <<'HEADER'
constexpr unsigned B_FULL_LOCK=2;
area_id create_area(const char*,void**,unsigned,size_t,unsigned,unsigned);
HEADER
    cat >mock/Drivers.h <<'HEADER'
#pragma once
#include <KernelExport.h>
constexpr status_t B_FILE_ERROR=-50;
status_t user_memcpy(void*,const void*,size_t);
HEADER
    "$cxx" "${flags[@]}" -Imock -c "$mod/Run002Module.cpp" -o module.o
else
    "$cxx" "${flags[@]}" -Imock -c "$mod/Run002Module.cpp" -o module.o
fi
flags+=(-Iheaders/private/kernel -I"$root/tests/run002-vtd-native"
       -I"$root/tests/run002-mock" -I"$root/tests/run002-m2"
       -I"$root/tests/run002-buffer-lab" -I"$root/tests/run002-tiled")
if [[ ${2:-} == --desktop && ${N150_PRIVATE_CHECK:-0} == 1 ]]; then
    # Compile the actual external issuer directory from the same flat
    # source set as Live. The service must not export these tables.
    "$cxx" "${flags[@]}" -c "$mod/Platform46d4.cpp" -o platform.o
    "$cxx" -shared -o n150_platform_46d4_contract platform.o
    for role in qualification iris_authority media_authority; do
        grep -aFq "generic/n150_platform_46d4_contract/$role/v1" n150_platform_46d4_contract
    done
    private="$(dirname "$mod")/n150_private_controls"
    test -s "$private/Jamfile"
    check=(-I"$private" -I"$root/tests/run002-tl18" "${flags[@]}" -Wframe-larger-than=4096)
    "$cxx" "${check[@]}" -c "$private/N150PrivateService.cpp" -o ctl-service.o
    "$cxx" "${check[@]}" -c "$private/N150PrivateOwners.cpp" -o ctl-owners.o
    "$cxx" "${check[@]}" -Dcreate_area=create_surface_area -Ddelete_area=delete_surface_area \
        -include "$root/tests/run002-m2/driver.h" -c "$private/N150PrivateFile.cpp" -o ctl-file.o
    "$cxx" "${check[@]}" -c "$private/N150PrivateVideo.cpp" -o ctl-video.o
    ld -r -o n150_private_controls.o ctl-{file,owners,service,video}.o
    bash "$root/experiments/run002/integration/check-private-controls.sh" n150_private_controls.o
fi
"$cxx" "${flags[@]}" -c "$mod/CandidateBootExercise.cpp" -o boot.o
"$cxx" "${flags[@]}" -c "$mod/NativeRenderService.cpp" -o service.o
"$cxx" "${flags[@]}" -Dcreate_area=create_surface_area -Ddelete_area=delete_surface_area \
    -include "$root/tests/run002-m2/driver.h" -c "$mod/NativeRenderDriver.cpp" -o driver.o
"$cxx" -shared -o n150_render driver.o
extra=()
if [[ ${2:-} == --desktop ]]; then
    flags+=(-DB_FILE_ERROR=-50)
    if grep -Fqx '#define N150_DESKTOP_TILE_FILE 1' "$mod/NativeRenderService.cpp"; then
        grep -Fq 'NativeTileDefaults.cpp' "$mod/Jamfile"
        "$cxx" "${flags[@]}" -Wframe-larger-than=768 -c "$mod/NativeTileDefaults.cpp" -o defaults.o
        extra+=(defaults.o)
    fi
    for name in CandidateM2 CandidateVendorProfile NativeFrameArena FrameRing NativeVcsEngine NativeRcsWindow NativeRcsGgtt PinnedRcsMemory RcsContext RcsStage NativeTranslatedDma CopyJob NativeCopySession NativeCopyController CandidateEngineOwner PinnedCopyMemory; do
        "$cxx" "${flags[@]}" -Wframe-larger-than=4096 -fstack-usage -c "$mod/$name.cpp" -o "$name.o"
        extra+=("$name.o")
    done
    cat ./*.su | sort -t$'\t' -k2,2rn | head -5 >top.txt || test $? == 141
    cat top.txt
fi
"$cxx" -shared -o n150_offscreen_review module.o boot.o service.o "${extra[@]}"
if [[ ${2:-} == --desktop ]]; then
    ledger=(n150_offscreen_review)
    if [[ ${N150_PRIVATE_CHECK:-0} == 1 ]]; then ledger+=(n150_platform_46d4_contract); fi
    python3 -B "$root/experiments/run002/boot/check-desktop-ledger.py" "${ledger[@]}"
fi
PYTHONPATH="$root/tests" python3 -B - <<'PY'
from pathlib import Path
import run002_native_stack as audit
assert audit.kernel_targets('.') == audit.NAMES + ('n150_render',)
f = audit.inspect(Path('n150_render'))
frame = max(data['frame'] for data in f.values())
chain = max(audit.chain_sizes(f).values())[0]
audit.check_limit('frame', frame, audit.FRAME_LIMIT)
audit.check_limit('chain', chain)
print('PASS Linux flat staging, render driver, render stack frame=%d chain=%d' % (frame, chain))
PY
