"""Check the two TL14 F6 model transcripts without running a compiler."""
import sys
import re
from pathlib import Path
if not __debug__ or len(sys.argv)!=3:
    raise SystemExit('python3 -B compare.py before.log after.log')
def rows(name, mode):
    raw=Path(name).read_text().splitlines()
    assert raw[-1]=='Host-only edge cases observed 27 '+mode
    data={}
    for line in raw:
        if ' EDGE ' not in line: continue
        label=line.split()[0]
        assert label not in data
        f={k:int(v) for k,v in re.findall(r'(\w+)=(\d+)',line)}
        assert f['var']==len(data)
        assert f['loads']<=1
        data[label]=(line, f)
    assert len(data)==27
    return data
a=rows(sys.argv[1],'observe')
b=rows(sys.argv[2],'strict')
assert a.keys()==b.keys()
changed={k for k in a if a[k]!=b[k]}
assert changed=={'reset_gt','switch_gt','gt_fault','gt_unreadable'},changed
for k in sorted(changed):
    pre,p=a[k]
    post,q=b[k]
    assert pre.endswith(' HARDWARE_PASSED') and p['verified']==3 and p['loads']==1
    assert post.endswith(' QUARANTINED') and not q['verified'] and q['held']==1 and q['returned']==0
    assert q['loads']==int(k in ('gt_fault','gt_unreadable'))
    assert q['rounds']==(1 if k=='reset_gt' else 2)
    if not q['loads']: assert q['stores']==0
    print(k, 'model PASS -> QUARANTINED, loads', q['loads'])
for k in ['control','el_18001','gt_no_valid','combined']:
    line,f=b[k]
    assert line.endswith(' HARDWARE_PASSED') and 'pair=1/1' in line
    assert f['loads']==1 and f['verified']==3 and f['returned']==7 and not f['held']
assert b['reset_ring'][1]['rounds']==1 and b['reset_ring'][1]['loads']==0
assert all(b[k][0].endswith(' QUARANTINED') for k in ('el_missing','eir'))
print('PASS: 4 changed as expected, 23 unchanged. Linux model only.')
