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
cp "$run"/owner/{NativeDisplayOwner.h,DisplayPublisher.inc,CandidateBootExercise.h,CandidateBootResult.h} candidate/
python3 -B "$t/prepare.py" "$run/owner/stage-display-candidate.sh"
cxx=( "${CXX:-g++}" -std=c++17 -pthread -O1 -g -Wall -Wextra -Werror
    -fsanitize=undefined -fno-sanitize-recover=all -fstack-usage
    -Imock -I"$repo/headers/private/graphics/intel_extreme" -I"$run" -I"$run/pci"
    -I"$run/owner" -I"$run/kernel" -Icandidate -I"$t" )
"${cxx[@]}" -c "$run/owner/NativeDisplayOwner.cpp" -o owner.o
"${cxx[@]}" -c "$run/owner/NativeScanout.cpp" -o scan.o
"${cxx[@]}" -c "$t/panel.cpp" -o panel.o
"${cxx[@]}" panel.o owner.o scan.o -o test
echo "host-only GCC stack estimates (bytes, instrumented)"
sort -t $'\t' -nrk2 owner.su scan.su | head -6
./test "${1:-all}"
