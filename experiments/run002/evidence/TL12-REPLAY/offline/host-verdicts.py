#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Reconcile reported operation masks with observed terminal custody (Linux model)."""
from collections import Counter
from pathlib import Path
import re
import sys


def require(ok, label):
    if not ok:
        raise ValueError(label)


def fields(line):
    tokens = [x.split('=', 1) for x in line.split() if '=' in x]
    result = dict(tokens)
    require(len(tokens) == len(result), 'duplicate key')
    return result


def verdict(block):
    case = fields(block.splitlines()[0])
    def row(name):
        lines = re.findall(r'^(?:n150_sid=[a-f0-9]{32} )?' + name + r' (.*)$', block, re.M)
        require(len(lines) == 1, name)
        return fields(lines[0])
    def check(record, **expected):
        for k, v in expected.items():
            require(record[k] == str(int(v) if isinstance(v, bool) else v), (k, record[k], v))
    clean, missed = case['fault'] == 'clean', case['fault'] == 'no_receipt'
    load = case['action'] == 'load'
    late = case['at'] in ('cache_park','cache_return')
    restored = clean or late or case['at'] in ('before_stop','after_stop')
    submitted = 3 if load and not missed else 0
    verified = submitted if clean or late else 0
    result = 5 if not clean else 3 if load else 4
    terminal = row('TL12_END')
    final = row('n150_final')
    platform = row('n150_platform_final')
    check(final, outcome=result, submitted=submitted, verified=verified, teardown=0 if clean else -1)
    check(row('n150_cleanup_final'), cleanupReported=1, status=0 if clean else -1)
    check(row('n150_windows'), reserve='released' if clean else 'retained')
    check(platform, dma='RESTORED' if restored else 'QUARANTINED')
    check(terminal, outcome=result, loads=load, words=case['words'], dma=3 if restored else 4,
          data=not (clean or late), sl=not (clean or late), window=not (clean or late), panel=clean,
          refs='0/0/0/0/1' if clean else '2/1/0/1/1' if late else '2/1/1/1/1')
    report, = re.findall(r'^candidate_execution=.*$', block, re.M)
    check(fields(report), submitted_mask=submitted, verified_mask=verified,
          candidate_execution='QUARANTINED' if not clean else 'HARDWARE_PASSED' if load else 'FAILED')
    submission = row('n150_submission')
    check(submission, init_stop=case['stop'], words=case['words'], attempt=load,
          cancel=not load, sq_restored=not missed)
    if clean:
        check(terminal, stopped=case['stop'], active=0, pte=7)
        check(submission, pte='7/7')
    if not load:
        check(platform, first='REGISTER_TRANSITION_REFUSED')
    if result == 3:
        check(platform, first='NONE', phase='complete', picture=1)
        check(row('n150_proof'), load=1, restored=7)
        check(row('n150_execution_final'), gpu='RETIRED', verification='COMPLETE')
        check(submission, mode='execlists', words=4, posted=1, retired=1, sampled=1, idle=1, ring=1, binding=1)
        check(final, copy='8/0', fill='8/0')
    return result, verified, restored


def verify(path):
    blocks = path.read_text().split('TL12_CASE ')[1:]
    # The explicit 16-slot sweeps revisit slot 15 in two earlier cases.
    # Check the ordered inputs, including those deliberate coverage overlaps.
    points = [f'pte{i}' for i in range(8)] + (
        'context drained disable disabled root latched old_context old_drained '
        'before_stop after_stop cache_park cache_return').split()
    expected = []
    def add(route, stop, n, at, fault, index):
        expected.append(f'route={route} stop={stop} ctl={int(n==5)} cursor={(n+2*route+stop)%11} '
                        f'action={"load" if n>4 else "cancel"} words={min(n,4)} at={at} fault={fault} index={index}')
    for route in (1, 2):
        for stop in (0, 1):
            add(route,stop,5,'none','no_receipt',0)
            for n in (5,6,0,1,2,3,4):
                add(route,stop,n,'none','clean',0)
                for i, point in enumerate(points):
                    v = (i+n+2*route+stop)%4
                    add(route,stop,n,point,('hws','csb','sq','sq')[v],(0,(i+n)%2,0,15)[v])
    for i in range(16):
        add(1,0,5,'pte0','sq',i)
        add(2,1,6,'before_stop','sq',i)
    require([b.splitlines()[0] for b in blocks] == expected, 'sessions')
    outcomes = Counter(map(verdict, blocks))
    require(outcomes == {(3,3,True):8, (4,0,True):20, (5,3,True):16,
                         (5,0,True):112, (5,0,False):468}, outcomes)
    # A correct data result cannot turn a failed cleanup into release.
    late = next(b for b in blocks if verdict(b) == (5,3,True))
    for before, after in (('candidate_execution=QUARANTINED','candidate_execution=HARDWARE_PASSED'),
                          ('reserve=retained','reserve=released'), ('dma=RESTORED','dma=QUARANTINED'),
                          ('panel=0','panel=1'), ('cleanupReported=1 status=-1','cleanupReported=1 status=0')):
        require(before in late, before)
        try:
            verdict(late.replace(before, after))
        except ValueError:
            continue
        raise AssertionError(before)
    print(path.name, 'PASS model only, 8 complete, 20 clean cancellations, 596 retained',
          '(128 with DMA restored, 16 with both masks=3), 5 changed verdicts rejected')


if __name__ == '__main__':
    for argument in sys.argv[1:]:
        verify(Path(argument))
