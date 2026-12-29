#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Paired scrolling, video, composition and presentation on a Linux host."""
from contextlib import ExitStack
from pathlib import Path
import json
import os
import subprocess
import sys
import report

VERSIONS = ('old', 'new')
FRAMES = 192


def collect(binaries, out, run):
    with ExitStack() as stack:
        children, traces = {}, {}
        clocks = {name: [] for name in VERSIONS}
        for name in VERSIONS:
            child = subprocess.Popen([binaries/('model-'+name), str(FRAMES)],
                                     stdin=subprocess.PIPE, stdout=subprocess.PIPE)
            stack.callback(child.wait)
            stack.callback(child.kill)
            children[name] = child
            traces[name] = stack.enter_context((out/f'{name}-{run}.trace').open('xb'))
        for step in range(2*(FRAMES+16)):
            reverse = (step+step//16+run) % 2
            for name in (VERSIONS[::-1] if reverse else VERSIONS):
                child = children[name]
                child.stdin.write(b'X')
                child.stdin.flush()
                line = child.stdout.readline()
                value, sep, body = line.partition(b' ')
                report.require(sep and body.endswith(b'\n'), 'missing model frame')
                traces[name].write(body)
                clocks[name].append(int(value))
        for child in children.values():
            child.stdin.close()
            report.require(child.wait(timeout=15)==0 and not child.stdout.read(), 'unexpected output')
        for name in VERSIONS:
            (out/f'{name}-{run}.cpu').write_text(''.join(f'{v}\n' for v in clocks[name]))


def read(out, name, run):
    trace = out/f'{name}-{run}.trace'
    runs = report.parse(trace, True)
    schedule = [(angle,lost,i) for angle in (90,270) for lost in (0,1)
                for i in range(16 if lost else FRAMES)]
    order = [tuple(map(int, line.split()[:3])) for line in trace.read_text().splitlines()]
    report.require(order == schedule, 'wrong scene order')
    clocks = list(map(int,(out/f'{name}-{run}.cpu').read_text().splitlines()))
    rows = [r for angle in (90,270) for fault in (0,1) for r in runs[angle,fault]]
    report.require(len(clocks)==len(rows)==2*(FRAMES+16), 'incomplete timing')
    for r, spent in zip(rows,clocks):
        report.require(0<=spent<=r['draw_cpu_ns'] and (r['controls']>0)==(spent>0), 'ioctl CPU')
        r['client_cpu_ns']=r['draw_cpu_ns']-spent
        r['ioctl_cpu_ns']=spent
        r['draw_rotate_ns']=r['draw_ns']+r['rotate_ns']
    return rows


def summary(rows):
    def ranks(field):
        vals=sorted(r[field] for r in rows)
        return [round(vals[(len(vals)*q+99)//100-1]/1000,1) for q in (50,95,99)]
    return dict(frames=len(rows),us_p50_p95_p99={k[:-3]:ranks(k) for k in rows[0] if k.endswith('_ns')})


def main():
    if len(sys.argv)==3:
        binaries, out = map(Path, sys.argv[1:])
        cpus = sorted(os.sched_getaffinity(0))[:3]
        report.require(len(cpus)==3, 'three host CPUs required for paired measurements')
        (out/'affinity.txt').write_text(' '.join(map(str, cpus))+'\n')
        for run in (1,2):
            collect(binaries,out,run)
    else:
        out = Path(sys.argv[1])
    affinity = list(map(int,(out/'affinity.txt').read_text().split()))
    report.require(len(affinity)==len(set(affinity))==3, 'wrong CPU assignment')
    data = {n: read(out,n,1)+read(out,n,2) for n in VERSIONS}
    for a,b in zip(data['old'],data['new']):
        report.require(all(a[k]==b[k] for k in report.FIELDS[:18]), 'pixel or transport mismatch')
    result = dict(affinity=affinity,gpu='NOT_RUN',frames=FRAMES)
    for name in VERSIONS:
        live = [r for r in data[name] if not r['lose']]
        active = [r for r in live if r['frame'] and not r['repeat']]
        result[name] = dict(all=summary(live), active=summary(active),
                            video=summary([r for r in active if not r['frame']%2]),
                            scroll=summary([r for r in active if r['frame']%2]),
                            fallback=summary([r for r in data[name] if r['fallback']]))
    pairs = [(a,b) for a,b in zip(data['old'],data['new'])
             if not (a['lose'] or a['repeat']) and a['frame']]
    result['active_pairs'] = len(pairs)
    result['faster'] = {field:sum(a[field]>b[field] for a,b in pairs)
                        for field in ('client_cpu_ns','draw_ns','draw_rotate_ns')}
    result['work_each'] = {k:sum(a[k] for a,b in pairs) for k in report.FIELDS[5:15]}
    print(json.dumps(result, indent=2))


if __name__ == '__main__':
    main()
