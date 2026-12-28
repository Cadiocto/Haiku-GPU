#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Run after recheck-m1.sh in the same directories. Linux model only.
set -euo pipefail
export LC_ALL=C PYTHONDONTWRITEBYTECODE=1 ASAN_OPTIONS=detect_leaks=0:halt_on_error=1
unset PYTHONOPTIMIZE PYTHONPATH
out=$(realpath -e "${2:?model output directory}")
export TMPDIR="$out"
cd "${1:?clean clone with history}"
test "$(git rev-parse HEAD)" = 1c27f76876d6bebe95b9ebdfbf89f17232224695
test -z "$(git status --porcelain)"
d="$out/experiments/run002/evidence/TL15-D"
(cd "$d" && sha256sum --quiet -c SHA256SUMS.txt)
mkdir "$out/close"
cp "$d"/{independent.py,v2.log} "$out/close"
python3 -B "$out/close/independent.py" fixed
cmp "$out/close/fixed.log" "$d/fixed.log"
sha256sum < "$out/close/fixed.log"
python3 -B "$d/check-independent.py" "$out/close"
test -z "$(git status --porcelain)"
echo 'PASS fresh fixed.log matches TL15-D. Trial 2 comparison uses archived v2.log.'
