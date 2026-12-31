#!/bin/bash
# SPDX-License-Identifier: MIT
# Compile the actual staged panel/owner and kernel gate against synthetic RAM.
# Only desktop service is a stub: count attempted start, stop before GPU work.
set -euo pipefail
ulimit -c 0
repo=$(cd "$(dirname "$0")/../.." && pwd)
run=$repo/experiments/run002
t=$repo/tests/run002-panel
mode=${1:-known-limit}
[[ $mode == known-limit || $mode == passive ]] || { echo 'usage: check-passive-boot.sh [known-limit|passive] [alternate DisplayPublisher.inc]' >&2; exit 2; }
publisher=${2:-$run/owner/DisplayPublisher.inc}
[[ -f $publisher ]] || exit 2
publisher=$(realpath "$publisher")
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"
bash "$repo/tests/run002-probe-stack/prepare-probe-mock.sh" "$repo"
cp -R "$repo/src/add-ons/kernel/drivers/graphics/intel_extreme" candidate
cp "$run"/owner/{ScanoutGate.h,NativeDisplayOwner.h,CandidateBootExercise.h,CandidateBootResult.h,CandidateSubmission.h} candidate/
cp "$publisher" candidate/DisplayPublisher.inc
python3 -B "$t/prepare.py" "$run/owner/stage-display-candidate.sh"
python3 -B "$t/passive-fixture.py" "$t/panel.cpp" passive.cpp
cxx=("${CXX:-g++}" -std=c++17 -pthread -O1 -g -Wall -Wextra -Werror
    -fsanitize="${SANITIZE:-undefined}" -fno-sanitize-recover=all
    -DN150_DESKTOP_SESSION -Imock -I"$repo/headers/private/graphics/intel_extreme" -I"$run" -I"$run/pci"
    -Icandidate -I"$run/boot" -I"$run/owner" -I"$run/kernel" -I"$run/render" -I"$t")
"${cxx[@]}" -c "$run/owner/NativeDisplayOwner.cpp" -o owner.o
"${cxx[@]}" -c "$run/owner/NativeScanout.cpp" -o scan.o
"${cxx[@]}" passive.cpp owner.o scan.o -o test
for kind in valid sid-missing sid-short sid-zero; do
    ./test "$mode" "$kind"
done
