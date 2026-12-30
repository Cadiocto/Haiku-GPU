#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Extract read-only constants for the fixed, disposable no-op GL fixtures.

Read only the before-submit images of the software device. Disallow writable
objects (including framebuffers, scratch and fences), other workloads and
any access to a physical device. No import or authorization on the target.
"""
from pathlib import Path
from hashlib import sha256
import sys
import runpy

reader = runpy.run_path(str(Path(__file__).with_name('draw-layout.py')))
require = reader['require']


def extract(folder, trace):
    lines = trace.read_text().splitlines()
    jobs = list(reader['paired'](lines))
    mode = trace.name.split('-')[1]
    if mode in ('triangle','blend','depth'):
        require(len(jobs) in (2, 3) and jobs[0][0][0] == 'render' and
                len({j[0][1] for j in jobs}) == 1 and
                any(r.startswith(f'CLIENT_SOURCE workload={mode} ') and
                    r.endswith(' fence=issued wait=0 gpu=NOT_RUN') for r in lines),
                'single-context fixture drift')
        for index in range(len(jobs)):
            print(mode.upper()+'_JOB', index, jobs[index][0][0], jobs[index][1])
            constants(folder, lines, jobs, index)
        return
    require(len(jobs) == 4 and [j[0][0] for j in jobs] == ['render', 'compute']*2,
            'unexpected fixture')
    a, b, c, d = [j[0][1] for j in jobs]
    require(a == b and a != c and c == d, 'context switch missing')
    _, length, _ = jobs[2]
    choices = {'draw': (2464, 12), 'texture': (3408, 15)}
    require((length, jobs[2][0][2]) == choices[mode] and
            any(r.startswith(f'CLIENT_SOURCE workload={mode} ') and
                r.endswith(' fence=issued wait=0 gpu=NOT_RUN') for r in lines),
            'not the pinned synthetic draw')
    constants(folder, lines, jobs, 2)


def constants(folder, lines, jobs, index):
    first = [i for i, row in enumerate(lines) if row.startswith('XREQ ')] + [len(lines)]
    for row in lines[first[index]:first[index+1]]:
        if not row.startswith('XBO '):
            continue
        i, h, size, va, flags = (int(s, 0) for s in row.split()[1:6])
        if flags & 4:
            continue
        require(0 <= i < jobs[index][0][2] and 0 < size <= 2097152 and size % 4096 == 0,
                'fixture geometry')
        data = (folder/'state'/f'{index}-{i}').read_bytes()
        require(len(data) == size, 'fixture size')
        print('READ_ONLY', i, h, size, hex(va), hex(flags), sha256(data).hexdigest())
        # Only nonzero lines of synthetic constants. Reconstruct the
        # implicit zeros and cross-check each BO hash on the review host.
        for at in range(0, size, 64):
            block = data[at:at+64]
            if block != bytes(64):
                print('LINE', at, block.hex())


if __name__ == '__main__':
    device = Path('/dev/dri')
    require(not device.exists() and not device.is_symlink(), 'CPU-only fixture required')
    extract(Path(sys.argv[1]), Path(sys.argv[2]))
