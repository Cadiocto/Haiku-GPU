#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Validate a complete mixed desktop run before reporting Linux RAM timings."""
from pathlib import Path
import hashlib
import json
import os
import platform
import subprocess
import sys

W, H = 1920, 1200
FIELDS = ('angle lose frame repeat fallback changed painted accelerated deferred_rects '
          'upload_B download_B transfers blits controls committed_B reused guard_B cleared_B video_ns scroll_ns '
          'producer_wait_ns stock_ns draw_ns ioctl_ns rotate_ns').split()


def require(ok, message):
    if not ok:
        raise ValueError(message)


def parse(trace, reuse):
    runs = {(a, f): [] for a in (90, 270) for f in (0, 1)}
    for number, line in enumerate(trace.read_text().splitlines(), 1):
        nums = list(map(int, line.split()))
        require(len(nums) in (len(FIELDS),len(FIELDS)+1) and min(nums) >= 0, f'bad row {number}')
        row = dict(zip(FIELDS, nums))
        if len(nums) > len(FIELDS):
            row['draw_cpu_ns'] = nums[-1]
            # Wall and CPU clocks are sampled separately. Sub-microsecond
            # rounding differences need not imply negative waiting.
            row['draw_off_cpu_ns'] = max(0, row['draw_ns'] - nums[-1])
        key = (row['angle'], row['lose'])
        require(key in runs, f'bad orientation or mode at line {number}')
        rows = runs[key]
        i, fault = len(rows), key[1]
        failed = fault and i >= 8
        stopped = fault and i > 8
        same = i % 16 == 1
        keep = reuse and same
        require(i == row['frame'] and row['repeat'] == same and row['fallback'] == failed,
                f'bad phase {number}')
        require(0 <= row['changed'] <= row['painted'] <= W*H and
                0 <= row['accelerated'] <= row['painted'] and
                (row['changed'] == 0) == same, f'bad damage {number}')
        require(row['controls'] == (0 if stopped or keep else 1 + (i == 0)) and
                row['blits'] == (0 if stopped or keep else 16) and
                row['committed_B'] == row['download_B'] == 4*row['accelerated'] and
                (row['deferred_rects'] == 0) == (failed or keep), f'bad submission {number}')
        require(row['draw_ns'] >= row['ioctl_ns'] and
                (row['transfers'] == row['upload_B'] == 0 if stopped or keep else
                 row['upload_B'] > 0 and row['transfers'] > 0) and
                (row['accelerated'] == 0 if failed or keep else row['upload_B'] <= row['download_B']),
                f'bad payload {number}')
        require(row['reused'] == (rows[-1]['accelerated'] if keep else 0), f'bad keep {number}')
        sparse = reuse and not (keep or failed) and row['download_B'] <= W*H*4//3
        prior = (rows[-2] if rows and rows[-1]['reused'] else rows[-1]) if rows else None
        clean = sparse and prior and prior['cleared_B']
        size = row['upload_B'] + row['download_B']
        require(row['guard_B'] == (W*H*8-size if clean else 0) and
                row['cleared_B'] == (size if sparse else 0), f'bad scratch reuse {number}')
        if same:
            require(row['painted'] == rows[-1]['painted'], f'wrong repeat region {number}')
        row['kept'] = W*H-row['painted']
        row['same_in_damage'] = row['painted']-row['changed']
        row['cpu'] = row['painted']-row['accelerated']-row['reused']
        row['client_ns'] = row['draw_ns']-row['ioctl_ns']
        rows.append(row)
    n = len(runs[90, 0])
    require(16 <= n <= 4096 and n % 16 == 0, 'bad run length')
    for fault in (0, 1):
        a, b = runs[90, fault], runs[270, fault]
        require(len(a) == len(b) == (16 if fault else n), 'truncated trace')
        for left, right in zip(a, b):
            require(all(left[k] == right[k] for k in FIELDS[1:18]), 'rotation disagreement')
    return runs


def summary(rows):
    def total(field):
        return sum(r[field] for r in rows)

    def percentiles(field):
        data = sorted(r[field] for r in rows)
        return [round(data[(len(data)*p + 99)//100 - 1]/1000, 1) for p in (50, 95, 99)]

    return {
        'frames': len(rows),
        'pixels': {k: total(k) for k in ('kept', 'painted', 'same_in_damage', 'changed',
                                          'accelerated', 'reused', 'cpu')},
        'transport': {k: total(k) for k in ('controls', 'blits', 'transfers', 'upload_B',
                                             'download_B', 'committed_B', 'deferred_rects')},
        'scratch': {k: total(k) for k in ('guard_B', 'cleared_B')},
        'us_p50_p95_p99': {k[:-3]: percentiles(k) for k in rows[0] if k.endswith('_ns')},
    }


def report(trace, client):
    sha = lambda file: hashlib.sha256(file.read_bytes()).hexdigest()
    runs = parse(trace, sha(client) != '94bf376136d75b6919b4d0ff4baaafb3c2b1b9a7afa4d299875e0d336b7c1813')
    cpu = next((line.split(':', 1)[1].strip()
                for line in Path('/proc/cpuinfo').read_text().splitlines()
                if line.startswith('model name')), platform.machine())
    info = {
        'kind': 'Linux userspace, BLTs and scanout in RAM, synchronous emulated ioctl',
        'GPU': 'NOT_RUN', 'physical_wait_us': None, 'physical_fps': None,
        'renku': '1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d',
        'kernel': platform.release(), 'cpu': cpu,
        'compiler': subprocess.check_output([os.getenv('CXX', 'g++'), '--version'],
                                            text=True).splitlines()[0],
        'sanitizers': os.getenv('SANITIZE', ''), 'frame_client_sha256': sha(client),
        'trace_sha256': sha(trace),
    }
    for angle in (90, 270):
        rows = runs[angle, 0]
        fault = runs[angle, 1]
        info[str(angle)] = {
            'all': summary(rows),
            'active': summary([r for r in rows[1:] if not r['repeat']]),
            'repeat': summary([r for r in rows if r['repeat']]),
            'lost_download': summary(fault[8:9]), 'stopped': summary(fault[9:]),
        }
    return info


if __name__ == '__main__':
    print(json.dumps(report(*map(Path, sys.argv[1:])), indent=2))
