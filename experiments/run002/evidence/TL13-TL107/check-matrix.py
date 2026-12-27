# SPDX-License-Identifier: MIT
"""TL13 / 107. Read only the extra host model output, never a user's device."""
from pathlib import Path
from itertools import product
import sys
import re
if not __debug__: raise RuntimeError('Assertions required')
raw=Path(sys.argv[1]).read_text()
groups=raw.split('TL_CSB ')[1:]
assert len(groups)==12
coverage=set()
success=held=0
for index,group in enumerate(groups):
    c=int(group.splitlines()[0])
    assert c==index
    samples=group.split('TL13_CASE ')[1:]
    assert len(samples)==10
    for sample in samples:
        mode,state=map(int,re.match(r'case=(\d+) state=(\d+) injection=none word=0\n',sample).groups())
        item=(c,mode,state)
        assert item not in coverage
        coverage.add(item)
        assert sample.count(f'n150_cold csb_lo={c} csb_hi={c} ')==1,item
        assert 'allocation=issued inventory=11776 eligible=136 pages=7 ranges=1 v=4' in sample
        assert sample.count('candidate_execution=')==1 and sample.count('n150_submission ')==1
        if state in (0,1):
            stop=int(mode in (3,32))
            ctl=int(mode in (7,3))
            assert f'csb_hi={c} eq_invalid={1-state} mask_all={state}' in sample,item
            assert f'n150_submission mode=leg_ok{ctl} init_stop={stop} stage=none reason=none words=4 attempt=1 posted=1 retired=1 ' in sample,item
            for key in ('candidate_execution=HARDWARE_PASSED','submitted_mask=3 verified_mask=3','LOAD=1 Copy=1 Fill=1','submitted=3 verified=3 copy=8/0 fill=8/0','n150_proof load=1 restored=7 index=30','sq_restored=1 ring=1 binding=1','gpu=RETIRED verification=COMPLETE','pte=7/7 cancel=0','dma=RESTORED picture=1','cleanupReported=1 status=0','reserve=released'):
                assert key in sample,(item,key)
            success+=1
        else:
            assert state in (2,14) and mode==7
            for key in ('candidate_execution=QUARANTINED','mode=leg_init','words=0 attempt=0 posted=0 retired=0','submitted_mask=0 verified_mask=0','LOAD=0 Copy=0 Fill=0','dma=NOT_STARTED','pte=0/0','reason='+('mode_changed' if state==2 else 'queue')):
                assert key in sample,(item,key)
            held+=1
assert coverage==set(product(range(12),(3,4,7,32),(0,1)))|set(product(range(12),(7,),(2,14)))
print('HOST ONLY. Matched cursors 0..11. Verified positives',success,'adoption failures without LOAD',held)
