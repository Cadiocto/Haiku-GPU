#!/usr/bin/env python3
"""Check an independent experiment. Model only. Never run guest code."""
from pathlib import Path
import sys
if not __debug__:
    raise SystemExit('assertions required')
base=Path(sys.argv[1]) if len(sys.argv)>1 else Path(__file__).resolve().parent
def read(name,version):
    data=(base/name).read_text().splitlines()
    rows=[dict(x.split('=') for x in l.split()[2:]) for l in data if l.startswith('REVIEW_15 ')]
    origins=[l for l in data if ' n150_origin ' in l]
    finals=[l for l in data if ' n150_final ' in l]
    assert len(rows)==len(origins)==len(finals)==19
    for i,(r,o,f) in enumerate(zip(rows,origins,finals)):
        point=i if i<17 else i-2
        assert int(r['point'])==point and int(r['sampled'])==(0 if not point else 2 if point<3 else 1)
        assert int(r['reg'],16)==(0x220d0 if i<=2 or i>=17 else 0x941c)
        assert int(r['val'],16)==(1 if i<=2 else 4)
        assert ' n150_origin tl='+str(version)+' ' in o
        assert ' outcome='+r['outcome']+' ' in f and ' verified='+r['verified']+' ' in f
        assert r['outcome']==('3' if not i or (version==14 and i<18) else '5')
        if not i:
            assert (r['rounds'],r['mode'],r['words'],r['loads'],r['verified'],r['pte'],r['released'],r['data'],r['sl'])==('2','1','4','1','3','7/7','1','0','0')
        if version==15:
            phase=(18,4,5,9,10,10,10,10,11,12,14,16,16,17,18,18,18,18,18)[i]
            kind=1 if not i else 6 if i<=2 else 7 if i<17 else 2
            raw=0 if not i else 1 if i<=2 else 4
            assert o.endswith(f' ctl={kind}{phase:02}{raw:08x} end')
            if i:
                setpte,words,loads,cleared=map(int,r['at'].split('/'))
                assert int(r['loads'])==loads==int(i>=9)
                assert int(r['words'])==words==min(4,max(0,i-4))
                assert r['pte']==f'{setpte}/{cleared}'
                assert r['released']=='0' and r['data']==r['sl']==str(int(i<14))
                assert int(r['verified'])==(3 if i>=14 else 0)
                if i<=2: assert int(r['rounds'])==i and r['mode']=='0'
    return rows
before=read('v2.log',14)
after=read('fixed.log',15)
for a,b in zip(before,after):
    assert all(a[k]==b[k] for k in ('point','reg','val','at'))
print('PASS independent model, normal pair preserved, 17 false successes in trial 2, 18/18 refusals on TL15, 5 after data release, no repeat LOAD')
