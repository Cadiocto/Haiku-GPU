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
classifier = runpy.run_path(run / 'kernel/classify-candidate.py')
ledger = classifier['classify']
bundle = classifier['validate_session_bundle']
guest = runpy.run_path(run / 'boot/verify-guest-report-bcs0.py')['verify']
SID = '0102030405060708090a0b0c0d0e0f10'
base_env = os.environ.copy()
base_env.pop('N150_CAPTURE_SESSION', None)
base_env.pop('TEST_SESSION_FAULT', None)
base_env.pop('TEST_SUBMISSION_FAULT', None)
base_env.pop('N150_OBSERVE_LEDGER', None)
base_env.pop('N150_EARLY_FD', None)
base_env.pop('N150_ALLOW_LEGACY_REPORT', None)


def reject(parser, text):
    try:
        parser(text)
    except ValueError:
        return
    raise AssertionError('unexpectedly accepted contradictory data')


SECOND = 'allowed=8 tried=2 first=127 selected=126 skip=no_context reserve=released'
FIRST = 'allowed=1 tried=1 first=511 selected=511 skip=none reserve=held'
NONE = 'allowed=0 tried=0 first=none selected=none skip=no_grant reserve=none'
FULL95 = 'allowed=1 tried=1 first=127 selected=none skip=no_context reserve=none'
PREPARE95 = ('prepare reason=plan_ggtt preflight=ready ggtt=no_context checked=512 zero=0 '
             'occupied=512 unstable=0 unavailable=0 longest=0 metadata=281')


def test_capture(tmp, text, trace, *, foreign=False, fail=False, no_log=False,
                 delayed=False, full=False, lost_early=False, partial=False, probe_failed=False,
                 windows=(SECOND,), late_window=0, sid_fault=None):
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

        rc = 2 if fail else 4 if 'candidate_wait=' in rest else 0
        script('n150-report', 'echo probe >>calls\ncat probe\nexit ' + str(3 if probe_failed else 0))
        final_id = '0'*32 if sid_fault == 'invalid' else SID
        early_id = SID[::-1] if sid_fault == 'early' else final_id
        early_state = 'RUNNING' if sid_fault == 'state' else 'NOT_RUN'
        emit_sid = '' if sid_fault == 'missing' else f'echo candidate_session_v1={final_id}\n'
        if sid_fault == 'duplicate':
            emit_sid += emit_sid
        script('n150-candidate-report', 'echo ledger >>calls\n'
               'echo "$N150_OBSERVE_LEDGER" >mode\n'
               'if [ "$N150_CAPTURE_SESSION" = 1 ]; then\n'
               + emit_sid
               + f'if [ "$N150_EARLY_FD" = 3 ]; then echo candidate_session_v1={early_id} >&3; fi\nfi\n'
               f'if [ "$N150_EARLY_FD" = 3 ]; then echo candidate_early={early_state} >&3; fi\n'
               + ('' if partial else 'cat result\n') + 'exit ' + str(rc))
        script('finddir', 'test "$1" = B_SYSTEM_LOG_DIRECTORY && pwd')
        # A partial log may already contain everything except the windows
        # record. Invalid records must neither end polling nor reach ROUTE.
        delay = ('count=$(wc -l <waits)\n'
                 'if [ "$count" -eq 1 ]; then cat markers >>syslog; fi\n'
                 f'if [ "$count" -eq {1 + late_window} ]; then cat windows >>syslog; fi')
        script('sleep', 'test -f RENKU-N150-RUN002.txt || exit 1\n'
               'echo wait >>waits\n' + (delay if delayed else ':'))
        malformed = (
            SECOND + ' private=0xabcdef', SECOND + 'x'*256, SECOND.split(' reserve=')[0],
            SECOND.replace('allowed=8', 'allowed=9'), SECOND.replace('allowed=8', 'allowed=1'),
            SECOND.replace('tried=2', 'tried=02'), SECOND.replace('tried=2', 'tried=1'),
            SECOND.replace('127', '0xabcdef'), SECOND.replace('127', '0'),
            SECOND.replace('127', 'none'), SECOND.replace('126', '127'),
            SECOND.replace('126', '512'), SECOND.replace('126', '-1'),
            SECOND.replace('126', '0126'), SECOND.replace('126', 'none'),
            SECOND.replace('no_context', 'none'), SECOND.replace('no_context', 'unstable'),
            SECOND.replace('no_context', 'private'), SECOND.replace('released', 'denied'),
            SECOND.replace('released', '*'), SECOND.replace('tried=', ' tried='),
            FIRST.replace('selected=511', 'selected=510'), FIRST.replace('none', 'no_extras'),
            NONE.replace('first=none', 'first=1'), NONE.replace('no_grant', 'no_context'),
            FULL95.replace('no_context', 'none'), FULL95.replace('reserve=none', 'reserve=held'))

        def lines(rows):
            return ''.join(f'KERN: n150_windows {row}\n' for row in rows)

        # TL05 negatives remain rejected on their own, independently of
        # whether they have a session tag. Also test a damaged B below.
        rejected = (
            'reason=window preflight=ready ggtt=busy checked=512 zero=1 '
            'occupied=512 unstable=0 unavailable=0 longest=0 metadata=1',
            'reason=window preflight=ready ggtt=busy checked=512 zero=0 '
            'occupied=512 unstable=0 unavailable=0 longest=1 metadata=1',
            'reason=window preflight=ready ggtt=busy checked=512 zero=512 '
            'occupied=0 unstable=0 unavailable=0 longest=512 metadata=1',
            'reason=0xabcdef preflight=ready ggtt=busy checked=512 zero=0 '
            'occupied=512 unstable=0 unavailable=0 longest=0 metadata=1')
        if late_window == 1:
            block = capture[capture.index('n150_prepare_summary() ('):capture.index('n150_route_context() (')]
            for helper, failures in (
                    ('n150_windows_summary', malformed), ('n150_prepare_summary', rejected),
                    ('n150_trace_summary capture', ['read=private put=0 failed_puts=01']),
                    ('n150_trace_summary timing', [
                        'start_us=0xabcdef prepare_us=2 submit_us=0 poll_us=0 return_us=10 budget_us=90000',
                        'start_us=1 prepare_us=2 submit_us=0 poll_us=0 return_us=10 budget_us=99999'])):
                sp.run(['/bin/sh', '-c', 'set -f\n' + block + '\nfor row do\n'
                        + helper + ' "$row" && exit 1\ndone\nexit 0', 'validate', *failures], check=True)

        def tagged(row):
            return f'KERN: n150_sid={SID} n150_{row} end\n'

        ready = ('prepare reason=stage_grant preflight=ready ggtt=ready checked=512 zero=7 '
                 'occupied=505 unstable=0 unavailable=0 longest=4 metadata=0')
        empty = ('prepare reason=no_grant preflight=ggtt ggtt=not_run checked=0 zero=0 '
                 'occupied=0 unstable=0 unavailable=0 longest=0 metadata=0')
        summary = (empty if windows and 'tried=0 ' in windows[0] else
                   ready if windows and 'selected=none' not in windows[0] else PREPARE95)

        def window_rows(row):
            f = dict(word.split('=') for word in row.split())
            count = int(f['tried'])
            indices = list(range(int(f['first']), int(f['first'])-count, -1)) if count else []
            allocated = f['selected'] != 'none'
            reason, pages = ('issued', 7) if allocated else ('no_context', 0)
            rows = tagged('windows ' + row)
            rows += tagged(f'grant source=kernel allocation={reason} inventory=65536 eligible=512 '
                           f'pages={pages} ranges={count}')
            for i, index in enumerate(indices, 1):
                stats = (ready if allocated and i == count else PREPARE95).split(' preflight=ready ')[1]
                rows += tagged(f'range ordinal={i} index={index} {stats}')
            return rows

        (root / 'windows').write_text(''.join(map(window_rows, windows)))
        (root / 'markers').write_text(
            tagged('final outcome=1 startup=-7 teardown=0 elapsed_us=125 submitted=0 '
                   'verified=0 copy=1/1 fill=1/1')
            + tagged(summary)
            + tagged('platform_final first=TREE_CHANGED stage=prior_tree_recheck native=-7 '
                     'phase=prior_tree dma=NOT_STARTED picture=0')
            + tagged('cleanup_final cleanupReported=1 status=0')
            + tagged('execution_final merged=1 gpu=NONE verification=NONE')
            + tagged('cache_final v4=1 valid_flags=00000000 reason=none stage=none')
            + tagged('scanout_final cause=0')
            + tagged('timing start_us=1 prepare_us=2 submit_us=0 poll_us=0 return_us=10 budget_us=90000')
            + tagged('capture read=-3 put=-4 failed_puts=01')
            + (lines(malformed) if late_window or not windows else ''))

        if lost_early:
            (root / 'RENKU-N150-EARLY.txt').mkdir()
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
                'KERN: n150_route stage=bad_field status=-13\n' + trace
                + ((tagged('route stage=exercise_enter') + tagged('route stage=exercise_return status=-7'))
                   if delayed else ''))
        code = capture.replace('/system/bin/', path + '/').replace('/boot/home/Desktop', path)
        if full:
            # Inject a full output device only at the mandatory trailer write.
            code = code.replace('"$probe_status" "$candidate_status" >>"$report"',
                                '"$probe_status" "$candidate_status" >>/dev/full')
            assert '/dev/full' in code
        env = dict(base_env, PATH=path+':'+base_env['PATH'], N150_OBSERVE_LEDGER='1')
        # A second launch cannot open either probe again.
        sp.run(['/bin/sh', '-c', code + '\nwait\n' + code + '\nwait\n'], check=True, cwd=path,
               timeout=10, env=env, stderr=sp.PIPE if full else None)
        assert (root / 'calls').read_text() == 'probe\nledger\n'
        assert (root / 'mode').read_text().strip() == ('' if foreign or probe_failed else '1')
        name = root / 'RENKU-N150-RUN002.txt'
        if full:
            assert not name.exists()
            return
        actual = name.read_text()
        side = root / 'RENKU-N150-ROUTE.txt'
        early = root / 'RENKU-N150-EARLY.txt'
        if foreign:
            assert actual == text and guest(actual) and not side.exists() and not early.exists()
            return
        if not lost_early:
            saved = early.read_text()
            assert saved.startswith('capture_stage=early\n') and '\ncandidate_execution=' not in saved
            assert f'candidate_early={early_state}' in saved
            assert 'windows' not in saved
        assert 'windows' not in actual
        if rc or partial or probe_failed or lost_early or sid_fault:
            assert f'candidate_report_exit={rc}\ncapture=failed' in actual, actual
            assert 'capture=complete' not in actual
            for parser in (parse, ledger, guest):
                reject(parser, actual)
            if lost_early:
                assert 'capture_stage=final early=unavailable' in actual
        else:
            expected = text.replace('candidate_observation=', f'candidate_session_v1={SID}\ncandidate_observation=')
            assert actual == expected.replace('n150_report_exit=0',
                                          'capture_stage=final early=recorded session=v1\nn150_report_exit=0'), actual
            assert 'REVIEW_SEPARATELY' in parse(actual)
            assert ledger(actual) == 'BLOCKED'
            mark = 'candidate_observation='
            retry = 'candidate_ioctl=v2 errno=11\ncandidate_retry=state_changed\n'
            historical_error = actual.replace(mark, retry + mark)
            assert ledger(historical_error) == 'BLOCKED'
            assert 'REVIEW_SEPARATELY' in parse(historical_error)
            for refused in (actual.replace(SID, '0'*32), actual.replace(SID, SID[:-1]),
                            actual.replace(SID, SID+'\ncandidate_session_v1='+SID),
                            actual.replace('candidate_session_v1='+SID+'\n', ''),
                            actual.replace(' session=v1', ''),
                            historical_error.replace('candidate_retry=state_changed\n', ''),
                            historical_error.replace(mark, retry + mark),
                            actual.replace('capture_stage=final', 'capture_stage=early'),
                            actual.replace('gpu_submission=NONE', 'gpu_submission=RETIRED'),
                            actual.replace('scanout_detail_v1=valid', 'scanout_detail_v1=invalid'),
                            actual.replace('version=4 size=248', 'version=4 size=112')):
                for parser in (parse, ledger, guest):
                    reject(parser, refused)
        context = side.read_text()
        assert context.endswith('route_context=end\n')
        complete = delayed and not rc and not sid_fault and len(windows) == 1
        unbound = bool(lost_early or probe_failed or partial or sid_fault)
        marker = 'unavailable' if no_log or unbound else 'seen' if complete else 'missing'
        rows = [line for line in context.splitlines() if line.startswith('windows')]
        assert rows == (['windows ' + windows[0]] if complete else []) + [
            'windows_marker=' + marker], context
        assert 'route_capture=' + ('complete' if complete else 'incomplete') in context
        if complete:
            assert [line for line in context.splitlines() if line.startswith('prepare ')] == [summary]
            assert context.count('timing start_us=') == 1
            assert 'timing start_us=1 prepare_us=2 submit_us=0 poll_us=0 return_us=10 budget_us=90000' in context
            assert context.count('capture read=') == 1 and 'capture read=-3 put=-4 failed_puts=01' in context
            assert 'exercise_return_marker=nonzero' in context and 'final_marker=seen' in context
            assert 'failure_stage=prior_tree_recheck first_failure=TREE_CHANGED' in context
            assert context.count('range ordinal=') == int(windows[0].split()[1].split('=')[1])
            assert all(f'candidate_session_v1={SID}' in r for r in (context, actual, saved))
            bundle(actual, saved, context)
            reject(lambda data: bundle(actual, data, context), saved.replace(SID, SID[::-1]))
            for tampered in (context.replace(SID, SID[::-1]), context.replace('elapsed_us=125', 'elapsed_us=126'),
                             context.replace('route_capture=complete', 'route_capture=incomplete'),
                             context.replace('failure_stage=prior_tree_recheck', 'failure_stage=none'),
                             context.replace('grant source=', 'missing source='), context[:-1]):
                reject(lambda data: bundle(actual, saved, data), tampered)
        else:
            assert 'timing start_us=' not in context and 'grant source=' not in context
            assert f'final_marker={marker}' in context
        if unbound:
            assert 'candidate_session_v1=' not in context and 'route_capture=incomplete' in context
        elif not no_log:
            assert 'route=pci_reserve status=-1' in context
        polls = 1 if unbound else (2 + late_window if complete else 4)
        assert f'route_polls={polls}' in context, context
        waits = root / 'waits'
        assert (waits.read_text() if waits.exists() else '') == 'wait\n'*(polls - 1)
        if no_log:
            assert 'syslog=unavailable' in context and 'app_server_image=unknown' in context
            return
        assert 'app_server_image=framebuffer' in context
        # No unscoped messages or data from the previous boot.
        for private in ('0xabcdef', 'private', 'vesa', 'bad_field', 'route=attach',
                        'fixture=', 'intel=device_open', 'intel=scanout_mapped'):
            assert private not in context, context

with tempfile.TemporaryDirectory() as work:
    sp.run(['bash', str(here / 'build-route-host.sh'), str(repo)], check=True, cwd=work)
    total = 0

    def execute(case, rc=0, observe=True, starts=0, samples=7):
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
            assert 'capture=complete' not in out and 'candidate_wait=incomplete' in out
            if case == 'running':
                assert 'candidate_execution=RUNNING' in out and 'reason=completion_timeout' in out
            else:
                assert 'candidate_execution=NOT_RUN' in out and 'reason=start_timeout' in out
                assert 'samples=6 saw_running=0 last=NOT_RUN end=window' in out
            for parser in (parse, ledger, guest):
                reject(parser, out)
        else:
            assert out.endswith('capture=complete\n')
            assert out.count('submitted_mask=0 verified_mask=0') == 1
            if case != 'foreign':
                assert 'probe_only submission_enabled=0 see_candidate_execution=1 blocker_code=6' in out
                reject(guest, out)
        total += 1
        print('HOST', log.splitlines()[-1], 'observe=' + str(int(observe)))
        return out, log

    # Assemble the exact x86_64 kernel fragment, without executing it or
    # relying on a host source of entropy. Boot identity is not a GPU grant.
    patch = (run / 'owner/live-boot.patch').read_text()
    fragment = patch[patch.index('+#ifdef __x86_64__'):patch.index('+#endif')+7]
    fragment = '\n'.join(line.removeprefix('+') for line in fragment.splitlines())
    sp.run(['g++', '-std=c++17', '-Wall', '-Wextra', '-Werror', '-O2', '-ffreestanding',
            '-mno-red-zone', '-fno-exceptions', '-c', '-x', 'c++', '-', '-o', 'sid.o'],
           cwd=work, input=('using uint64=unsigned long long;\n'
                            'void add_boot_item(const char*,void*,unsigned long);\n'
                            'void publish() {\n'+fragment+'\n}\n'), text=True, check=True)
    for fault in ('', 'missing', 'size', 'version', 'zero', 'changed'):
        env = dict(base_env, N150_OBSERVE_LEDGER='1', N150_CAPTURE_SESSION='1',
                   N150_EARLY_FD='3', TEST_SESSION_FAULT=fault)
        session = sp.run(['/bin/sh', '-c', 'exec ./route-host late 3>early'],
                         cwd=work, text=True, capture_output=True, env=env, timeout=8)
        out, log = session.stdout, session.stderr
        assert 'probes=2 ' in log and session.returncode == (2 if fault else 0), (fault, log)
        if fault:
            assert 'candidate_report=INVALID' in log and 'field=session' in log
            assert 'capture=complete' not in out and '\ncandidate_execution=' not in out
        else:
            assert out.count('candidate_session_v1=' + SID + '\n') == 1
            assert (Path(work) / 'early').read_text() == (
                f'candidate_session_v1={SID}\ncandidate_early=NOT_RUN\n')
            for stage in ('exercise_enter', 'exercise_return'):
                assert log.count(f'n150_sid={SID} n150_route stage={stage}') == 1
            assert 'mock_starts=1' in log
    print('PASS TL06 session ABI v1, 2 original opens, 1 mock launch, 5 session faults')
    for fault in ('', 'missing', 'sid', 'ledger', 'size', 'version', 'reserved', 'stage',
                  'reason', 'words', 'attempt', 'posted', 'retired', 'restored', 'idle', 'binding'):
        env = dict(base_env, N150_OBSERVE_LEDGER='1', N150_CAPTURE_SESSION='1')
        if fault:
            env['TEST_SUBMISSION_FAULT'] = fault
        p = sp.run(['./route-host', 'late'], cwd=work, text=True, capture_output=True, env=env, timeout=8)
        assert p.returncode == (2 if fault else 0), (fault, p.stderr, p.stdout)
        if fault:
            assert 'candidate_report=INVALID' in p.stderr and 'field=submission' in p.stderr
            assert '\nsubmission_v1=' not in p.stdout and '\ncandidate_execution=' not in p.stdout
        else:
            assert f'submission_v1=valid sid={SID} mode=unknown ' in p.stdout
            assert 'end=terminal submission=v1\n' in p.stdout
    print('PASS TL11 CLI, valid supplemental read and 15 rejected mutations, no extra device opens')
    initial, _ = execute('initial', observe=False, samples=1)
    assert 'observation=single_sample' in parse(initial)
    assert 'NO_START_OBSERVED' in parse(initial) and ledger(initial) == 'NOT_RUN'
    archived_idle = initial.replace('platform_v1=', 'candidate_observation=bounded first=NOT_RUN '
                                    'samples=6 saw_running=0 last=NOT_RUN end=window\nplatform_v1=', 1)
    assert 'observation=bounded_window' in parse(archived_idle) and ledger(archived_idle) == 'NOT_RUN'
    for parser in (parse, ledger):
        reject(parser, archived_idle.replace('samples=6', 'samples=5'))
    events = dict(owner='owner_module status=-9', pci='pci_reserve status=-1',
                  panel='n150_open status=-8', attach='attach status=-3', retain='pci_release status=-1')
    for fault, marker in events.items():
        out, log = execute(fault, observe=False, samples=1)
        assert out == initial and marker in log
    print('PASS identical ledger bytes for unopened display and five different injected failure paths')
    for fault, marker in events.items():
        out, log = execute(fault, rc=4)
        assert marker in log
        if fault == 'retain':
            assert log.index('attach status=-3') < log.index(marker) and 'refs=1' in log
        if fault == 'pci':
            pci_log = log
            for options in ({}, {'no_log': True}, {'fail': True}, {'delayed': True}):
                test_capture(work, out, log, **options)
    foreign, _ = execute('foreign', observe=False, samples=1)
    assert guest(foreign) and 'FOREIGN_GPU' in parse(foreign)
    test_capture(work, foreign, '', foreign=True)
    print('PASS capture, error exit, redaction, unavailable syslog and unmodified foreign-GPU grammar')
    assert execute('late', observe=False, samples=1)[0] == initial
    late, _ = execute('late', starts=1, samples=4)
    for options in ({}, {'delayed': True}, {'full': True}, {'lost_early': True},
                    {'partial': True}, {'probe_failed': True}):
        test_capture(work, late, pci_log, **options)
    for fault in ('missing', 'invalid', 'early', 'duplicate', 'state'):
        test_capture(work, late, pci_log, delayed=True, sid_fault=fault)
    print('PASS TL06 rejects 5 missing, invalid, inconsistent or duplicate EARLY and RUN002 bindings')
    for late_window in (1, 2):
        test_capture(work, late, pci_log, delayed=True, late_window=late_window)
    for reason in ('stale', 'deadline', 'map_failed', 'denied'):
        refused = FULL95.replace('no_context reserve=none', f'{reason} reserve=denied')
        test_capture(work, late, pci_log, delayed=True, windows=(refused,))
    for rows in ((), (FIRST, SECOND), (FIRST,), (FULL95,), (NONE,),
                 (NONE.replace('no_grant', 'none'),),
                 (SECOND.replace('no_context', 'protected').replace('released', 'retained'),),
                 ('allowed=8 tried=8 first=8 selected=1 skip=no_extras reserve=released',)):
        test_capture(work, late, pci_log, delayed=True, windows=rows)
    print('PASS passive GGTT windows, late, unavailable, malformed and ambiguous syslog, per-window counts')
    elapsed, _ = execute('elapsed93', starts=1, samples=16)
    assert 'elapsed_us=8009491' in elapsed and 'samples=15 saw_running=1 last=BLOCKED' in elapsed
    assert ledger(elapsed) == 'BLOCKED'
    # Standalone v1..v4 + scanout + ledger only. No invented boot wrapper.
    standalone = runpy.run_path(run / 'kernel/classify-candidate.py')['late93']
    wire = 'platform_v1=' + elapsed.split('platform_v1=')[1].split('n150_report_exit=')[0]
    assert standalone(wire) == 'BLOCKED elapsed_us=8009491 pre_submit=1 cause=UNKNOWN'
    for parser in (parse, ledger, guest):
        reject(parser, wire)
    for old, new in (('BLOCKED', 'HARDWARE_PASSED'), ('copy_status=1', 'copy_status=8'),
                     ('verified_mask=0', 'verified_mask=3'), ('submitted_mask=0', 'submitted_mask=3'),
                     ('cleanup_reported=1', 'cleanup_reported=0'), ('v1_picture=equal', 'v1_picture=not_checked'),
                     ('cause=none', 'cause=unknown_alias'), ('valid_flags=0001ffff', 'valid_flags=0000ffff'),
                     ('sample1_mocs3=00000005', 'sample1_mocs3=00000031'),
                     ('sample0_l3_pair=00100030', 'sample0_l3_pair=00110030'),
                     ('dma_transition=NOT_STARTED', 'dma_transition=RESTORED'),
                     ('elapsed_us=8009491', 'elapsed_us=0')):
        assert old in wire
        reject(standalone, wire.replace(old, new))
    reject(standalone, wire + "capture=complete\n")
    reject(standalone, wire.split('scanout_detail_v1=')[0])
    print("PASS standalone LATE93 refusal, 14 invalid records rejected")

    assert 'first=NOT_RUN samples=3 saw_running=0 last=BLOCKED' in late
    assert 'phase=prior_tree' in late and ledger(late) == 'BLOCKED'
    assert 'NO_START_OBSERVED' not in parse(late)
    assert 'saw_running=1 last=BLOCKED' in execute('progress', starts=1, samples=4)[0]
    for case in ('blocked', 'detach', 'between'):
        out, log = execute(case, starts=1, samples=2)
        assert 'candidate_execution=BLOCKED' in out and ledger(out) == 'BLOCKED'
        if case in ('detach', 'between'):
            assert 'display_owner_state=0' in out
    exercise, log = execute('exercise', rc=4)
    assert 'exercise_module status=-9' in log and 'display_owner_state=1' in exercise
    assert 'identity_dma_candidate=rejected' in execute('translation', rc=4)[0]
    execute('running', rc=4, samples=31)
    for case, n in [('ioerr', 2), ('first_bad', 1), ('malformed', 2), ('transition', 3),
                    ('interrupted', 1), ('contradiction', 7)]:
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
    runpy.run_path(str(here / 'check-session.py'))
    print('RUN30_HOST_ROUTE=PASS hardware=NOT_TESTED')
