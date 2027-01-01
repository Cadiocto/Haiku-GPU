#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Observe resource demand, never authorize jobs or claim physical residency."""
from pathlib import Path
import runpy
import sys

here = Path(__file__).resolve().parent
decoder = runpy.run_path(str(here/'draw-layout.py'))
require = decoder['require']
paired = decoder['paired']
pixels = 1200*1920
page = 4096


def cuts(lines, prefix):
    return [i for i, row in enumerate(lines) if row.startswith(prefix)]


def segment(rows):
    jobs = list(paired(rows))
    indices = cuts(rows, 'XREQ ')+[len(rows)]
    require(len(jobs)+1 == len(indices), 'incomplete request')
    result = []
    for i, (job, size, fine) in enumerate(jobs):
        group = rows[indices[i]:indices[i+1]]
        objects = {}
        for line in group:
            if line.startswith('XBO '):
                _, _, handle, length, va, flags, *_ = line.split()
                key = (int(handle), int(va, 0), int(length)//page)
                require(key not in objects, 'repeated allocation')
                objects[key] = bool(int(flags, 0) & 4)
        require(len(objects) == job[2] and sum(k[2] for k in objects) == job[4], 'accounting')
        result.append((job, size, objects))
    return result


def emit_cycle(lines, first):
    # The kernel uses a new file generation on reopen. Never merge handles,
    # even if a test driver assigns the same numbers to both EGL displays.
    ctx = [int(lines[i].split()[1]) for i in cuts(lines, 'XCONTEXT ')]
    require(len(ctx) == 2 and len(set(ctx)) == 2, 'independent contexts')
    require(any(s.startswith('XGL ') and 'ADL-N' in s and 'Mesa 25.3.6' in s
                and s.endswith('| iris') for s in lines), 'adapter')
    require([lines[i] for i in cuts(lines, 'SERVER_ENQUEUED ')] ==
            [f'SERVER_ENQUEUED seq={n} width=128 height=128 GPU=NOT_RUN'
             for n in range(first, first+16)], 'texture sequence')
    begin, = cuts(lines, 'PANEL_BEGIN ')
    prefix = segment(lines[:begin])
    require(len(prefix) == 35 and [j[0][:2] for j in prefix] ==
            [('render',ctx[1]), ('compute',ctx[1]), ('render',ctx[0]), ('compute',ctx[0]),
             ('render',ctx[1])] + [('render',i) for _ in range(15) for i in ctx], 'texture requests')
    jobs = segment(lines)
    require(39 <= len(jobs) <= 64, 'panel requests')
    require(all(j[0][1] in ctx for j in jobs), 'unknown context')
    writer, reader = ctx
    points = [begin]+cuts(lines, 'PANEL_ENQUEUED ')
    number = len(prefix)
    for bits, low, high in zip((8, 10), points, points[1:]):
        batch = segment(lines[low+1:high])
        roles = [(j[0][0], j[0][1]) for j in batch]
        require(('render',writer) in roles and ('render',reader) in roles and
                roles.index(('render',writer)) < roles.index(('render',reader)), 'panel order')
        outputs, sources, downloads = set(), set(), set()
        for job, length, objs in batch:
            number += 1
            for key, write in objs.items():
                if key[2]*page < pixels*4:
                    continue
                if job[1] == writer and write:
                    outputs.add(key)
                if job[1] == reader:
                    (downloads if write else sources).add(key)
            print(f'PANEL_REQUEST first={first} bits={bits} job={number} engine={job[0]} '
                  f'context={job[1]} bytes={length} objects={job[2]} pages={job[4]} '
                  f'write_pages={sum(k[2] for k in objs if objs[k])} largest={max(k[2] for k in objs)}')
        shared = outputs & sources
        require(shared and downloads - outputs, 'panel output, input or PBO absent')
        # Within this pair, identify interval demand by handle, VA and size.
        # This is not a claim that all historical allocations are resident.
        union = set().union(*(set(j[2]) for j in batch))
        print(f'PANEL_PAIR first={first} bits={bits} jobs={len(batch)} '
              f'max_request_pages={max(j[0][4] for j in batch)} '
              f'unique_referenced_pages={sum(k[2] for k in union)} '
              f'shared_pages={sum(k[2] for k in shared)}')
    require(number == len(jobs), 'unattributed close requests')
    print(f'PANEL_OPENING first={first} commands={len(jobs)} contexts={len(ctx)} '
          f'peak_request_pages={max(j[0][4] for j in jobs)} GPU=NOT_RUN')


def review(lines):
    expected = []
    for first in (1, 17):
        expected += [f'PANEL_OPEN first={first} GPU=NOT_RUN', f'PANEL_BEGIN first={first} GPU=NOT_RUN']
        expected += [f'PANEL_ENQUEUED first={first} bits={b} width=1200 height=1920 GPU=NOT_RUN'
                     for b in (8, 10)]
        expected.append(f'PANEL_CLOSE first={first} GPU=NOT_RUN')
    expected.append('PANEL_QUEUE opens=2 waits=server pixels=UNMEASURED GPU=NOT_RUN')
    require([x for x in lines if x.startswith('PANEL_')] == expected, 'panel markers')
    calls = cuts(lines, 'PANEL_OPEN ')
    ends = cuts(lines, 'PANEL_CLOSE ')
    for ix in cuts(lines, ('XREQ ', 'XFENCE ', 'XBO ', 'N150_', 'XCONTEXT ', 'XEND', 'SERVER_ENQUEUED ')):
        require(any(a < ix < b for a,b in zip(calls,ends)), 'record outside cycle')
    for first, a, b in zip((1, 17), calls, ends):
        emit_cycle(lines[a:b+1], first)
    print('PANEL_METADATA=PASS cycles=2 panels=4 completion=UNMEASURED residency=UNMEASURED GPU=NOT_RUN')


if __name__ == '__main__':
    review(Path(sys.argv[1]).read_text().splitlines())
