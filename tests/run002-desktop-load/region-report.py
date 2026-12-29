#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Validate the paired traces from check.sh --repeat-regions before timing."""
from pathlib import Path
import hashlib
import json
import os
import platform
import subprocess
import sys

FIELDS = ('angle spans frame kept controls blits transfers upload_B download_B pixels '
          'draw_ns draw_cpu_ns ioctl_ns rotate_ns').split()
PIXELS = 960*540


def parse(path, reuse):
    data = path.read_bytes()
    lines = data.decode('ascii').splitlines()
    cases = [(a, n, f) for a in (90, 270) for n in range(1, 17) for f in range(1, 17)]
    if len(lines) != len(cases) or not data.endswith(b'\n'):
        raise ValueError(f'incomplete trace {path}')
    for line, (angle, count, frame) in zip(lines, cases):
        kept = int(reuse and (frame-1)%4 >= 2)
        submitted = 1-kept
        copies = submitted*count
        size = submitted*4*PIXELS
        values = list(map(int, line.split()))
        if (len(values) != len(FIELDS) or min(values) < 0 or
                values[:10] != [angle, count, frame, kept, submitted, copies,
                                copies*540*2, size, size, PIXELS]):
            raise ValueError(f'wrong order, coverage or transfer count {path} {line}')
        row = dict(zip(FIELDS, values))
        if row['draw_ns'] < row['ioctl_ns'] or kept and row['ioctl_ns']:
            raise ValueError(f'inconsistent ioctl timing {path} {line}')
        row['draw_plus_rotate_ns'] = row['draw_ns'] + row['rotate_ns']
        yield row


def summary(rows):
    def ranks(field):
        samples = sorted(r[field] for r in rows)
        return [round(samples[(len(samples)*p+99)//100-1]/1000, 1) for p in (50, 95, 99)]
    return dict(frames=len(rows), work={k: sum(r[k] for r in rows) for k in FIELDS[3:10]},
                us_p50_p95_p99={k[:-3]: ranks(k) for k in rows[0] if k.endswith('_ns')})


def report(directory):
    result = dict(kind='Linux RAM, RenkuOS BRegion, wrapped synchronous ioctl, 3 runs',
                  GPU='NOT_RUN', physical_fps=None, physical_scanout='NOT_RUN',
                  cpu=next((x.split(':', 1)[1].strip() for x in Path('/proc/cpuinfo').read_text().splitlines()
                            if x.startswith('model name')), platform.machine()),
                  affinity=sorted(os.sched_getaffinity(0)),
                  compiler=subprocess.check_output([os.getenv('CXX', 'g++'), '--version'],
                                                   text=True).splitlines()[0],
                  trace_sha256={})
    for version in ('old', 'new'):
        pooled = []
        for iteration in (1, 2, 3):
            path = directory/f'{version}-{iteration}.trace'
            pooled.extend(parse(path, version == 'new'))
            result['trace_sha256'][path.name] = hashlib.sha256(path.read_bytes()).hexdigest()
        data = result[version] = {'sources': (directory/f'{version}.sha256').read_text().splitlines()}
        for angle in (0, 90, 270):
            rows = [r for r in pooled if not angle or r['angle'] == angle]
            edited = [r for r in rows if (r['frame']-1)%4 < 2]
            data[str(angle or 'both')] = {
                'all': summary(rows),
                'repeat': summary([r for r in rows if (r['frame']-1)%4 >= 2]),
                'edit': summary(edited),
                'edit_after_repeat': summary([r for r in edited if r['frame'] > 1 and r['frame']%4 == 1]),
                'edit_after_edit': summary([r for r in edited if r['frame']%4 == 2]),
                'edit_last': summary([r for r in rows if r['frame']%8 in (1, 6)]),
                'edit_first': summary([r for r in rows if r['frame']%8 in (2, 5)]),
                'spans_5_16': summary([r for r in rows if r['spans'] > 4]),
            }
    return result


if __name__ == '__main__':
    print(json.dumps(report(Path(sys.argv[1])), indent=2))
