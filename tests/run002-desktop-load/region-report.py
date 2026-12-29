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


def parse(path, reuse, trimmed=False, mixed=False):
    data = path.read_bytes()
    lines = data.decode('ascii').splitlines()
    cases = [(a, n, f) for a in (90, 270) for n in range(1, 17) for f in range(1, 17)]
    if len(lines) != len(cases) or not data.endswith(b'\n'):
        raise ValueError(f'incomplete trace {path}')
    for line, (angle, count, frame) in zip(lines, cases):
        kept = int(reuse and (frame-1)%4 >= 2)
        submitted = 1-kept
        copies = submitted*count
        window = (1, 32, 375, 540)[(frame-1)//4] if mixed else 1
        height = window if trimmed else 540
        size = submitted*4*960*height
        values = list(map(int, line.split()))
        if (len(values) != len(FIELDS) or min(values) < 0 or
                values[:10] != [angle, count, frame, kept, submitted, copies,
                                copies*height*2, size, size, PIXELS]):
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


def settings(directory):
    profile = (directory/'profile.txt').read_text().strip()
    if profile not in ('--repeat-regions', '--compare-bands', '--mixed-bands', '--dense-bands', '--dense-rows'):
        raise ValueError('invalid workload')
    baseline = 'TL18 WORK' if profile == '--repeat-regions' else 'rows' if profile == '--dense-rows' else 'band'
    workload = 'dense' if profile.startswith('--dense-') else 'mixed' if profile == '--mixed-bands' else 'edges'
    return baseline, workload


def collect(directory, binaries):
    # Both processes have the same CPU affinity. A token requests exactly
    # one timed frame. No pipe operations occur inside a measured section.
    from contextlib import ExitStack
    baseline, workload = settings(directory)
    prior = baseline != 'TL18 WORK'
    versions = ('old', 'new')
    for iteration in (1, 2, 3):
        with ExitStack() as stack:
            children = {}
            output = {}
            for name in versions:
                mode = 'band' if name == 'old' and prior else name
                args = [binaries/('model-'+name), mode, '8', workload]
                child = subprocess.Popen(args,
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
    # Earlier archives used the WORK baseline with whole-row returns
    # and predate profile.txt. Only accept that known client as legacy.
    legacy = not (directory/'profile.txt').exists()
    if legacy:
        expected = '2488a7708edae1640f42126c280333a17b2e7445f93800a1aafea4fd5b77c78a  N150FrameClient.cpp'
        if expected not in (directory/'new.sha256').read_text().splitlines():
            raise ValueError('missing workload profile')
        baseline, workload = 'TL18 WORK', 'edges'
    else:
        baseline, workload = settings(directory)
    prior = baseline != 'TL18 WORK'
    mixed = workload == 'mixed'
    result['baseline'] = baseline
    result['profile'] = workload
    batches = {}
    for version in ('old', 'new'):
        pooled = []
        for iteration in (1, 2, 3):
            path = directory/f'{version}-{iteration}.trace'
            trimmed = version == 'new' and not legacy and workload != 'dense'
            pooled.extend(parse(path, version == 'new' or prior, trimmed, mixed))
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
                'spans_5_16': summary([r for r in rows if r['spans'] > 4]),
            }
            group = data[str(angle or 'both')]
            if mixed:
                for index, height in enumerate((1, 32, 375, 540)):
                    group[f'edit_rows_{height}'] = summary([r for r in edited if (r['frame']-1)//4 == index])
            elif workload == 'edges':
                group['edit_last'] = summary([r for r in edited if r['frame']%8 in (1, 6)])
                group['edit_first'] = summary([r for r in edited if r['frame']%8 in (2, 5)])
    result['paired'] = {}
    for group, selector in (('all', lambda f: True), ('edit', lambda f: (f-1)%4 < 2),
                            ('repeat', lambda f: (f-1)%4 >= 2),
                            ('edit_after_edit', lambda f: f%4 == 2),
                            ('edit_after_repeat', lambda f: f > 1 and f%4 == 1)):
        result['paired'][group] = paired(*([r for r in rows if selector(r['frame'])]
                                            for rows in batches.values()))
    if mixed:
        for index, height in enumerate((1, 32, 375, 540)):
            result['paired'][f'edit_rows_{height}'] = paired(*(
                [r for r in rows if (r['frame']-1)//4 == index and (r['frame']-1)%4 < 2]
                for rows in batches.values()))
    return result


if __name__ == '__main__':
    if len(sys.argv) == 3:
        collect(Path(sys.argv[1]), Path(sys.argv[2]))
    print(json.dumps(report(Path(sys.argv[1])), indent=2))
