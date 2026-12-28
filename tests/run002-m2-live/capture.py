#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Observe the model's real terminal CLI, validate the shell and Python joins."""
from pathlib import Path
import runpy
import shlex
import subprocess
import sys
import tempfile

if not __debug__:
    raise RuntimeError('Assertions required')
kernel = Path('experiments/run002/kernel')
parser = runpy.run_path(str(kernel / 'classify-candidate.py'))
observer = (kernel / 'live-capture-bcs0.sh').read_text()
build = '0123456789abcdef0123456789abcdef01234567'
cases = Path(sys.argv[1]).read_text().split('M2_LIVE_MODEL ')[1:]
tl17 = sys.argv[2:] == ['--tl17']
jobs = 4 if tl17 else 3
assert len(cases) == jobs+4


def capture(case):
    lines = case.splitlines()
    client, = [line for line in lines if line.startswith('candidate_telemetry=')]
    sid = client.partition(' sid=')[2]
    tag = f'candidate_session_v1={sid}\n'
    assert client == f'candidate_telemetry=15 build={build} sid={sid}' and len(sid) == 32
    # The unbound CLI printed these rows itself. Simulate only the two
    # initial capture descriptors and the kernel logger's outer prefix.
    cli = ''.join(line+'\n' for line in lines if line.startswith((
        'submission_v1=', 'platform_v1=', 'platform_v2=', 'platform_v3=', 'cache_policy_v4=',
        'scanout_detail_v1=', 'candidate_execution=')))
    m2 = ''.join(line+'\n' for line in lines if line.startswith(('candidate_m2_', 'm2_job=')))
    joined, = [line for line in lines if line.startswith('JOIN ')]
    rc = int(joined.partition(' rc=')[2].split()[0])
    state = cli.partition('candidate_execution=')[2].split()[0]
    frames = [f'n150_sid={sid} n150_route stage=exercise_enter end',
              f'n150_sid={sid} n150_route stage=exercise_return status={rc} end']
    frames.extend(line for line in lines if line.startswith('n150_sid='))
    raw = ''.join('KERN: ' + line + '\n' for line in frames)
    with tempfile.TemporaryDirectory() as work:
        root = Path(work)
        for name, body in [('n150-report', 'cat probe'),
                           ('n150-candidate-report', 'cat early >&3; cat ledger'),
                           ('finddir', 'pwd')]:
            path = root / name
            path.write_text('#!/bin/sh\ncd ' + shlex.quote(work) + '\n' + body + '\n')
            path.chmod(0o700)
        (root/'probe').write_text('RENKU-N150 RUN002 read-only report v5\n' + parser['EXACT']
            + '\nprobe_only submission_enabled=0 see_candidate_execution=1 blocker_code=6\n')
        (root/'early').write_text(client+'\n'+tag+'candidate_early=terminal\n')
        (root/'ledger').write_text(client+'\n'+tag + m2 +
            f'candidate_observation=bounded first={state} samples=1 '
            f'saw_running=0 last={state} end=terminal submission=v1\n' + cli)
        (root/'syslog').write_text(raw)
        script = observer.replace('/boot/home/Desktop', work).replace('/system/bin/', work+'/')
        subprocess.run(['/bin/sh'], input='sleep(){ :; }\n'+script+'\nwait\n',
                       text=True, check=True, timeout=10)
        report, early, route = ((root / f'RENKU-N150-{name}.txt').read_text()
                                for name in ('RUN002', 'EARLY', 'ROUTE'))
        result = subprocess.run([
            sys.executable, '-B', str(kernel/'classify-candidate.py'),
            str(root/'RENKU-N150-RUN002.txt'), '--early', str(root/'RENKU-N150-EARLY.txt'),
            '--route', str(root/'RENKU-N150-ROUTE.txt'), '--syslog', str(root/'syslog'),
            '--tl17' if tl17 else '--m2', '--expected-build', build], text=True, capture_output=True, check=True)
        measured = [line for line in result.stdout.splitlines() if line.startswith('m2_latency=')]
        assert len(measured) == (jobs if state == 'HARDWARE_PASSED' else 0)
        for value, job in zip(measured, m2.splitlines()[1:]):
            data = dict(item.split('=') for item in value.split())
            original = dict(item.split('=') for item in job.split())
            delta = int(original['proof_us']) - int(original['submit_us'])
            assert int(data['submit_to_proof_us']) == delta == 90000 - int(data['remaining_us'])
    return report, early, route, raw


def validate(bundle, m2=True, sha=build):
    return parser['validate_session_bundle'](*bundle, m2=m2 and not tl17, tl17=m2 and tl17, expected_build=sha)


count = 0


def refuse(*args):
    global count
    try:
        validate(*args)
    except ValueError:
        count += 1
        return
    raise AssertionError('accepted damaged M2 result')


for case in cases:
    bundle = capture(case)
    report, early, route, raw = bundle
    good = ' fault=0' in case.splitlines()[0]
    try:
        assert validate(bundle) == ('HARDWARE_PASSED' if good else 'FAILED')
    except ValueError:
        print(report, early, route, raw)
        raise
    refuse(bundle, False)
    refuse(bundle, True, build[::-1])
    if tl17:
        suffix = 'frame_ram=PASS' if good else 'frame_ram=NOT_RUN'
        assert suffix in report and 'candidate_m2_v3=' in report
        for invalid in ('frame_ram=FAIL', 'frame_ram=PASS' if not good else 'frame_ram=NOT_RUN',
                        '', suffix+' '+suffix):
            refuse((report.replace(suffix,invalid),early,route,raw))
        refuse((report.replace('candidate_m2_v3=', 'candidate_m2_v2='),early,route,raw))
    if not good:
        fault = int(case.splitlines()[0].split("fault=")[1])
        if fault > 1:
            mutated = report.replace(f"verified={fault-1} pixels=", "verified=0 pixels=")
            assert mutated != report
            refuse((mutated, early, route, raw))
        # A negative capture cannot be promoted just by replacing its
        # outcome in the public ledger.
        refuse((report.replace('candidate_execution=FAILED','candidate_execution=HARDWARE_PASSED'),
                early, route, raw))
        continue
    refuse((report, early, route.replace(f'load={jobs} restored=', 'load=1 restored='),
            raw.replace(f'load={jobs} restored=', 'load=1 restored=')))
    m2 = [x for x in report.splitlines(True) if x.startswith(('candidate_m2_', 'm2_job='))]
    assert len(m2) == jobs+1
    # Fresh epoch, fixed three commands. A monotone but skipped last tag
    # and an in-order timestamp disagreeing with the kernel are both invalid.
    last=m2[-1]
    assert f' tag={jobs} ' in last
    refuse((report.replace(last,last.replace(f' tag={jobs} ',f' tag={jobs+1} ')),early,route,raw))
    stamps=dict(item.split('=',1) for item in last.split())
    assert stamps['start_us'] != stamps['prepare_us']
    wrong=last.replace('prepare_us='+stamps['prepare_us'],'prepare_us='+stamps['start_us'])
    refuse((report.replace(last,wrong),early,route,raw))
    for line in m2:
        for replace in ('', line*2, line.rstrip()+' x=1\n'):
            refuse((report.replace(line, replace), early, route, raw))
        for field in line.split():
            name, value = field.split('=')
            change = '0' if value != '0' else '1'
            damaged = line.replace(field, name+'='+change, 1)
            refuse((report.replace(line, damaged), early, route, raw))
print(f'PASS M2 ioctl + shell + classifier: {len(cases)} modeled boots, {count} corruptions rejected')
