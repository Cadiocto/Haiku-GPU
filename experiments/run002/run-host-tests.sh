#!/bin/bash
# SPDX-License-Identifier: MIT
set -euo pipefail
cd "$(dirname "$0")/../.."
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cxx=${CXX:-g++}
flags=(-std=c++17 -O2 -Wall -Wextra -Werror -fsanitize=undefined)
for test in layout run002_copy run002_packet run002_ppgtt run002_ring run002_dmar \
	run002_dmar_provider run002_dma_admit run002_ggtt run002_media run002_rotation; do
	"$cxx" "${flags[@]}" -Itests/run002-mock tests/"$test".cpp -o "$work/test"
	"$work/test"
done
"$cxx" "${flags[@]}" -Itests/run002-mock tests/run002_pinned.cpp \
	experiments/run002/PinnedCopyMemory.cpp -o "$work/pinned"
"$work/pinned"
"$cxx" "${flags[@]}" tests/run002_dispatch.cpp experiments/run002/BcsDispatch.cpp -o "$work/dispatch"
"$work/dispatch"
"$cxx" "${flags[@]}" -U__SSE2__ tests/run002_rotation.cpp -o "$work/scalar"
"$work/scalar"
"$cxx" "${flags[@]}" tests/run002_rcs.cpp experiments/run002/rcs/RcsStage.cpp -o "$work/rcs"
"$work/rcs"
python3 tests/hooks.py
