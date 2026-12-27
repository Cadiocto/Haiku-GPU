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
    return model_session(case)


def model_session(case):
    rows = case.splitlines()
    ledger = '\n'.join(r for r in rows if r.startswith(('submission_v1=', 'platform_v1', 'platform_v2',
        'platform_v3', 'cache_policy_v4', 'scanout_detail_v1', 'candidate_execution='))) + '\n'
    state = re.search(r'candidate_execution=(\w+)', ledger)[1]
    sid = re.search(r'n150_sid=([0-9a-f]{32}) n150_final ', case)[1]
    rc = re.search(r'JOIN \S+ rc=(-?\d+) ', case)[1]
    frames = [f'n150_sid={sid} n150_route stage=exercise_enter end',
              f'n150_sid={sid} n150_route stage=exercise_return status={rc} end']
    frames.extend(r for r in rows if r.startswith('n150_sid='))
    syslog = ''.join('KERN: ' + r + '\n' for r in frames)

    # Use the independent CLI declaration emitted by the model binary,
    # never infer a build or protocol version from the log under test.
    client = ''.join(r + '\n' for r in rows if r.startswith('candidate_telemetry='))

    def capture(raw, cli=ledger, *, early_tag=client, final_tag=client,
                extended=ledger.startswith('submission_v1=')):
        extension = ' submission=v1' if extended else ''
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
            (folder/'early').write_text(early_tag + tag + 'candidate_early=terminal\n')
            (folder/'ledger').write_text(final_tag + tag + f'candidate_observation=bounded first={state} samples=1 '
                f'saw_running=0 last={state} end=terminal{extension}\n' + cli)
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
    verify.data = (ledger, syslog, report, early, route)
    verify.capture = capture
    return verify


def _rejected(callback, *args):
    try:
        callback(*args)
    except ValueError:
        return
    raise AssertionError('accepted contradictory submission')


def mutate_submission(verify, mutations, envelope=False):
    """Corrupt all three witnesses together, then damage single copies."""
    ledger, raw, main, early, route = verify.data
    validate = parser['validate_session_bundle']
    event, = [line for line in raw.splitlines(True) if ' n150_submission ' in line]
    cli, = [line for line in ledger.splitlines(True) if line.startswith('submission_v1=')]
    replica, = [line for line in route.splitlines(True) if line.startswith('submission ')]

    def reject(line, frame, row):
        altered = raw.replace(event, frame)
        mutated = ledger.replace(cli, line)
        _, _, captured = verify.capture(altered, mutated)
        assert 'route_capture=incomplete' in captured and '\nsubmission ' not in captured, (line, frame)
        # Supply an otherwise complete ROUTE to Python, even if sh has
        # rejected the record independently and suppressed all fields.
        _rejected(validate, main.replace(cli, line), early, route.replace(replica, row), altered)

    for before, after in mutations:
        assert all(text.count(before) == 1 for text in (cli, event, replica))
        reject(*(text.replace(before, after) for text in (cli, event, replica)))
    if envelope:
        sid = cli.split()[1].partition('=')[2]
        other = sid[::-1]
        assert other != sid
        reject('', '', '')  # observation still requires an event
        reject(cli, '', replica)
        reject(cli, event * 2, replica)
        reject(cli * 2, event, replica)
        reject(cli.replace(sid, other), event, replica)
        reject(cli, event.replace(sid, other), replica)
        reject(cli, event.replace(' end\n', ' extra=0xdeadbeef end\n'), replica)
        reject(cli, event.replace('init_stop=0', 'init_stop=1'), replica)
        _rejected(validate, main, early, route.replace('renku_route_4', 'renku_route_3'))
        _rejected(validate, main, early, route.replace(replica, ''))
        _rejected(validate, main, early, route.replace(replica, replica * 2))
        _rejected(validate, main.replace(' submission=v1\n', '\n'), early, route)
    return len(mutations) + (12 if envelope else 0)


def check_guard_reports(blocks):
    checks = [
        (0, 'hwsp', 'first_word', 'hwsp', [('binding=2', 'binding=1'), ('words=0', 'words=2')]),
        (2, 'cursor', 'descriptor', 'csb', [('words=2', 'words=0'), ('attempt=0', 'attempt=1')]),
        (4, 'hwsp', 'before_load', 'hwsp', [('words=4', 'words=3'), ('stage=before_load', 'stage=posting')]),
        (4, 'clock', 'before_load', 'clock', [('sq_restored=1', 'sq_restored=0'), ('cancel=1', 'cancel=0')]),
        (4, 'leave', 'posting', 'no_receipt', [('attempt=1', 'attempt=0'), ('posted=0', 'posted=1')]),
    ]
    total = 0
    for step, check, stage, cause, mutations in checks:
        prefix = f'route=1 mode=1 step={step} check={check}\n'
        block, = [block for block in blocks if block.startswith(prefix)]
        verify = model_session(block)
        ledger, raw, main, early, route = verify.data
        expected = f'stage={stage} reason={cause} words={step} attempt={int(check == "leave")} posted=0'
        assert all(expected in data for data in (ledger, raw, main, route))
        assert ('cancel=1 sq_restored=1' in main) == (check == 'clock')
        without_panel = parser['kernel_refusal']
        refusal = without_panel('KERN: unrelated private 0xabcdef\n' + raw)
        assert expected in refusal and 'private' not in refusal and '0x' not in refusal
        sid = ledger.split()[1].partition('=')[2]
        mixed = raw.replace(sid, sid[::-1]) + raw
        assert without_panel(mixed, sid) == refusal
        _rejected(without_panel, mixed)
        _rejected(without_panel, raw + raw)
        _rejected(without_panel, raw.replace('n150_submission ', 'n150_other '))
        _rejected(without_panel, raw.replace('n150_submission ', 'n150_submission token=0xabcdef '))
        total += mutate_submission(verify, mutations)
    print(f'PASS TL11 {len(checks)} guarded boundaries and {total} damaged copies in shell + Python')


def check_return_reports(path, historical, replay105=False):
    blocks = Path(path).read_text().split('TL10_BEGIN ')[1:]
    keys = [x.splitlines()[0] for x in blocks]
    assert len(set(keys)) == len(keys) == 133, len(keys)
    causes = {4: 'legacy_unsupported', 7: 'legacy_unsupported', 8: 'ring_start', 9: 'ring_control',
              10: 'ring_head', 11: 'ring_tail', 12: 'ring_endpoint'}
    seen = set()
    total = 0
    for key, block in zip(keys, blocks):
        try:
            verify = model_session(block)
            ledger, raw, main, early, route = verify.data
            if historical:
                assert 'submission_v1=' not in ledger and 'renku_route_3' in route
                continue
            assert ledger.startswith('submission_v1=valid sid=') and 'renku_route_4' in route
            meta = dict(part.split('=') for part in key.split())
            case = int(meta['case'])
            if case in (4, 7) and not replay105:
                mode = 'leg_ok0' if case == 4 else 'leg_ok1'
                assert all('mode=' + mode + ' ' in text for text in (ledger, raw, main, route))
                assert 'candidate_execution=HARDWARE_PASSED' in main and 'pte=7/7' in main
                if case == 7:
                    seen.add(('adopted', mode))
                    total += mutate_submission(verify, [('mode='+mode, 'mode='+bad)
                                                        for bad in ('legacy','leg_init','leg_exec')])
            elif case in causes:
                legacy = case in (4, 7)
                pair = ('admission' if legacy else 'retirement', causes[case])
                stage = 'stage=%s reason=%s ' % pair
                assert all(stage in text for text in (ledger, raw, main, route))
                assert stage in parser['kernel_refusal'](raw)
                if case != 4:
                    seen.add(pair)
                if legacy:
                    assert 'words=0 attempt=0 posted=0 retired=0' in main and 'pte=0/0' in main
                    assert 'candidate_execution=BLOCKED' in main and 'dma_transition=NOT_STARTED' in main
                    if case == 7:
                        total += mutate_submission(verify, [('mode=legacy', 'mode=execlists'),
                            ('stage=admission', 'stage=first_word'), ('pte=0/0', 'pte=1/0')])
                else:
                    assert 'words=4 attempt=1 posted=1 retired=1' in main and 'pte=7/0' in main
                    assert 'candidate_execution=QUARANTINED' in main and 'ring=2 binding=1' in main
                    if case == 8:
                        total += mutate_submission(verify, [('ring=2', 'ring=1'),
                            ('posted=1', 'posted=0'), ('stage=retirement', 'stage=before_load')])
            if meta['route'] == '1' and meta['layout'] == '0' and case == 1:
                _rejected(parser['kernel_refusal'], raw)  # kernel-only output cannot certify a pass
                total += mutate_submission(verify, [
                    ('mode=execlists', 'mode=legacy'), ('stage=none', 'stage=release'),
                    ('reason=none', 'reason=undocumented'), ('words=4', 'words=3'),
                    ('attempt=1', 'attempt=0'), ('posted=1', 'posted=0'), ('retired=1', 'retired=0'),
                    ('sampled=1', 'sampled=0'), ('stop=1', 'stop=0'), ('idle=1', 'idle=0'),
                    ('pte=7/7', 'pte=7/6'), ('cancel=0', 'cancel=1'), ('sq_restored=1', 'sq_restored=0'),
                    ('ring=1', 'ring=2'), ('binding=1', 'binding=2')], envelope=True)
        except Exception as error:
            raise RuntimeError(key) from error
    if not historical:
        assert len(seen) == 6 and total == 33, (seen, total)
        print(f'PASS TL11 cases 7..12 distinct in CLI/syslog/ROUTE and {total} mutations rejected')
    print('PASS TL10 all 133 return sessions, CLI, V1-V4, shell capture and SID-joined syslog')


if __name__ == '__main__' and sys.argv[1] in ('--return', '--legacy-return', '--tl12-return', '--submit'):
    if sys.argv[1] == '--submit':
        check_guard_reports(Path(sys.argv[2]).read_text().split('TL11_CASE ')[1:])
    else:
        check_return_reports(sys.argv[2], sys.argv[1] == '--legacy-return', sys.argv[1] == '--tl12-return')
    sys.exit(0)

if __name__ == '__main__':
    warm = session(sys.argv[1], 'TL06_CASE ', '16 1')
    _, raw, main, early, route = warm.data
    assert 'submission mode=execlists ' in raw and ' attempt=1 ' in raw
    assert 'candidate_execution=HARDWARE_PASSED' in main
    def unversioned(text):
        return ''.join(x for x in text.splitlines(True) if 'origin tl=' not in x
                       and not x.startswith('candidate_telemetry='))
    old = [unversioned(x) for x in (main, early, route, raw)]
    assert 'route_capture=incomplete' in warm.capture(old[-1], early_tag='', final_tag='')[2]
    _rejected(parser['validate_session_bundle'], *old)
    _rejected(parser['validate_session_bundle'], *old[:3])
    assert parser['validate_session_bundle'](*old, historical_tl13=True) == 'HARDWARE_PASSED'
    print('PASS TL14 unversioned warm execution refused, explicit archive mode preserved')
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
