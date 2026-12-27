#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Disallow a release or a LOAD with a changed semaphore operand."""
import runpy
import sys
from pathlib import Path

if not __debug__:
    raise RuntimeError('Assertions required')
tools = runpy.run_path(str(Path(__file__).with_name('test-route-tl10.py')))
seen = set()
for case in Path(sys.argv[1]).read_text().split('TL13_CASE ')[1:]:
    key = dict(x.split('=') for x in case.splitlines()[0].split())
    word = int(key['word'])
    kind = key['injection']
    reason = dict(preempt='content', late_wait='content', late_owner='owner', late_wake='owner', late_tes='owner',
                  late_pte='pte', late_neighbour='pte', late_sq='sq_changed', late_stop='stopped')[kind]
    assert word in range(5) and (word, kind) not in seen
    seen.add((word, kind))
    ledger, raw, main, early, route = tools['model_session'](case).data
    stage = 'first_word' if not word else ('before_load' if word == 4 else 'descriptor')
    assert all(f'stage={stage} reason={reason} words={word} attempt=0 posted=0 retired=0' in row
               for row in (ledger, raw, main, route, tools['parser']['kernel_refusal'](raw)))
    assert 'candidate_execution=QUARANTINED' in main and 'mode=leg_exec' in ledger
    assert 'pte=7/0' in main and 'submitted_mask=0 verified_mask=0' in main
    if reason == 'content':
        assert 'binding=2' in ledger
assert len(seen) == 45
print('PASS TL13 45 final permission and state checks, all 5 guarded stores withheld, no LOAD or release')
