#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Compile the immutable TL16 desktop scene a second time with render-v1 enabled."""
import hashlib
from pathlib import Path
import subprocess
import sys

repo = Path(__file__).resolve().parents[2]
work = Path(sys.argv[1]).resolve()
source = repo / 'experiments/run002/evidence/TL16-M2-START/sequence/sequence.cpp'
if hashlib.sha256(source.read_bytes()).hexdigest() != 'cfc250b2e3056e46a9f30055eea2029914e77ac61905ea797d133c3b647c8068':
    raise SystemExit('TL16 owner scene changed, review before replay')

# Retain the original oracle, ticket, clipping, cancellation and pixel checks.
# Change only the execution mode, its counters and the test entry point.
scene = source.read_text()
changes = (
    ('int main() {', 'static void deviceSequence() {'),
    ('    Sequence s;', '    Sequence s;\n    assert(s.q.open() && s.q.active());'),
    ('done.work.cpuPixels==pixels && !done.work.verifiedPixels && !done.work.verifiedTiles',
     'done.work.verifiedPixels==pixels && !done.work.cpuPixels && !done.work.cpuTiles'),
    ('s.q.counts().cpuPixels==s.written && !s.q.counts().verifiedPixels',
     's.q.counts().verifiedPixels==s.written && !s.q.counts().cpuPixels && s.q.counts().verifiedTiles'),
    ('!s.q.active() && s.q.close()', 's.q.active() && s.q.close()'),
    ('PASS host CPU only:', 'PASS render-v1 model:'),
    ('verifiedGPU=0', 'physicalGPU=0'),
)
for old, new in changes:
    if scene.count(old) != 1:
        raise SystemExit('missing or ambiguous TL16 sequence expression: ' + old)
    scene = scene.replace(old, new)
(work / 'sequence.inc').write_text(scene)
subprocess.run([sys.executable, '-B', repo / 'tests/run002_app_server_adapter.py',
                '--emit-drawing', work / 'drawing.inc'], check=True)
