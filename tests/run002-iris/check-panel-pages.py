#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Replay object footprints only. No command data, binding, tickets or GPU submissions."""
from hashlib import sha256
from pathlib import Path
import contextlib
import io
import os
import re
import runpy
import subprocess as sp
import sys
import tempfile

here = Path(__file__).resolve().parent
src = here.parents[1]/'experiments/run002'
research = src/'research/tl18-iris'
sys.path.insert(0, str(research))
observer = runpy.run_path(str(research/'panel-report.py'))
data = (here/'panel47.txt').read_bytes()
if sha256(data).hexdigest() != 'f7e29208f51ae64d7221f49eaaaa14dbb0a3d3170f33a77f388d7a6e76f092a8':
    raise ValueError('expected Iris 47 panel-reopen.txt')
lines = data.decode().splitlines()
with contextlib.redirect_stdout(io.StringIO()):
    observer['review'](lines)
arena = (src/'kernel/NativeFrameArena.cpp').read_text()
counts, = re.findall(r'constexpr unsigned tables=(\d+),inputs=(\d+),outputs=(\d+);', arena)
records = []
for generation, (a, b) in enumerate(zip(observer['cuts'](lines, 'PANEL_OPEN '),
                                       observer['cuts'](lines, 'PANEL_CLOSE ')), 1):
    for seq, (job, size, objects) in enumerate(observer['segment'](lines[a:b]), 1):
        engine, ctx, count, *_ = job
        records.append(f'{generation} {seq} {ctx} {int(engine=="compute")} {size} {count}')
        for (handle, va, pages), write in objects.items():
            records.append(f'{handle} {va} {pages} {int(write)}')
with tempfile.TemporaryDirectory() as work:
    app = Path(work)/'panel'
    flags = ['-D'+k+'='+v for k, v in zip(('NT', 'NI', 'NO'), counts)]
    sp.run([os.environ.get('CXX', 'g++'), '-std=c++17', '-Wall', '-Wextra', '-Werror', '-O2',
            '-fsanitize=address,undefined', '-fno-sanitize-recover=all', '-fno-pie', '-no-pie',
            '-I'+str(src/'kernel'), '-I'+str(src), *flags, here/'panel-pages.cpp', '-o', app], check=True)
    sp.run([app], input='\n'.join(records)+'\n', text=True, check=True)
