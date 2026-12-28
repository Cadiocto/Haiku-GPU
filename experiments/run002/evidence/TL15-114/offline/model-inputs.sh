#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Run in a clean TL15 source tree. No Haiku executable or device I/O.
set -euo pipefail
export PYTHONDONTWRITEBYTECODE=1
unset PYTHONOPTIMIZE PYTHONPATH
OUT=$(realpath -m "${1:?new output directory}")
export OUT
mkdir "$OUT"
git rev-parse HEAD >"$OUT/source.txt"
test -z "$(git status --porcelain --untracked-files=no)"
python3 -B - <<'PY'
from pathlib import Path
import subprocess
h = Path("tests/run002-vtd-native/check.sh").read_text()
# Build the original flow and CLI with additional instrumentation.
cmds, tail = h.split('if [[ ${1:-} == --with-joined || ${1:-} == --va-only')
assert cmds.count('-fsanitize=undefined') == 1
cmds = cmds.replace('-fsanitize=undefined','-fsanitize=address,undefined -fno-omit-frame-pointer -no-pie')
cmds += r'''
build_flow production
export TL13_OWNER105=1
for pair in POSITIVE: COLD:TL13_COLD CLOCK:TL13_CLOCK WAIT:TL13_WAIT TL14:TL14_OWNER107 GT:TL14_GT CTL:TL15_CTL; do
    key=${pair%:*}
    flag=${pair#*:}
    if [[ -z "$flag" ]]; then "$tmp/flow" > "$OUT/$key"
    else env "$flag=1" "$tmp/flow" > "$OUT/$key"; fi
    echo "$key finished"
done
'''
subprocess.run(["bash","-c",cmds], check=True)
PY
p=tests/run002-probe-stack
python3 -B "$p/test-route-tl13.py" "$OUT/POSITIVE"
python3 -B "$p/test-cold-tl13.py" "$OUT/COLD" "$OUT/WAIT"
python3 -B "$p/test-wait-tl13.py" "$OUT/WAIT"
python3 -B "$p/test-route-tl14.py" "$OUT/TL14"
python3 -B "$p/session-version.py" "$OUT/TL14" --strict
python3 -B "$p/test-gt-origin.py" "$OUT/TL14" "$OUT/GT"
python3 -B "$p/test-reset-origin.py" "$OUT/TL14" "$OUT/CTL"
test -z "$(git status --porcelain --untracked-files=no)"
