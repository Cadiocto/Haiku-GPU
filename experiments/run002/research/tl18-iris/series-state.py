#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Replay CPU-only Mesa series. Check each recorded BO and contrast state across submissions."""
from collections import Counter
from hashlib import sha256
from pathlib import Path
import runpy
import sys
import layout

here = Path(__file__).resolve().parent
reader = runpy.run_path(str(here/'server-reader.py'))
draw = runpy.run_path(str(here/'draw-objects.py'))
require = reader['require']


def restore(rows, objects, index, info, length, fine):
    require(rows.pop().split() == list(map(str, ('CONTEXT', info[1], info[0], length, info[2],
                                                 'fine', *fine))), 'context mismatch')
    primary = rows.pop().split()
    require(len(primary) == 3 and primary[:2] == ['PRIMARY', str(index)], 'missing primary')
    raw = None
    for i, (n, handle, size, va, flags) in enumerate(objects):
        require(n == i and size <= 2097152 and size % 4096 == 0 and size > 0, 'capacity')
        if flags & 4:
            continue
        entry = rows.pop().split()
        require(len(entry) == 7 and entry[0] == 'READ_ONLY'
                and tuple(int(x, 0) for x in entry[1:6]) == objects[i], 'BO drift')
        data, last = bytearray(size), -1
        while rows and rows[-1].startswith('LINE '):
            _, pos, word = rows.pop().split()
            at = int(pos)
            require(last < at <= size-64 and at % 64 == 0 and len(word) == 128, 'sparse line')
            block = bytes.fromhex(word)
            require(len(block) == 64 and any(block), 'bad sparse payload')
            data[at:at+64] = block
            last = at
        require(sha256(data).hexdigest() == entry[6], 'object digest')
        if i == 0:
            raw = bytes(data[:length])
            require(len(raw) == length and sha256(raw).hexdigest() == primary[2]
                    and not any(data[length:]), 'batch digest or padding')
    require(raw is not None, 'missing primary object')
    return raw


def replay(root, mode, workload, first, rules):
    stem = f'server16-{mode}-{workload}-{first}'
    lines = (root/(stem+'.txt')).read_text().splitlines()
    rows = (root/(stem+'-state.txt')).read_text().splitlines()[::-1]
    reader['check_prefixes'](lines, mode in ('cold', 'cold-separated', 'cold-renew'))
    jobs, size, files = reader['validate'](lines, workload, first, 16)
    starts = [i for i, line in enumerate(lines) if line.startswith('XREQ ')] + [len(lines)]
    packets, lengths, checks = [], [], 0
    for i, (info, length, fine) in enumerate(jobs):
        group = lines[starts[i]:starts[i+1]]
        objects = [tuple(int(x, 0) for x in s.split()[1:6]) for s in group if s.startswith('XBO ')]
        require(len(objects) == info[2], 'object count')
        raw = restore(rows, objects, i, info, length, fine)
        ops = list(layout.walk(raw, rules))
        writes = [(at, *args) for at, n, word, name, args in ops if args and args[0]]
        observed = [tuple(int(x, 0) for x in s.split()[1:]) for s in group if s.startswith('XPIPE ')]
        draw['post_sync'](info, fine, writes, observed)
        require(ops[-2][0] == writes[-1][0], 'late instructions')
        checks += len(writes)
        packets.append(Counter(op[3] for op in ops))
        lengths.append(length)
    expected = (f'SERVER16_METADATA workload={workload} first={first} enqueued=16 jobs=35 signals=35 '
                f'wait_triples=31 resizes={3 if workload=="draw" else 0} files={files} bytes={size} '
                'GPU=NOT_RUN scanout=UNMEASURED')
    require(rows == [expected], 'trailing or missing metadata')
    return packets, lengths, checks


def cold_states(packets):
    required = {'PIPELINE_SELECT', 'STATE_BASE_ADDRESS', '3DSTATE_BINDING_TABLE_POOL_ALLOC',
                '3DSTATE_DRAWING_RECTANGLE', 'MI_SEMAPHORE_WAIT'}
    for index in range(4, 35):
        require(required <= set(packets[index]), f'cold state missing at {index+1}')


def compare(root, rules, cold):
    for workload in ('draw', 'texture'):
        for first in (1, 17):
            normal, sizes, writes = replay(root, 'uncompressed', workload, first, rules)
            reemit, lengths, extra = replay(root, 'reemit', workload, first, rules)
            require(normal[:5] == reemit[:5] and sizes[:5] == lengths[:5], 'initial state')
            print('PAIR', workload, first, 'jobs=70', 'writes='+str(writes+extra))
            if cold:
                cmds, expanded, controls = replay(root, 'cold', workload, first, rules)
                require(cmds[:4] == normal[:4] and expanded[:4] == sizes[:4], 'startup drift')
                cold_states(cmds)
                print('COLD_STATE', workload, first, 'jobs=35 retained=0 repeats=31',
                      'writer', sorted(set(expanded[5::2])), 'reader', sorted(set(expanded[4::2])),
                      'writes='+str(controls), 'GPU=NOT_RUN')
            for role, index in (('writer', 5), ('reader', 6)):
                base = normal[2] if index == 5 else normal[0] + normal[4]
                series = range(index, 35, 2)
                missing = set.intersection(*(set(base)-set(reemit[i]) for i in series))
                added = set.intersection(*(set(reemit[i])-set(normal[i]) for i in series))
                require({'STATE_BASE_ADDRESS', 'PIPELINE_SELECT',
                         '3DSTATE_BINDING_TABLE_POOL_ALLOC'} <= missing, 'warm-state assumptions changed')
                print('REPEAT', role, 'bytes', sorted(set(sizes[index::2])), sorted(set(lengths[index::2])),
                      'missing', sorted(missing), 'added', sorted(added))


if __name__ == '__main__':
    require(sys.argv[3:] in ([], ['--cold']), 'expected ARTIFACT GENXML [--cold]')
    compare(Path(sys.argv[1]), list(layout.schema(Path(sys.argv[2]))), bool(sys.argv[3:]))
