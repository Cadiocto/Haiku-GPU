#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Recount archived CPU frames and check the fixed 122 control. No boot."""
import csv
import hashlib
import lzma
from pathlib import Path
import sys

here = Path(__file__).resolve().parent
past = here.parent
def check(ok, label):
    if not ok:
        raise SystemExit('Mismatch: ' + label)

def digest(file):
    h = hashlib.sha256()
    with file.open('rb') as f:
        for chunk in iter(lambda: f.read(1024 * 1024), b''):
            h.update(chunk)
    return h.hexdigest()

def main():
    if len(sys.argv) > 2:
        raise SystemExit('Usage: python3 audit122.py [path-to-122.iso]')
    frames = past / 'TL17-LONG' / 'frames.csv.xz'
    probes = past / 'TL17-122' / 'USER-QEMU-PROBES.txt'
    check(digest(frames) == 'd365b58a082c5f62386f6c2e65f2e28b57c0b9cd0060c0828a4dad19a8db83ca', 'frames')
    check(digest(probes) == 'b63e5d2f0862b54dc94e3ada011dc43f8b2d54217871c194277871a07cc1925c', 'probes')
    t = probes.read_text().splitlines()
    check('end=iris-client rc=77' in t and 'N150_VA_LINK=PASS GPU=NOT_RUN' in t, 'guest controls')
    check((here/'iris.txt').read_text().splitlines() ==
          ['NATIVE_IRIS_CLIENT=PASS','NATIVE_MESA=NOT_RUN','IRIS_HW=NOT_RUN'], 'Iris')
    rcs = (here/'rcs-window.log').read_text().splitlines()[-1]
    check('95 Linux host trials' in rcs and 'gpu_submit=0' in rcs, 'RCS host')
    check('BCS_ONLY codecs=0 vcs_submit=0' in (here/'media.log').read_text(), 'media')
    check((here/'joined-excerpt.log').read_text().count('verified=4 rc=0 retained=0 desktop=BLOCKED end') == 4, 'joined')
    check((here/'service.log').read_text().count('fill=-6 copy=-6 batch=-6 B_NOT_ALLOWED=-6') == 4, 'service')
    print('Archived 122: desktop=BLOCKED, native Mesa=NOT_RUN, QEMU Iris=77, HW codecs=0')
    groups = {0: [0,0,0], 1: [0,0,0]}
    prev = None
    worst = streak = 0
    with lzma.open(frames, 'rt', newline='') as f:
        for r in csv.DictReader(f):
            key = (r['codec'], r['round'])
            if key != prev:
                streak = 0
            prev = key
            drop = int(r['shown_us']) == -1
            g = groups[int(r['shared'])]
            g[0] += 1
            g[1] += int(drop)
            g[2] += int(r['stall'])
            streak = streak + 1 if drop else 0
            worst = max(worst, streak)
    check(groups == {0:[11970,728,7],1:[25200,1285,0]} and worst == 24, 'CPU/RAM baseline')
    n, lost, stalls = map(sum,zip(*groups.values()))
    print(f'CPU/RAM frames={n} delivered={n-lost} dropped={lost} ({100*lost/n:.3f}%) max_series={worst} injected_stalls={stalls}')
    for k,(n,lost,stalls) in groups.items():
        print(f'shared={k} dropped={lost}/{n} ({100*lost/n:.3f}%) injected_stalls={stalls}')
    if len(sys.argv)==2:
        iso=Path(sys.argv[1])
        check(iso.stat().st_size==323813376 and digest(iso)=='90b73189fc389b894d0386d9aafc2c665c5316e5d57a14434b637864342273c7','ISO')
        print('ISO size + SHA256 matched')
    print('Baseline corroborated. No hardware run. No permission to boot.')

if __name__ == '__main__':
    main()
