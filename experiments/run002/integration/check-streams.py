#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Summarize synthetic VA driver receipts, separately from native ELF and VCS."""
from pathlib import Path
import re
import sys


def parse(text):
    expected = {(c, p) for c in ('h264', 'hevc', 'vp9', 'av1') for p in ('NV12', 'P010')
                if (c, p) != ('h264', 'P010')}
    results = []
    for line in text.splitlines():
        if not line.startswith('PASS synthetic VA '):
            continue
        row = re.fullmatch(
            r'PASS synthetic VA (\w+) (\w+) VLD=16 slice_bytes=([1-9]\d*) reorder_edges=(\d+) '
            r'displayed=15 injected_late=1 surfaces=(\d+)/(\d+) reuse=(\d+) '
            r'worker_us_p50=(\d+) p95=(\d+) direct=(\d+) host_cpu_us=(\d+)', line)
        if not row:
            raise ValueError('incomplete stream receipt')
        key = row.group(1, 2)
        if key not in expected:
            raise ValueError('unexpected or repeated stream')
        expected.remove(key)
        edges, freed, alloc, reuse, median, high, direct, cpu = map(int, row.groups()[3:])
        if (freed != alloc or alloc <= 1 or high < median or direct > 16 or reuse > 16
                or (key[0] in ('h264', 'hevc') and not edges)):
            raise ValueError(f'contradictory counters for {key}')
        results.append((alloc, reuse, cpu))
    if expected:
        raise ValueError(f'missing streams {sorted(expected)}')
    return tuple(map(sum, zip(*results)))


def paired(text):
    # Compare deterministic stream and ownership counters, excluding timing.
    original = 'PASS synthetic VA '
    model = 'PASS renku_iHD mock_ioctl '
    receipts = [line.replace(model, original, 1)
                for line in text.splitlines() if line.startswith(model)]
    values = parse('\n'.join(receipts))
    def stable(line):
        return line.split(' worker_us_p50=', 1)[0], line.split(' direct=')[1].split()[0]
    baseline = [line for line in text.splitlines() if line.startswith(original)]
    if sorted(map(stable, baseline)) != sorted(map(stable, receipts)):
        raise ValueError('transport receipts diverge')
    return values


def conversion(text):
    expected = {(c, b) for c in ('h264', 'hevc', 'vp9', 'av1') for b in ('8', '10')
                if (c, b) != ('h264', '10')}
    for line in text.splitlines():
        if line.startswith('PASS AVCodecDecoder CPU '):
            row = re.fullmatch(r'PASS AVCodecDecoder CPU (\w+) (\d+) decoded=16 layouts=2 '
                               r'RGB32=96 scaler=0 GPU=UNTESTED', line)
            if not row or row.group(1, 2) not in expected:
                raise ValueError('invalid or duplicate decoder conversion receipt')
            expected.remove(row.group(1, 2))
    if expected:
        raise ValueError(f'missing decoder conversions {sorted(expected)}')


if __name__ == '__main__':
    allocated, reused, cpu = parse(Path(sys.argv[1]).read_text(errors='replace'))
    print('HOST_SYNTHETIC_VA=PASS streams=7 dispatch=112 displayed_in_memory=105 injected_late=7',
          f'returned={allocated}/{allocated} reuse={reused} cpu_us={cpu}',
          'PHYSICAL_DISPLAY=UNTESTED VCS=UNTESTED')
    if '--require-transport' in sys.argv[2:]:
        allocated, reused, cpu = paired(Path(sys.argv[1]).read_text(errors='replace'))
        print('HOST_VLD_MOCK_IOCTL=PASS streams=7 dispatch=112',
              f'returned={allocated}/{allocated} reuse={reused} cpu_us={cpu}',
              'YUV=MODEL VCS=NOT_RUN')
    if '--require-conversion' in sys.argv[2:]:
        conversion(Path(sys.argv[1]).read_text(errors='replace'))
        print('HOST_MEDIAKIT_DECODER_METHODS=PASS streams=7 cpu_frames=112 layouts=2',
              'rgb32_checks=672 scaler=PROBE VCS=NOT_RUN')
