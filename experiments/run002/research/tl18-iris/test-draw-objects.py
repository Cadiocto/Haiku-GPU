#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Use tiny synthetic BOs to check Gen120 pointer arithmetic. CPU only."""
from contextlib import redirect_stdout
from io import StringIO
from pathlib import Path
import runpy
import struct

code = runpy.run_path(str(Path(__file__).with_name('draw-objects.py')))
check = code['post_sync']
job = (None, None, None, None, None, 3, (4096, 0x1000))
fine = 0x2000, 7
writes = [(40, 1, 0x1080, 0x104404, 0, 0), (68, 1, 0x2000, 0x10007021, 7, 0)]
check(job, fine, writes, writes)

for i, j in [(0, 1), (0, 2), (0, 4), (0, 5), (1, 1), (1, 2), (1, 4), (1, 5)]:
    edited = list(writes)
    row = list(edited[i])
    row[j] ^= 1
    edited[i] = tuple(row)
    for seen in [writes, edited]:
        try:
            check(job, fine, edited, seen)
        except ValueError:
            continue
        raise ValueError('accepted post-sync drift')

table, surface = bytearray(4096), bytearray(4096)
struct.pack_into('<I', table, 0x20 << 3, 0x80)
struct.pack_into('<Q', surface, 0x80+8*4, 0x5fff)
objects = [(0x1000, 0, table), (0x100000000, 0, surface),
           (0x3000, 0, bytes(4096)), (0x5000, 4, bytes(4096))]
ops = [(0, 'STATE_BASE_ADDRESS', [0, 0, 0, 0, 1, 1, 1, 2, 0, 0, 1, 0]),
       (88, '3DSTATE_BINDING_TABLE_POOL_ALLOC', [0, 0x1800, 0, 4096]),
       (104, '3DSTATE_BINDING_TABLE_POINTERS_PS', [0, 0x20]),
       (112, '3DSTATE_PS', [0, 0x3fc0, 0, 1 << 18]+[0]*8),
       (160, '3DPRIMITIVE', [0, 0, 3, 0, 1, 0, 0])]
with redirect_stdout(StringIO()):
    pointers = code['pointers']
    assert pointers(objects, ops) == (4, 0, 1)
    struct.pack_into('<Q', surface, 0x80+8*4, 0x6000)
    assert pointers(objects, ops) == (3, 1, 1)
    assert pointers(objects[1:], ops) == (1, 1, 1)
    assert pointers(objects[:1], ops) == (1, 2, 1)
print('GEN12_DRAW_POINTERS=PASS post_sync_refusals=16 indirect_gaps=3 GPU=NOT_RUN')
