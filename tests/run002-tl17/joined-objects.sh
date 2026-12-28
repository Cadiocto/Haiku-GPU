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
"$cxx" "${flags[@]}" -Imock -c "$mod/Run002Module.cpp" -o module.o
flags+=(-Iheaders/private/kernel -I"$root/tests/run002-vtd-native"
       -I"$root/tests/run002-mock" -I"$root/tests/run002-m2"
       -I"$root/tests/run002-buffer-lab" -I"$root/tests/run002-tiled")
"$cxx" "${flags[@]}" -c "$mod/CandidateBootExercise.cpp" -o boot.o
"$cxx" "${flags[@]}" -c "$mod/NativeRenderService.cpp" -o service.o
"$cxx" "${flags[@]}" -Dcreate_area=create_surface_area -Ddelete_area=delete_surface_area \
    -include "$root/tests/run002-m2/driver.h" -c "$mod/NativeRenderDriver.cpp" -o driver.o
"$cxx" -shared -o n150_render driver.o
"$cxx" -shared -o n150_offscreen_review module.o boot.o service.o
PYTHONPATH="$root/tests" python3 -B - <<'PY'
from pathlib import Path
import run002_native_stack as audit
assert audit.kernel_targets('.') == audit.NAMES + ('n150_render',)
f = audit.inspect(Path('n150_render'))
frame = max(data['frame'] for data in f.values())
chain = max(audit.chain_sizes(f).values())[0]
audit.check_limit('frame', frame, audit.FRAME_LIMIT)
audit.check_limit('chain', chain)
print('PASS Linux flat staging 4 units, service v3, render stack frame=%d chain=%d' % (frame, chain))
PY
