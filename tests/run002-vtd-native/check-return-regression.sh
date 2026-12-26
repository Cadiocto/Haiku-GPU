#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Model only. Build the production driver path from an isolated Git export.
set -euo pipefail
ulimit -c 0
repo=$(realpath "${1:?git checkout required}")
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
git -C "$repo" archive "${2:-HEAD}" | tar -xf - -C "$work"
cd "$work"
python3 -B - <<'PY'
from pathlib import Path
p=Path("experiments/run002/kernel/NativeEnginePark.cpp")
s=p.read_text()
needle="if (i==0 && fRetired.epoch)"
assert s.count(needle)==1
p.write_text(s.replace(needle,"if (i==0 && fRetired.epoch && (state.ringCtl&1)) return false;\n\t"+needle))
PY
export N150_TL06_LOG="$work/broken"
rc=0
bash tests/run002-vtd-native/check.sh --return-only >"$work/out" 2>&1 || rc=$?
tail -4 "$work/out" |cut -c1-220
test "$rc" = 134
grep -q -E "Assertion .* failed" "$work/broken.return"
grep -q 'first=ENGINE_PARK_REJECTED stage=dma_restore' "$work/broken.return"
echo 'PASS model rejects a restored admission-only CTL gate during return'
