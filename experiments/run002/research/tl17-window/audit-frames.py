#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Validate the seven-clip TL17 frame ledger independently of the GL producer."""
import argparse
import csv
import io
from pathlib import Path

columns = 'clip frame pts_us angle window yuv_us prepare_us scalar_us model_blt_us rotate_us upload_bytes download_bytes'.split()
labels = 'av1-8 av1-10 h264-8 hevc-8 hevc-10 vp9-8 vp9-10'.split()


def check(rows):
    if len(rows) != 225 or rows[0] != columns:
        raise ValueError('header or count')
    total_up = total_down = 0
    for index, row in enumerate(rows[1:]):
        if len(row) != len(columns) or any(not x.isascii() or not x.isdecimal() for x in row[1:]):
            raise ValueError('field format')
        clip, frame = divmod(index // 2, 16)
        pts = ((frame + 2 * (frame >= 8)) * 1000 + 15) // 30 * 1000
        if row[:5] != [labels[clip], str(frame), str(pts), ('90','270')[index % 2], str(1-frame%2)]:
            raise ValueError('clip, PTS, window or orientation at row '+str(index+2))
        if index % 2:
            if row[4:9]+row[10:] != previous[4:9]+previous[10:]:
                raise ValueError('inconsistent shared work')
        else:
            previous = row
            up, down = map(int, row[10:])
            if (up,down) != (16384 if index == 0 else 8192, 16384):
                raise ValueError('unexpected transfer size')
            total_up += up
            total_down += down
    return total_up, total_down


def audit(data, controls=False):
    rows = list(csv.reader(io.StringIO(data)))
    up, down = check(rows)
    print(f'PASS software ledger: 7 x 16 x 2, upload={up} download={down}, transfers counted once per source frame')
    if not controls:
        return
    cases = [rows[:-1], rows+[rows[-1]]]
    for i, j, x in [(1,0,'h264-8'),(2,3,'90'),(17,2,'267000'),(2,4,'0'),(1,10,'8192'),
                    (1,9,'-1'),(20,5,str(int(rows[20][5])+1)),(224,11,'0')]:
        copy = [row[:] for row in rows]
        copy[i][j] = x
        cases.append(copy)
    for i, case in enumerate(cases):
        try:
            check(case)
        except ValueError:
            continue
        raise RuntimeError(f'negative control {i} accepted')
    print(f'PASS rejected {len(cases)} inconsistent frame ledgers')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('csv', type=Path)
    parser.add_argument('--controls', action='store_true')
    args = parser.parse_args()
    audit(args.csv.read_text(encoding='utf-8'), args.controls)
