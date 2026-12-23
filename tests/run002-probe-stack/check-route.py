#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Linux host only. Compile production code against in-memory fixtures."""
from pathlib import Path
import os
import re
import runpy
import subprocess as sp
import tempfile

here = Path(__file__).resolve().parent
repo = here.parents[1]
run = repo / 'experiments/run002'
capture = (run / 'kernel/live-capture-bcs0.sh').read_text()
assert not any(k in capture for k in ('/dev/graphics', 'start_once', 'CandidateBootExercise'))
assert capture.count('/system/bin/n150-candidate-report >>') == 1
assert capture.count('/system/bin/n150-report >') == 1
parse = runpy.run_path(run / 'kernel/classify-report.py')['classify']
ledger = runpy.run_path(run / 'kernel/classify-candidate.py')['classify']
guest = runpy.run_path(run / 'boot/verify-guest-report-bcs0.py')['verify']
base_env = os.environ.copy()
base_env.pop('N150_OBSERVE_LEDGER', None)


def reject(parser, text):
    try:
        parser(text)
    except ValueError:
        return
    raise AssertionError('unexpectedly accepted contradictory data')


def test_capture(tmp, text, trace, *, foreign=False, fail=False, no_log=False):
    """Run the exact capture block under sh, substituting only fixture paths."""
    with tempfile.TemporaryDirectory(dir=tmp) as path:
        root = Path(path)
        # No shell metacharacters in substituted absolute paths.
        assert re.fullmatch(r'[/a-zA-Z0-9._-]+', path)
        prefix, suffix = text.split('probe_only ', 1)
        line, rest = suffix.split('\n', 1)
        (root / 'probe').write_text(prefix + 'probe_only ' + line + '\n')
        (root / 'result').write_text(rest.split('n150_report_exit=')[0])

        def script(name, source):
            dest = root / name
            dest.write_text('#!/bin/sh\ncd "' + path + '" || exit 1\n' + source + '\n')
            dest.chmod(0o700)

        script('n150-report', 'echo probe >>calls\ncat probe')
        script('n150-candidate-report', 'echo ledger >>calls\n'
               'echo "$N150_OBSERVE_LEDGER" >mode\ncat result\nexit ' + ('2' if fail else '0'))
        script('finddir', 'test "$1" = B_SYSTEM_LOG_DIRECTORY && pwd')
        if not no_log:
            script('listimage', """test "$1" = app_server || exit 1
echo 'TEAM  381 (/boot/system/servers/app_server ):'
echo '123 0xabcdef 0x222 0 0 /boot/system/add-ons/accelerants/framebuffer.accelerant'
echo 'TEAM  700 (/bin/listimage app_server):'
echo '124 0xabcdef 0x111 0 0 /tmp/vesa.accelerant'""")
            (root / 'syslog').write_text(
                'private path 0xabcdef\nKERN: intel_extreme: CALLED status_t device_open(...)\n'
                'KERN: intel_extreme: N150: preserved Intel scanout pipe=0, mode locked\n'
                'KERN: n150_route stage=attach status=0 private address 0xabcdef\n'
                'KERN: n150_route stage=bad_field status=-13\n' + trace)
        code = capture.replace('/system/bin/', path + '/').replace('/boot/home/Desktop', path)
        sp.run(['/bin/sh', '-c', code + '\nwait\n'], check=True, cwd=path, timeout=10,
               env=dict(base_env, N150_OBSERVE_LEDGER='1'))
        assert (root / 'calls').read_text() == 'probe\nledger\n'
        assert (root / 'mode').read_text().strip() == ('' if foreign else '1')
        actual = (root / 'RENKU-N150-RUN002.txt').read_text()
        side = root / 'RENKU-N150-ROUTE.txt'
        if fail:
            assert 'candidate_report_exit=2\ncapture=failed' in actual
            assert 'capture=complete' not in actual
        else:
            assert actual == text
        if foreign:
            assert guest(actual) and not side.exists()
            return
        context = side.read_text()
        assert context.endswith('route_context=end\n')
        if no_log:
            assert 'syslog=unavailable' in context and 'app_server_image=unknown' in context
            return
        for expected in ('app_server_image=framebuffer', 'intel=device_open',
                         'intel=scanout_mapped', 'route=pci_reserve status=-1'):
            assert expected in context, context
        for private in ('0xabcdef', 'private', 'vesa', 'bad_field', 'route=attach', 'fixture='):
            assert private not in context, context


with tempfile.TemporaryDirectory() as work:
    sp.run(['bash', str(here / 'build-route-host.sh'), str(repo)], check=True, cwd=work)
    total = 0

    def execute(case, rc=0, observe=True, starts=0, samples=6):
        global total
        env = dict(base_env, N150_OBSERVE_LEDGER='1') if observe else base_env
        p = sp.run([str(Path(work) / 'route-host'), case], text=True, capture_output=True,
                   env=env, timeout=8)
        out, log = p.stdout, p.stderr
        assert p.returncode == rc, (case, p.returncode, log, out)
        assert f'probes=2 boot_reads={samples} ' in log and f'mock_starts={starts} ' in log, log
        assert log.count('stage=exercise_enter') == starts
        assert log.count('stage=exercise_return') == starts
        if rc == 2:
            assert 'candidate_report=INVALID' in log and '\ncandidate_execution=' not in out
        elif rc == 4:
            assert 'candidate_execution=RUNNING' in out and 'capture=complete' not in out
        else:
            assert out.endswith('capture=complete\n')
            assert out.count('submitted_mask=0 verified_mask=0') == 1
            if case != 'foreign':
                assert 'probe_only submission_enabled=0 see_candidate_execution=1 blocker_code=6' in out
                reject(guest, out)
        total += 1
        print('HOST', log.splitlines()[-1], 'observe=' + str(int(observe)))
        return out, log

    initial, _ = execute('initial', observe=False, samples=1)
    assert 'observation=single_sample' in parse(initial)
    assert 'NO_START_OBSERVED' in parse(initial) and ledger(initial) == 'NOT_RUN'
    events = dict(owner='owner_module status=-9', pci='pci_reserve status=-1',
                  panel='n150_open status=-8', attach='attach status=-3', retain='pci_release status=-1')
    for fault, marker in events.items():
        out, log = execute(fault, observe=False, samples=1)
        assert out == initial and marker in log
    print('PASS identical ledger bytes for unopened display and five different injected failure paths')
    for fault, marker in events.items():
        out, log = execute(fault)
        assert marker in log and ledger(out) == 'NOT_RUN'
        assert 'observation=bounded_window' in parse(out)
        if fault == 'retain':
            assert log.index('attach status=-3') < log.index(marker) and 'refs=1' in log
        if fault == 'pci':
            for options in ({}, {'no_log': True}, {'fail': True}):
                test_capture(work, out, log, **options)
    foreign, _ = execute('foreign', observe=False, samples=1)
    assert guest(foreign) and 'FOREIGN_GPU' in parse(foreign)
    test_capture(work, foreign, '', foreign=True)
    print('PASS capture, error exit, redaction, unavailable syslog and unmodified foreign-GPU grammar')
    assert execute('late', observe=False, samples=1)[0] == initial
    late, _ = execute('late', starts=1, samples=3)
    assert 'first=NOT_RUN samples=3 saw_running=0 last=BLOCKED' in late
    assert 'phase=prior_tree' in late and ledger(late) == 'BLOCKED'
    assert 'NO_START_OBSERVED' not in parse(late)
    assert 'saw_running=1 last=BLOCKED' in execute('progress', starts=1, samples=3)[0]
    for case in ('blocked', 'detach', 'between'):
        out, log = execute(case, starts=1, samples=1)
        assert 'candidate_execution=BLOCKED' in out and ledger(out) == 'BLOCKED'
        if case in ('detach', 'between'):
            assert 'display_owner_state=0' in out
    exercise, log = execute('exercise')
    assert 'exercise_module status=-9' in log and 'display_owner_state=1' in exercise
    assert ledger(exercise) == 'NOT_RUN'
    assert 'identity_dma_candidate=rejected' in execute('translation')[0]
    execute('running', rc=4)
    for case, n in [('ioerr', 2), ('first_bad', 1), ('malformed', 2), ('transition', 3),
                    ('interrupted', 1), ('contradiction', 6)]:
        execute(case, rc=2, samples=n)
    bad = [('reserved=0/0', 'reserved=1/0'), ('v1_phase=none', 'v1_phase=prior_tree'),
           ('candidate_report_exit=0', 'candidate_report_exit=1'), ('capture=complete', ''),
           ('submitted_mask=0', 'submitted_mask=3'), ('gpu_submission=NONE', 'gpu_submission=PUBLISHED'),
           ('candidate_execution=NOT_RUN', 'other=NOT_RUN'), ('display_owner_state=0', 'display_owner_state=3'),
           ('first_failure=NONE', 'first_failure=TREE_CHANGED'), ('blocker_code=6', 'blocker_code=2'),
           ('cleanup_status=NOT_REPORTED', 'cleanup_status=FAILED'),
           ('capture=complete', 'candidate_execution=NOT_RUN\ncapture=complete'),
           ('capture=complete', 'capture=complete\ncapture=complete')]
    for old, new in bad:
        assert old in initial
        for parser in (parse, ledger):
            reject(parser, initial.replace(old, new))
    truncated = initial.split('platform_v1=')[0] + 'capture=complete\n'
    for parser in (parse, ledger):
        reject(parser, truncated)
    print(f'PASS {total} host fixtures, {len(bad)+1} incomplete or contradictory idle reports rejected by both parsers')
    print('RUN30_HOST_ROUTE=PASS hardware=NOT_TESTED')
