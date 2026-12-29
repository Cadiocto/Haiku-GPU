#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Observe the first draw through the pinned no-op driver. No execution or implicit admission."""
from pathlib import Path
import runpy
import struct
import sys
import layout

here = Path(__file__).resolve().parent
reader = runpy.run_path(str(here.parents[3]/'tests/run002-iris/check-trace.py'))
require = reader['require']


def paired(lines):
    block, packet = [], []
    for line in lines:
        if not line.startswith(('N150_', 'XREQ ', 'XFENCE ', 'XBO ', 'XPIPE ', 'XEND')):
            continue
        row = line.split()
        if row == ['N150_END']:
            require(packet and packet[-1] == ['XEND'] and block, 'missing observation')
            info = reader['request'](block)
            require(packet[0][0] == 'XREQ' and packet[0][1:] == block[0][2:-1], 'submission mismatch')
            sizes = {r[1]: r[2] for r in block if r[0] == 'N150_INPUT'}
            objects = [r[1:] for r in block if r[0] == 'N150_BO']
            fences = [r[1:] for r in block if r[0] == 'N150_SYNC']
            observed = [r[1:] for r in packet if r[0] == 'XBO']
            require([r[1:] for r in packet if r[0] == 'XFENCE'] == fences, 'fence mismatch')
            require(len(objects) == len(observed), 'object count')
            for n, (bo, raw) in enumerate(zip(objects, observed)):
                require(raw == [str(n), bo[0], sizes[bo[0]], *bo[1:], '0', '0', '0', '0'],
                        'BO size, VA, permission or relocation mismatch')
            role, = [r for r in block if r[0] == 'N150_FINE']
            yield info, int(block[0][4]), tuple(int(x, 0) for x in role[2:])
            block, packet = [], []
        elif row[0].startswith('N150_'):
            block.append(row)
        else:
            require(not block, 'interleaved observations')
            packet.append(row)
    require(not packet and not block, 'incomplete trace')


def report(xml, folder, trace):
    text = trace.read_text()
    jobs = list(paired(text.splitlines()))
    repeated = 'CLIENT_SOURCE workload=repeat ' in text
    rules = list(layout.schema(xml))
    require(0 < len(jobs) <= 16 and len(list(folder.glob('triangle[0-9]*'))) == len(jobs),
            'draw batch count')
    instructions = []
    for i, (job, size, fine) in enumerate(jobs):
        data = (folder/f'triangle{i}').read_bytes()
        require(len(data) == size, 'draw length')
        print('DRAW_BATCH', i, 'engine', job[0], 'bytes', size, 'objects', job[2], 'fences', job[3],
              'pages', job[4], flush=True)
        last = None
        for offset, length, head, name, args in layout.walk(data, rules):
            instructions.append(name)
            print('DRAW_INST', offset, length, hex(head), name, flush=True)
            if repeated and i >= 2 and length > 1:
                words = struct.unpack_from(f'<{length}I', data, offset)
                print('REPEAT_FIELDS', i, offset, *(hex(x) for x in words[1:]), flush=True)
            if args and args[0]:
                last = offset, args
            if name == '3DPRIMITIVE':
                require(length == 7, 'unexpected primitive format')
                vertices, start, instances = struct.unpack_from('<III', data, offset+8)
                print('PRIMITIVE', vertices, start, instances, flush=True)
        require(last and size-last[0] in (28, 32) and last[1][0] == 1 and
                (last[1][1], last[1][3], last[1][4]) == (*fine, 0), 'draw final fence')
    if repeated:
        require([j[0][0] for j in jobs] == ['render'] + ['compute']*4, 'expected four dispatches')
        require(len({j[0][1] for j in jobs}) == 1, 'context drift')
        require(len({j[2] for j in jobs[1:]}) == 4, 'stale completion')
        require(instructions.count('GPGPU_WALKER') == 4, 'dispatch count')
        print('REPEATED_DISPATCH=PASS submissions=5 contexts=1 GPU=NOT_RUN')
        return
    require({'3DSTATE_PS', '3DSTATE_VS', '3DPRIMITIVE'} <= set(instructions), 'missing graphics state')
    print('DRAW_SOURCE=PASS instructions='+str(len(instructions)),
          'INDIRECT_STATE=NOT_VALIDATED GPU=NOT_RUN')


if __name__ == '__main__':
    report(*map(Path, sys.argv[1:]))
