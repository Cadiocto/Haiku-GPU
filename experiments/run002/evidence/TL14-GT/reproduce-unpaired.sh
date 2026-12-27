#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# cd to the new source. Only narrow the Linux test vector list.
set -euo pipefail
export PYTHONDONTWRITEBYTECODE=1
unset PYTHONOPTIMIZE
out=$(realpath -m "${1:?new output directory}")
mkdir "$out"
git archive 5cd9f73a9e82338bdfeec57f44d892e739aa0559 | tar xf - -C "$out"
for version in prior current; do
 (
 test "$version" = current || cd "$out"
 export AUX="$out/$version"
 mkdir "$AUX"
 python3 -B - <<'PY'
from pathlib import Path
import os,subprocess
p=Path("tests/run002-vtd-native")
out=Path(os.environ["AUX"])
# Select the same first failing inputs as test-route-tl10.py and test-route-tl12.py.
text=(p/"tl11-submission.inc").read_text()
i=text.index("for (auto route:",text.index("static void run()"))
j=text.index('printf("PASS TL11 ',i)
(out/"one.inc").write_text(text[:i]+'''for (const auto& d:faults) if (!strcmp(d.name,"hwsp"))
            one(vaTest::Inherited,Valid,0,d);
        assert(cases==1);
        '''+text[j:])
(out/"one.cpp").write_text((p/"flow.cpp").read_text().replace('#include "tl11-submission.inc"','#include "one.inc"'))
commands=(p/"check.sh").read_text().split('unset TL13_OWNER105')[0].replace('"$h/flow.cpp"','"$AUX/one.cpp"').replace(' -O2 ',' -O0 ')
commands+='build_flow production\nTL11_SUBMIT=1 "$tmp/flow" >"$AUX/11.log"\nTL12_CAPTURE=1 "$tmp/flow" >"$AUX/12.log"\n'
subprocess.run(['bash','-c',commands],check=True)
PY
 )
done
python3 -B - "$out" <<'PY'
import sys, runpy, re
from pathlib import Path
old=Path(sys.argv[1])
p='tests/run002-probe-stack/test-route-tl10.py'
readers={'prior':runpy.run_path(str(old/p)), 'current':runpy.run_path(p)}
for test,tag in [(11,'TL11_CASE '),(12,'TL12_CAPTURE ')]:
 def load(v): return (old/v/f"{test}.log").read_text().split(tag)[1:]
 before,after=load('prior'),load('current')
 assert len(before)==len(after)==(1 if test==11 else 32)
 for a,b in zip(before,after):
    assert a==re.sub(r' gt=[0-9a-f]{11} end',' end',b), a.splitlines()[0]
 for source,blocks in [('prior',before),('current',after)]:
    for dest,impl in readers.items():
        for block in blocks:
            try: impl['model_session'](block)
            except ValueError as exc:
                assert source!=dest and str(exc)=='unpaired client and kernel telemetry',exc
            else: assert source==dest
        print(test,source,'->',dest,len(blocks),'matched' if source==dest else 'refused: unpaired client and kernel telemetry')
PY
