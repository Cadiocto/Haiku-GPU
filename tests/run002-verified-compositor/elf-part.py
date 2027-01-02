#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Verify the exact direct same-method split and its refusal boundaries."""
from pathlib import Path
import runpy

root = Path(__file__).resolve().parents[2]
resolve = runpy.run_path(str(root/'experiments/run002/app_server/verify-elf-part.py'))['own_part']
name = 'AccelerantHWInterface::_StopRamPanel'
target = '<'+name+'() [clone .part.0]>'
edge = '  1000:\tjmp    2000 '+target
body = '\n  2000:\tcall   3000 <__ioctl@plt>\n  2005:\tcall   4000 <AccelerantHWInterface::_ResumeRamPanel(n150_panel::State const&, bool)>\n'
listing = '0000000000002000 '+target+':'+body+'\n'
assert resolve(listing, edge, name).strip() == body.strip()
for l, e in ((listing, ''), (listing, edge+'\n'+edge),
             (listing, edge.replace('jmp', 'lea')),
             (listing, edge.replace('2000', '2001')),
             (listing, edge.replace('.part.0', '.part.1')),
             (listing, edge.replace('_StopRamPanel', '_StartRamPanel')),
             (listing, edge[:-1]+'+0x1>'),
             (listing+listing, edge),
             (listing.replace('2000 '+target, '2001 '+target), edge)):
    try:
        resolve(l,e,name)
    except ValueError:
        continue
    raise AssertionError('accepted invalid clone edge')
print('HOST_RAM_ELF_PART=PASS direct=1 refused=9 GPU=NOT_RUN')
