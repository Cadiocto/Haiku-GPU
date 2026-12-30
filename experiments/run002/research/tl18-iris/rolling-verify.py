#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Cross-check the ordered signals behind tests/run002-iris/file.cpp in a CPU artifact."""
from hashlib import sha256
from pathlib import Path
import sys


def require(test, reason):
    if not test:
        raise ValueError(reason)


def expected(count):
    # Independent state machine. Distinct from the per-sequence derivation in file.cpp.
    signals = [5, 6, 2, 3, 8, 10] + list(range(12, 41))
    latest = {}
    out = []
    for i, signal in enumerate(signals[:count]):
        ctx = 2 if i < 2 or (i >= 4 and i % 2 == 0) else 1
        slot = int(i in (1, 3))
        waits = [] if i < 4 else [latest[3-ctx, 0], latest[3-ctx, 1], latest[ctx, 0]]
        out.append((ctx, 0xc1800+slot, len(waits)+1, [(signal, 2), *((s, 1) for s in waits)]))
        latest[ctx, slot] = signal
    return out


def read(rows):
    out = []
    for row in rows:
        words = row.split()
        if row.startswith('XREQ '):
            require(len(words) == 7, 'request width')
            out.append((int(words[1]), int(words[4], 0), int(words[6]), []))
        if row.startswith('XFENCE '):
            require(out and len(words) == 3, 'fence format')
            out[-1][-1].append((int(words[1]), int(words[2])))
    return out


def main(root):
    count = jobs = waits = swapped = 0
    for series in ('server', 'server16-uncompressed', 'server16-reemit'):
        n = 13 if series == 'server' else 35
        for scene in ('draw', 'texture'):
            for first in (1, 17):
                file = root/f'{series}-{scene}-{first}.txt'
                rows = file.read_text().splitlines()
                trace = read(rows)
                reference = expected(n)
                require(trace == reference, file.name+' order drift')
                for i, row in enumerate(rows[:-1]):
                    if (not row.startswith('XFENCE ') or not row.endswith(' 1')
                            or not rows[i+1].startswith('XFENCE ')):
                        continue
                    rows[i], rows[i+1] = rows[i+1], rows[i]
                    require(read(rows) != reference, 'wait reordering missed')
                    rows[i], rows[i+1] = rows[i+1], rows[i]
                    swapped += 1
                digest = sha256(''.join(s+'\n' for s in rows if s.startswith('XFENCE ')).encode())
                print(f'{file.name} requests={n} SHA256_XFENCE={digest.hexdigest()}')
                count += 1
                jobs += n
                waits += sum(len(s)-1 for _, _, _, s in trace)
    print(f'PASS ordered fences traces={count} requests={jobs} waits={waits} rejected_swaps={swapped} GPU=NOT_RUN')


if __name__ == '__main__':
    main(Path(sys.argv[1]))
