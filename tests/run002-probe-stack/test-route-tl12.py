#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Cross-check the return fault independently of the first submission failure."""
import itertools
import os
from pathlib import Path
import runpy
import shlex
import subprocess
import sys
import tempfile

if not __debug__:
    raise RuntimeError("Enable assertions")
here = Path(__file__).resolve().parent
fixture = runpy.run_path(str(here / 'test-route-tl10.py'))
refusal = fixture['parser']['kernel_refusal']
reject = fixture['_rejected']


def wire():
    """Exercise all binary enum pairs and the longest formatted frame."""
    with tempfile.TemporaryDirectory() as work:
        binary = Path(work) / 'wire'
        subprocess.run([*shlex.split(os.environ.get('CXX', 'c++')), '-std=c++17',
                        '-Wall', '-Wextra', '-Werror', '-I', here.parents[1] / 'experiments/run002',
                        here / 'test-return-wire.cpp', '-o', binary], check=True)
        frames = subprocess.check_output([binary], text=True).splitlines(keepends=True)
    blocked = frames.pop()
    phases = 'capture bind detach ggtt vtd resume cache free activate'.split()
    channels = 'image hws csb sq engine pte root stop'.split()
    pairs = list(itertools.product(phases, channels))
    assert len(frames) == len(pairs)
    for (phase, channel), frame in zip(pairs, frames):
        assert frame.endswith(f' binding=2.{phase}.{channel} end\n')
        assert len(frame) < 256 and frame.isascii()
    assert blocked.endswith(' binding=0.capture.hws end\n')
    prefix = blocked.split()[0] + ' n150_'
    log = (prefix + 'final outcome=1 startup=0 teardown=0 elapsed_us=100 submitted=0 verified=0 '
           'copy=1/1 fill=1/1 end\n' + prefix + 'platform_final first=ENGINE_REFUSED stage=admission '
           'native=-1 phase=engine_restore dma=NOT_STARTED picture=1 end\n' + prefix +
           'cleanup_final cleanupReported=1 status=0 end\n' + blocked)
    assert 'binding=0.capture.hws dma=NOT_STARTED cleanup=0' in refusal(log)
    print(f'PASS TL12 {len(pairs)} fault pairs, clean capture refusal, malformed codes and false PASS, '
          f'longest kernel frame {max(map(len, frames))} bytes')
    return frames


def binding_rejections(verify, frames):
    """Synthetic grammar coverage. Hold the first CSB failure constant."""
    ledger, raw, _, early, _ = verify.data
    before = ledger.splitlines()[0].split(' ', 2)[2]
    for frame in frames:
        body = frame.split(' n150_submission ')[1].removesuffix(' end\n')
        body = body.replace('reason=restore_failed', 'reason=csb')
        altered = raw.replace(before, body)
        main, first, route = verify.capture(altered, ledger.replace(before, body))
        assert fixture['parser']['validate_session_bundle'](main, first, route, altered) == 'QUARANTINED'
        assert first == early and body in refusal(altered) and body in main and body in route
    print(f'PASS TL12 {len(frames)} synthetic binding=2 pairs in shell, Python and kernel-only reports')


def damaged(verify, binding):
    """Corrupt all replicas, then change just one otherwise valid witness."""
    ledger, raw, main, early, route = verify.data
    bad = ('3.vtd.hws', '1.vtd', '1.hws', '1..hws', '1.vtd.', '1.vtd.hws.extra', '1.vtd.hws ',
           '1.vtd.0xdead', '1.VTD.hws', '1.unknown.hws', '1.vtd.nonce', '1.52', '01.vtd.hws')
    old = 'binding=' + binding
    for new in bad:
        reject(refusal, raw.replace(old, 'binding=' + new))
    fixture['mutate_submission'](verify, [(old, 'binding=' + new) for new in bad])
    changed = raw.replace(old, 'binding=1.vtd.csb')
    assert changed != raw
    reject(fixture['parser']['validate_session_bundle'], main, early, route, changed)
    _, _, observed = verify.capture(changed, ledger)
    assert 'route_capture=incomplete' in observed and '\nsubmission ' not in observed
    # The kernel-only explanation uses the complete, SID-bound
    # records even when panel access or the rest of the capture was lost.
    minimal = ''.join(line for line in raw.splitlines(True) if line.split()[2] in (
        'n150_final', 'n150_platform_final', 'n150_cleanup_final', 'n150_origin', 'n150_submission'))
    sid = ledger.split()[1].partition('=')[2]
    mixed = minimal.replace(sid, sid[::-1]) + minimal
    assert refusal(minimal) == refusal(raw) == refusal(mixed, sid)
    reject(refusal, mixed)
    reject(refusal, minimal + minimal)
    reject(refusal, minimal[:-1])
    reject(refusal, minimal.replace('n150_submission ', 'n150_submission private=0xdead '))
    print(f'PASS TL12 {len(bad)} malformed suffixes, mismatched witness, partial logs and SID checks')


def joined(path, frames):
    blocks = Path(path).read_text().split('TL12_CASE ')[1:]
    assert blocks and f'PASS TL12 {len(blocks)} linked sessions,' in blocks[-1]
    phases = {**{f'pte{i}': 'ggtt' for i in range(8)},
              **dict.fromkeys('context drained disable disabled root latched old_context old_drained'.split(), 'vtd'),
              'before_stop': 'resume', 'after_stop': 'resume', 'cache_park': 'cache', 'cache_return': 'cache'}
    checked = set()
    seen = set()
    for block in blocks:
        key = block.splitlines()[0]
        meta = dict(item.split('=') for item in key.split())
        try:
            verify = fixture['model_session'](block)
            ledger, raw, report, _, route = verify.data
            event = dict(pair.split('=') for pair in ledger.splitlines()[0].split()[2:])
            where, fault = meta['at'], meta['fault']
            binding = '1'
            if where != 'none':
                binding += '.' + phases[where] + '.' + fault
                seen.add((where, fault))
            assert event['binding'] == binding, event
            assert event['init_stop'] == meta['stop'] and event['words'] == meta['words']
            if meta['action'] == 'cancel':
                stage = {'0': 'first_word', '4': 'before_load'}.get(meta['words'], 'descriptor')
                assert (event['stage'], event['reason'], event['cancel']) == (stage, 'clock', '1')
                if stage == 'before_load' and where == 'context' and 'binding' not in checked:
                    binding_rejections(verify, frames)
                    checked.add('binding')
            if 'candidate_execution=HARDWARE_PASSED' in report:
                assert fault == 'clean' and meta['action'] == 'load'
                reject(refusal, raw)
                if 'pass' not in checked:
                    fixture['mutate_submission'](verify, [('binding=1', 'binding=1.resume.stop')])
                    checked.add('pass')
            else:
                fields = ledger.splitlines()[0].split(' ', 2)[2]
                assert fields in refusal(raw) and fields in report and fields in route
                if where != 'none':
                    assert 'candidate_execution=QUARANTINED' in report
                if binding == '1.vtd.hws' and 'fault' not in checked:
                    damaged(verify, binding)
                    checked.add('fault')
        except Exception as error:
            raise RuntimeError(key) from error
    assert checked == {'pass', 'fault', 'binding'}
    assert seen == set(itertools.product(phases, ('hws', 'csb', 'sq')))
    print(f'PASS TL12 {len(blocks)} joined CLI/EARLY/RUN002/ROUTE/syslog sessions, '
          f'{len(seen)} boundary/channel pairs, first failure and cleanup distinct')


def capture(path):
    """The first four samples fail before DMA. Later losses require retention."""
    expected = set(itertools.product((1, 2), range(1, 17)))
    for block in Path(path).read_text().split('TL12_CAPTURE ')[1:]:
        meta = dict(item.split('=') for item in block.splitlines()[0].split())
        scenario = int(meta['scenario'])
        key = int(meta['route']), scenario
        expected.remove(key)
        ledger, raw, main, _, trace = fixture['model_session'](block).data
        fields = ledger.splitlines()[0].split(' ', 2)[2]
        assert fields in main and fields in trace and fields in refusal(raw), key
        event = dict(pair.split('=') for pair in fields.split())
        assert event['words'] == event['attempt'] == event['posted'] == '0', key
        if scenario <= 4:
            channel = ('hws', 'csb', 'sq', 'sq')[scenario - 1]
            assert event['binding'] == '0.capture.' + channel and event['pte'] == '0/0', key
            assert 'candidate_execution=FAILED' in main and 'dma=NOT_STARTED cleanup=0' in refusal(raw), key
        else:
            channel = ('hws', 'csb', 'sq')[(scenario - 5) % 3]
            assert event['binding'] == '0.bind.' + channel, (key, event)
            assert event['pte'] == ('0/0' if scenario <= 7 else '3/0' if scenario <= 10 else '7/0'), key
            assert 'candidate_execution=QUARANTINED' in main and 'dma=QUARANTINED' in refusal(raw), key
    assert not expected, expected
    print('PASS TL12 8 refused samples with clean teardown and 24 retained binding drifts')


if __name__ == '__main__':
    frames = wire()
    if len(sys.argv) > 2:
        capture(sys.argv[2])
    if len(sys.argv) > 1:
        joined(sys.argv[1], frames)
