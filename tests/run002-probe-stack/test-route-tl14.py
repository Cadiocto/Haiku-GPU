#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Replay Linux model observations. Never infer hardware results from these SID fixtures."""
from pathlib import Path
import runpy
import sys

if not __debug__:
    raise RuntimeError("Enable assertions")
tools = runpy.run_path(str(Path(__file__).with_name('test-route-tl10.py')))
parser = tools['parser']
blocks = Path(sys.argv[1]).read_text().split('TL13_CASE ')[1:]
positive = set()
changes = cancelled = held = seed_failures = 0
for block in blocks:
    key = block.splitlines()[0]
    fields = dict(p.split('=') for p in key.split())
    state, case = int(fields['state']), int(fields['case'])
    try:
        verify = tools['model_session'](block)
    except Exception:
        print(key, block[:1600])
        raise
    ledger, raw, main, early, route = verify.data
    assert 'grant source=kernel allocation=issued inventory=11776 eligible=138 pages=7 ranges=1 v=4' in route
    assert 'scan4 z=0 np=253 p=11523 guard=23 deny=11615 same=0 run=1 free=138 span=5 saved=7' in route
    assert 'ggtt=leased checked=512 zero=0 occupied=512 unstable=0 unavailable=0 longest=0 metadata=253' in route
    assert 'allowed=1 tried=1 first=30 selected=30' in route
    if state not in (12, 13):
        assert 'cold csb_lo=7 csb_hi=' in route and 'eq_invalid=1 mask_all=0' in route
    if state == 0 and case in (7, 4, 3, 32) and fields['injection'] == 'none':
        assert 'candidate_execution=HARDWARE_PASSED' in main
        assert 'submitted_mask=3 verified_mask=3' in main and 'copy=8/0 fill=8/0' in raw
        assert 'LOAD=1 Copy=1 Fill=1' in block and 'words=4 attempt=1 posted=1 retired=1' in route
        assert 'pte=7/7 cancel=0 sq_restored=1 ring=1 binding=1' in route
        assert 'dma_transition=RESTORED' in main and 'picture=equal' in main
        assert 'reserve=released' in route and 'cleanup_status=OK' in main
        row, = [l for l in route.splitlines() if l.startswith('csb ')]
        entry = int(row.split()[1][4:])
        assert entry in (0x7007, 7, 0x0707)
        assert f'cold csb_lo=7 csb_hi={entry>>8} eq_invalid=1 mask_all=0 v=14' in route
        assert row == f'csb raw={entry} seed=2827 bind=2827 load=2827 done=2817 tail=1 stop=2817 exit=2827 mask=0'
        positive.add((entry, case))
        if case == 7 and entry == 0x7007:
            frame, = [l for l in raw.splitlines(True) if ' n150_csb ' in l]
            for bad in ['', row+'\n'+row+'\n'] + [
                    row.replace(part, part.split('=')[0]+'='+value)+'\n'
                    for part in row.split()[1:] for value in ('2', '65537', '02')
                    if part != 'mask=0' or value != '2']:
                log = raw.replace(frame, ''.join(frame.replace(row, line) for line in bad.splitlines()))
                assert 'route_capture=incomplete' in verify.capture(log)[2]
                tools['_rejected'](parser['validate_session_bundle'], main, early, route.replace(row+'\n', bad), log)
                changes += 1
    else:
        assert 'candidate_execution=HARDWARE_PASSED' not in main
        assert 'mode=leg' in parser['kernel_refusal'](raw)
        if 'cancel=1 ' in route:
            assert 'attempt=0' in route and 'pte=7/7' in route
            cancelled += 1
        if 'candidate_execution=QUARANTINED' in main:
            held += 1
        if state >= 15:
            assert 'mode=leg_init' in route and 'candidate_execution=QUARANTINED' in main
            assert 'attempt=0' in route and 'pte=0/0' in route
            assert 'dma_transition=NOT_STARTED' in main and 'seed=2827 bind=65536' in route
            seed_failures += 1
assert (len(blocks), len(positive), cancelled, seed_failures, changes) == (49, 12, 5, 10, 28)
print(f'PASS TL14 49 sessions, 12 positive, 5 clean cancellations, {held} retained, '
      f'{seed_failures} post-seed failures, {changes} corrupt reports rejected, Linux model only')
