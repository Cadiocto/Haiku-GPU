#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Decode the kernel-owned HEVC sequences independently, including low bits."""
from pathlib import Path
import re
import subprocess

source = (Path(__file__).resolve().parents[2] /
          'experiments/run002/hevc/NativeHevcProbe.h').read_text()

# First three pictures from a moving 32x80 red stripe over blue.
# x265, 128x80, ref=1, keyint=6, no B, weighted P, SAO, WPP or open GOP.
# QP=2 at 8 bits and QP=8 at 10 bits. Preserve the actual VPS/SPS/PPS.
headers = {
    8: bytes.fromhex(
        '0000000140010c01ffff01600000030090000003000003001eba024000000001'
        '42010101600000030090000003000003001ea010205165ba924c2f0168080000'
        '03000800000300f040000000014401c1718112000001'
    ),
    10: bytes.fromhex(
        '0000000140010c01ffff02200000030090000003000003001eba024000000001'
        '42010102200000030090000003000003001ea0102051365ba924c2f016808000'
        '0003008000000f04000000014401c1718112000001'
    ),
}
for bits, fmt in ((8, 'nv12'), (10, 'p010le')):
    stream = headers[bits]
    expected = bytearray()
    for i in range(3):
        part = re.findall(rf'sample{bits}_{i}\[\]=\{{(.*?)\}};', source, re.S)
        assert len(part) == 1
        raw = bytes(int(x, 16) for x in part[0].split(','))
        stream += (b'\x00\x00\x00\x01' if i else b'') + raw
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
                             '-f', 'hevc', '-i', 'pipe:0', '-pix_fmt', fmt,
                             '-f', 'rawvideo', 'pipe:1'], check=True, input=stream,
                            stdout=subprocess.PIPE).stdout
    assert actual == expected
    print(f'PASS HEVC IPP bits={bits} bytes={len(actual)} all pixels CPU only, VCS=NOT_RUN')
