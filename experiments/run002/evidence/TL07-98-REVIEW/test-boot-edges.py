#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Negative parser fixtures on disassembled text. Never modify/load target code."""
import contextlib
import io
from pathlib import Path
import runpy
import sys
from unittest.mock import patch

edges = runpy.run_path(str(Path(__file__).with_name('boot-edges.py')))
elf = edges['Elf']
dis = elf.dis
root = Path(sys.argv[1])
display = elf(root/'intel_extreme_n150_candidate')
target = 'device_open'
rows = list(dis(display, target))
assert __debug__
with contextlib.redirect_stdout(io.StringIO()):
    edges['verify'](root)
    at = edges['check_display'](display)
bad = [
    ('entry',at['get']+19,'nop'),
    ('prefix',at['get']-5,'nop'),
    ('arg',at['enter']-1,'mov %r14,%rsi'),
    ('compare',at['denied']-2,'nop'),
    ('length',at['denied']-7,'cmp $0x2a,%rax'),
    ('tag',at['enter'],'nop'),
    ('refusal',at['denied'],'nop'),
    ('logger',at['log'],'nop'),
    ('callback',at['callback'],'call *0x20(%rax)'),
    ('return',at['puts'][0],'nop'),
    ('module',at['get'],'nop'),
]
for label, index, changed in bad:
    assert rows[index] != changed
    def mutate(self, name):
        copy = list(dis(self, name))
        if self.path.name == display.path.name and name == target:
            copy[index] = changed
        return copy
    with patch.object(elf, 'dis', mutate), contextlib.redirect_stdout(io.StringIO()):
        try:
            edges['check_display'](display)
        except ValueError as ex:
            refusal = str(ex)
        else:
            raise RuntimeError('false positive '+label)
    print('REJECTED disassembly fixture',label,refusal)
print(f'BOOT_EDGES_NEGATIVE={len(bad)}/{len(bad)}')
