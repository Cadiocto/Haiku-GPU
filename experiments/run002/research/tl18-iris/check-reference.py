#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Rebuild CPU constants in memory and compare with a separate run's BO digests."""
import hashlib
from pathlib import Path
import re
import sys


def require(ok, message):
    if not ok:
        raise ValueError(message)


def verify(baseline, packed):
    expected = []
    active = False
    for line in baseline.splitlines():
        if line.startswith('BATCH '):
            active = line == 'BATCH 2 context 1 engine render'
        if active and line.startswith('PRIVATE_BO '):
            row = line.split()
            require(len(row) == 7, 'invalid object')
            if not int(row[5], 0) & 4:
                expected.append(row[1:])
    require(len(expected) >= 2, 'missing object inventory')
    lines = iter(packed.splitlines())
    row = next(lines, None)
    for obj in expected:
        require(row == 'READ_ONLY '+' '.join(obj), 'different object order, address, flags, size or digest')
        size = int(obj[2])
        require(0 < size <= 2097152 and not size % 4096, 'unbounded object size')
        data = bytearray(size)
        previous = -1
        row = next(lines, None)
        while row and row.startswith('LINE '):
            match = re.fullmatch(r'LINE (0|[1-9][0-9]{0,6}) ([0-9a-f]{128})', row)
            require(match, 'invalid cache line')
            offset = int(match[1])
            block = bytes.fromhex(match[2])
            require(previous < offset <= size-64 and not offset % 64 and any(block), 'bad offset or fill')
            data[offset:offset+64] = block
            previous = offset
            row = next(lines, None)
        require(hashlib.sha256(data).hexdigest() == obj[-1], 'data mismatch')
    require(row is None, 'trailing object')
    return len(expected)


if __name__ == '__main__':
    first, second = map(Path, sys.argv[1:])
    require(first.resolve() != second.resolve(), 'need separate runs')
    require((first/'client-routes.txt').read_bytes() == (second/'client-routes.txt').read_bytes(),
            'route drift')
    total = negatives = 0
    for case in ('draw', 'texture'):
        for index in (1, 17):
            source = (first/f'{case}-objects-{index}.txt').read_text()
            packed = (second/f'{case}-reference-{index}.txt').read_text()
            total += verify(source, packed)
            lines = packed.splitlines(keepends=True)
            data = next(i for i, line in enumerate(lines) if line.startswith('LINE '))
            for changed in [lines[1:], lines[:data]+lines[data+1:],
                            lines[:data]+[lines[data]]+lines[data:], lines+lines[:1]]:
                try:
                    verify(source, ''.join(changed))
                except ValueError:
                    negatives += 1
                else:
                    raise ValueError('accepted changed data')
    print(f'PASS cross-run read-only objects={total} negative={negatives} GPU=NOT_RUN')
