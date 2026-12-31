#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Replay the extra storage-renew series using #149's unchanged C++ mock and file predicates.
Only select the new filenames and adjust totals printed by the Python test harness.
"""
from pathlib import Path
import subprocess as sp
import sys
import tempfile

repo, traces = [Path(p).resolve() for p in sys.argv[1:]]
with tempfile.TemporaryDirectory() as work:
    src = repo/'tests/run002-iris'
    text = (src/'replay-file-traces.py').read_text()
    for before, after in [("('uncompressed', 'cold-renew')","('storage-renew',)"),
                          ('traces=8 requests=280','traces=4 requests=140')]:
        if text.count(before)!=1:
            raise SystemExit('unexpected replay source')
        text = text.replace(before,after)
    base = Path(work)
    program = base/'replay.py'
    program.write_text(text)
    binary = base/'file'
    sp.run(['g++','-std=c++17','-Wall','-Wextra','-Werror','-O2','-fsanitize=undefined',
            '-fno-sanitize-recover=all','-fno-omit-frame-pointer','-no-pie',
            '-Iexperiments/run002/kernel','-Iexperiments/run002','-Iexperiments/run002/rcs',
            '-Itests/run002-buffer-lab','-Itests/run002-mock',src/'file.cpp','-o',binary],
           cwd=repo,check=True)
    sp.run([sys.executable,'-B',program,traces,binary],check=True)
