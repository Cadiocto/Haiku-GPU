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
park_checks = set()


def check_park(verify, phase, bad, *, original=None):
    """Keep the raw log and ROUTE identical so a mismatch cannot explain rejection."""
    _, raw, main, early, route = verify.data
    if original is not None:
        # A stop during the settle interval has both CTL samples, like phase 7.
        raw, route = (s.replace(f' reset={original}', f' reset={phase}') for s in (raw, route))
        assert 'route_capture=complete' in verify.capture(raw)[2]
        assert parser['validate_session_bundle'](main, early, route, raw) == 'QUARANTINED'
        assert f' reset={phase}' in parser['kernel_refusal'](raw)
    old, = [word for word in route.split() if word.startswith('park=')]
    log, trace = (s.replace(old, 'park=' + bad) for s in (raw, route))
    assert log != raw and trace != route
    assert 'route_capture=incomplete' in verify.capture(log)[2]
    tools['_rejected'](parser['validate_session_bundle'], main, early, trace, log)
    tools['_rejected'](parser['validate_session_bundle'], main, early, trace)
    tools['_rejected'](parser['kernel_refusal'], log)
    park_checks.add(phase)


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
    if state in (26, 27):
        assert 'candidate_execution=BLOCKED' in main and 'dma_transition=NOT_STARTED' in main
        assert 'mode=unknown ' in route and ' reason=engine ' in route
        assert 'sample=0 park=' + '0'*20 in route and 'cold ' not in route
        assert 'LOAD=0 Copy=0 Fill=0' in block and 'pte=0/0' in route and 'reserve=none' in route
        assert ('ctl=70200000008' if state == 26 else 'ctl=20100000004') in parser['kernel_refusal'](raw)
        continue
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
        assert f'cold csb_lo=7 csb_hi={entry>>8} eq_invalid=1 mask_all=0 reset=9 v=15' in route
        done = 8194 if case == 4 else 2
        assert row == f'csb raw={entry} seed=0 bind=0 load=0 done={done} tail=2 stop={done} exit=0 mask=0'
        positive.add((entry, case))
        if case == 7 and entry == 0x7007:
            # Keep raw and normalized reports identical. Only the invalid
            # REQUEST history distinguishes the negative case.
            assert 'park=1f33' in raw
            for ctl in ('20', '22', '23', '30', '32', '33'):
                changed, trace = (x.replace('park=1f33', 'park=1f'+ctl) for x in (raw, route))
                assert ('route_capture=complete' in verify.capture(changed)[2]) == (ctl != '23')
                if ctl == '23':
                    tools['_rejected'](parser['validate_session_bundle'], main, early, trace, changed)
                    tools['_rejected'](parser['validate_session_bundle'], main, early, trace)
                else:
                    assert parser['validate_session_bundle'](main, early, trace, changed) == 'HARDWARE_PASSED'
            frame, = [l for l in raw.splitlines(True) if ' n150_csb ' in l]
            for bad in ['', row+'\n'+row+'\n'] + [
                    row.replace(part, part.split('=')[0]+'='+value)+'\n'
                    for part in row.split()[1:] for value in ('3', '65537', '02')
                    if part != 'mask=0' or value != '3']:
                log = raw.replace(frame, ''.join(frame.replace(row, line) for line in bad.splitlines()))
                assert 'route_capture=incomplete' in verify.capture(log)[2]
                tools['_rejected'](parser['validate_session_bundle'], main, early, route.replace(row+'\n', bad), log)
                changes += 1
    else:
        assert 'candidate_execution=HARDWARE_PASSED' not in main
        assert 'mode=leg' in parser['kernel_refusal'](raw)
        if ' sample=1 park=' in route:
            phase = int(route.split(' reset=')[1].split()[0])
            if phase not in park_checks:
                # Well-formed observations from the wrong phase. In particular
                # states 2, 7 and 25 must reject dropped or premature samples.
                bad = ('1f330000ffffffff0000',) * 4 + (
                    '03330000000000000000', '0'*20, '01300000000000000000',
                    '01300000000000000000', '03330000000000000000', '0'*20)
                check_park(verify, phase, bad[phase])
                if phase >= 6:
                    park, = [word[5:] for word in route.split() if word.startswith('park=')]
                    check_park(verify, phase, park[:2]+'23'+park[4:])
                if phase == 7 and 6 not in park_checks:
                    check_park(verify, 6, bad[6], original=7)
                if phase == 9:
                    check_park(verify, phase, '1f310000ffffffff0000')
                    check_park(verify, phase, '1f330000000000000000')
                    check_park(verify, phase, '07337107000000000000')
        if 'cancel=1 ' in route:
            assert 'attempt=0' in route and 'pte=7/7' in route
            cancelled += 1
        if 'candidate_execution=QUARANTINED' in main:
            held += 1
        if state >= 25:
            step = [1, 1, 1, 2, 3, 4, 5, 7, 8, 8, 5, 5, 5, 4, 4, 5, 5, 5, 5, 7, 9, 5, 5, 5, 6, 8][state - 25]
            if state in (30, 31):
                assert ("ctl=70400000004" if state == 30 else "ctl=70500000004") in route
            if state in (38, 39):
                # READY loss and CAT now stop on the first ACK, before round 2.
                assert ("ctl=60400000001" if state == 38 else "ctl=20400000004") in route
            assert f' reset={step}\n' in route and 'attempt=0' in route and 'pte=0/0' in route
            assert 'dma_transition=NOT_STARTED' in main and 'LOAD=0 Copy=0 Fill=0' in block
            assert ('candidate_execution=QUARANTINED' in main) == (step != 1)
            if state == 34:
                assert 'binding=0.activate.csb' in route and 'reason=binding' in route
        elif state >= 15:
            assert 'mode=leg_init' in route and 'candidate_execution=QUARANTINED' in main
            assert 'attempt=0' in route and 'pte=0/0' in route
            assert 'dma_transition=NOT_STARTED' in main and 'seed=0 bind=65536' in route
            seed_failures += 1
assert park_checks == set(range(10))
assert (len(blocks), len(positive), cancelled, seed_failures, changes) == (75, 12, 5, 10, 28)
print(f'PASS TL14 75 sessions, 12 positive, 5 clean cancellations, {held} retained, '
      f'{seed_failures} post-seed failures, {changes} corrupt reports rejected, Linux model only')
