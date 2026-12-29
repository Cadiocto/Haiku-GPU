# SPDX-License-Identifier: MIT
"""Compare the five fixed no-op submissions. No raw objects in artifacts."""
from pathlib import Path
import struct
import sys


def require(condition, message):
    if not condition:
        raise ValueError(message)


def changes(before, after):
    if before == after:
        return
    start = None
    for i, (a, b) in enumerate(zip(before, after)):
        if a != b and start is None:
            start = i
        if a == b and start is not None:
            yield start, i
            start = None
    if start is not None:
        yield start, len(after)


def report(folder, trace):
    rows = trace.read_text().splitlines()
    meta = [r for r in rows if r.startswith(('XREQ ', 'XFENCE ', 'XBO '))]
    fixture = Path(__file__).resolve().parents[4]/'tests/run002-iris/repeat-layout.txt'
    require(meta == fixture.read_text().splitlines(), 'repeat metadata differs from CPU run 16')
    reference = (folder.parent/'reference').read_bytes()
    require(len(reference) == 65536, 'independent program length')
    require(len(list(folder.iterdir())) == 40, 'expected 40 object snapshots')
    previous, handles = {}, {}
    job, total, fences = -1, 0, 0
    for row in rows:
        kind = row.split(' ', 1)[0]
        if kind == 'XREQ':
            job += 1
            handles = {}
        elif kind == 'XBO':
            index, handle, size, va, flags, *_ = (int(x, 0) for x in row.split()[1:])
            path = folder / f'{job}{index}'
            require(not path.is_symlink() and path.is_file(), 'missing repeat object')
            data = path.read_bytes()
            require(len(data) == size and handle not in handles, 'invalid repeat object')
            if handle in previous:
                address, before = previous[handle]
                require((va, size) == (address, len(before)), 'object moved')
                spans = list(changes(before, data))
                print('DELTA', job, handle, 'changed', sum(b-a for a, b in spans),
                      'ranges', len(spans), *(f'{a}:{b}' for a, b in spans[:64]))
            if va == 0xfffef000:
                require(data == reference, 'program differs from independent control')
            if va == 0x7effe00000:
                require(not any(data), 'AUX changed')
            if va == 0x27fff0000:
                for offset in range(64, 321, 64):
                    print('DYNAMIC', job, hex(offset), *(hex(x) for x in struct.unpack_from('<16I', data, offset)))
            previous[handle] = handles[handle] = (va, data)
            total += 1
        elif kind == 'N150_FINE':
            handle, address, seq = (int(x, 0) for x in row.split()[1:])
            base, data = handles[handle]
            require(job == fences and address == base and seq == max(1, job), 'fine sequence')
            initial, = struct.unpack_from('<Q', data)
            print('FINE_INPUT', job, handle, hex(address), 'initial', initial, 'sequence', seq)
            require(initial == 0, 'unexpected completion on no-op')
            fences += 1
    require((total, fences, job) == (40, 5, 4), 'incomplete repeat trace')
    print('IRIS_REPEAT_INPUTS=PASS objects=40 submissions=5 GPU=NOT_RUN')


if __name__ == '__main__':
    report(*map(Path, sys.argv[1:]))
