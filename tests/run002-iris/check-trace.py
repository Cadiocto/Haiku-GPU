#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Check N150_IRIS_TRACE metadata. Does not assert execution or parse GPU commands."""
import argparse
from pathlib import Path


def require(ok, why):
    if not ok:
        raise ValueError(why)


def request(rows):
    op, name, *args = rows[0]
    require(op == 'N150_REQ' and name in ('render', 'compute'), 'wrong request')
    ctx, start, length, flags, count, nfences, rc = [int(x, 0) for x in args]
    require(rc == 0, f'{name} ctx={ctx} rejected rc={rc}')
    require(0 < ctx < 1 << 32 and not start and length > 0 and not length % 8, 'context or batch')
    require(flags in (0xc1800, 0xc1801) and 0 < count <= 256 and 0 < nfences <= 128,
            'unsupported submission')
    inputs, objects, fences, roles = {}, {}, {}, {}
    for kind, *args in rows[1:]:
        data = [int(x, 0) for x in args]
        require(data, 'empty record')
        h = data[0]
        require(0 < h < 1 << 32, 'invalid handle')
        if kind == 'N150_INPUT':
            _, size, va, written = data
            require(0 < size and 0 < va and not (size | va) % 4096 and va + size <= 1 << 39,
                    'outside private VM')
            require(written in (0, 1), 'invalid write bit')
            old_size, old_va, old_write = inputs.get(h, (size, va, 0))
            require((size, va) == (old_size, old_va), 'backing changed')
            inputs[h] = (size, va, written | old_write)
        elif kind == 'N150_BO':
            _, va, mask = data
            require(h not in objects and mask & ~0xc4 == 0x18, 'unexpected flags or duplicate')
            objects[h] = va, mask
        elif kind == 'N150_SYNC':
            _, mode = data
            require(h not in fences and mode in (1, 2), 'syncobj')
            fences[h] = mode
        else:
            require(kind in ('N150_SCRATCH', 'N150_FINE') and kind not in roles, 'unknown role')
            roles[kind] = data
    require(len(objects) == count and inputs.keys() == objects.keys() and
            len(fences) == nfences and 2 in fences.values(), 'list mismatch')
    require(set(roles) == {'N150_SCRATCH', 'N150_FINE'}, 'missing role')
    wa, scratch = roles['N150_SCRATCH']
    fine, counter, seq = roles['N150_FINE']
    require(wa != fine and 0 < seq < 1 << 32, 'fence identity')
    spans = []
    for h, (size, va, written) in inputs.items():
        address, mask = objects[h]
        require(va == address and bool(mask & 4) == bool(written or h == wa), 'wrong VA or WRITE')
        spans.append((va, va + size))
    spans.sort()
    require(all(a[1] <= b[0] for a, b in zip(spans, spans[1:])), 'overlapping BOs')
    total = sum(end - start for start, end in spans)
    require(total <= 128 << 20, 'aperture exceeded')
    batch = next(iter(objects))
    require(batch == next(iter(inputs)) and not objects[batch][1] & 4 and length <= inputs[batch][0],
            'invalid primary batch')
    for h, target in ((wa, scratch), (fine, counter)):
        require(h in objects and objects[h][1] & 4 and not target % 8 and
                0 <= target - inputs[h][1] <= inputs[h][0] - 8, 'invalid post-sync target')
    return name, ctx, count, nfences, total // 4096, wa, inputs[wa][:2], {h for h in fences if fences[h] == 2}


def check(lines):
    block, jobs = [], []
    for line in lines:
        if not line.startswith('N150_'):
            continue
        row = line.split()
        if row == ['N150_END']:
            require(block, 'unexpected end')
            jobs.append(request(block))
            block = []
        else:
            block.append(row)
    require(not block, 'truncated trace')
    pairs = 0
    for a, b in zip(jobs, jobs[1:]):
        if (a[0], b[0]) == ('render', 'compute'):
            require(a[5:7] == b[5:7] and a[7].isdisjoint(b[7]), 'changed scratch or stale signal')
            pairs += 1
    require(pairs, 'no render followed by compute')
    return jobs, pairs


def fixture(lines):
    # Break one property at a time in the actual staged trace.
    changes = [
        ('N150_REQ render', 'N150_REQ compute'),
        ('N150_BO 5 0x2000 0xdc', 'N150_BO 5 0x2000 0xd8'),
        ('N150_BO 4 0x4000 0xd8', 'N150_BO 4 0x4000 0xdc'),
        ('N150_INPUT 7 4096 0x1000', 'N150_INPUT 7 4096 0x8000000000'),
        ('N150_SCRATCH 5 0x2080', 'N150_SCRATCH 5 0x3000'),
        ('N150_FINE 3 0x3008 1', 'N150_FINE 3 0x3008 0'),
        ('N150_SYNC 3 2', 'N150_SYNC 2 2'),
        ('N150_SYNC 2 2', 'N150_SYNC 3 2'),
        ('N150_SYNC 2 1', 'N150_SYNC 2 7'),
        ('N150_REQ compute 2 0 64 0xc1801 5 2 0', 'N150_REQ compute 2 0 64 0xc1801 5 2 -1'),
    ]
    text = '\n'.join(lines)
    for before, after in changes:
        require(before in text, 'fixture drift '+before)
        try:
            check(text.replace(before, after, 1).splitlines())
        except ValueError:
            continue
        raise ValueError('accepted '+after)
    print('HOST_TRACE_MUTATIONS_REJECTED', len(changes))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--fixture', action='store_true')
    parser.add_argument('trace', type=Path)
    args = parser.parse_args()
    lines = args.trace.read_text().splitlines()
    jobs, pairs = check(lines)
    if args.fixture:
        fixture(lines)
    for name, ctx, count, sync, pages, *_ in jobs:
        print(f'{name} ctx={ctx} objects={count} sync={sync} pages={pages}')
    print(f'PASS metadata pairs={pairs} fixture={int(args.fixture)} GPU=NOT_VERIFIED')
