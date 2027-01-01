#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Replay Mesa's private descriptors. All rendered and PBO pixels come from the host fixture."""
from hashlib import sha256
from pathlib import Path
import runpy
import struct
import subprocess as sp
import sys

here = Path(__file__).resolve().parents[2]/'experiments/run002/research/tl18-iris'
sys.path.insert(0, str(here))
series = runpy.run_path(str(here/'series-state.py'))
reader = series['reader']
require = reader['require']


def single(values):
    value, = values
    return value


def replay(root, policy, workload, first, manifest):
    stem = f'server16-{policy}-{workload}-{first}'

    def load(suffix):
        name = stem+suffix
        data = (root/name).read_bytes()
        require(sha256(data).hexdigest() == manifest[name], 'trace digest')
        return data.decode().splitlines()

    lines, state = load('.txt'), load('-state.txt')
    rows = state[::-1]
    reader['check_prefixes'](lines, policy == 'cold-renew')
    jobs, size, files = reader['validate'](lines, workload, first, 16)
    starts = [i for i, line in enumerate(lines) if line.startswith('XREQ ')] + [len(lines)]
    result, views, descriptors = [], [], []
    for i, (info, length, fine) in enumerate(jobs):
        group = lines[starts[i]:starts[i+1]]
        objects = [tuple(int(x, 0) for x in s.split()[1:6]) for s in group if s.startswith('XBO ')]
        require(len(objects) == info[2] == len({o[1] for o in objects}), 'object count or alias')
        # Verify the full sparse snapshot and primary digest. Forward
        # only the small surface state rows relevant to the result.
        series['restore'](rows, objects, i, info, length, fine)
        views.append(objects)
        descriptors.append({})
    require(len(rows) == 1 and rows[0] == (
        f'SERVER16_METADATA workload={workload} first={first} enqueued=16 jobs=35 signals=35 '
        f'wait_triples=31 resizes={3 if workload=="draw" else 0} files={files} bytes={size} '
        'GPU=NOT_RUN scanout=UNMEASURED'), 'trailing metadata')
    idx = -1
    for line in state:
        if line.startswith('CONTEXT '):
            idx += 1
        elif line.startswith('READ_ONLY '):
            obj = int(line.split()[1])
            desc = descriptors[idx][obj] = []
        elif line.startswith('LINE '):
            _, pos, word = line.split()
            desc.append((int(pos), *struct.unpack('<16I', bytes.fromhex(word))))

    seen, previous, stable_pack = set(), None, None
    for frame in range(16):
        w, r = (2 if not frame else 3+frame*2), 4+frame*2
        # Match the writing and reading objects by handle, extent and
        # address. Do not select "the fifth BO" of a first-frame replay.
        outputs = {o[1:4]: o[0] for o in views[w] if o[4] & 4}
        inputs = {o[1:4]: o[0] for o in views[r] if not o[4] & 4}
        key = single(outputs.keys() & inputs.keys())
        resize = workload == 'draw' and frame % 4 == 0
        if not frame or resize:
            require(key[0] not in seen, 'reused image at resize')
            seen.add(key[0])
        else:
            require(previous == key, 'unannounced image change')
        previous = key
        for n in (w, r):
            bindings = views[n]
            require(len(bindings) == 12, 'fixture object budget')
            image = inputs[key] if n == r else outputs[key]
            fine = jobs[n][2]
            require(fine[1] == frame+1+(n == r), 'counter')
            fence = single(o[0] for o in bindings if o[3] == fine[0] and o[4] & 4)
            scratch = single(o[0] for o in bindings if o[1] == views[0][1][1] and o[4] & 4)
            out = single(o[0] for o in bindings if o[4] & 4 and o[0] not in (scratch, fence))
            require(scratch == 1 and (out == image) == (n == w), 'role collision')
            if n == r:
                pack = bindings[out][1:4]
                require(not stable_pack or stable_pack == pack, 'PBO changed')
                stable_pack = pack
            desc = single(k for k, lines in descriptors[n].items() if any(
                row[1] == 0x231df000 and (row[10] << 32 | row[9]) == key[2] for row in lines))
            require(bindings[desc][2] == 65536, 'state extent')
            lines = descriptors[n][desc]
            result.append((first+frame, n+1, image, desc, out, fence, len(lines)))
            result.extend(o[1:] for o in bindings)
            result.extend(lines)
    return ''.join(' '.join(map(str, row))+'\n' for row in result)


if __name__ == '__main__':
    root, executable = map(Path, sys.argv[1:])
    manifest = {}
    for entry in (root/'SHA256SUMS').read_text().splitlines():
        digest, name = entry.split()
        require(name not in manifest, 'duplicate entry')
        manifest[name] = digest
    for policy in ('storage-renew', 'cold-renew'):
        payload = ''.join(replay(root, policy, workload, first, manifest)
                          for workload in ('draw', 'texture') for first in (1, 17))
        print(f'IRIS_SNAPSHOTS={policy} jobs=140 pairs=64 BO_permissions=recorded GPU=NOT_RUN', flush=True)
        sp.run([executable, '--trace'], text=True, input=payload, check=True)
