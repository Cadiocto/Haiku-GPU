#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Observe the full joined synthetic cold-start route, including terminal faults."""
import collections
from pathlib import Path
import runpy
import sys

if not __debug__:
    raise RuntimeError('Assertions required')
tools = runpy.run_path(str(Path(__file__).with_name('test-route-tl10.py')))
legacy = Path(__file__).with_name('owner105-model-tl12.txt').read_text()
previous = tools['model_session'](legacy)
assert 'candidate_execution=BLOCKED' in previous.data[2]
assert 'reason=legacy_unsupported' in tools['parser']['kernel_refusal'](previous.data[1])
cases = Path(sys.argv[1]).read_text().split('TL13_CASE ')[1:]
keys = set()
counts = collections.Counter()
negative = 0
for block in cases:
    key = block.splitlines()[0]
    assert key not in keys
    keys.add(key)
    fields = dict(p.split('=') for p in key.split())
    state, case = int(fields['state']), int(fields['case'])
    try:
        verify = tools['model_session'](block)
        ledger, raw, main, early, route = verify.data
        x = dict(w.split('=') for w in ledger.splitlines()[0].split())
        mode = x['mode']
        counts[mode] += 1
        detail = tools['parser']['native_mode_summary'](ledger)
        assert detail.startswith('initial=legacy working=')
        if mode in ('leg_ok0', 'leg_ok1'):
            assert 'working=execlists disposition=native_park_closed final_ctl=' + mode[-1] in detail
        else:
            assert detail.endswith('final_ctl=unknown')
        assert 'grant source=kernel allocation=issued inventory=11776 eligible=136 pages=7 ranges=1 v=4' in route
        assert 'first=30 ' in route and 'span=5 saved=7 change=0 miss=0 last=0 tail=0' in route
        assert int(x['init_stop']) == int(case in (3, 32))
        if state in (0, 1) and case in (3, 4, 7, 32) and fields['injection'] == 'none':
            assert mode == ('leg_ok1' if case in (3, 7) else 'leg_ok0')
            assert 'candidate_execution=HARDWARE_PASSED' in main
            assert 'LOAD=1 Copy=1 Fill=1' in block and 'submitted_mask=3 verified_mask=3' in main
            assert 'dma_transition=RESTORED' in main and 'picture=equal' in main
            tools['_rejected'](tools['parser']['kernel_refusal'], raw)
            if case == 7 and not state:
                negative += tools['mutate_submission'](verify, [
                    ('mode=leg_ok1', 'mode='+bad) for bad in ('leg_exec', 'leg_init', 'legacy', 'unknown')])
        else:
            assert 'candidate_execution=HARDWARE_PASSED' not in main
            assert 'mode=' + mode in tools['parser']['kernel_refusal'](raw)
            if 2 <= state <= 5 or state == 8:
                assert mode == 'leg_init' and x['stage'] == 'admission'
                assert x['reason'] == {2:'mode_changed',3:'queue',4:'ring_mode',5:'binding',8:'binding'}[state]
                assert x['binding'] == ('0.activate.hws' if state in (5,8) else '0.activate.engine')
                assert 'dma_transition=NOT_STARTED' in main and 'candidate_execution=QUARANTINED' in main
                negative += tools['mutate_submission'](verify, [('mode=leg_init','mode=legacy')])
                if state != 2:
                    negative += tools['mutate_submission'](verify, [('mode=leg_init','mode=leg_exec')])
                if state == 2:
                    negative += tools['mutate_submission'](verify, [
                        ('stage=admission reason=mode_changed','stage=none reason=none'),
                        ('mode=leg_init','mode=leg_exec'), ('binding=0.activate.engine','binding=0'),
                        ('sq_restored=0','sq_restored=1'), ('ring=0','ring=1'),
                        ('binding=0.activate.engine','binding=1.activate.engine')])
            elif state in (6, 7):
                assert mode == 'legacy' and 'dma_transition=NOT_STARTED' in main
                assert 'engine_busy_before' not in main and 'legacy_unsupported' not in route
                if state in (6, 7):
                    negative += tools['mutate_submission'](verify, [('mode=legacy','mode=leg_exec')])
            elif fields['injection'] == 'clock':
                assert mode == 'leg_ok0' and x['cancel'] == '1' and x['pte'] == '7/7'
                if case == 7 and fields['word'] == '0':
                    negative += tools['mutate_submission'](verify, [
                        ('mode=leg_ok0','mode=legacy'), ('mode=leg_ok0','mode=leg_ok1')])
            else:
                assert mode == 'leg_exec' and 'candidate_execution=QUARANTINED' in main
                assert x['pte'] == '7/0'
                if state in (9, 10):
                    assert x['reason'] == 'csb' and x['stage'] == ('retirement' if state == 9 else 'park')
                    assert x['retired'] == ('0' if state == 9 else '1') and x['binding'] == '2'
    except Exception as exc:
        raise RuntimeError(key) from exc
assert len(keys) == 44 and counts == dict(leg_ok1=4, leg_ok0=14, leg_exec=19, leg_init=5, legacy=2), counts
assert negative == 23
print(f'PASS TL13 {len(keys)} sessions + TL12 control, 8 returns, 10 cancellations, '
      f'10 uncertain stores, 16 other refusals, {negative} contradictions rejected')
