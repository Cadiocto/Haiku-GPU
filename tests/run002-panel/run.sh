#!/bin/bash
# SPDX-License-Identifier: MIT
# Exercise only the actual candidate transformation. No OS checkout or Git ref emulation.
set -euo pipefail
repo=$(cd "$(dirname "$0")/../.." && pwd)
run=$repo/experiments/run002
t=$repo/tests/run002-panel
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"
bash "$repo/tests/run002-probe-stack/prepare-probe-mock.sh" "$repo"
cp -R "$repo/src/add-ons/kernel/drivers/graphics/intel_extreme" candidate
cp "$run"/owner/{ScanoutGate.h,NativeDisplayOwner.h,DisplayPublisher.inc,CandidateBootExercise.h,CandidateBootResult.h,CandidateSubmission.h} candidate/
python3 -B "$t/prepare.py" "$run/owner/stage-display-candidate.sh"
cxx=( "${CXX:-g++}" -std=c++17 -pthread -O1 -g -Wall -Wextra -Werror
    -fsanitize=undefined -fno-sanitize-recover=all -fstack-usage
    -Imock -I"$repo/headers/private/graphics/intel_extreme" -I"$run" -I"$run/pci"
    -I"$run/boot" -I"$run/owner" -I"$run/kernel" -Icandidate -I"$t" )
if [[ ${1:-} == --bridge ]]; then
    cxx+=(-fPIC -fvisibility=hidden -DTL_PANEL_BRIDGE)
fi
"${cxx[@]}" -c "$run/owner/NativeDisplayOwner.cpp" -o owner.o
"${cxx[@]}" -c "$run/owner/NativeScanout.cpp" -o scan.o
"${cxx[@]}" -c "$t/panel.cpp" -o panel.o
if [[ ${1:-} == --bridge ]]; then
    "${cxx[@]}" -shared -Wl,-Bsymbolic panel.o owner.o scan.o -o "$2"
    exit
fi
"${cxx[@]}" panel.o owner.o scan.o -o test
echo "host-only GCC stack estimates (bytes, instrumented)"
# Consume all records so pipefail preserves real sort failures without an early close.
sort -t $'\t' -nrk2 owner.su scan.su | sed -n '1,6p'
./test "${1:-all}"
if [[ $# == 0 || $1 == all ]]; then
    cp candidate/N150Panel.inc pristine
    for how in direct indirect; do
        python3 -B - "$how" <<'PY'
from pathlib import Path
import sys
src=Path('pristine').read_text()
old='sPanel->protection = B_KERNEL_READ_AREA;'
assert src.count(old)==1
bad='sPanel->protection = B_READ_AREA | B_WRITE_AREA;'
if sys.argv[1]=='indirect':
    bad='const uint32 indirect=B_READ_AREA|B_WRITE_AREA;\n    sPanel->protection = indirect;'
Path('candidate/N150Panel.inc').write_text(src.replace(old,bad))
PY
        "${cxx[@]}" "$t/panel.cpp" owner.o scan.o -o mutant
        rc=0
        ./mutant guard > result || rc=$?
        grep -Fx 'PRIMARY_MAP spec=0x20000004 protection=0x3 fixed=0x33 user=1 clones=0 starts=0 before_read=1' result
        [[ $rc == 92 ]]
        echo "PASS primary mutation $how rejected rc=$rc before first read"
    done
fi
