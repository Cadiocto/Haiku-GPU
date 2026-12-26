#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Observe model sessions in sh. Recheck even rejected scans in a complete Python bundle."""
from pathlib import Path
import re
import runpy
import shlex
import subprocess
import sys
import tempfile

if not __debug__:
    raise RuntimeError("Run without Python optimization")
kernel = Path(__file__).resolve().parents[2] / 'experiments/run002/kernel'
parser = runpy.run_path(str(kernel / 'classify-candidate.py'))
observer = (kernel / 'live-capture-bcs0.sh').read_text()
counts = [0, 0]


def session(trace, marker, key):
    case, = [c for c in Path(trace).read_text().split(marker)[1:] if c.startswith(key + '\n')]
    rows = case.splitlines()
    ledger = '\n'.join(r for r in rows if r.startswith(('platform_v1', 'platform_v2',
        'platform_v3', 'cache_policy_v4', 'scanout_detail_v1', 'candidate_execution='))) + '\n'
    state = re.search(r'candidate_execution=(\w+)', ledger)[1]
    sid = re.search(r'n150_sid=([0-9a-f]{32}) n150_final ', case)[1]
    rc = re.search(r'JOIN \S+ rc=(-?\d+) ', case)[1]
    frames = [f'n150_sid={sid} n150_route stage=exercise_enter end',
              f'n150_sid={sid} n150_route stage=exercise_return status={rc} end']
    frames.extend(r for r in rows if r.startswith('n150_sid='))
    syslog = ''.join('KERN: ' + r + '\n' for r in frames)

    def capture(raw):
        with tempfile.TemporaryDirectory() as work:
            folder = Path(work)
            for name, body in [('n150-report', 'cat probe'),
                               ('n150-candidate-report', 'cat early >&3; cat ledger'),
                               ('finddir', 'pwd')]:
                path = folder / name
                path.write_text('#!/bin/sh\ncd ' + shlex.quote(work) + '\n' + body + '\n')
                path.chmod(0o700)
            tag = f'candidate_session_v1={sid}\n'
            (folder/'probe').write_text('RENKU-N150 RUN002 read-only report v5\n' + parser['EXACT']
                + '\nprobe_only submission_enabled=0 see_candidate_execution=1 blocker_code=6\n')
            (folder/'early').write_text(tag + 'candidate_early=terminal\n')
            (folder/'ledger').write_text(tag + f'candidate_observation=bounded first={state} samples=1 '
                f'saw_running=0 last={state} end=terminal\n' + ledger)
            (folder/'syslog').write_text(raw)
            fixture = observer.replace('/boot/home/Desktop', work).replace('/system/bin/', work+'/')
            subprocess.run(['/bin/sh'], input='sleep(){ :; }\n'+fixture+'\nwait\n',
                           text=True, check=True, timeout=10)
            return tuple((folder / f'RENKU-N150-{name}.txt').read_text()
                         for name in ('RUN002', 'EARLY', 'ROUTE'))

    report, early, route = capture(syslog)
    assert parser['validate_session_bundle'](report, early, route, syslog) == state

    def verify(label, valid, **updates):
        # Alter the ROUTE and syslog replicas together. An incomplete shell
        # report, missing SID or mismatched copy cannot explain Python refusal.
        raw, witness = syslog, route
        for field, value in updates.items():
            pattern = rf'(?<!\S){field}=\w+'
            sub = f'{field}={value}'
            raw, n = re.subn(pattern, sub, raw)
            witness, m = re.subn(pattern, sub, witness)
            assert m == n == 1, (field, m, n)
        assert not updates or raw != syslog, label
        main, first, observed = capture(raw)
        assert main == report and first == early
        assert ('route_capture=complete' in observed) == valid, (label, 'sh', observed)
        if valid:
            assert observed == witness
        try:
            verdict = parser['validate_session_bundle'](report, early, witness, raw)
        except ValueError:
            assert not valid, (label, witness)
        else:
            assert valid and verdict == state, (label, 'Python', verdict)
        counts[valid] += 1
        print('TL10 scan4', label, 'accepted' if valid else 'rejected')
    return verify


if sys.argv[1] == '--return':
    keys = [x.splitlines()[0] for x in Path(sys.argv[2]).read_text().split('TL10_BEGIN ')[1:]]
    assert len(set(keys)) == len(keys) == 133, len(keys)
    for key in keys:
        try:
            session(sys.argv[2], 'TL10_BEGIN ', key)
        except Exception as error:
            raise RuntimeError(key) from error
    print('PASS TL10 all 133 return sessions, CLI, V1-V4, shell capture and SID-joined syslog')
    sys.exit(0)

blocked = session(sys.argv[1], 'TL06_CASE ', '16 6')
issued = session(sys.argv[2], 'TL09_CASE ', '1 0')
blocked('all-present', True)
issued('mixed-words', True)
blocked('no-context-for-aux', False, allocation='no_aux')
issued('different-classes-cannot-be-identical', False, same=4607, run=4608)
issued('run-longer-than-largest-class', False, same=4348, run=4349)
issued('too-few-runs-to-cover-classes', False, same=4606, run=4096)


def sample(label, why, length, *, nz=0, free=0, span=0, prior=0, runs=1,
           peak=None, change=0, miss=0, last=0, tail=0, zeros=0, **damage):
    # Synthetic PTE classes. The interrupted read counts towards inventory
    # and possibly guard, but contributes to neither classes nor deny.
    seen = length-change-miss
    fields = dict(allocation=why, inventory=length, eligible=prior+free, z=zeros,
                  np=nz, p=seen-zeros-nz, guard=length//512, deny=seen-seen//512-prior-free,
                  same=seen-runs, run=seen if peak is None else peak, free=free, span=span,
                  change=change, miss=miss, last=last, tail=tail)
    blocked(label, True, **fields)
    for name, delta in damage.items():
        blocked(label+'-'+name, False, **{**fields, **delta})


sample('last-three', 'no_context', 512, nz=3, free=3, span=3, runs=2, peak=509,
       no_aux=dict(allocation='no_aux'), saved=dict(saved=1))
sample('first-four', 'no_aux', 512, nz=4, free=4, span=4, runs=2, peak=508,
       no_context=dict(allocation='no_context'))
sample('six-followed-by-guard', 'no_aux', 512, nz=7, free=6, span=6, runs=2, peak=505,
       grantable=dict(free=7, span=7, eligible=7, deny=504))
sample('guard-only-zero', 'no_context', 512, zeros=1, last=1, tail=1, runs=2, peak=511,
       unreported=dict(last=0, tail=0))
sample('previous-context', 'no_aux', 1024, nz=4, prior=4, runs=2, peak=1020,
       too_few=dict(eligible=3, deny=1019))
sample('previous-fragments', 'no_context', 1024, nz=384, prior=384, runs=256, peak=513,
       no_aux=dict(allocation='no_aux'))
sample('three-per-four', 'no_context', 512, nz=384, free=384, span=3, runs=256, peak=3,
       short_span=dict(span=2))
sample('last-page', 'no_context', 503*512, out_of_range=dict(inventory=504*512, guard=504,
       deny=504*511, p=504*512, same=504*512-1, run=504*512))
sample('all-zero-after-unmap', 'budget', 512, zeros=512, free=511, span=511, last=512, tail=1,
       phantom_separator=dict(same=510, run=511))
sample('first-failure', 'unavailable', 1, miss=1, runs=0, unstable=dict(allocation='unstable'))
sample('failed-guard', 'unstable', 512, change=1, missing=dict(allocation='unavailable'),
       missing_deny=dict(deny=510), false_refusal=dict(allocation='no_context'))
sample('early-checkpoint', 'budget', 32, truncated=dict(allocation='no_context'),
       impossible_clock=dict(inventory=31, p=31, same=30, run=31, deny=31))
sample('partial-run', 'lost', 32, nz=32, free=32, span=32, short_span=dict(span=31))
sample('page-boundary-reset', 'lost', 512, zeros=5, prior=4, runs=2, peak=507,
       reported_refusal=dict(allocation='no_context'))
sample('guard-fault-overridden', 'budget', 512, miss=1, tail_fault=dict(tail=1, last=1, z=1, p=510,
       same=509, run=510))
sample('next-window-fault', 'unavailable', 513, miss=1, nz=4, prior=4, runs=2, peak=508,
       stale_window=dict(free=4, span=4))
sample('recheck-failed', 'lost', 512, nz=7, free=7, span=7, runs=2, peak=505,
       refusal=dict(allocation='no_aux'))
blocked('partial-saved-original', True, allocation='lost', inventory=512, eligible=7,
        np=7, p=505, guard=1, deny=504, same=510, run=505, free=7, span=7, saved=3)
print(f'PASS TL10 scan4 shell + Python, {counts[1]} controls, {counts[0]} contradictions')
