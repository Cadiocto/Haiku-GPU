#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Cross-check both depth batches and the address walk against pinned Gen120 XML."""
from contextlib import redirect_stdout
from io import StringIO
from pathlib import Path
import runpy
import struct
import sys
import xml.etree.ElementTree as ET

import layout

here = Path(__file__).resolve().parent
refs = runpy.run_path(str(here/'triangle-reference.py'))
walk = runpy.run_path(str(here/'draw-objects.py'))
require = refs['require']
xml, capture = map(Path, sys.argv[1:])
rules = list(layout.schema(xml.resolve()))
depth = ET.parse(xml/'gen120.xml').find("instruction[@name='3DSTATE_DEPTH_BUFFER']")
fmt = depth.find("field[@name='Surface Format']")
d24 = int(fmt.find("value[@name='D24_UNORM_X8_UINT']").get('value'))
require(fmt.get('bits') == '26:24' and d24 == 3, 'wrong generation')


def field(words, name):
    item = depth.find(f"field[@name='{name}']")
    high, low = map(int, item.get('bits').split(':'))
    at = int(item.get('dword'))
    raw = words[at] if high < 32 else words[at] | words[at+1] << 32
    return (raw >> low) & ((2 << (high-low))-1)


for first in (1, 17):
    size, meta, data, _ = refs['inputs'](capture, first, 'depth')
    refs['check_depth'](data, meta)
    objects = [(va, flags, data.get((0, i), bytes(length)))
               for (batch, i), (_, length, va, flags, _) in meta.items() if not batch]
    stream = data[0,0]
    ops = [(at, name, struct.unpack_from(f'<{n}I', stream, at))
           for at, n, _, name, _ in layout.walk(stream[:size], rules)]
    active = []
    for at, name, words in ops:
        if name != '3DSTATE_DEPTH_BUFFER':
            continue
        base = field(words, 'Surface Base Address')
        if not base:
            require(field(words, 'Surface Type') == 7, 'non-null unbind')
            continue
        active.append(at)
        fields = ['Surface Type', 'Surface Format', 'Surface Pitch', 'Width', 'Height',
                  'Depth Write Enable', 'Control Surface Enable', 'Depth Buffer Compression Enable',
                  'Hierarchical Depth Buffer Enable', 'Tiled Resource Mode']
        require([field(words, key) for key in fields] == [1, d24, 511, 127, 127, 1, 0, 0, 0, 0]
                and base == objects[6][0]+65536, 'wrong depth target')
    require(active == [1168, 2828], 'clear and draw must bind the same depth image')
    with redirect_stdout(StringIO()) as log:
        _, missing, draws = walk['pointers'](objects, ops)
    lines = log.getvalue().splitlines()
    require(not missing and draws == 4 and lines.count('DEPTH 3 128 128 512 0x7effd50000') == 2,
            'graphics pointer walk disagrees with XML')
    for stage, delta in [('VS', 0), ('PS', 64)]:
        row = f'INDIRECT {stage}_constant_3 {hex(objects[2][0]+delta)} 32 object 2 offset {delta} ro '
        require(sum(line.startswith(row) for line in lines) == 1, 'constant buffer indirection')
    # Deliberately perturb the private bytearray, never any published capture.
    for obj, offset in [(0, 1175), (0, 1176), (0, 1184), (0, 2776), (0, 2834),
                        (0, 2836), (0, 3676), (4, 288), (4, 352)]:
        contents = data[0,obj]
        contents[offset] ^= 1
        try:
            refs['check_depth'](data, meta)
        except ValueError:
            pass
        else:
            raise ValueError(f'accepted mutation at BO {obj} offset {offset}')
        finally:
            contents[offset] ^= 1
print('IRIS_D24_XML=PASS seeds=1,17 bindings=4 mutations=18 GPU=NOT_RUN')
