#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Observe the full offscreen client on the pinned Linux no-op fixture."""
from hashlib import sha256
from pathlib import Path
import runpy
import sys

reader = runpy.run_path(str(Path(__file__).with_name('draw-reference.py')))
require = reader['require']


def geometry(workload, offset):
    if workload == 'texture':
        return 128, 128
    return ((32, 32), (40, 32), (32, 36), (32, 32))[offset//4]


def validate(lines, workload, first, frames):
    # The five-frame form is only for replaying run 34 on a review host.
    require(frames in (5, 16) and workload in ('draw', 'texture') and first in (1, 17), 'fixture')
    require([s for s in lines if s.startswith('SERVER_SOURCE ')] == [
        f'SERVER_SOURCE workload={workload} first={first} enqueued={frames} wait=server gpu=NOT_RUN'],
        'server marker')
    require([s for s in lines if s.startswith('XCONTEXT ')] == ['XCONTEXT 1', 'XCONTEXT 2'],
            'distinct writer and reader contexts')
    require(any(s.startswith('XGL ') and 'ADL-N' in s and 'Mesa 25.3.6' in s and s.endswith('| iris')
                for s in lines), 'wrong adapter')
    jobs = list(reader['reader']['paired'](lines))
    require(len(jobs) == 3+2*frames and [jobs[i][1] for i in (0, 1, 3)] == [448, 360, 360],
            'job count or setup drift')
    starts = [i for i, row in enumerate(lines) if row.startswith('XREQ ')] + [len(lines)]
    signals, latest, counters, views = set(), {}, {}, []
    total = files = 0
    for index, (info, length, fine) in enumerate(jobs):
        group = lines[starts[index]:starts[index+1]]
        engine, ctx, count, nfences, _, _, _, signalled = info
        # The reader is created second but submitted first. Each side
        # submits one compute setup job and then uses its render stream.
        expected = 2 if index < 2 or (index >= 4 and index % 2 == 0) else 1
        require(ctx == expected and engine == ('compute' if index in (1, 3) else 'render'), 'context order')
        require(count <= 20 and length <= 16384, 'fixture geometry')
        require(len(signalled) == 1 and signals.isdisjoint(signalled), 'reused signal')
        waits = {int(s.split()[1]) for s in group if s.startswith('XFENCE ') and s.endswith(' 1')}
        # Cross-context render+compute dependencies and same-context predecessor.
        wanted = set() if index < 4 else {
            latest[3-ctx, 'render'], latest[3-ctx, 'compute'], latest[ctx, 'render']}
        require(waits == wanted and nfences == len(wanted)+1, 'missing or stale dependency')
        latest[ctx, engine], = signalled
        signals.update(signalled)
        address, seq = fine
        key = ctx, engine
        if key not in counters:
            require(address not in {a for a, _ in counters.values()}, 'shared counter')
        before, value = counters.get(key, (address, 0))
        require((address, seq) == (before, value+1), 'counter drift')
        counters[key] = fine
        pipes = [[int(v, 0) for v in s.split()[1:]] for s in group if s.startswith('XPIPE ')]
        require(pipes and length-pipes[-1][0] in (28, 32)
                and pipes[-1][1:3] == [1, address] and pipes[-1][4:] == [seq, 0], 'final post-sync')
        objects = [[int(v, 0) for v in s.split()[1:6]] for s in group if s.startswith('XBO ')]
        views.append({h: (size, va, flags) for _, h, size, va, flags in objects})
        total += length
        files += 1
        for _, _, size, _, flags in objects:
            if not flags & 4:
                require(size <= 2097152, 'read-only size')
                total += size
                files += 1
        markers = [s for s in group if s.startswith('SERVER_ENQUEUED ')]
        if index < 4 or ctx != 2:
            require(not markers, 'premature frame')
            continue
        offset = (index-4)//2
        w, h = geometry(workload, offset)
        dims = f' width={w} height={h}' if frames == 16 else ''
        require(markers == [f'SERVER_ENQUEUED seq={first+offset}{dims} GPU=NOT_RUN']
                and group.index('N150_END') < group.index(markers[0]), 'frame sequence or resize')
        writer, consumer = views[2 if not offset else index-1], views[index]
        matches = []
        for obj in writer.keys() & consumer.keys():
            require(writer[obj][:2] == consumer[obj][:2], 'mapping drift')
            if writer[obj][2] & 4 and not consumer[obj][2] & 4:
                matches.append(obj)
        require(matches, 'missing writer-to-reader object')
    require(total <= 256 << 20 and files <= 35*21, 'snapshot budget')
    require(sum(s.startswith('SERVER_ENQUEUED ') for s in lines) == frames, 'stray frame')
    return jobs, total, files


def check_prefixes(lines, cold):
    # This marker belongs to setup of the next render. It is not a
    # member of the N150_* block for the preceding submit.
    actual = [i for i, line in enumerate(lines) if line.startswith('SERVER_COLD_PREFIX')]
    ends = [i for i, line in enumerate(lines) if line == 'N150_END']
    expected = [n+1 for i, n in enumerate(ends) if i not in (1, 3)] if cold else []
    require(actual == expected and (not cold or len(actual) == 33), 'cold prefix order')
    require(all(lines[i] == 'SERVER_COLD_PREFIX bytes=396 GPU=NOT_RUN' for i in actual),
            'cold prefix extent')


def observe(trace, folder, workload, first, frames=16):
    lines = trace.read_text().splitlines()
    check_prefixes(lines, trace.name.startswith('server16-cold-'))
    jobs, total, files = validate(lines, workload, first, frames)
    for index, (info, length, fence) in enumerate(jobs):
        data = (folder/f'triangle{index}').read_bytes()
        require(len(data) == length and data == (folder/'state'/f'{index}-0').read_bytes()[:length],
                'primary mismatch')
        print('CONTEXT', info[1], info[0], length, info[2], 'fine', *fence)
        print('PRIMARY', index, sha256(data).hexdigest())
        reader['constants'](folder, lines, jobs, index)
    if frames == 5:
        print('SERVER_METADATA enqueued=5 jobs=13 GPU=NOT_RUN scanout=UNMEASURED')
        return
    print('SERVER16_METADATA workload='+workload, 'first='+str(first), 'enqueued=16 jobs=35 signals=35',
          'wait_triples=31', 'resizes='+str(3 if workload == 'draw' else 0),
          'files='+str(files), 'bytes='+str(total), 'GPU=NOT_RUN scanout=UNMEASURED')


if __name__ == '__main__':
    device = Path('/dev/dri')
    require(not device.exists() and not device.is_symlink(), 'CPU-only fixture required')
    observe(Path(sys.argv[1]), Path(sys.argv[2]), sys.argv[3], int(sys.argv[4]))
