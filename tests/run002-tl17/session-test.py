#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Replay check.sh --joined and --tl17 logs through the actual capture and classifier."""
import argparse
import json
import os
from pathlib import Path
import runpy
import subprocess
import sys
import tempfile

if not __debug__:
    raise SystemExit('Python assertions required')
HERE = Path(__file__).resolve().parent
TOOL = HERE / 'session.py'
CAPTURE = HERE.parent / 'run002-m2-live/capture.py'
api = runpy.run_path(str(TOOL))
BUILD = api['MODEL']
NAMES = api['NAMES']
rejected = 0


def load(path):
    # capture.py runs its own CLI/shell corruption suite before returning
    # the exact functions used to reconstruct EARLY, ROUTE and RUN002.
    previous = sys.argv
    try:
        sys.argv = [str(CAPTURE), str(path), '--tl17']
        module = runpy.run_path(str(CAPTURE))
    finally:
        sys.argv = previous
    for case in module['cases']:
        report, early, route, raw = module['capture'](case)
        # capture.py supplies enter and return. Put the additional kernel
        # records from this same simulated boot between the two markers.
        events = ''.join('KERN: ' + line + '\n' for line in case.splitlines()
                         if line.startswith(('tl17_scope ', 'tl17_service ', 'tl17_poll ')))
        first, rest = raw.split('\n', 1)
        raw = first + '\n' + events + rest
        yield [report, early, route, raw], int(case.splitlines()[0].split('fault=')[1])


def cli(data, profile, expected):
    with tempfile.TemporaryDirectory() as work:
        for name, body in zip(NAMES, data):
            (Path(work) / name).write_bytes(body.encode('latin-1'))
        cmd = [sys.executable, '-B', str(TOOL), work, '--profile', profile, '--expected-build', BUILD]
        proc = subprocess.run(cmd, capture_output=True, timeout=30)
        assert proc.returncode == expected, (proc.returncode, proc.stderr)
        if expected == 2:
            assert not proc.stdout and b'invalid TL17 session' in proc.stderr
            return
        return json.loads(proc.stdout)


def validate(data, profile, build=BUILD):
    return api['check']([body.encode('latin-1') for body in data], build, profile)


def reject(data, profile='joined', build=BUILD):
    global rejected
    try:
        validate(data, profile, build)
    except ValueError:
        rejected += 1
        return
    raise AssertionError('accepted an invalid ' + profile + ' session')


def replace(text, old, new):
    assert old in text and old != new
    return text.replace(old, new, 1)


def negative(data, failed):
    report, early, route, raw = data
    service, = [line for line in raw.splitlines(True) if 'tl17_service ' in line]
    begin, end = [line for line in raw.splitlines(True) if 'tl17_scope ' in line]
    sid = service.split('session=')[1].split()[0]
    def damaged(log):
        return [report, early, route, log]
    for line in (service, begin, end):
        for replacement in ('', line * 2, line.replace(BUILD, BUILD[::-1]),
                            line.replace(sid, sid[::-1]), line.rstrip() + ' extra=1\n'):
            reject(damaged(replace(raw, line, replacement)))
    reject(damaged(replace(raw, service + end, end + service)))
    reject(damaged(replace(raw, 'elapsed_us=', 'elapsed_us=1')))
    reject(damaged(replace(raw, 'bound=1', 'bound=0')))
    reject(damaged(replace(raw, 'retained=0', 'retained=1')))
    reject(damaged(replace(raw, 'verified=4', 'verified=3')))
    for code in ('-1', '-0', '00', '1', '-2147483649'):
        reject(damaged(replace(raw, ' rc=0 ', ' rc=' + code + ' ')))
    for suffix in ('KERN: n150_sid=' + sid[::-1] + ' n150_route stage=exercise_enter end\n',
                   'KERN: n150_session_refused stage=final reason=invalid_or_changed\n',
                   'KERN: tl17_service\n', 'KERN: stage=Iris PASS\n', 'desktop=READY\n',
                   'candidate_execution=FAILED\n', 'candidate_execution=HARDWARE_PASSED\n'):
        reject(damaged(raw + suffix))
    reject(damaged(replace(raw, 'desktop=BLOCKED', 'desktop=PASS')))
    reject(data, 'bcs0')
    reject(data, 'joined', BUILD[::-1])
    reject([report, early, failed[2], raw])
    reject([report + service, early, route, raw])
    reject([report, early.replace(sid, sid[::-1]), route, raw])
    reject([report, early, route, failed[3]])
    reject([replace(report, 'tag=2', 'tag=1'), early, route, raw])
    reject([replace(report, 'descriptor_us=', 'descriptor_us=9'), early, route, raw])
    reject([replace(report, 'verified=4', 'verified=0'), early, route, raw])
    bad = damaged(raw + service)
    cli(bad, 'joined', 2)
    cli(damaged(raw[:-1]), 'joined', 2)
    cli([report + 'x'*16384, early, route, raw], 'joined', 2)
    # Native code emits one tl17_poll per attempted transaction. The
    # non-Haiku fixture omits these, so exercise that format synthetically.
    polls = ''.join(f'KERN: tl17_poll job={i} polls=2 waits=1 wait_us=1\n' for i in range(1, 5))
    real_format = [s.replace(BUILD, BUILD[::-1]) for s in damaged(replace(raw, service, polls+service))]
    metrics = validate(real_format, 'joined', BUILD[::-1])
    assert metrics['scope'] == 'TEXT_ONLY' and metrics['jobs'][0]['wait_us'] == 1
    for old, new in ((polls, ''), (polls, polls * 2), ('job=1', 'job=2'),
                     ('waits=1', 'waits=0'), ('wait_us=1', 'wait_us=999999')):
        reject([*real_format[:3], replace(real_format[3], old, new)], 'joined', BUILD[::-1])


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('joined', type=Path)
    parser.add_argument('bcs0', type=Path, nargs='?')
    args = parser.parse_args()
    joined, control = args.joined.resolve(), args.bcs0.resolve() if args.bcs0 else None
    os.chdir(HERE.parents[1])
    for profile, path in [('joined', joined), ('bcs0', control)]:
        if path is None:
            continue
        cases = list(load(path))
        assert len(cases) == 8
        for data, fault in cases:
            result = cli(data, profile, int(bool(fault)))
            assert result['scope'] == 'MODEL' and result['hardware_verdict'] == 'NOT_DETERMINED'
            assert result['offscreen_BCS0'] == ('FAILED' if fault else 'PASS')
            assert set(result['stages'].values()) == {'NOT_RUN'}
            assert len(result['jobs']) == (fault or 4)
            assert result['platform']['cleanup_status'] == 'OK'
            assert result['platform']['first_failure'] == ('GPU_DATA_MISMATCH' if fault else 'NONE')
            svc = result['service']
            assert svc['status'] == ('NOT_RUN' if profile == 'bcs0' else 'FAIL' if fault else 'PASS')
            if profile == 'joined':
                assert svc['desktop'] == 'BLOCKED' and svc['verified'] == (fault-1 if fault else 4)
                if fault:
                    assert svc['rc'] < 0 and not result['jobs'][-1]['verified']
                    for code in ('0', '-999'):
                        log = replace(data[3], ' rc=' + str(svc['rc']) + ' ', ' rc=' + code + ' ')
                        reject([*data[:3], log])
                    reject([replace(data[0], 'status=9 tag=', 'status=8 tag='), *data[1:]])
                    reject([replace(data[0], 'candidate_execution=FAILED',
                                    'candidate_execution=HARDWARE_PASSED'), *data[1:]])
                    reject([replace(data[0], 'pixels=0', 'pixels=3'), *data[1:]])
            for measured, line in zip(result['jobs'], (r for r in data[0].splitlines() if r.startswith('m2_job='))):
                stamps = dict(tok.split('=') for tok in line.split())
                for a, b in [('descriptor', 'load'), ('load', 'proof'), ('proof', 'readback'),
                             ('readback', 'return'), ('submit', 'proof'), ('start', 'return')]:
                    assert measured[a+'_to_'+b+'_us'] == int(stamps[b+'_us']) - int(stamps[a+'_us'])
        if profile == 'joined':
            negative(cases[0][0], cases[4][0])
        else:
            reject(cases[0][0], 'joined')
        print(f'PASS {profile} 4 offscreen model successes, 4 failures, service and time deltas checked')
    print(f'PASS additional negative cases={rejected}, CLI input failures=3, hardware verdicts=0')


if __name__ == '__main__':
    main()
