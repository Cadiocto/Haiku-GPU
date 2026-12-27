#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Replay collected Linux model sessions in the exact build's two analyzers."""
from pathlib import Path
import runpy,sys,collections,re
assert __debug__
root=Path(sys.argv[1]).resolve()
model=runpy.run_path(str(root/'tests/run002-probe-stack/test-route-tl10.py'))
cli=runpy.run_path(str(root/'experiments/run002/kernel/classify-candidate.py'))
prefix=Path(sys.argv[2])
for suf,marker,totals in (
    ('submit','TL11_CASE ',[780,20,8,4]),('return','TL10_BEGIN ',[25,84,20,4])):
    records=Path(str(prefix)+'.'+suf).read_text().split(marker)[1:]
    counts=collections.Counter()
    for block in records:
        status=re.findall('^candidate_execution=(\\w+) ',block,re.M)
        assert len(status)==1
        status=status[0]
        counts[status]+=1
        raw=''.join(row+'\n' for row in block.splitlines() if row.startswith('n150_sid='))
        try:
            trace=cli['kernel_refusal'](raw)
        except ValueError:
            assert status=='HARDWARE_PASSED',block.splitlines()[0]
        else:
            assert status!='HARDWARE_PASSED' and 'outcome='+status+' ' in trace
            assert '0x' not in trace and 'address' not in trace
        if '--full' in sys.argv:
            model['model_session'](block)
    assert counts==dict(zip(('QUARANTINED','FAILED','HARDWARE_PASSED','BLOCKED'),totals)),counts
    print(suf,len(records),'Linux model only',counts)
print('PASS all kernel rejections, no positive hardware verdict from kernel-only output')
