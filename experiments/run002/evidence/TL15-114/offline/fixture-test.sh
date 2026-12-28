#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Smoke test of readers against Linux mock DSOs. No target execution.
set -euo pipefail
export LC_ALL=C PYTHONDONTWRITEBYTECODE=1
unset PYTHONOPTIMIZE PYTHONPATH
here=$(cd "$(dirname "$0")" && pwd -P)
src=$(realpath -e "$1")
out=$(realpath -m "$2")
mkdir "$out"
cd "$out"
python3 -B "$here/adapt.py" "$src" "$src" readers >readers.log
bash readers/layout.sh "$src" >layout.log
python3 -B readers/test-verify-live-extra.py readers/verify-live.py >verify-extra.log 2>&1
bash "$here/fixture.sh" "$src" fixture
python3 -B "$here/stores.py" readers fixture --fixture >stores.log
python3 -B "$here/csb14.py" readers fixture --fixture >csb.log
if python3 -B "$here/csb14.py" readers fixture --commit 0123456789abcdef0123456789abcdef01234567 >negative.log 2>&1; then
    echo "fixture passed as native" >&2
    exit 1
fi
grep -Fq 'ValueError: native vs fixture mode' negative.log
python3 -B - "$here" >route.log <<'PY'
import runpy,sys
from pathlib import Path
rt=runpy.run_path(str(Path(sys.argv[1])/'route.py'))
lib=runpy.run_path('readers/linkage.py')
p=lib['Module'](Path('fixture/n150_platform_46d4_contract'))
m=lib['Module'](Path('fixture/n150_offscreen_review'))
p.edge(rt['P']+'saveOriginal',rt['P']+'adopt')
p.edge(rt['P']+'adopt',rt['P']+'resetCopy')
for mod,fn,test in [(p,rt['P']+'adopt',rt['mode']),(m,rt['D']+'seal',rt['handoff'])]:
    rows=mod.code[mod.function(fn)]
    rt['negatives'](test,rows,test(rows))
rt['retire_checks'](m)
print('HOST_FIXTURE route subset PASS')
PY
python3 -B "$here/gt14.py" readers fixture --fixture >gt14.log
tail -qn1 stores.log csb.log route.log gt14.log
echo 'HOST_FIXTURE NEGATIVE PASS NO_TARGET_EXECUTION NO_HARDWARE'
