#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Cross-check the semantic MMIO witness, CLI ledger and same-session syslog."""
import re
import runpy
import sys
from pathlib import Path

if not __debug__:
    raise RuntimeError("Enable assertions")
model = runpy.run_path(str(Path(__file__).parents[1] / 'run002-probe-stack/test-route-tl10.py'))['check_guard_reports']
faults = {
    'guc':'engine', 'guc_dma':'engine', 'eq_valid':'queue',
    'ring':'ring_valid', 'queue':'active', 'eir':'eir', 'not_idle':'idle_lost',
    'mode':'mode_changed', 'hwsp':'hwsp', 'stop':'stopped', 'esr':'esr',
    'cursor':'csb', 'active':'queue', 'unreadable':'unreadable', 'active1':'queue',
    'pending_load':'queue', 'two_pending_loads':'queue', 'mode_drift':'mode_changed',
    'start':'ring_start', 'head':'ring_head', 'tail':'ring_tail', 'cursor_read':'csb',
    'cursor_write':'csb', 'hwsp_mmio':'hwsp', 'csb_tail':'csb', 'csb_entry':'csb',
    'nonce':'content', 'sq7':'sq_changed', 'sq_high':'sq_changed', 'neighbour':'pte',
    'owner':'owner', 'leave':'owner', 'clock':'clock',
    **{'pte_'+s:'pte' for s in ('ring','hwsp','evidence','ctx0','ctx1','ctx2','ctx3')}
}
expected = {(r,m,i,f) for r in (1,2) for m in (1,3) for i in range(5) for f in faults}
expected.update((r,m,4,'control') for r in (1,2) for m in (1,2,3,32))
expected.update((r,m,0,'legacy') for r in (1,2) for m in (4,7))
count = len(expected)
blocks = Path(sys.argv[1]).read_text().split('TL11_CASE ')[1:]
for block in blocks:
    r, m, i, name = re.fullmatch(r'route=(\d+) mode=(\d+) step=(\d+) check=(\w+)', block.splitlines()[0]).groups()
    key = r,m,i,name = int(r),int(m),int(i),name
    expected.remove(key)
    (sid, body), = re.findall(r'^n150_sid=([a-f0-9]{32}) n150_submission (.+) end$', block, re.M)
    assert re.findall('^submission_v1=valid (.+)$', block, re.M) == ['sid='+sid+' '+body], key
    x = dict(w.split('=') for w in body.split())
    pos, cancel, legacy = name=='control', name=='clock', name=='legacy'
    words = i+int(name=='leave' and i!=4)
    load = int(pos or (i==4 and name=='leave'))
    assert x['init_stop']==str(int(m in (3,32))) and x['mode']==('legacy' if legacy else 'execlists'), key
    assert (x['words'], x['attempt'], x['posted'], x['retired'])==tuple(map(str,(words,load,int(pos),int(pos)))), key
    assert x['pte']==('0/0' if legacy else '7/7' if pos or cancel else '7/0'), key
    assert x['cancel']==str(int(cancel)) and x['sq_restored']==str(int(pos or cancel)), key
    if legacy:
        assert 'TL11_GUARD' not in block and x['reason']=='legacy_unsupported' and x['stage']=='admission', key
    else:
        wrote=int(pos or name=='leave')
        assert f'TL11_GUARD step={i} check={name} wrote={wrote} words={words} loads={load}\n' in block, key
        stage='none' if pos else 'posting' if load else 'before_load' if i==4 else 'descriptor' if i else 'first_word'
        reason='none' if pos else 'no_receipt' if load else faults[name]
        assert (x['stage'],x['reason'])==(stage,reason), (key,x)
    if pos or cancel:
        assert x['stop']==x['idle']==x['ring']==x['binding']=='1', key
assert not expected, expected
model(blocks)
print(f'PASS TL11 {count} semantic MMIO captures and matching SID, shell/Python bundles')
