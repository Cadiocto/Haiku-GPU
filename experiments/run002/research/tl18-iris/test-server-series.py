#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Replay run 34's four five-frame metadata fixtures without a driver."""
from contextlib import redirect_stdout
from hashlib import sha256
from io import StringIO
from pathlib import Path
import runpy
import sys
import tempfile

server = runpy.run_path(str(Path(__file__).with_name('server-reader.py')))
require = server['require']


def replay(out, workload, seed):
    trace = out/f'server-{workload}-{seed}.txt'
    state = out/f'server-{workload}-{seed}-state.txt'
    text = trace.read_text()
    jobs, total, files = server['validate'](text.splitlines(), workload, seed, 5)
    with tempfile.TemporaryDirectory() as work:
        root = Path(work)
        (root/'state').mkdir()
        # Restore only the public sparse, immutable lines to the temporary
        # fixture. No binary input from any operating system or device.
        rows = iter(state.read_text().splitlines())
        row = next(rows)
        for index, (_, length, _) in enumerate(jobs):
            require(row.startswith('CONTEXT '), 'missing context')
            primary = next(rows).split()
            require(primary[:2] == ['PRIMARY', str(index)], 'missing primary')
            row = next(rows)
            while row.startswith('READ_ONLY '):
                _, i, _, size, _, _, digest = row.split()
                slot = int(i)
                require(0 <= slot < 20 and 0 < int(size) <= 2097152, 'state bounds')
                data = bytearray(int(size))
                row = next(rows)
                while row.startswith('LINE '):
                    _, at, block = row.split()
                    pos = int(at)
                    require(pos % 64 == 0 and 0 <= pos <= len(data)-64 and len(block) == 128, 'line')
                    data[pos:pos+64] = bytes.fromhex(block)
                    row = next(rows)
                require(sha256(data).hexdigest() == digest, 'read-only hash')
                (root/'state'/f'{index}-{slot}').write_bytes(data)
                if slot == 0:
                    require(sha256(data[:length]).hexdigest() == primary[2], 'primary hash')
                    (root/f'triangle{index}').write_bytes(data[:length])
        restored = [f for f in root.rglob('*') if f.is_file()]
        require(len(restored) == files and sum(f.stat().st_size for f in restored) == total, 'accounting')
        actual = StringIO()
        with redirect_stdout(actual):
            server['observe'](trace, root, workload, seed, 5)
        require(actual.getvalue().encode() == state.read_bytes(), 'metadata mismatch')
    mutations = [
        (f'SERVER_ENQUEUED seq={seed} ', 'SERVER_ENQUEUED seq=0 '),
        ('XFENCE 2 1', 'XFENCE 6 1'),  # mirrored in the paired submission below
        ('XFENCE 8 2', 'XFENCE 6 2'),
        ('N150_FINE 15 0x7effd99000 2', 'N150_FINE 15 0x7effd99000 1'),
        ('XPIPE 420 1', 'XPIPE 404 1'),
    ]
    for before, after in mutations:
        require(before in text, 'test vector drift')
        broken = text.replace(before, after, 1)
        if before.startswith('XFENCE '):
            broken = broken.replace(before.replace('XFENCE', 'N150_SYNC'),
                                    after.replace('XFENCE', 'N150_SYNC'), 1)
        try:
            server['validate'](broken.splitlines(), workload, seed, 5)
        except ValueError:
            continue
        raise ValueError('accepted '+after)
    print(f'SERVER_REPLAY=PASS workload={workload} first={seed} frames=5 jobs=13 files={files} '
          f'bytes={total} mutations={len(mutations)} GPU=NOT_RUN')


if __name__ == '__main__':
    device = Path('/dev/dri')
    require(not device.exists() and not device.is_symlink(), 'CPU-only fixture required')
    for workload in ('draw', 'texture'):
        for seed in (1, 17):
            replay(Path(sys.argv[1]), workload, seed)
