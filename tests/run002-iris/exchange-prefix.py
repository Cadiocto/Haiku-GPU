#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Compare the five submitted requests before client-wait timeout on CPU Iris #35."""
from hashlib import sha256
from pathlib import Path
import sys


def require(ok, what):
    if not ok:
        raise ValueError(what)


def trace(root, stem, scene, seed, jobs):
    path = root/f'{stem}-{scene}-{seed}.txt'
    rows = path.read_text().splitlines()
    info = [r for r in rows if r.startswith(('XREQ ', 'XFENCE ', 'XBO ', 'XPIPE ',
                                           'XEND', 'N150_SCRATCH ', 'N150_FINE '))]
    starts = [i for i, r in enumerate(info) if r.startswith('XREQ ')] + [len(info)]
    require(len(starts) == jobs+1, f'{path.name} job count')
    require(sum(s.startswith('N150_FINE ') for s in info) == jobs, 'fine count')
    if stem == 'series':
        require([r for r in rows if r.startswith('SERIES_')] == [
            'SERIES_UNAVAILABLE stage=client_wait value=37147 GPU=NOT_RUN'],
            'client did not report GL_TIMEOUT_EXPIRED')
    else:
        frames = [int(s.split()[1].split('=')[1]) for s in rows if s.startswith('SERVER_ENQUEUED ')]
        require(frames == list(range(seed, seed+(jobs-3)//2)), 'enqueued frame order')
    return info[:starts[5]]


def main(root):
    print((root/'source.txt').read_text().strip())
    for scene in ('draw', 'texture'):
        for seed in (1, 17):
            client = trace(root, 'series', scene, seed, 5)
            for tag, jobs in [('server', 13), ('server16-uncompressed', 35), ('server16-reemit', 35)]:
                require(client == trace(root, tag, scene, seed, jobs), f'{scene}/{seed}/{tag} prefix mismatch')
            digest = sha256(('\n'.join(client)+'\n').encode()).hexdigest()
            print(f'PREFIX scene={scene} first={seed} requests=5 records={len(client)} sha256={digest}')
    print('PASS matching_request_metadata=12 client_timeouts=4 completed_pixels=UNAVAILABLE GPU=NOT_RUN')


if __name__ == '__main__':
    main(Path(sys.argv[1]))
