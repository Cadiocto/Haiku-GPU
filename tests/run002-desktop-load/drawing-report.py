#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Paired host-only drawing traces. No latency thresholds or hardware claims."""
from contextlib import ExitStack
from pathlib import Path
import json
import os
import platform
import subprocess
import sys

SHAPES = [('fill', 183, 85), ('batch', 117, 73), ('overlap', 593, 327),
          ('disjoint', 593, 327), ('dense_fill', 1601, 607),
          ('vertical', 1920, 1183), ('diagonal', 1697, 1011), ('apart', 811, 551)]
SCROLL = os.environ.get('SCROLL') == '1'
KINDS = (2, 5, 6, 7) if SCROLL else range(5)
FIELDS = ('angle kind frame blits transfers upload_B download_B lock_ns lock_cpu_ns '
          'ioctl_ns ioctl_cpu_ns draw_ns rotate_ns').split()
if SCROLL:
    FIELDS += ['prepare_ns', 'prepare_cpu_ns']


def read_frame(line, angle, kind, n):
    values = list(map(int, line.split()))
    copies = kind in (2, 3, 5, 6, 7)
    count = 16 if kind == 1 else 1
    _, w, h = SHAPES[kind]
    size = 4*w*h*count
    work = [angle, kind, n, count, (1 if w == 1920 else h)*count*(1+copies), size*copies, size]
    if not line.endswith(b'\n') or len(values) != len(FIELDS) or min(values) < 0 or values[:7] != work:
        raise ValueError(f'wrong coverage, order or transfers: {line!r}')
    row = dict(zip(FIELDS, values))
    row['client_ns'] = row['lock_ns']-row['ioctl_ns']
    row['client_cpu_ns'] = row['lock_cpu_ns']-row['ioctl_cpu_ns']
    if min(row.values()) < 0 or row['lock_ns'] > row['draw_ns']:
        raise ValueError(f'inconsistent lock timing: {line!r}')
    if SCROLL and (row['prepare_ns'] > row['client_ns'] or row['prepare_cpu_ns'] > row['client_cpu_ns']):
        raise ValueError(f'inconsistent preparation timing: {line!r}')
    return row


def ranks(rows, key):
    vals = sorted(r[key] for r in rows)
    return [round(vals[(len(vals)*p+99)//100-1]/1000, 1) for p in (50, 95, 99)]


def collect(binaries, out, run):
    with ExitStack() as stack:
        children, traces = {}, {}
        data = {'old': [], 'new': []}
        for name in data:
            child = subprocess.Popen([binaries/('model-'+name), 'scroll' if SCROLL else 'pairs'], stdin=subprocess.PIPE, stdout=subprocess.PIPE)
            stack.callback(child.wait)
            stack.callback(child.kill)
            children[name] = child
            traces[name] = stack.enter_context((out/f'{name}-{run}.trace').open('xb'))
        for angle in (90, 270):
            for kind in KINDS:
                for n in range(60 if SCROLL else 120):
                    reverse = (run+n+kind+(angle == 270)) % 2
                    for name in (('new', 'old') if reverse else ('old', 'new')):
                        child = children[name]
                        child.stdin.write(b'X')
                        child.stdin.flush()
                        line = child.stdout.readline()
                        row = read_frame(line, angle, kind, n)
                        traces[name].write(line)
                        data[name].append(row)
        for child in children.values():
            child.stdin.close()
            if child.wait(timeout=15) or child.stdout.read():
                raise RuntimeError('failed model or extra frames')
        return data


def main():
    binaries, out = map(Path, sys.argv[1:])
    data = {'old': [], 'new': []}
    for run in (1, 2):
        for name, rows in collect(binaries, out, run).items():
            data[name].extend(rows)
    result = dict(host=platform.platform(), affinity=sorted(os.sched_getaffinity(0)),
                  gpu='NOT_RUN', pairs=len(data['old']), fields=FIELDS, us_p50_p95_p99={})
    for k in KINDS:
        label = SHAPES[k][0]
        times = {}
        for name, rows in data.items():
            group = [r for r in rows if r['kind'] == k]
            times[name] = {key[:-3]: ranks(group, key) for key in group[0] if key.endswith('_ns')}
        result['us_p50_p95_p99'][label] = times
        if SCROLL:
            pairs = [(old, new) for old, new in zip(data['old'], data['new']) if old['kind'] == k]
            result.setdefault('wins', {})[label] = {key: sum(new[key] < old[key] for old, new in pairs)
                                                    for key in ('lock_ns', 'client_cpu_ns', 'prepare_cpu_ns')}
    print(json.dumps(result, indent=2))


if __name__ == '__main__':
    main()
