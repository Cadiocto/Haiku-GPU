# SPDX-License-Identifier: MIT
"""Discriminate the two Gen12 3DPRIMITIVE encodings in a CPU trace."""
from itertools import combinations
from pathlib import Path
import struct
import sys
import layout

rules = list(layout.schema(Path(sys.argv[1]).resolve()))
for a, b in combinations(rules, 2):
    if not (a[1] ^ b[1]) & a[0] & b[0]:
        raise ValueError(('overlapping XML declarations', a[-1], b[-1]))


def decode(dw0, count):
    words = [dw0] + [0]*(count-1) + [0x05000000] + [0]*(1-count % 2)
    result = list(layout.walk(struct.pack(f'<{len(words)}I', *words), rules))
    if len(result) != 2 or result[-1][3] != 'MI_BATCH_BUFFER_END':
        raise ValueError('unexpected primitive boundary')
    return result[0][3]


for bit, count, suffix in ((0, 7, ''), (0x800, 10, '_EXTENDED')):
    for extra in (0, 0x700):
        value = 0x7b000000 | bit | extra
        if decode(value | (count-2), count) != '3DPRIMITIVE'+suffix:
            raise ValueError('wrong primitive declaration')
        for bad in (count-1, count+1, 17-count):
            try:
                decode(value | (bad-2), bad)
            except ValueError:
                continue
            raise ValueError(('invalid primitive length accepted', bit, bad))
print(f'GEN12_PRIMITIVE=PASS unique={len(rules)} legal=4 rejected=12')
