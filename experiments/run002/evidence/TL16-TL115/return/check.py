#!/usr/bin/env python3
"""Verify the complete matrix of model outcomes independently of the C++ assertions."""
from collections import Counter
from pathlib import Path
import sys
if not __debug__: raise SystemExit('normal Python assertions are required')
path=Path(sys.argv[1]) if len(sys.argv)>1 else Path(__file__).with_name('summary.log')
expected={(trial,fault,at) for trial in (7,3,4,32) for fault in range(8,31)
          for at in (2,3) if (fault,at) not in ((15,3),(13,2))}
counts=Counter()
for line in path.read_text().splitlines():
    marker,*fields=line.split()
    assert marker=='TLR'
    rec=dict(field.split('=',1) for field in fields)
    def nums(s): return tuple(int(rec[k]) for k in s.split())
    trial,fault,at=nums('trial fault at')
    expected.remove((trial,fault,at))
    rc,verdict,attempts,submitted,proved,verified,loads,pubs=nums('rc verdict attempts submitted proved verified loads pubs')
    counts[verdict]+=1
    assert (verdict==3)==(rc==0)==(rec['reason']=='NONE')
    if fault==15:
        assert verdict==3 and attempts==submitted==proved==verified==loads==pubs==3
    else:
        assert attempts==at and proved==verified+int(fault==10) and verified==at-1
        assert loads==at-int(fault in (14,20) or fault>=21)
        assert pubs==submitted==loads-int(fault==16)
        if fault==10:
            assert verdict==4 and rec['reason']=='GPU_DATA_MISMATCH'
        else:
            assert verdict==5
    held=verdict==5
    assert rec['pte']==('7/0' if held else '7/7')
    assert nums('released active data sl panel dma')==((0,1,1,1,0,4) if held else (1,0,0,0,1,3))
assert not expected and counts=={3:4,4:8,5:164}
print('PASS Linux model 176 unique sessions. 4 controls, 8 pixel mismatches with full release, 164 quarantines. 80 between-job changes stopped before the next LOAD.')
