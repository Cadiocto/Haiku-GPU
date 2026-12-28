#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Run from repository root. Reuse the real-service Linux fixture only.
set -euo pipefail
export LC_ALL=C PYTHONDONTWRITEBYTECODE=1
d=$(cd "$(dirname "$0")" && pwd -P)
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
sha256sum --quiet -c "$d/INPUTS.sha256"
export TL17_SRC="$d"
python3 -B - "$tmp" <<'PY'
from pathlib import Path
import sys
out=Path(sys.argv[1])
m=Path('tests/run002-m2')
def change(s,a,b):
    if s.count(a)!=1: raise RuntimeError(a)
    return s.replace(a,b)
v=(m/'verdict.inc').read_text()
v=change(v,'else if (scenario16==C::Desktop) assert(loads==1783);',
'''else if (scenario16==C::Desktop) {
    extern unsigned tl17Expected;
    assert(tl17Expected>0 && loads==3+tl17Expected);
}''')
(out/'verdict.inc').write_text(v)
c=(m/'client.cpp').read_text()
a='if (lastStatus==B_OK && c->operation==N150_RENDER_READ) timing.reads+=c->size;'
c=change(c,a,a+'''
    extern bool tl17LoseReply;
    if (tl17LoseReply && blt && lastStatus==B_OK) {
        tl17LoseReply=false;
        return -1;
    }''')
(out/'client.cpp').write_text(c)
s=(m/'check.sh').read_text()
s=change(s,'cd "$(dirname "$0")/../.."',':')
s=change(s,'work=$(mktemp -d)','work=$(dirname "$0")')
s=change(s,'trap \'rm -rf "$work"\' EXIT',':')
s=change(s,'    python3 -B tests/run002-m2-desktop/emit.py "$work"','    :')
s=change(s,'tests/run002-m2-desktop/service.cpp','"$TL17_SRC/batch.cpp"')
s=change(s,'"$m/client.cpp"','"$work/client.cpp"')
(out/'build.sh').write_text(s)
PY
bash "$tmp/build.sh" --desktop >"$tmp/model.log" 2>&1 || { tail -15 "$tmp/model.log"; exit 1; }
grep -E '^(TL17 |M2 result=|PASS M2 Linux model --desktop)' "$tmp/model.log"
grep -q '^PASS M2 Linux model --desktop runs=1' "$tmp/model.log"
