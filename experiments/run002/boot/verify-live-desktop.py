#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Inspect extracted app_server. Never load a target executable on the host."""
from pathlib import Path
import hashlib
import runpy
import subprocess
import sys

checks = runpy.run_path(str(Path(__file__).resolve().parents[1]/'integration/verify.py'))
require = checks['require']
server = Path(sys.argv[1])
data = server.read_bytes()
require(data[:6] == b'\x7fELF\x02\x01' and data[18:20] == b'>\0', 'app_server ABI')
for marker in (b'/dev/misc/n150_render', b'app_server TL16 batches=120', b'app_server TL16 queue_total'):
    require(marker in data, 'missing '+marker.decode())
listing = subprocess.check_output(['objdump', '-dC', server], text=True, errors='replace')
checks['desktop_producer'](listing)
checks['desktop_routes'](listing)
marker = '<AccelerantHWInterface::_CopyBackToFront(BRegion&)>:'
require(listing.count(marker) == 1, 'desktop consumer')
body = listing.split(marker)[1].split('\n\n', 1)[0]
require(any('call' in line and '<n150_render::DesktopQueue::presentCompleted(' in line
            for line in body.splitlines()) and '<HWInterface::_CopyBackToFront(' in body,
        'desktop presentation or fallback missing')
print('APP_SERVER_SHA256='+hashlib.sha256(data).hexdigest())
print('DESKTOP_STATIC=batch,draw,copy,fill,presentCompleted,CPU_fallback')
print('DESKTOP_GPU=NOT_RUN')
