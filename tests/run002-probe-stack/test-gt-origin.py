#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Cross-check TL14 GT observations in the shell, bundles, and kernel-only refusals."""
from pathlib import Path
import re
import runpy
import sys

if not __debug__:
    raise RuntimeError('Assertions required')
if len(sys.argv) not in (2, 3):
    raise SystemExit('usage: test-gt-origin.py OWNER107_LOG [GT_LOG]')
tools = runpy.run_path(str(Path(__file__).with_name('test-route-tl10.py')))
validate = tools['parser']['validate_session_bundle']
refusal = tools['parser']['kernel_refusal']
reject = tools['_rejected']
blocks = Path(sys.argv[1]).read_text().split('TL13_CASE ')[1:]
counts = [0, 0]


def case(state):
    return next(b for b in blocks if b.startswith(f'case=7 state={state} injection=none word=0\n'))


def field(text):
    row, = [line for line in text.splitlines() if ' n150_origin ' in line]
    return re.search(r' gt=[0-9a-f]{11}(?= end$)', row)[0]


def check(session, fragment, valid=False, *, change=None, changes=()):
    """Corrupt all copies together. A missing shell witness cannot explain Python rejection."""
    ledger, raw, main, early, route = session.data
    original = field(raw)
    assert raw.count(original) == route.count(original) == 1
    log, trace = (x.replace(original, fragment) for x in (raw, route))
    if change:
        old, new = change
        assert all(x.count(old) == 1 for x in (ledger, log, main, trace))
        ledger, log, main, trace = (x.replace(old, new) for x in (ledger, log, main, trace))
    for old, new in changes:
        assert old in log or old in ledger
        ledger, log, main, trace = (x.replace(old, new) for x in (ledger, log, main, trace))
    assert log != raw or valid
    report, first, witness = session.capture(log, ledger)
    # A corrupted CLI may fail capture before syslog is read. Python
    # still gets a complete report with all replicas corrupted together.
    assert first == early and (report == main or (changes and 'capture=failed' in report))
    state = re.search(r'^candidate_execution=(\w+)', main, re.M)[1]
    if valid:
        assert witness == trace and 'route_capture=complete' in witness, (fragment, witness)
        assert validate(main, early, trace, log) == validate(main, early, trace) == state
        if state != 'HARDWARE_PASSED':
            assert fragment in refusal(log)
        if log != raw:
            reject(validate, main, early, trace, raw)
    else:
        assert 'route_capture=incomplete' in witness and '\norigin ' not in witness, (fragment, witness)
        reject(validate, main, early, trace, log)
        reject(validate, main, early, trace)
        reject(refusal, log)
    counts[valid] += 1


def check_injections(path):
    """Compare the compact report with independent MMIO fixture observations."""
    data = path.read_text()
    seen = set()
    returns = dict(return3=16, return7=16, resumed=17, cache=18)
    for block in data.split('TL13_CASE ')[1:]:
        marker, = [line for line in block.splitlines() if line.startswith('TL14_GT case=')]
        injected = dict(word.split('=') for word in marker.split()[1:])
        name = injected['case']
        assert name not in seen
        seen.add(name)
        verify = tools['model_session'](block)
        ledger, raw, main, early, route = verify.data
        gt = field(raw)
        assert gt in route and gt.endswith(injected['signal'])
        assert 'verified_mask='+injected['verified']+' ' in ledger
        assert ' attempt='+injected['loads']+' ' in ledger
        assert 'final outcome='+injected['outcome']+' ' in route
        if name == 'prior':
            # With neither cold nor CSB frames, the new reason is itself
            # enough to reject an attempted downgrade to historical TL13.
            untagged = ''.join(line for line in raw.splitlines(True) if ' n150_origin ' not in line)
            copies = [''.join(line for line in item.splitlines(True)
                              if not line.startswith(('candidate_telemetry=', 'origin ')))
                      for item in (main, early, route)]
            witness = verify.capture(untagged, early_tag='', final_tag='')[2]
            assert 'route_capture=incomplete' in witness
            reject(validate, *copies, untagged)
            reject(lambda: validate(*copies, untagged, historical_tl13=True))
            reject(lambda: refusal(untagged, historical_tl13=True))
            counts[0] += 1
        wrong = {
            'cache': [('cleanupReported=1 status=-1', 'cleanupReported=1 status=0')],
            'bad_fill': [('cleanupReported=1 status=0', 'cleanupReported=1 status=-1'),
                         ('verification=PARTIAL', 'verification=COMPLETE'), ('gpu=RETIRED', 'gpu=NONE')],
            'prior': [('dma=NOT_STARTED', 'dma=ACTIVE')],
            'after_load': [('copy=10/1 fill=10/1', 'copy=11/0 fill=11/0')],
        }
        for old, new in wrong.get(name, ()):
            assert raw.count(old) == 1
            reject(refusal, raw.replace(old, new))
            counts[0] += 1
        if name in ('post_resume', 'pre_bind'):
            check(verify, ' gt=30800000001')
        if name in ('bad_copy', 'bad_fill'):
            # Retired work with a mismatch is a clean return, not a held close.
            for bad in ('31800000001', '418ffffffff'):
                check(verify, ' gt='+bad)
            mask = injected['verified']
            for old, new in ((' verified='+mask+' ', ' verified='+str(3-int(mask))+' '),
                             ('9/6', '9/0'), ('8/0', '8/6')):
                assert raw.count(old) == 1
                reject(refusal, raw.replace(old, new))
                counts[0] += 1
            invalid = ((' verified='+mask+' ', ' verified='+str(3-int(mask))+' '),
                       ('verified_mask='+mask+' ', 'verified_mask='+str(3-int(mask))+' '))
            check(verify, gt, changes=invalid)
        if name in ('prior', 'between_resets', 'mode', 'pre_bind', 'first_word',
                    'descriptor', 'before_load', 'after_load', 'stop', 'return3'):
            # If GT was the first reason, its stage must identify that operation.
            check(verify, ' gt=31800000001')
        if name in ('cache', 'power'):
            reject(refusal, raw.replace('fill=8/0', 'fill=11/0'))
            counts[0] += 1
            assert gt.startswith(' gt=318')
            assert injected['verified'] == '3' and injected['outcome'] == '5'
            for bad in ('31600000001', '31700000001', '417ffffffff'):
                check(verify, ' gt='+bad)
            # A different close failure can occur after completed cleanup
            # but before observing the last GT sample.
            check(verify, ' gt=11700000000', True, change=(' reason=gt_fault ', ' reason=release_failed '))
        if name in returns:
            assert gt.startswith(f' gt=3{returns[name]:02d}'), (name, gt)
        if injected['outcome'] != '3':
            assert gt in refusal(raw)
        if ' reason=gt_fault ' in ledger:
            check(verify, ' gt=11800000000')
        elif injected['outcome'] == '3':
            check(verify, ' gt=31800000001')
        else:
            check(verify, '')
    assert returns.keys() <= seen
    assert data.splitlines()[-1] == f'PASS TL14 GT {len(seen)} Linux model sessions, no target execution'
    print('PASS TL14 GT', len(seen), 'joined Linux fault and control sessions')


passed = tools['model_session'](case(0))
posted = tools['model_session'](case(9))
legacy = tools['model_session'](case(7))
reset = tools['model_session'](case(29))
# Inherited failure before capture. No cold snapshot, no LOAD attempt.
entry = ''.join(line for line in case(7).splitlines(True) if ' n150_cold ' not in line)
entry = entry.replace(' sample=1 ', ' sample=0 ').replace('0.activate.engine', '0.capture.image')
entry = entry.replace(' reason=owner ', ' reason=engine ').replace(field(entry), ' gt=00000000000')
early = tools['model_session'](entry)

for session in (passed, posted, legacy, early):
    gt = field(session.data[1])
    for damaged in ('', gt+gt, gt[:-1], gt+'0', gt+' extra=1', ' '+gt, gt.replace('gt=', 'GT=')):
        check(session, damaged)

for bad in ('11800000001', '118FFFFFFFE', '118ffffffff', '1180000000g',
            '01800000000', '00000000002', '00000000001', '10000000000',
            '11900000000', '19900000000', '10a00000000', '51800000000',
            '20100000002', '20200000001', '30100000001', '318fffffffe',
            '201ffffffff', '318ffffffff', '41800000001', '400ffffffff', '419ffffffff'):
    check(early, ' gt='+bad)

# Success always needs a clean close. Even nonzero payload bits may be stale.
for bad in ('00000000000', '10900000000', '11700000000', '31800000001', '418ffffffff'):
    check(passed, ' gt='+bad)
check(passed, ' gt=118fffffffe', True)
for snapshot in (legacy, posted):
    check(snapshot, ' gt=00000000000')
for bad in ('20100000001', '30200000001', '31100000001', '401ffffffff', '411ffffffff'):
    check(posted, ' gt='+bad)
for bad in ('20100000001', '401ffffffff', '11200000000', '11300000000', '31200000001', '413ffffffff'):
    check(legacy, ' gt='+bad)

# A later observation cannot change the first failure. GT may be the first
# cause only if the saved sample itself is failed or unreadable.
for at in range(12, 19):
    check(posted, f' gt=3{at:02d}00000001', True)
check(posted, ' gt=412ffffffff', True)
for session, reason, signal in ((early, 'engine', '20100000001'), (early, 'engine', '401ffffffff'),
                                (legacy, 'owner', '30300000001'), (reset, 'clock', '30400000001'),
                                (posted, 'csb', '31200000001')):
    cause = (' reason='+reason+' ', ' reason=gt_fault ')
    check(session, ' gt='+signal, True, change=cause)
    check(session, ' gt=11800000000', change=cause)
check(early, ' gt=00000000000', change=(' reason=engine ', ' reason=gt_fault '))
capture = tools['model_session'](entry.replace('0.capture.image', '0.capture.engine'))
check(capture, ' gt=30200000001', True, change=(' reason=engine ', ' reason=gt_fault '))

# A failed PTE return can carry raw pixel observations, but the paired
# job returns CleanupPending. Neither partial nor full verified bits survive.
retained = tools['model_session'](case(10))
for mask, verification, fill, result in ((3, 'COMPLETE', 8, 0), (1, 'PARTIAL', 9, 6)):
    check(retained, ' gt=31600000001', changes=(
        ('verified=0 copy=11/0 fill=11/0', f'verified={mask} copy=8/0 fill={fill}/{result}'),
        ('copy_status=11 copy_result=0 color_fill_status=11 color_fill_result=0',
         f'copy_status=8 copy_result=0 color_fill_status={fill} color_fill_result={result}'),
        ('verified_mask=0', f'verified_mask={mask}'), ('verification=NONE', 'verification='+verification),
        ('stage=park reason=csb', 'stage=restore reason=gt_fault'), ('pte=7/0', 'pte=7/3'),
        ('sq_restored=0 ring=1 binding=2', 'sq_restored=1 ring=1 binding=1'),
        ('stop=258 exit=', 'stop=2 exit=')))

if len(sys.argv) == 3:
    check_injections(Path(sys.argv[2]))

print('PASS TL14 GT shell, bundle and kernel-only controls,', counts[1], 'accepted,',
      counts[0], 'damaged or contradictory samples rejected, Linux model only')
