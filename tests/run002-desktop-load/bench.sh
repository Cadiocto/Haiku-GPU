#!/bin/bash
# SPDX-License-Identifier: MIT
# Save all six traces separately. Timing is descriptive and never a pass gate.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
os=${1:?RenkuOS pinned checkout}
baseline=${2:?N150FrameClient.cpp from 7c224d2bb1cbc57acd7d7ca233edd2e28eccc2be}
out=${3:?empty output directory}
test "$(sha256sum "$baseline" | cut -d' ' -f1)" = 94bf376136d75b6919b4d0ff4baaafb3c2b1b9a7afa4d299875e0d336b7c1813
mkdir -p "$out"
test -z "$(ls -A "$out")"
unset SANITIZE
export FRAMES=128
for run in old-1 new-1 new-2 old-2 old-3 new-3; do
    export TRACE="$out/$run.trace"
    if [[ $run == old* ]]; then export CLIENT_SOURCE="$baseline"; else unset CLIENT_SOURCE; fi
    bash "$here/check.sh" "$os" > "$out/$run.json"
done
python3 -B "$here/compare.py" "$out"
