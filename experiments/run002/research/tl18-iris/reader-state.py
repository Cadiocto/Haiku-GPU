#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Observe the shared image dependency and the context of each cross-engine flush."""
import hashlib
from pathlib import Path
import runpy
import sys

here = Path(__file__).resolve().parent
reader = runpy.run_path(str(here/'draw-reference.py'))
paired, require = reader['reader']['paired'], reader['require']


def analyze(trace, folder=None):
    rows = trace.read_text().splitlines()
    jobs = list(paired(rows))
    require(len(jobs) == 5 and [j[0][0] for j in jobs] == ['render', 'compute']*2+['render'],
            'missing render or setup')
    first, second, third, fourth, last = (j[0][1] for j in jobs)
    require(first == second == last and first != third == fourth, 'cross-context order')
    start = [i for i, row in enumerate(rows) if row.startswith('XREQ ')] + [len(rows)]
    views = []
    for index, (info, length, fence) in enumerate(jobs):
        group = rows[start[index]:start[index+1]]
        objects = [[int(t, 0) for t in s.split()[1:6]] for s in group if s.startswith('XBO ')]
        require(len(objects) == info[2] == len({o[1] for o in objects}), 'object ownership')
        views.append({h: (size, va, flags) for i, h, size, va, flags in objects})
        print('CONTEXT', info[1], info[0], length, info[2], 'fine', *fence,
              'waits', sum(s.startswith('XFENCE ') and s.endswith(' 1') for s in group))
        if not folder:
            continue
        data = (folder/f'triangle{index}').read_bytes()
        require(len(data) == length and data == (folder/'state'/f'{index}-0').read_bytes()[:length],
                'primary stream mismatch')
        print('PRIMARY', index, hashlib.sha256(data).hexdigest())
        # Use the same immutable sparse representation as the cold-profile check.
        reader['constants'](folder, rows, jobs, index)
    writer, consumer = views[2], views[4]
    resources = []
    for handle in sorted(writer.keys() & consumer.keys()):
        size, va, flags = writer[handle]
        other_size, other_va, other_flags = consumer[handle]
        require((size, va) == (other_size, other_va), 'shared mapping drift')
        if flags & 4 and not other_flags & 4:
            resources.append(handle)
            print('SHARED', handle, size, hex(va), hex(flags), hex(other_flags))
    require(resources, 'missing writer-to-reader object')
    print('READER_PERIOD=FIRST_ONLY COMPLETION=NOT_OBSERVED GPU=NOT_RUN')


if __name__ == '__main__':
    device = Path('/dev/dri')
    require(not device.exists() and not device.is_symlink(), 'CPU-only fixture required')
    analyze(Path(sys.argv[1]), Path(sys.argv[2]) if len(sys.argv) > 2 else None)
