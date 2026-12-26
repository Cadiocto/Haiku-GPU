#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Check joined driver and CLI output on a Linux-only synthetic display and DMA model."""
from pathlib import Path
import runpy
import sys

assert __debug__
root = Path(__file__).resolve().parents[2]
validator = runpy.run_path(str(root / 'experiments/run002/kernel/classify-candidate.py'))
trace = Path(sys.argv[1]).read_text()
faults = ('ring', 'hwsp', 'evidence', 'ctx0', 'ctx1', 'ctx2', 'ctx3')
published = ('first', 'second', 'last', 'holes', 'guard', 'short', 'bad_copy', 'bad_fill', 'cleanup', 'pte_held')
cases = (*published, 'full', 'guard_only', 'fragmented', 'six', 'metadata', 'unreadable', 'denied',
         'map_fail', 'late', *faults)
chunks = trace.split('TL05_WINDOW ')
assert not chunks[0] and len(chunks) == len(cases) + 1
for case, chunk in zip(cases, chunks[1:]):
    lines = chunk.splitlines()
    assert lines[0] == case

    def extract(key):
        rows = [line.split()[1:] for line in lines if line.startswith(key + ' ')]
        assert len(rows) == 1, (case, key, rows)
        values = dict(item.split('=', 1) for item in rows[0])
        assert len(values) == len(rows[0]), (case, key, values)
        return values

    final = extract('n150_final')
    prep = extract('n150_prepare')
    platform = extract('n150_platform_final')
    execution = extract('n150_execution_final')
    timing = extract('n150_timing')
    window = extract('n150_windows')
    terminal = extract('TL05_JOIN')
    sent = case in published
    cleanup = case in ('cleanup', 'pte_held')
    selected = sent or case in faults
    mask = {'bad_copy': 2, 'bad_fill': 1}.get(case, 3 if sent else 0)
    allowed = 8 if case in ('first', 'second', 'last', 'full') else 0 if case == 'denied' else 2
    if case == 'guard_only':
        allowed = 1
    tried = 1 if case in ('first', 'late') else 2 if case == 'second' else allowed
    expected_id = {'first': '127', 'last': '24', 'holes': '96'}.get(case, '126' if selected else 'none')
    skip = {'first': 'none', 'denied': 'no_grant', 'late': 'deadline', 'guard': 'protected', 'guard_only': 'protected', 'short': 'no_extras'}.get(case, 'no_context')
    reserve = 'retained' if cleanup else 'released' if selected else 'none'
    if case in ('unreadable', 'denied', 'map_fail', 'late'):
        reserve = 'denied'
    first = '126' if case == 'holes' else '127' if tried else 'none'
    assert window == dict(allowed=str(allowed), tried=str(tried), first=first,
                          selected=expected_id, skip=skip, reserve=reserve), (case, window)
    changes = '7' if sent else '0'
    assert terminal == dict(case=case, maps=str(tried), words='4' if sent else '0',
                            loads=str(int(sent)), installs=changes, restores=changes,
                            released=str(int(not cleanup))), (case, terminal)

    # These are per-window counters. The seven free slots in the second or
    # last candidate must never include the first 512 entries in this row.
    expected = {
        'first': ('ready', 512, 512, 0, 0, 512, 0),
        'guard_only': ('ready', 512, 7, 505, 0, 6, 0),
        'full': ('no_context', 512, 0, 512, 0, 0, 0),
        'fragmented': ('no_context', 512, 384, 128, 0, 3, 0),
        'six': ('no_extras', 512, 6, 506, 0, 6, 0),
        'metadata': ('no_context', 512, 0, 512, 0, 0, 512),
        'unreadable': ('pte_unavailable', 451, 450, 0, 1, 450, 0),
        'denied': ('not_run', 0, 0, 0, 0, 0, 0),
        'map_fail': ('not_run', 0, 0, 0, 0, 0, 0),
        'late': ('not_run', 0, 0, 0, 0, 0, 0),
    }.get(case, ('ready', 512, 7, 505, 0, 4, 505))
    keys = ('ggtt', 'checked', 'zero', 'occupied', 'unavailable', 'longest', 'metadata')
    assert tuple(prep[k] for k in keys) == tuple(map(str, expected)) and prep['unstable'] == '0', (case, prep)
    if sent:
        assert prep['preflight'] == prep['reason'] == 'ready'
    elif case in ('full', 'guard_only', 'fragmented', 'six', 'metadata'):
        assert prep['reason'] == 'plan_ggtt' and prep['preflight'] == 'ready'
    elif case in faults:
        assert prep['reason'] == 'pte_original' and prep['preflight'] == 'ready'
    else:
        assert prep['reason'] == {'unreadable': 'discover', 'denied': 'no_grant',
                                  'map_fail': 'map_failed', 'late': 'search_deadline'}[case]
        assert prep['preflight'] == 'ggtt'

    assert list(timing) == ['start_us', 'prepare_us', 'submit_us', 'poll_us', 'return_us', 'budget_us']
    assert all(v.isascii() and v.isdigit() for v in timing.values())
    start, prepare, submit, poll, end, budget = map(int, timing.values())
    assert budget == 90000 and 0 < start <= prepare <= end <= start + int(final['elapsed_us'])
    assert (prepare <= submit <= poll <= end if sent else submit == poll == 0)
    assert (end - prepare >= 400000) == (case == 'late')

    at, = [i for i, line in enumerate(lines) if line.startswith('platform_v1=')]
    rows = lines[at:at + 6]
    assert lines[at + 6] == 'candidate CLI rc=0'
    v1, v2, v3, v4, panel, job = validator['_joined'](rows)
    assert v1['picture'] == 'equal' and panel['cause'] == 'none'
    assert extract('n150_scanout_final') == dict(cause='0')
    assert extract('n150_cache_final') == dict(v4='1', valid_flags=v4['valid_flags'],
                                              reason=v4['reason'], stage=v4['stage'])
    assert extract('n150_cleanup_final') == dict(cleanupReported='1', status=v3['cleanup_native_status'])
    assert v3['cleanup_status'] == ('FAILED' if cleanup else 'OK')
    assert platform == dict(first=v2['first_failure'], stage=v2['failure_stage'], native=v2['native_status'],
                            phase=v1['phase'], dma=v2['dma_transition'], picture='1')
    assert execution == dict(merged='1', gpu='RETIRED' if sent else 'NONE',
                             verification='COMPLETE' if mask == 3 else 'PARTIAL' if mask else 'NONE')
    assert execution['gpu'] == v2['gpu_submission'] and execution['verification'] == v2['verification']
    assert job['submitted_mask'] == final['submitted'] == ('3' if sent else '0')
    assert job['verified_mask'] == final['verified'] == str(mask)
    for field in ('startup', 'teardown', 'elapsed_us'):
        assert job[field] == final[field]
    for field, key in (('copy', 'copy'), ('fill', 'color_fill')):
        assert final[field] == job[key + '_status'] + '/' + job[key + '_result']
        if sent:
            assert final[field] == ('9/6' if case == 'bad_' + field else '8/0')
        else:
            assert final[field] == ('4/1' if case in faults else '1/1')
    outcome = job['candidate_execution']
    if cleanup:
        assert outcome == 'QUARANTINED' and platform['first'] == 'CLEANUP_FAILED'
    elif sent and mask == 3:
        assert outcome == 'HARDWARE_PASSED' and platform['first'] == 'NONE'
    elif sent:
        assert outcome == 'FAILED' and platform['first'] == 'GPU_DATA_MISMATCH'
    else:
        assert outcome == ('FAILED' if case in faults else 'BLOCKED')
        assert platform['first'] == 'APERTURE_UNAVAILABLE'
    assert platform['dma'] == ('RESTORED' if sent else 'NOT_STARTED')
    assert final['outcome'] == {'HARDWARE_PASSED': '3', 'QUARANTINED': '5',
                                'BLOCKED': '1', 'FAILED': '4'}[outcome]
    assert lines.count('PANEL returned -> separate RW clone -> rotated tile -> revoke and release') == int(not cleanup)
    validator['validate_capture']([validator['EXACT'], 'probe_only simulated=1',
        f'candidate_observation=bounded first={outcome} samples=1 saw_running=0 last={outcome} end=terminal',
        *rows, 'capture_stage=final early=recorded', 'n150_report_exit=0', 'candidate_report_exit=0', 'capture=complete'])
print(f'PASS TL05 {len(cases)} joined synthetic GGTT sessions, one LOAD per pair, independent Copy/Fill. Hardware NOT RUN.')
