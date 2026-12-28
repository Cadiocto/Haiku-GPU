#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Negative control using the original diagnostic ZIP from Live 113.
set -euo pipefail
export LC_ALL=C PYTHONDONTWRITEBYTECODE=1
unset PYTHONOPTIMIZE PYTHONPATH
here=$(cd "$(dirname "$0")" && pwd -P)
repo=$(realpath -e "${1:?git clone}")
archive=$(realpath -e "${2:?original diagnostics from Live 113}")
commit=$(git -C "$repo" rev-parse --verify "${3:?TL15 source SHA}^{commit}")
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
cd "$tmp"
python3 -B - "$repo" "$archive" <<'PY'
import json,sys,hashlib,subprocess
sha='154789807fb8352ffdee9d8c55a5c0292b9ff5b7'
meta=subprocess.check_output(["git","-C",sys.argv[1],"show",sha+":experiments/run002/evidence/TL14-113/identity.log"],text=True)
line,=[x for x in meta.splitlines() if x.startswith("diagnostics.zip ")]
item={"digest":line.split()[-1]}
with open(sys.argv[2],'rb') as f:
    assert item['digest']=='sha256:'+hashlib.file_digest(f,'sha256').hexdigest()
print('LIVE113_DIAGNOSTICS',item['digest'])
PY
git -C "$repo" archive "$commit" tests/run002_native_stack.py tests/run002-vtd-native/check.sh tests/run002-probe-stack/test-route-tl13.py experiments/run002/kernel/live-capture-bcs0.sh | tar -xf -
python3 -B "$here/adapt.py" "$repo" . readers >generated
unzip -qq "$archive" native/n150_platform_46d4_contract native/n150_offscreen_review
if python3 -B "$here/route.py" readers native >negative.log 2>&1; then
    echo "Live 113 accepted" >&2
    exit 1
fi
grep -Fx 'ValueError: provider: missing or mixed private ABI' negative.log
echo 'TL15_NEGATIVE_113=PASS'
