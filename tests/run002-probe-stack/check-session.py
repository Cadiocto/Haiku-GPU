#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""TL06. Feed the production observer the two sanitized #96 timelines.
IDs, grant and per-range rows are synthetic fixtures for the new protocol.
No claim about unreported PTEs, allocation or execution on the board.
"""
from pathlib import Path
import itertools
import shlex
import subprocess as sp
import tempfile

repo = Path(__file__).resolve().parents[2]
src = (repo/'experiments/run002/kernel/live-capture-bcs0.sh').read_text()
block = src[src.index('n150_prepare_summary() ('):src.index('desktop=/boot/home/Desktop')]
find = 'logdir=$(/system/bin/finddir B_SYSTEM_LOG_DIRECTORY 2>/dev/null) || logdir='
# Desktop and diagnostic observers poll independently. Require one
# system log lookup in each, with no lookup in the shared parser.
shared, desktop = block.split('n150_desktop_report() (')
desktop, diagnostic = desktop.split('n150_route_context() (')
assert find not in shared and desktop.count(find) == diagnostic.count(find) == 1
block = block.replace(find, 'logdir="$PWD"').replace('/system/bin/listimage', './absent-listimage')
A = '0123456789abcdef0000000000000001'
B = '0102030405060708090a0b0c0d0e0f10'
stats = 'ggtt=no_context checked=512 zero=0 occupied=512 unstable=0 unavailable=0 longest=0 metadata=0'
ledger = ('candidate_execution=BLOCKED startup=0 teardown=0 copy_status=1 copy_result=1 '
          'color_fill_status=1 color_fill_result=1 submitted_mask=0 verified_mask=0 elapsed_us=8128566')
views = dict(
    v2_line=('platform_v2=valid version=2 size=112 reserved=0/0 v1_modules=7f v1_live_usb=1 '
             'v1_phase=engine_restore v1_engine_mask=17 v1_failed_engine=0 v1_parked=1 '
             'v1_domain_restored=0 v1_picture=equal'),
    v3_line=('platform_v3=valid version=3 size=128 cleanup_reported=1 reserved=0 '
             'first_failure=APERTURE_UNAVAILABLE failure_stage=acquire_policy native_status=-2147483633 '
             'cleanup_status=OK cleanup_native_status=0 dma_transition=NOT_STARTED gpu_submission=NONE '
             'verification=NONE outcome=BLOCKED'),
    cache_line='cache_policy_v4=valid version=4 size=248 reason=none stage=none item=none valid_flags=0001ffff',
    scan_line='scanout_detail_v1=valid version=1 cause=none')


def episode(sid, elapsed, start, prepare, returned):
    body = [
        'route stage=exercise_enter',
        'route stage=exercise_return status=-2147483633',
        f'final outcome=1 startup=0 teardown=0 elapsed_us={elapsed} submitted=0 verified=0 copy=1/1 fill=1/1',
        'prepare reason=plan_ggtt preflight=ready ' + stats,
        'platform_final first=APERTURE_UNAVAILABLE stage=acquire_policy native=-2147483633 '
        'phase=engine_restore dma=NOT_STARTED picture=1',
        'cleanup_final cleanupReported=1 status=0',
        'execution_final merged=1 gpu=NONE verification=NONE',
        'cache_final v4=1 valid_flags=0001ffff reason=none stage=none',
        'scanout_final cause=0',
        f'timing start_us={start} prepare_us={prepare} submit_us=0 poll_us=0 return_us={returned} budget_us=90000',
        'windows allowed=8 tried=8 first=127 selected=none skip=no_context reserve=none',
        'grant source=kernel allocation=no_context inventory=65536 eligible=0 pages=0 ranges=8']
    for i, index in enumerate((127, 126, 125, 124, 96, 72, 48, 24), 1):
        body.append(f'range ordinal={i} index={index} ' + stats)
    return [f'KERN: n150_sid={sid} n150_{row} end\n' for row in body]


a = episode(A, 8115187, 7790370, 10358789, 10527748)
b = episode(B, 8128566, 7610998, 10175946, 10345159)
tests = 0


def check(name, rows, complete=False, *, rotate=None, polls=None, sid=B, line=ledger,
          shell='/bin/sh', evidence=views, count=8):
    global tests
    with tempfile.TemporaryDirectory() as d:
        path = Path(d)
        (path/'syslog').write_text(''.join(rows))
        if rotate:
            (path/'next').write_text(''.join(rotate))
        cmd = ('set -f\nsleep(){ echo wait >>waits; if [ -f next ]; then mv next syslog; fi; }\n'
               + block + '\n' + '\n'.join(f'{k}={shlex.quote(v)}' for k, v in
                   dict(evidence, ledger_line=line, session=sid, bound='1', identity='1').items()) + '\nn150_route_context\n')
        p = sp.run([shell], input=cmd, cwd=d, capture_output=True, check=True, text=True, timeout=8)
        text = p.stdout
        assert not p.stderr, (name, p.stderr)
        waits = path/'waits'
        nw = len(waits.read_text().splitlines()) if waits.is_file() else 0
    tests += 1
    polls = polls or (1 if complete else 4)
    assert nw + 1 == polls and f'route_polls={polls}\n' in text, (name, text)
    assert 'route_capture=' + ('complete' if complete else 'incomplete') + '\nroute_context=end\n' in text, (name, text)
    assert '7790370' not in text and '8115187' not in text and A not in text, (name, text)
    if complete:
        assert text.count('timing start_us=') == 1 and 'timing start_us=7610998 ' in text
        assert text.count('windows allowed=') == 1 and 'windows_marker=seen' in text
        assert text.count('range ordinal=') == count and 'final_marker=seen' in text
        returned = 'ok' if 'HARDWARE_PASSED' in line else 'nonzero'
        assert f'exercise_return_marker={returned}' in text and 'elapsed_us=8128566' in text
        if returned == 'ok':
            assert 'format=renku_route_4\n' in text and evidence['telemetry']+'\n' in text
            assert '\norigin tl=15 ' in text and '\nsubmission mode=execlists ' in text
    else:
        for forbidden in ('timing ', 'prepare ', 'final outcome=', 'grant ', 'range ', 'windows ', 'marker=seen'):
            assert forbidden not in text, (name, text)
    if tests <= 10:
        print('TL06', name, 'polls', polls, 'complete' if complete else 'incomplete')
    return text


# The ioctl and delayed output are exercised as production code. Compare
# their canonical bytes with the independent B fixture consumed by sh.
with tempfile.TemporaryDirectory() as work:
    run = repo/'experiments/run002'
    with (run/'boot/renku-efi-inventory.patch').open('rb') as patch:
        sp.run(['git', 'apply', '--include=headers/private/kernel/boot/n150_efi_reservations.h', '-'],
               stdin=patch, cwd=work, check=True)
    inc = [Path(work)/'headers/private/kernel', repo/'tests/run002-vtd-native', repo/'tests/run002-mock',
           run, *(run/folder for folder in ('boot', 'kernel', 'owner', 'acpi', 'pci'))]
    sp.run(['g++', '-std=c++17', '-O2', '-Wall', '-Wextra', '-Werror', '-fstack-usage',
            '-ffunction-sections', '-fdata-sections', '-fsanitize=undefined', '-fno-sanitize-recover=all',
            *['-I'+str(folder) for folder in inc], Path(__file__).with_name('session-host.cpp').resolve(),
            run/'kernel/NativeGpuMmio.cpp', '-Wl,--wrap=geteuid,--gc-sections', '-o', 'sid'],
           cwd=work, check=True)
    trace = sp.run(['./sid'], check=True, stdout=sp.PIPE, text=True, cwd=work).stdout
    records = ['KERN: '+row for row in trace.splitlines(keepends=True)]
    assert records.pop(7) == (f'KERN: n150_sid={B} n150_submission mode=unknown init_stop=0 stage=none '
        'reason=none words=0 attempt=0 posted=0 retired=0 sampled=0 stop=0 idle=0 pte=0/0 cancel=0 '
        'sq_restored=0 ring=0 binding=0 end\n')
    assert records == b[2:]
    print('PASS TL06 real reportControl, deferred emitter, 18 legacy rows + one submission exactly once, synthetic B')

check('B', b, True)
check('A+B', a+b, True)
check('B-no-windows', b[:10])
check('A+B-no-windows', a+b[:10])
check('B-enter-only', b[:1])
check('A+B-enter-only', a+b[:1])
check('A then B completes', a+b[:1], True, rotate=a+b, polls=2)
check('old file rotated out', a+b[:10], True, rotate=b, polls=2)
check('no cross-rotation join', b[:10], rotate=b[10:])
check('interleaving', list(itertools.chain.from_iterable(zip(a, b))), True)
check('B with A still being written', b+a[:8], True, shell='/bin/bash')
check('complete A alone', a)
check('A presented as B', [r.replace(A, B) for r in a])
check('missing SID', [r.replace('n150_sid='+B+' ', '') for r in b])
check('different terminal', b, line=ledger.replace('8128566', '8128567'))
check('two attempts', b+b)
check('unframed tail', b[:-1]+[b[-1].rstrip('\n')])
check('truncated prefix', [b[0][15:]] + b[1:])
check('truncated payload', b[:-1]+[b[-1][:-6]+'\n'])
for n in range(len(b)):
    check('duplicate', b[:n+1]+b[n:])
    check('partial', b[:n]+b[n+1:])
    check('wrong session', b[:n]+[b[n].replace(B, A)]+b[n+1:])
for old, new in (('ordinal=2', 'ordinal=3'), ('index=126', 'index=127'), ('ranges=8', 'ranges=9'),
                 ('inventory=65536', 'inventory=0x10000'), ('pages=0', 'pages=7'),
                 ('allocation=no_context', 'allocation=unknown'), ('source=kernel', 'source=guest'),
                 ('start_us=7610998', 'start_us=bad'), ('budget_us=90000', 'budget_us=99999'),
                 ('gpu=NONE', 'gpu=RETIRED'), ('phase=engine_restore', 'phase=complete'),
                 ('cleanupReported=1', 'cleanupReported=0'), ('cause=0', 'cause=5'),
                 ('copy=1/1', 'copy=8/0'), ('fill=1/1', 'fill=8/0'),
                 ('reason=plan_ggtt', 'reason=garbled'), ('preflight=ready', 'preflight=forged'),
                 ('metadata=0', 'metadata=513'), ('checked=512', 'checked=511')):
    broken = [r.replace(old, new) for r in b]
    assert broken != b
    check('damaged', broken)
# The shipping path may issue one range, or fail before mapping any.
# Exercise both wire cases independently of the eight-range replay.
idle = b[:10] + [
    f'KERN: n150_sid={B} n150_windows allowed=0 tried=0 first=none selected=none skip=no_grant reserve=denied end\n',
    f'KERN: n150_sid={B} n150_grant source=kernel allocation=no_owner inventory=0 eligible=0 pages=0 ranges=0 end\n']
idle[3] = (f'KERN: n150_sid={B} n150_prepare reason=no_grant preflight=ggtt ggtt=not_run checked=0 zero=0 '
           'occupied=0 unstable=0 unavailable=0 longest=0 metadata=0 end\n')
check('empty refusal', idle, True, count=0)
check('no range with stale counters', idle[:3] + [b[3]] + idle[4:])
check('empty without authority', [r.replace('source=kernel', 'source=none') for r in idle], True, count=0)
check('corrupted trailing duplicate', b + [b[-1][:-1]])
check('overlapping tags', [f'KERN: n150_sid={A} ' + r for r in b])
check('range count mismatch', b[:-1])
good_views = dict(views)
good_views['v2_line'] = views['v2_line'].replace('engine_restore', 'complete').replace('domain_restored=0', 'domain_restored=1')
good_views['v3_line'] = ('platform_v3=valid version=3 size=128 cleanup_reported=1 reserved=0 '
                         'first_failure=NONE failure_stage=none native_status=0 cleanup_status=OK '
                         'cleanup_native_status=0 dma_transition=RESTORED gpu_submission=RETIRED '
                         'verification=COMPLETE outcome=HARDWARE_PASSED')
good_ledger = ('candidate_execution=HARDWARE_PASSED startup=0 teardown=0 copy_status=8 copy_result=0 '
               'color_fill_status=8 color_fill_result=0 submitted_mask=3 verified_mask=3 elapsed_us=8128566')
ready = 'ggtt=ready checked=512 zero=7 occupied=505 unstable=0 unavailable=0 longest=4 metadata=0'
success = [f'KERN: n150_sid={B} n150_{row} end\n' for row in (
    'route stage=exercise_enter',
    'route stage=exercise_return status=0',
    'final outcome=3 startup=0 teardown=0 elapsed_us=8128566 submitted=3 verified=3 copy=8/0 fill=8/0',
    'prepare reason=ready preflight=ready ' + ready,
    'platform_final first=NONE stage=none native=0 phase=complete dma=RESTORED picture=1',
    'cleanup_final cleanupReported=1 status=0',
    'execution_final merged=1 gpu=RETIRED verification=COMPLETE',
    'cache_final v4=1 valid_flags=0001ffff reason=none stage=none',
    'scanout_final cause=0',
    'timing start_us=7610998 prepare_us=10175946 submit_us=10234566 poll_us=10234567 return_us=10345159 budget_us=90000',
    'proof load=1 restored=7 index=64 limit=127 proved_us=10234568',
    'windows allowed=1 tried=1 first=64 selected=64 skip=none reserve=released',
    'grant source=kernel allocation=issued inventory=512 eligible=7 pages=7 ranges=1',
    'range ordinal=1 index=64 ' + ready)]
# Keep the original TL06 synthetic success as a negative control. Despite
# a complete proof row, missing both telemetry witnesses cannot certify it.
check('unversioned success', success, line=good_ledger, evidence=good_views, count=1)
build = '0123456789abcdef0123456789abcdef01234567'
submission = ('mode=execlists init_stop=0 stage=none reason=none words=4 attempt=1 posted=1 retired=1 '
              'sampled=1 stop=1 idle=1 pte=7/7 cancel=0 sq_restored=1 ring=1 binding=1')
origin = f'origin tl=15 build={build} sample=0 park={"0"*20} gt=11800000000 ctl=11800000000'
good_views.update(telemetry=f'candidate_telemetry=15 build={build} sid={B}',
                  submission_line=f'submission_v1=valid sid={B} {submission}')
check('missing kernel witness', success, line=good_ledger, evidence=good_views, count=1)
success[9:9] = [f'KERN: n150_sid={B} n150_{row} end\n' for row in (origin, 'submission '+submission)]
route = check('synthetic success', success, True, line=good_ledger, evidence=good_views, count=1)
assert origin+'\nsubmission '+submission+'\n' in route
for old, new in (('pages=7', 'pages=0'), ('eligible=7', 'eligible=6'), ('inventory=512', 'inventory=0'),
                 ('allocation=issued', 'allocation=lost'), ('source=kernel', 'source=none'),
                 ('index=64', 'index=65'), ('ready checked=512', 'ready checked=511'),
                 ('reserve=released', 'reserve=retained'), ('submit_us=10234566', 'submit_us=0'),
                 ('submit_us=10234566', 'submit_us=10345160'), ('poll_us=10234567', 'poll_us=0'),
                 ('exercise_return status=0', 'exercise_return status=-1'), ('longest=4', 'longest=3'),
                 ('reason=ready', 'reason=plan_ggtt'), ('verified=3', 'verified=1'), ('copy=8/0', 'copy=9/1')):
    broken = [r.replace(old, new) for r in success]
    assert broken != success
    check('contradictory success', broken, line=good_ledger, evidence=good_views)
print(f'PASS TL06 {tests} session checks, synthetic windows, no device access')

prior=tests
def proof_case(rows, valid=False, line=good_ledger, evidence=good_views):
    check('TL07 receipt', rows, valid, line=line, evidence=evidence, count=1)
proof, = [i for i, row in enumerate(success) if ' n150_proof ' in row]
proof_case(success[:proof]+success[proof+1:])
proof_case(success[:proof]+success[proof:proof+1]+success[proof:])
proof_case(success+[f'KERN: n150_sid={B} n150_route stage=attach status=-3 end\n'])
for old,new in (('load=1','load=0'),('load=1','load=2'),('restored=7','restored=6'),
                ('limit=127','limit=64'), ('limit=127','limit=512'),('index=64','index=63'),
                ('proved_us=10234568','proved_us=10234566'),('proved_us=10234568','proved_us=0'),
                ('proved_us=10234568','proved_us=0x456'),('proved_us=10234568','proved_us=1 extra=1')):
    mutated = success.copy()
    mutated[proof] = mutated[proof].replace(old,new)
    assert mutated != success
    proof_case(mutated)
for delta in (89999,90000,90001):
    proof_case([r.replace('proved_us=10234568',f'proved_us={10234566+delta}') for r in success],delta<90000)
for key,old,new in [('domain_restored','v1_domain_restored=1','v1_domain_restored=0'),
                    ('parked','v1_parked=1','v1_parked=0')]:
    broken = dict(good_views)
    broken['v2_line'] = broken['v2_line'].replace(old,new)
    proof_case(success, evidence=broken)
proof_case([r.replace('return_us=10345159','return_us=17000000') for r in success])
proof_case([r.replace('inventory=512','inventory=513') for r in success])
proof_case([r.replace('copy=8/0','copy=9/0') for r in success],line=good_ledger.replace('copy_status=8','copy_status=9'))
print(f'PASS TL07 {tests-prior} receipt checks including retirement at 89999, 90000 and 90001 us')

# The inherited GOP can place the start above 8. This sample originally
# starts at 64; scanning a second page moves its derived start to 63.
prior=tests
def inventory_case(blocks, eligible, clear, longest, valid):
    mutated = [row.replace('inventory=512 eligible=7', f'inventory={blocks*512} eligible={eligible}')
               .replace('zero=7 occupied=505', f'zero={clear} occupied={512-clear}')
               .replace('longest=4', f'longest={longest}') for row in success]
    proof_case(mutated, valid)

inventory_case(1, 511, 512, 512, True)
inventory_case(1, 511, 512, 7, False)
inventory_case(1, 511, 7, 7, False)
inventory_case(1, 510, 512, 512, False)
inventory_case(2, 384+7, 7, 7, True)
inventory_case(2, 385+7, 7, 7, False)
inventory_case(2, 384+511, 512, 512, True)
inventory_case(2, 385+511, 512, 512, False)
inventory_case(2, 511*2, 512, 512, False)
inventory_case(57, 384*56+7, 7, 7, True)
inventory_case(58, 7, 7, 7, False)
print(f'PASS TL08 {tests-prior} first-fit, raised floor, guard and run-count checks')



def check_driver_log(path, kind="va"):
    """Optional integration against N150_TL06_LOG from check.sh --va-only.
    The host bridge suppresses panel logging. Rebuild only its two framing
    rows from JOIN's real return code, keeping kernel and CLI records intact.
    """
    import runpy
    classify = runpy.run_path(repo/'experiments/run002/kernel/classify-candidate.py')
    total, mutations, expected = {
        'va': (46, 1076, {'HARDWARE_PASSED':7, 'BLOCKED':36, 'QUARANTINED':3}),
        'recovery': (8, 131, {'FAILED':5, 'QUARANTINED':3}),
        'grant': (21, 567, {'BLOCKED':16, 'HARDWARE_PASSED':5}),
    }[kind]
    episodes = path.read_text().split('TL06_CASE ' if kind=='va' else 'PRIMARY_MAP ')[1:]
    assert len(episodes) == total
    check_bundle = runpy.run_path(str(Path(__file__).with_name('test_bundle.py')))['check_bundle']
    contradictions = 0
    outcomes = {}
    for case in episodes:
        lines = case.splitlines()

        def one(prefix):
            row, = [line for line in lines if line.startswith(prefix)]
            return row

        rc = one('JOIN ' if kind=='recovery' else 'JOIN end-touch rc=').split()[2].partition('=')[2]
        body = [line for line in lines if line.startswith('n150_sid=')]
        active = body[0].split()[0]
        sid = active.partition('=')[2]
        assert all(line.startswith(active+' ') for line in body)
        rows = [active + ' n150_route stage=exercise_enter end',
                active + f' n150_route stage=exercise_return status={rc} end', *body]
        fields = dict(v2_line=one('platform_v2='), v3_line=one('platform_v3='),
                      cache_line=one('cache_policy_v4='), scan_line=one('scanout_detail_v1='),
                      ledger_line=one('candidate_execution='), submission_line=one('submission_v1='),
                      session=sid, bound='1', identity='1',
                      telemetry=one('candidate_telemetry='))
        with tempfile.TemporaryDirectory() as d:
            (Path(d)/'syslog').write_text(''.join(f'KERN: {r}\n' for r in rows))
            cmd = ('set -f\nsleep(){ return 1; }\n' + block + '\n' +
                   '\n'.join(f'{k}={shlex.quote(v)}' for k, v in fields.items()) + '\nn150_route_context\n')
            route = sp.run(['/bin/sh'], cwd=d, text=True, input=cmd, check=True, capture_output=True).stdout
        assert 'route_polls=1\nroute_capture=complete\n' in route, (lines[0], route)
        outcome = fields['ledger_line'].split()[0].partition('=')[2]
        outcomes[outcome] = outcomes.get(outcome, 0) + 1
        # The host harness supplies the probe trailer and initial sample.
        probe = ('RENKU-N150 RUN002 read-only report v5\n' + classify['EXACT'] +
                 '\nprobe_only submission_enabled=0 see_candidate_execution=1 blocker_code=6\n')
        tag = fields['telemetry'] + f'\ncandidate_session_v1={sid}\n'
        early = 'capture_stage=early\nn150_report_exit=0\n'+probe+tag+'candidate_early=terminal\n'
        main = (probe + tag + f'candidate_observation=bounded first={outcome} samples=1 '
                f'saw_running=0 last={outcome} end=terminal submission=v1\n'
                + fields['submission_line'] + '\n' + one('platform_v1=') + '\n'
                + '\n'.join(list(fields.values())[:5]) + '\ncapture_stage=final early=recorded session=v1\n'
                'n150_report_exit=0\ncandidate_report_exit=0\ncapture=complete\n')
        classify['validate_session_bundle'](main, early, route)
        contradictions += check_bundle(classify,main,early,route,rows)
    assert outcomes==expected and contradictions>=mutations, (kind,outcomes,contradictions)
    print(f'PASS TL08 {contradictions} contradictory records rejected across {total} {kind} sessions')
    print(f'PASS {total} {kind} driver traces + CLI in production shell and bundle validator, '
          'synthetic panel delimiters and probe envelope, host only:', outcomes)


if __name__ == '__main__':
    import sys
    if len(sys.argv) > 1:
        assert len(sys.argv) in (2,4)
        for trace,kind in zip(sys.argv[1:],('va','recovery','grant')):
            check_driver_log(Path(trace),kind)
