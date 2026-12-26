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
verify = edges['verify']
root = Path(sys.argv[1])
with contextlib.redirect_stdout(io.StringIO()):
    verify(root)
for key, old, new in [
    ('entry', 'je 6629 <', 'je 6630 <'),
    ('prefix', 'mov -0xe8(%rbp),%r15', 'mov -0xe0(%rbp),%r15'),
    ('arg', 'mov %r15,%rdi', 'mov %r14,%rdi'),
    ('callback', 'call *0x18(%rax)', 'call *0x20(%rax)'),
    ('return', '<put_module@plt>', '<other@plt>'),
]:
    def changed(self, name):
        rows = list(dis(self, name))
        if self.path.name == 'intel_extreme_n150_candidate' and name == 'device_open':
            addr = dict(entry=0x63fa, prefix=0x6629, arg=0x6630,
                        callback=0x6658, **{'return': 0x66a3})[key]
            i = self.pcs[name].index(addr)
            if old not in rows[i]:
                raise RuntimeError((key, rows[i]))
            rows[i] = rows[i].replace(old, new)
        return rows
    with patch.object(elf, 'dis', changed), contextlib.redirect_stdout(io.StringIO()):
        try:
            verify(root)
        except ValueError as ex:
            if str(ex) != 'device_open: boot exercise edge missing':
                raise
        else:
            raise RuntimeError('false positive '+key)
    print('REJECTED disassembly fixture', key)
print('BOOT_EDGES_NEGATIVE=5/5')
