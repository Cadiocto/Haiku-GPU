#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Initial CSB diagnostics only, no addresses or authority in the observer."""
from pathlib import Path
import runpy
import sys

if not __debug__:
    raise RuntimeError('Assertions required')
tools = runpy.run_path(str(Path(__file__).with_name('test-route-tl10.py')))
parser = tools['parser']
channels = 'image hws csb sq engine pte root stop'.split()


def witnesses(check, changes, present=True, allowed=False):
    """Keep CLI, raw and ROUTE consistent, testing the observation order itself."""
    ledger, raw, main, early, route = check.data
    for before, after in changes:
        assert all(s.count(before) == 1 for s in (ledger, raw, main, route))
        ledger, raw, main, route = (s.replace(before, after) for s in (ledger, raw, main, route))
    if not present:
        frame, = [line for line in raw.splitlines(True) if ' n150_cold ' in line]
        row, = [line for line in route.splitlines(True) if line.startswith('cold ')]
        raw, route = raw.replace(frame, ''), route.replace(row, '')
        raw, route = (x.replace(' sample=1', ' sample=0') for x in (raw, route))
    elif 'mode=legacy ' in ledger:
        # A valid first cursor can still drift in the second UC sample.
        original, = [line for line in route.splitlines() if line.startswith('cold ')]
        stable = 'cold csb_lo=3 csb_hi=3 eq_invalid=1 mask_all=0 reset=0'
        raw, route = raw.replace(original, stable), route.replace(original, stable)
    _, _, captured = check.capture(raw, ledger)
    if allowed:
        assert captured == route and 'route_capture=complete' in route
        assert parser['validate_session_bundle'](main, early, route, raw) == 'FAILED'
        assert 'mode=legacy ' in parser['kernel_refusal'](raw)
    else:
        assert 'route_capture=incomplete' in captured
        tools['_rejected'](parser['validate_session_bundle'], main, early, route, raw)
        tools['_rejected'](parser['kernel_refusal'], raw)


expect = {0: (3, 3, 1, 0), 1: (3, 3, 0, 1), 2: (3, 3, 1, 0),
          12: (15, 240, 1, 0), 13: (2, 1, 1, 0)}
count = 0
for case in Path(sys.argv[1]).read_text().split('TL13_CASE ')[1:]:
    key = dict(x.split('=') for x in case.splitlines()[0].split())
    state = int(key['state'])
    lo, hi, eq, mask = expect.pop(state)
    check = tools['model_session'](case)
    ledger, raw, main, early, route = check.data
    row = f'cold csb_lo={lo} csb_hi={hi} eq_invalid={eq} mask_all={mask}'
    row += ' reset=0' if state in (12, 13) else ' reset=9'
    if state in (0, 1):
        row += ' v=14'
    assert route.splitlines().count(row) == raw.count(' n150_' + row + ' end') == 1
    if state in (12, 13):
        assert 'mode=legacy ' in ledger and 'binding=0.capture.csb' in ledger
        assert 'attempt=0' in ledger and 'pte=0/0' in ledger
        assert 'dma_transition=NOT_STARTED' in main
        assert 'candidate_execution=FAILED' in main
    if state in (12, 13, 2):
        assert row in parser['kernel_refusal'](raw)
    else:
        assert 'mode=leg_ok1 ' in ledger and 'candidate_execution=HARDWARE_PASSED' in main
    changes = [row.replace('csb_lo='+str(lo), 'csb_lo=256'),
               row.replace('csb_hi='+str(hi), 'csb_hi=0'+str(hi)),
               row.replace('mask_all='+str(mask), 'mask_all=2'),
               row.replace('eq_invalid='+str(eq), 'eq_invalid=-1')]
    if state in (0, 1, 2):
        changes.extend([row.replace('csb_lo=3', 'csb_lo=4'),
                        row.replace('csb_lo=3 csb_hi=3', 'csb_lo=12 csb_hi=12')])
    frame, = [line for line in raw.splitlines(True) if ' n150_cold ' in line]
    for copies in (0, 2):
        tampered = raw.replace(frame, frame * copies)
        _, _, captured = check.capture(tampered)
        assert 'route_capture=incomplete' in captured
        tools['_rejected'](parser['validate_session_bundle'], main, early,
                           route.replace(row+'\n', (row+'\n')*copies), tampered)
        if state in (12, 13, 2):
            tools['_rejected'](parser['kernel_refusal'], tampered)
        count += 1
    if state == 12:
        # Capture.Image precedes the sample. Capture.Engine has two
        # sites straddling it. Only Activate.Engine can report revocation.
        for phase in ('capture', 'activate'):
            for why in channels:
                for present in (False, True):
                    for reason in ('engine', 'owner'):
                        fault = phase + '.' + why
                        valid = ((present and why in ('hws', 'csb', 'sq', 'engine'))
                                 or (not present and fault in ('capture.image', 'capture.engine')))
                        valid &= reason == 'engine' or fault == 'activate.engine'
                        witnesses(check, [('binding=0.capture.csb', 'binding=0.' + fault),
                                          ('reason=engine ', 'reason=' + reason + ' ')], present, valid)
                        count += not valid
    for changed in changes:
        tampered = raw.replace(row, changed)
        _, _, captured = check.capture(tampered)
        assert 'route_capture=incomplete' in captured
        tools['_rejected'](parser['validate_session_bundle'], main, early, route.replace(row, changed), tampered)
        if state in (12, 13, 2):
            tools['_rejected'](parser['kernel_refusal'], tampered)
        count += 1
legacy = tools['model_session'](Path(__file__).with_name('owner105-model-tl12.txt').read_text())
ledger, raw, main, early, route = legacy.data
frame, = [line for line in raw.splitlines(True) if ' n150_submission ' in line]
fake = 'cold csb_lo=3 csb_hi=3 eq_invalid=1 mask_all=0'
tampered = raw.replace(frame, frame + frame.partition(' n150_submission ')[0] + ' n150_' + fake + ' end\n')
assert 'route_capture=incomplete' in legacy.capture(tampered)[2]
tools['_rejected'](parser['kernel_refusal'], tampered)
tools['_rejected'](parser['validate_session_bundle'], main, early,
                   route.replace('\ntiming ', '\n'+fake+'\ntiming '), tampered)
count += 1
late, = [case for case in Path(sys.argv[2]).read_text().split('TL13_CASE ')[1:]
         if case.startswith('case=7 state=0 injection=late_wait word=0\n')]
guard = tools['model_session'](late)
assert 'mode=leg_exec ' in guard.data[0] and 'pte=7/0 ' in guard.data[0]
for why in channels:
    witnesses(guard, [('binding=2', 'binding=2.capture.' + why)])
    count += 1
assert not expect and count == 98
print(f'PASS TL13 cold CSB 5 sessions, 2 invalid cursors left untouched, {count} contradictions rejected')
