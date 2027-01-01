#!/bin/bash
# SPDX-License-Identifier: MIT
# Exercise the resident owner, scanout/GGTT gates and transformed console
# together. The test drives owner callbacks, not a graphics ioctl or GPU.
set -euo pipefail
ulimit -c 0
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
python3 -B "$t/passive-fixture.py" "$t/panel.cpp" passive.cpp
python3 -B "$t/../run002-gop/prepare.py" "$work/staged"
python3 -B - <<'PY'
from pathlib import Path
console=Path('staged/console.inc').read_text()
start='#if defined(N150_DESKTOP_SESSION) && !defined(_BOOT_MODE)\nnamespace n150_gate {\nstruct PassiveCursor'
assert console.count(start)==1
Path('ram-console.inc').write_text(console[console.index(start):])
panel=Path('passive.cpp').read_text()
main='int main(int argc,char** argv)'
hook='const void* get_boot_item(const char* item,size_t* n) {'
assert panel.count(main)==1 and panel.count(hook)==1
panel=panel[:panel.index(main)].replace(hook,hook+'''
    if (!strcmp(item,RENKU_CPU_DISPLAY_ITEM)) {
        extern const n150_cpu_display* ramTable(size_t*);
        return ramTable(n);
    }
''')
lookup='status_t get_area_info(area_id id,area_info* out)\n{'
assert panel.count(lookup)==1
panel=panel.replace(lookup,lookup+'''
    if (id==81 || id==82) {
        extern status_t ramInfo(int32_t,area_info*);
        return ramInfo(id,out);
    }
''')
Path('ram.cpp').write_text(panel+'\n#include "ram-owner.inc"\n')
PY
modes=(cancel pre-take early confirmed active zero-frames revoked lost not-retired put-pci detach)
if [[ ${1:-} == --publisher ]]; then
    python3 -B "$t/ram-publisher-fixture.py" "$run/owner/stage-ram-publisher.py"
    modes=(live cancel bind-fail no-session no-module stop-busy zero-frames clone-error copyout revoke-error abrupt)
fi
"${CXX:-g++}" -std=c++17 -pthread -O1 -g -Wall -Wextra -Werror \
    -fsanitize="${SANITIZE:-undefined}" -fno-sanitize-recover=all -fno-pie -no-pie \
    -DN150_DESKTOP_SESSION -Imock -I"$repo/headers/private/graphics/intel_extreme" -I"$run" -I"$run/pci" \
    -Icandidate -I"$run/boot" -I"$run/owner" -I"$run/kernel" -I"$run/render" -I"$t" -I. \
    "$run/owner/NativeDisplayOwner.cpp" "$run/owner/NativeScanout.cpp" ram.cpp -o test
for mode in "${modes[@]}"; do
    timeout 15 ./test "$mode"
done
