#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Require independent kernel and client evidence in current model captures."""
import argparse
from pathlib import Path
import runpy

if not __debug__:
    raise RuntimeError('Assertions required')
args = argparse.ArgumentParser()
args.add_argument('trace', type=Path)
args.add_argument('--strict', action='store_true', help='require all three positive cursor controls')
options = args.parse_args()
tools = runpy.run_path(str(Path(__file__).with_name('test-route-tl10.py')))
validate = tools['parser']['validate_session_bundle']
refusal = tools['parser']['kernel_refusal']
reject = tools['_rejected']
build = '0123456789abcdef0123456789abcdef01234567'
other = 'f' * 40
positive = set()
negative = set()
checks = 0


def row(text, pattern):
    match, = [line for line in text.splitlines(True) if pattern in line]
    return match


for case in options.trace.read_text().split('TL13_CASE ')[1:]:
    good = case.startswith('case=7 state=0 injection=none word=0\n')
    if not good and (' n150_csb ' not in case or 'candidate_execution=QUARANTINED' not in case):
        continue
    cursor = int(row(case, ' n150_csb ').split(' raw=')[1].split()[0])
    if not good and cursor in negative:
        continue
    verify = tools['model_session'](case)
    ledger, raw, main, early, route = verify.data
    tag = row(main, 'candidate_telemetry=')
    sid = tag.partition(' sid=')[2].strip()
    assert tag == f'candidate_telemetry=14 build={build} sid={sid}\n'
    origin = row(raw, ' n150_origin ')
    assert f'n150_origin tl=14 build={build} sample=2 park=1f' in origin and origin.endswith(' end\n')
    cold, csb = row(raw, ' n150_cold '), row(raw, ' n150_csb ')
    assert ' reset=9 v=14 ' in cold
    expected = 'HARDWARE_PASSED' if good else 'QUARANTINED'
    assert validate(main, early, route, raw, expected_build=build) == expected
    reject(lambda: validate(main, early, route, raw, expected_build=other))
    if good:
        assert cursor not in positive
        positive.add(cursor)
        reject(refusal, raw)
    else:
        negative.add(cursor)
        assert f'build={build}' in refusal(raw, expected_build=build)
        reject(lambda: refusal(raw, expected_build=other))

    def replica(frame):
        return frame.split(' n150_sid=')[1].split(' n150_', 1)[1].removesuffix(' end\n')+'\n'

    changes = [
        [(csb, '')], [(cold, cold.replace(' reset=9 v=14 ', ' '))],
        [(csb, ''), (cold, cold.replace(' reset=9 v=14 ', ' '))],
        [(cold, '')], [(cold, ''), (csb, '')], [(origin, '')],
        [(origin, origin*2)], [(origin, origin.replace('tl=14', 'tl=13'))],
        [(origin, origin.replace('sample=2', 'sample=1'))],
        [(origin, origin.replace(build, other))],
        [(origin, origin.replace(sid, sid[::-1]))], [(csb, csb.replace(sid, sid[::-1]))],
    ]
    for mutations in changes:
        log, trace = raw, route
        for frame, changed in mutations:
            log = log.replace(frame, changed)
            # Even a complete-looking ROUTE cannot fill a kernel gap.
            trace = trace.replace(replica(frame), ''.join(replica(line) for line in changed.splitlines(True)
                                                          if f'n150_sid={sid} ' in line))
        assert log != raw and trace != route
        report, first, witness = verify.capture(log)
        assert (report, first) == (main, early) and 'route_capture=incomplete' in witness
        reject(validate, main, early, trace, log)
        reject(validate, main, early, trace)
        reject(validate, main, early, route, log)
        if not good:
            reject(lambda: refusal(log, sid, expected_build=build))
        checks += 1
    for altered in ('', tag*2, tag.replace(sid, sid[::-1]), tag.replace(build, other),
                    tag.replace('=14 ', '=13 '), tag.replace(build, '0'*40)):
        for early_copy, final_copy in ((tag, altered), (altered, tag), (altered, altered)):
            report, first, witness = verify.capture(raw, early_tag=early_copy, final_tag=final_copy)
            assert 'route_capture=incomplete' in witness
            reject(validate, main.replace(tag, final_copy), early.replace(tag, early_copy), route, raw)
            checks += 1
    if good and cursor == 0x707:
        # Construct the exact pre-TL14 text. Unknown provenance is not
        # evidence of historical origin, even after simultaneous loss.
        old = raw.replace(origin, '').replace(csb, '').replace(' reset=9 v=14 ', ' ')
        witness = route.replace(replica(origin), '').replace(replica(csb), '').replace(' reset=9 v=14\n', '\n')
        copies = [x.replace(tag, '') for x in (main, early, witness)]
        reject(validate, *copies, old)
        assert 'route_capture=incomplete' in verify.capture(old, early_tag='', final_tag='')[2]
        assert validate(*copies, old, historical_tl13=True) == expected
        reject(lambda: validate(main, early, route, raw, historical_tl13=True))
        checks += 4

if options.strict:
    assert positive == {0x7007, 0x0707, 7} and negative
print('PASS TL14 version, build and SID, model only,', len(positive), 'positive,',
      len(negative), 'negative controls and', checks, 'loss/mixing checks')
