#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Relate Mesa read-only data to writable BOs across the 16-frame experiment."""
from pathlib import Path
import runpy
import struct
import sys
import layout

here = Path(__file__).resolve().parent
series = runpy.run_path(str(here/'series-state.py'))
shared = runpy.run_path(str(here/'shared-reference.py'))
require = series['require']


def records(trace, state):
    # Only after series.replay checked all sparse extents and packets.
    requests, data = [], []
    for line in trace.splitlines():
        if line.startswith('XREQ '):
            requests.append({})
        if line.startswith('XBO '):
            index, h, cap, va, flags = map(lambda x: int(x, 0), line.split()[1:6])
            require(h and h not in requests[-1] and index == len(requests[-1]), 'BO index')
            require(va % 4096 == 0 and cap and cap % 4096 == 0, 'BO alignment')
            for size, base, _ in requests[-1].values():
                require(base+size <= va or va+cap <= base, 'BO overlap')
            requests[-1][h] = cap, va, bool(flags & 4)
    for line in state.splitlines():
        if line.startswith('CONTEXT '):
            data.append({})
        if line.startswith('READ_ONLY '):
            _, i, handle, cap, *_ = line.split()
            image = data[-1][int(handle)] = bytearray(int(cap))
        if line.startswith('LINE '):
            _, start, block = line.split()
            image[int(start):int(start)+64] = bytes.fromhex(block)
    require(len(requests) == len(data) == 35, 'submission count')
    for req, inputs in zip(requests, data):
        require(set(inputs) == {h for h, (_, _, write) in req.items() if not write}, 'missing inputs')
    return requests, data


def vertex_bytes(seq):
    # Three vertices straddling a page boundary. Their first corner rotates.
    corners = ((17, 16), (113, 16), (113, 112), (17, 112))
    return struct.pack('<6f', *(v/64-1 for i in range(3) for v in corners[(seq+i) % 4]))


def study(requests, data, workload, first):
    wa = list(requests[0])[1]
    writer_counter = list(requests[2])[-1]
    reader_counter = list(requests[0])[-1]
    require(len({wa, writer_counter, reader_counter}) == 3, 'shared counters')
    vbos, same, extra, found, identities = set(), [], [], [], []
    for i in range(16):
        w, r = (2 if not i else 3+i*2), 4+i*2
        writer, reader = requests[w], requests[r]
        targets = {h for h, desc in writer.items() if desc[2] and h in data[r]}
        require(len(targets) == 1, 'ambiguous target')
        target, = targets
        require(writer[target][:2] == reader[target][:2], 'target changed')
        identities.append(target)
        writable = {h for h in writer if writer[h][2]}
        writes = {wa, writer_counter, target}
        require(len(writes) == 3 and writes <= writable, 'incorrect producer')
        extra.append(len(writable - writes))
        dest = {h for h in reader if reader[h][2]}
        require({wa, reader_counter} <= dest and len(dest) == 3, 'incorrect consumer')
        seq = first+i
        if workload == 'draw':
            pat = vertex_bytes(seq)
            current = {h for h, b in data[w].items() if b.find(pat) % 4096 == 4088}
            vbos.update(current)
            same.append(int(target in vbos))
            found.append(len(current))
        else:
            samples = [shared['upload'](seq, j, 4096 if j else 16384) for j in (0, 1)]
            exact = [{h for h, b in data[w].items() if b.find(x) >= 0} for x in samples]
            found.append(sum(len(h) == 1 for h in exact))
    return same, extra, found, identities


def compare(root, rules, policy, workload, first):
    cmds, sizes, writes = series['replay'](root, policy, workload, first, rules)
    series['cold_states'](cmds)
    stem = f'server16-{policy}-{workload}-{first}'
    req, data = records((root/(stem+'.txt')).read_text(), (root/(stem+'-state.txt')).read_text())
    same, extra, found, identities = study(req, data, workload, first)
    print('IMAGE_STORAGE', policy, workload, first, 'writer_bytes='+str(sorted(set(sizes[5::2]))),
          'shared_with_vertex_slab='+str(sum(same)), 'extra_writable='+str(sum(extra)),
          'direct_inputs='+str(sum(found)), 'targets='+str(len(set(identities))),
          'post_sync='+str(writes), 'GPU=NOT_RUN')
    if workload == 'draw':
        require(not any(extra), 'unknown writable draw BO')
        if policy == 'cold':
            require(same == [0]*4+[1]*8+[0]*4 and found == [1]*4+[0]*8+[1]*4,
                    'recheck the original shared slab')
        else:
            require(not any(same) and found == [1]*16, 'vertex data not isolated')
    elif policy == 'cold':
        require(extra == [0]+[2]*15 and found == [2]+[0]*15, 'recheck original texture uploads')
    elif policy == 'cold-renew':
        require(not any(extra) and found == [2]*16, 'missing isolated texture uploads')


if __name__ == '__main__':
    require(sys.argv[3:] in ([], ['--compare']), 'ARTIFACT GENXML [--compare]')
    rules = list(layout.schema(Path(sys.argv[2])))
    for mode in (['cold', 'cold-separated', 'cold-renew'] if sys.argv[3:] else ['cold']):
        for name in ('draw', 'texture'):
            for start in (1, 17):
                compare(Path(sys.argv[1]), rules, mode, name, start)
