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
          'draw_ns draw_cpu_ns ioctl_ns rotate_ns ioctl_cpu_ns rotate_cpu_ns').split()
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
        if (row['draw_ns'] < row['ioctl_ns'] or row['draw_cpu_ns'] < row['ioctl_cpu_ns']
                or kept and (row['ioctl_ns'] or row['ioctl_cpu_ns'])):
            raise ValueError(f'inconsistent ioctl timing {path} {line}')
        row['draw_plus_rotate_ns'] = row['draw_ns'] + row['rotate_ns']
        row['client_ns'] = row['draw_ns']-row['ioctl_ns']
        row['client_cpu_ns'] = row['draw_cpu_ns']-row['ioctl_cpu_ns']
        row['client_rotate_cpu_ns'] = row['client_cpu_ns'] + row['rotate_cpu_ns']
        yield row


def summary(rows):
    def ranks(field):
        samples = sorted(r[field] for r in rows)
        return [round(samples[(len(samples)*p+99)//100-1]/1000, 1) for p in (50, 95, 99)]
    return dict(frames=len(rows), work={k: sum(r[k] for r in rows) for k in FIELDS[3:10]},
                us_p50_p95_p99={k[:-3]: ranks(k) for k in rows[0] if k.endswith('_ns')})


def collect(directory, binaries):
    # Both processes have the same CPU affinity. A token requests exactly
    # one timed frame. No pipe operations occur inside a measured section.
    from contextlib import ExitStack
    versions = ('old', 'new')
    for iteration in (1, 2, 3):
        with ExitStack() as stack:
            children = {}
            output = {}
            for name in versions:
                child = subprocess.Popen([binaries/('model-'+name), name, '8'],
                                         stdin=subprocess.PIPE, stdout=subprocess.PIPE)
                stack.callback(child.wait)
                stack.callback(child.kill)
                children[name] = child
                output[name] = stack.enter_context((directory/f'{name}-{iteration}.trace').open('xb'))
            for index in range(512):
                # Balance order independently of whether a frame is a repeat.
                reverse = (iteration-1 + index + index//16) % 2
                for name in (versions[::-1] if reverse else versions):
                    target = children[name]
                    target.stdin.write(b'X')
                    target.stdin.flush()
                    line = target.stdout.readline()
                    if not line.endswith(b'\n'):
                        raise ValueError(f'no response for {name} frame {index}')
                    output[name].write(line)
            for child in children.values():
                child.stdin.close()
                if child.wait(timeout=10) != 0 or child.stdout.read():
                    raise ValueError('model failed or returned extra output')
                child.stdout.close()


def paired(old, new):
    # Subtract the synchronous service interval on each frame before
    # comparing matching samples. Do not subtract aggregate percentiles.
    def ranks(field):
        delta = sorted(b[field]-a[field] for a, b in zip(old, new))
        return [round(delta[(len(delta)*p+99)//100-1]/1000, 1) for p in (50, 95, 99)]
    if not old or len(old) != len(new):
        raise ValueError('mismatched paired runs')
    for a, b in zip(old, new):
        if any(a[k]!=b[k] for k in ('angle', 'spans', 'frame', 'pixels')):
            raise ValueError('paired geometry drift')
    result = {'pairs': len(old), 'new_minus_old_us_p50_p95_p99':
              {k[:-3]: ranks(k) for k in old[0] if k.endswith('_ns')},
              'client_cpu_faster': sum(b['client_cpu_ns'] < a['client_cpu_ns']
                                       for a, b in zip(old, new))}
    if all((a['frame']-1)%4 < 2 for a in old):
        # Use the same nonzero service denominator for both members of
        # an edited pair. Repeats skip ioctl, so ratios do not apply.
        values = []
        for a, b in zip(old, new):
            budget = (a['ioctl_cpu_ns'] + b['ioctl_cpu_ns'])/2
            if budget <= 0:
                raise ValueError('missing edited service samples')
            values.append(100*(b['client_cpu_ns']-a['client_cpu_ns'])/budget)
        values.sort()
        result['client_cpu_delta_pct_of_mean_ioctl_cpu_p50_p95_p99'] = [
            round(values[(len(values)*p+99)//100-1], 2) for p in (50, 95, 99)]
    return result


def report(directory):
    result = dict(kind='Linux RAM, RenkuOS BRegion, wrapped synchronous ioctl, 3 paired runs',
                  GPU='NOT_RUN', physical_fps=None, physical_scanout='NOT_RUN',
                  cpu=next((x.split(':', 1)[1].strip() for x in Path('/proc/cpuinfo').read_text().splitlines()
                            if x.startswith('model name')), platform.machine()),
                  affinity=sorted(os.sched_getaffinity(0)),
                  compiler=subprocess.check_output([os.getenv('CXX', 'g++'), '--version'],
                                                   text=True).splitlines()[0],
                  trace_sha256={})
    batches = {}
    for version in ('old', 'new'):
        pooled = []
        for iteration in (1, 2, 3):
            path = directory/f'{version}-{iteration}.trace'
            pooled.extend(parse(path, version == 'new'))
            result['trace_sha256'][path.name] = hashlib.sha256(path.read_bytes()).hexdigest()
        batches[version] = pooled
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
    result['paired'] = {}
    for group, selector in (('all', lambda f: True), ('edit', lambda f: (f-1)%4 < 2),
                            ('repeat', lambda f: (f-1)%4 >= 2),
                            ('edit_after_edit', lambda f: f%4 == 2),
                            ('edit_after_repeat', lambda f: f > 1 and f%4 == 1)):
        result['paired'][group] = paired(*([r for r in rows if selector(r['frame'])]
                                            for rows in batches.values()))
    return result


if __name__ == '__main__':
    if len(sys.argv) == 3:
        collect(Path(sys.argv[1]), Path(sys.argv[2]))
    print(json.dumps(report(Path(sys.argv[1])), indent=2))
