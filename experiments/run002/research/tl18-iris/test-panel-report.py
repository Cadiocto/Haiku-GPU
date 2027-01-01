#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Tests of accounting only. Never export these synthetic rows as evidence."""
import contextlib
import io
from pathlib import Path
import runpy
import sys

reader = runpy.run_path(str(Path(__file__).with_name('panel-report.py')))


def review(rows):
    with contextlib.redirect_stdout(io.StringIO()):
        reader['review'](rows)


def model(root):
    rows = []
    for first in (1, 17):
        lines = (root/f'server16-storage-renew-texture-{first}.txt').read_text().splitlines()
        end = next(i for i,s in enumerate(lines) if s.startswith('SERVER_SOURCE '))
        rows.append(f'PANEL_OPEN first={first} GPU=NOT_RUN')
        rows.extend(lines[:end])
        rows.append(f'PANEL_BEGIN first={first} GPU=NOT_RUN')
        begin = next(i for i,s in enumerate(lines) if s.startswith(f'SERVER_ENQUEUED seq={first+14} '))
        block = '\n'.join(lines[begin+1:end-1])
        # Synthetic dimensions solely to exercise the metadata reader.
        for job, (size, base) in zip(reader['segment'](block.splitlines()), [
                (9216000, '0x400000000'), (9216000, '0x500000000')]):
            output, = [k for k, write in job[2].items() if write and k[2] == 16]
            handle, va, pages = output
            old = f'{handle} {pages*4096} {hex(va)} '
            block = block.replace(old, f'{handle} {size} {base} ').replace(
                f'N150_BO {handle} {hex(va)} ', f'N150_BO {handle} {base} ')
        for bits in (8, 10):
            rows.extend(block.splitlines())
            rows.append(f'PANEL_ENQUEUED first={first} bits={bits} width=1200 height=1920 GPU=NOT_RUN')
        rows.append(f'PANEL_CLOSE first={first} GPU=NOT_RUN')
    rows.append('PANEL_QUEUE opens=2 waits=server pixels=UNMEASURED GPU=NOT_RUN')
    return rows


if __name__ == '__main__':
    rows = model(Path(sys.argv[1]))
    review(rows)
    changed = 0
    for tag in ('PANEL_OPEN ', 'PANEL_BEGIN ', 'PANEL_ENQUEUED ', 'PANEL_CLOSE ', 'PANEL_QUEUE ',
                'XBO ', 'N150_INPUT ', 'XCONTEXT ', 'XREQ ', 'XFENCE ', 'N150_BO ', 'N150_END',
                'SERVER_ENQUEUED '):
        for index in {reader['cuts'](rows, tag)[i] for i in (0,-1)}:
            try:
                review(rows[:index]+rows[index+1:])
            except ValueError:
                changed += 1
            else:
                raise ValueError('accepted missing '+tag)
    print(f'PANEL_READER_MODEL=PASS dropped={changed} synthetic=1 GPU=NOT_RUN')
