#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Check archived Linux results and recalculate nearest-rank percentiles."""
import csv
import lzma
from pathlib import Path

if not __debug__:
    raise RuntimeError("Enable assertions")
root = Path(__file__).resolve().parent
assert (root/'full.rc').read_text().splitlines() == [
    'run-bcs0-host-tests rc=0','run-host-tests rc=0','cp35 rc=0']
for name in ['run-bcs0-host-tests','run-host-tests','cp35']:
    log = lzma.open(root/(name+'.log.xz'),'rt').read()
    if name == 'cp35':
        expected = ['CP35_PATHS_OK manifest_entries=221 review_inputs=5',
                    'frozen input blobs matched: 221','all seven independent simulated refusals observed']
    else:
        expected = ['PASS queue horizon 28561 keys, 371293 starts',
                    'PASS TL11 812 model sessions','PASS TL12 624 linked sessions',
                    'PASS TL13 44 sessions','PASS TL14 75 sessions',
                    'PASS TL15 RESET_CTL 134 model sessions, 17 controls, 117 refusals',
                    '112 damaged, historical or mixed records rejected']
        if name == 'run-bcs0-host-tests':
            expected.append('CP37D_BCS0_HOST_QUALIFICATION=PASS')
        else:
            expected.extend(['PASS TL14 host scroll 81 shifts','PASS TL14 host front order 90/270',
                             'PASS TL09 render service signed clocks'])
    for marker in expected:
        assert marker in log,(name,marker)
    print('PASS',name,len(expected),'markers')
with (root/'host-frame.csv').open() as f:
    rows=list(csv.DictReader(f))
assert len(rows)==960
lines=(root/'host-frame.log').read_text().splitlines()
for a in (90,270):
    series=[r for r in rows if int(r['rotation'])==a]
    assert [int(r['id']) for r in series]==list(range(480))
    for k,n in [('all',480),('full',120),('partial',360)]:
        selected=[r for r in series if k=='all' or r['kind']==k]
        assert len(selected)==n
        def pcts(key):
            times=sorted(int(r[key]) for r in selected)
            assert times[0]>0
            return '/'.join(str(times[(p*n-1)//100]//1000) for p in (50,95,99))
        over=sum(int(r['wall_ns'])>16667000 for r in selected)
        record=(f'HOST_RAM {a} {k} exact {n} us_p50/p95/p99 {pcts("wall_ns")} '
                f'draw+publish_cpu_us {pcts("work_cpu_ns")} over_16667us {over}')
        assert record==lines.pop(0)
assert not lines
print('PASS 960 host timings, both rotations, full and partial. No panel or GPU.')
