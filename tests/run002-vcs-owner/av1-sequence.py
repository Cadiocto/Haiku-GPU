#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Decode all fixed AV1 source frames without using the driver's parser."""
from pathlib import Path
import re
import struct
import subprocess

source = (Path(__file__).resolve().parents[2] /
          'experiments/run002/media/NativeVp9Probe.h').read_text()

# libaom-av1 128x80, one tile, no lag, no alternate references, QP=0.
# FFmpeg VA hands off the tile alone. Keep the corresponding OBU prefixes
# for independent decoding. Rebuild each IVF frame from the actual header.
prefix = {
    8: ('12000a0a0000000337f9e6d7cc02322c1000800000',
        '1200321a3003808000004680004000', '120032143004c10002004680004000'),
    10: ('12000a0a0000000337f9e6d7ce02322f1000800000',
         '120032343003808000004680004000', '1200328b013004c10002007a000100'),
}
for bits, fmt in ((8, 'nv12'), (10, 'p010le')):
    stream = struct.pack('<4sHH4sHHIIII', b'DKIF', 0, 32, b'AV01', 128, 80, 30, 1, 3, 0)
    expected = bytearray()
    for i in range(3):
        part = re.findall(rf'av1_{bits}_{i}\[\]=\{{(.*?)\}};', source, re.S)
        assert len(part) == 1
        raw = bytes.fromhex(prefix[bits][i]) + bytes(int(x, 16) for x in part[0].split(','))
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
    print(f'PASS AV1 key+inter+inter bits={bits} bytes={len(actual)} all pixels CPU only, VCS=NOT_RUN')
