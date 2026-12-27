#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""TL15 model only. Cross-check the independent RESET_CTL record in sh and Python."""
from pathlib import Path
import re
import runpy
import sys

if not __debug__:
    raise RuntimeError('Assertions required')
if len(sys.argv) != 3:
    raise SystemExit('usage: test-reset-origin.py OWNER107_LOG CTL_LOG')
tools = runpy.run_path(str(Path(__file__).with_name('test-route-tl10.py')))
validate = tools['parser']['validate_session_bundle']
refusal = tools['parser']['kernel_refusal']
reject = tools['_rejected']
build = '0123456789abcdef0123456789abcdef01234567'
counts = [0, 0]


def row(text, marker):
    line, = [line for line in text.splitlines(True) if marker in line]
    return line


def ctl(text):
    return re.search(r' ctl=[0-9a-f]{11}(?= end\n)', row(text, ' n150_origin '))[0]


def change(session, new, valid=False):
    """Keep ROUTE and syslog identical so a mismatch cannot explain rejection."""
    _, raw, main, early, route = session.data
    old = ctl(raw)
    assert old != new and raw.count(old) == route.count(old) == 1
    log, trace = (x.replace(old, new) for x in (raw, route))
    report, first, witness = session.capture(log)
    assert (report, first) == (main, early)
    if valid:
        state = re.search(r'^candidate_execution=(\w+)', main, re.M)[1]
        assert witness == trace and 'route_capture=complete' in witness
        assert validate(main, early, trace, log) == validate(main, early, trace) == state
        if state != 'HARDWARE_PASSED':
            assert new in refusal(log)
        reject(validate, main, early, trace, raw)
        reject(validate, main, early, route, log)
    else:
        assert 'route_capture=incomplete' in witness and '\norigin ' not in witness, (new, witness)
        reject(validate, main, early, trace, log)
        reject(validate, main, early, trace)
        reject(refusal, log)
    counts[valid] += 1


def history(session, expected):
    """Reconstruct TL14 grammar from an unchanged observation, never from a CTL fault."""
    _, raw, main, early, route = session.data
    tag = row(main, 'candidate_telemetry=')
    sid = tag.partition(' sid=')[2].strip()
    assert tag == f'candidate_telemetry=15 build={build} sid={sid}\n'
    assert tag == row(early, 'candidate_telemetry=')
    frame = row(raw, ' n150_origin ')
    assert frame.startswith(f'KERN: n150_sid={sid} n150_origin tl=15 build={build} ')
    # The largest fixed-width fields must fit together in a kernel line
    # including SID, terminator and newline, before the syslog prefix.
    maximum = ('n150_sid=' + 'f'*32 + ' n150_origin tl=15 build=' + 'f'*40 +
               ' sample=2 park=1f337007fffffffff00f gt=418ffffffff ctl=418ffffffff end\n')
    assert len(frame.removeprefix('KERN: ')) == len(maximum) < 256 and frame.isascii()
    for line in raw.splitlines(True):
        assert line.isascii() and len(line.removeprefix('KERN: ')) < 256
    old = ctl(raw)

    def archived(text):
        return (text.replace('candidate_telemetry=15 ', 'candidate_telemetry=14 ')
                .replace('origin tl=15 ', 'origin tl=14 ').replace(' v=15', ' v=14').replace(old, ''))

    old_main, old_early, old_route, old_log = map(archived, (main, early, route, raw))
    assert validate(old_main, old_early, old_route, old_log, historical_tl14=True) == expected
    reject(validate, old_main, old_early, old_route, old_log)
    reject(lambda: validate(main, early, route, raw, historical_tl14=True))
    reject(refusal, old_log)
    if expected == 'HARDWARE_PASSED':
        reject(lambda: refusal(old_log, historical_tl14=True))
    else:
        assert 'origin tl=14 ' in refusal(old_log, historical_tl14=True)
    for previous_client, previous_kernel in ((True, True), (True, False), (False, True)):
        log, trace = (old_log, old_route) if previous_kernel else (raw, route)
        final, first = (old_main, old_early) if previous_client else (main, early)
        copy = archived(tag) if previous_client else tag
        assert 'route_capture=incomplete' in session.capture(log, early_tag=copy, final_tag=copy)[2]
        reject(validate, final, first, trace, log)
        counts[0] += 1
    for bad in (tag.replace(build, 'f'*40), tag.replace(sid, sid[::-1]), '', tag + tag):
        # A bad EARLY tag on its own and matching bad client copies.
        for final in (tag, bad):
            assert 'route_capture=incomplete' in session.capture(raw, early_tag=bad, final_tag=final)[2]
            reject(validate, main.replace(tag, final), early.replace(tag, bad), route, raw)
            counts[0] += 1


def missing_metadata(warm):
    """A positive warm claim must not survive the loss of the complete extension."""
    ledger, raw, main, early, route = warm.data
    assert 'submission mode=execlists ' in route and 'candidate_execution=HARDWARE_PASSED' in main
    assert ' sample=0 ' in route and 'renku_route_4' in route and ' submission=v1\n' in main

    def strip(text):
        return (''.join(line for line in text.splitlines(True)
                        if not line.startswith(('candidate_telemetry=', 'submission_v1=', 'submission ', 'origin '))
                        and ' n150_origin ' not in line and ' n150_submission ' not in line)
                .replace(' submission=v1\n', '\n').replace('renku_route_4', 'renku_route_3'))

    final, first, trace, log = map(strip, (main, early, route, raw))
    assert 'route_capture=complete' in trace and 'renku_route_3' in trace
    assert ' submission=v1' not in final and 'candidate_telemetry=' not in first
    reject(validate, final, first, trace, log)
    reject(validate, final, first, trace)
    # The archived grammar can still express the old claim. It takes an
    # explicit historical selection without a current build expectation.
    assert validate(final, first, trace, log, historical_tl13=True) == 'HARDWARE_PASSED'
    reject(refusal, log)
    report, _, observed = warm.capture(log, strip(ledger), early_tag='', final_tag='', extended=False)
    assert ' submission=v1' not in report and 'route_capture=incomplete' in observed
    counts[0] += 1


def sessions(path):
    data = path.read_text()
    blocks = data.split('TL13_CASE ')[1:]
    assert data.splitlines()[-1] == f'PASS TL15 CTL {len(blocks)} Linux model sessions, no target execution'
    controls, examples, tested = set(), {}, set()
    positives = 0
    for n, block in enumerate(blocks):
        marker = row(block, 'TL15_CTL point=')
        info = dict(pair.split('=') for pair in marker.split()[1:])
        try:
            session = tools['model_session'](block)
        except Exception:
            print(marker, flush=True)
            raise
        ledger, log, main, early, trace = session.data
        state = {'1': 'BLOCKED', '3': 'HARDWARE_PASSED', '4': 'FAILED', '5': 'QUARANTINED'}[info['outcome']]
        assert validate(main, early, trace, log, expected_build=build) == state
        item = ctl(log)
        assert item in trace and 'route_capture=complete' in trace
        assert ' verified_mask='+info['verified']+' ' in ledger
        assert ' attempt='+info['loads']+' ' in ledger and ' words='+info['words']+' ' in ledger
        point = info['point']
        tested.add(point)
        if state == 'HARDWARE_PASSED':
            positives += 1
            reject(refusal, log)
            # The cold InitialStop fixture leaves READY set from round one.
            ready = point != 'clean' or (info['warm'], info['stop']) == ('0', '1')
            assert item == (' ctl=11800000002' if ready else ' ctl=11800000000')
            assert info['loads'] == '1' and info['verified'] == '3' and info['pte'] == '7/7'
            assert info['released'] == '1' and info['data'] == info['sl'] == '0'
            if point == 'clean':
                controls.add((info['warm'], info['stop']))
                examples.setdefault('warm' if info['warm'] == '1' else 'cold', session)
        else:
            assert item in refusal(log, expected_build=build), marker
            assert item.endswith(info['raw']), marker
            if point == 'drop':
                assert item == ' ctl=11800000000' and state == 'QUARANTINED'
            else:
                assert item[5] not in '01', marker
            if info['gt'] == '1':
                assert f' gt=3{item[6:8]}72000101' in trace, marker
            if point in ('cache', 'final'):
                assert info['verified'] == '3' and info['released'] == '0'
                assert info['data'] == info['sl'] == '0' and state == 'QUARANTINED'
            examples.setdefault(point, session)
        if n == 53:
            assert positives == 13  # two independent review series, 41 negative cases
    assert len(blocks) > 54 and controls == {('0', '0'), ('0', '1'), ('1', '0'), ('1', '1')}
    assert set('entry busy ack between settle mode seed bind install hws sq posted complete stop '
               'unqueue unbind restore domain resume cache final'.split()) <= tested
    print('PASS TL15 RESET_CTL', len(blocks), 'model sessions,', positives, 'controls,',
          len(blocks)-positives, 'refusals with raw evidence')
    return examples


examples = sessions(Path(sys.argv[2]))
cases = Path(sys.argv[1]).read_text().split('TL13_CASE ')[1:]
prior = tools['model_session'](next(b for b in cases if b.startswith('case=7 state=9 injection=none word=0\n')))
history(prior, 'QUARANTINED')
for name in ('cold', 'warm'):
    passed = examples[name]
    history(passed, 'HARDWARE_PASSED')
    for bad in ('00000000000', '11700000000', '11800000001', '11800000004', '11800000007',
                '118ffffffff', '21800000004', '31800000001', '418ffffffff', '51800000000',
                '71800000004'):
        change(passed, ' ctl=' + bad)
    for good in ('11800000002', '118fffffffa'):
        change(passed, ' ctl=' + good, True)
missing_metadata(examples['warm'])
for name in ('cold', 'warm', 'ack', 'posted', 'cache'):
    session = examples[name]
    field = ctl(session.data[1])
    for damaged in ('', field+field, field[:-1], field+'0', field+' extra=1', ' '+field,
                    field.replace('ctl=', 'CTL=')):
        change(session, damaged)
for bad in ('01800000000', '00000000001', '10000000000', '21900000004', '2a800000004',
            '2120000000C', '2120000000g', '21200000002', '212ffffffff', '31200000000',
            '31200000005', '312ffffffff', '41200000004', '51200000001', '61200000000',
            '71200000000', '81200000001', '21100000004'):
    change(examples['posted'], ' ctl=' + bad)
for bad in ('21600000004', '31700000001', '417ffffffff'):
    change(examples['cache'], ' ctl=' + bad)
print('PASS TL15 shell and Python RESET_CTL,', counts[1], 'additional valid controls,',
      counts[0], 'damaged, historical or mixed records rejected in live mode')
