#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Independent regression on the current provider. TL17-RESUME remains pinned separately.
set -euo pipefail
export LC_ALL=C PYTHONDONTWRITEBYTECODE=1
d=$(cd "$(dirname "$0")" && pwd -P)
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
# Compare the four unchanged historical fixtures. The fifth is the system under test.
ref=experiments/run002/evidence/TL17-RESUME/vtd/INPUTS.sha256
test "$(wc -l < "$ref")" -eq 5
grep -v "  experiments/run002/kernel/NativeTranslatedDma.cpp$" "$ref" >"$tmp/fixed"
test "$(wc -l < "$tmp/fixed")" -eq 4
sha256sum --quiet -c "$tmp/fixed"
sha256sum experiments/run002/kernel/{NativeTranslatedDma,NativeForcewake}.cpp
mkdir -p "$tmp/old/experiments"
cp -R src tests headers "$tmp/old/"
cp -R experiments/run002 "$tmp/old/experiments/"
python3 -B - "$tmp/old/experiments/run002/kernel/Platform46d4.cpp" <<'PY'
from pathlib import Path
import sys
p=Path(sys.argv[1])
s=p.read_text()
a="if (!gKernelShutdown && sGated && sConfirmed && sStatus.formatKnown) {"
if s.count(a)!=1: raise RuntimeError("unexpected raw condition")
p.write_text(s.replace(a,"if (!gKernelShutdown && sGated && sConfirmed) {"))
PY
( cd "$tmp/old" && bash tests/run002-vtd-native/check.sh ) > "$tmp/control" 2>&1 && {
    echo 'Regression was not detected'
    exit 1
} || rc=$?
test "$rc" -eq 1
bash tests/run002-vtd-native/check.sh > "$tmp/current" 2>&1 || { tail -10 "$tmp/current"; exit 1; }
python3 -B - "$tmp" <<'PY'
from pathlib import Path
import sys,re
p=Path(sys.argv[1])
for label,want in [('control','FAIL'),('current','PASS')]:
    log=(p/label).read_text().replace('\\n','\n')
    rows=[s[s.index(want+' prior fixture 9 '):] for s in log.splitlines() if want+' prior fixture 9 ' in s]
    if len(rows)!=1: raise RuntimeError((label,'missing prior fixture 9'))
    fields=dict(re.findall(r'(\w+)=(\S+)',rows[0]))
    expected=dict(expected='TABLE_ROUTE_LOST',expected_stage='prior_table_read',result='CLEANUP_PENDING',
                  retained='1',old_views='0',register_views='3',publication_ok='1',resources_ok='1',phase_ok='1')
    if label=='control':
        expected.update(first_failure='ROUTE_LEASE_LOST',failure_ok='0')
    else:
        expected.update(first_failure='TABLE_ROUTE_LOST',failure_stage='prior_table_read',failure_ok='1')
    if any(fields.get(k)!=v for k,v in expected.items()): raise RuntimeError((label,rows[0]))
    print(label,rows[0].strip())
print("PASS host fixture 9 distinguishes pre-format table loss from generic route loss.")
PY
