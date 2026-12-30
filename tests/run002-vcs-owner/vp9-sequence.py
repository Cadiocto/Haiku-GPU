#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Decode all fixed VP9 source frames without using the driver's parser."""
from pathlib import Path
import re
import struct
import subprocess

source = (Path(__file__).resolve().parents[2] /
          'experiments/run002/media/NativeVp9Probe.h').read_text()

# libvpx-vp9 lossless, realtime speed 6, lag=0, alt-ref=0, 1 thread.
# The stripe moves by 32 pixels per frame across the 128x80 coded image.
for bits, fmt in ((8, 'nv12'), (10, 'p010le')):
    stream = struct.pack('<4sHH4sHHIIII', b'DKIF', 0, 32, b'VP90', 128, 80, 30, 1, 3, 0)
    expected = bytearray()
    for i in range(3):
        part = re.findall(rf'sample{bits}_{i}\[\]=\{{(.*?)\}};', source, re.S)
        assert len(part) == 1
        raw = bytes(int(x, 16) for x in part[0].split(','))
        stream += struct.pack('<IQ', len(raw), i) + raw
        for row in range(120):
            for x in range(128):
                red = x // 32 == i
                sample = 81 if red else 41
                if row >= 80:
                    sample = ((90, 240) if red else (240, 110))[x % 2]
                if bits == 10:
                    expected.append(0)
                expected.append(sample)
    actual = subprocess.run(['ffmpeg', '-xerror', '-loglevel', 'error',
                             '-threads', '1', '-filter_threads', '1',
                             '-f', 'ivf', '-i', 'pipe:0', '-pix_fmt', fmt,
                             '-f', 'rawvideo', 'pipe:1'], check=True, input=stream,
                            stdout=subprocess.PIPE).stdout
    assert actual == expected
    print(f'PASS VP9 key+inter+inter bits={bits} bytes={len(actual)} all pixels CPU only, VCS=NOT_RUN')
