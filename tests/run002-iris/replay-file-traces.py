#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Replay exact CPU trace context/fence metadata through NativeRcsFile's host fixture.

This never copies a captured command stream into a driver. The file.cpp
provider uses inert mock objects, synthetic completion and no GPU. Success
means only that the file-level dependency chain can be reconstructed.
"""
from pathlib import Path
import copy
import subprocess as sp
import sys


def require(condition, reason):
    if not condition:
        raise ValueError(reason)


def parse(lines):
    result = []
    active = None
    for line in lines:
        if line.startswith('XREQ '):
            require(active is None, 'nested XREQ')
            words = line.split()
            require(len(words) == 7, 'XREQ width')
            context, start, size, flags, objects, count = map(lambda x: int(x, 0), words[1:])
            require(context in (1, 2) and start == 0 and 0 < size <= 4096 and size % 8 == 0
                    and flags in (0xc1800, 0xc1801) and 0 < objects <= 20 and count in (1, 4),
                    'XREQ dimensions')
            active = [context, size, flags, count, []]
        elif line.startswith('XFENCE '):
            require(active is not None, 'XFENCE without XREQ')
            words = line.split()
            require(len(words) == 3, 'XFENCE width')
            signal, flags = map(int, words[1:])
            require(0 < signal < 64 and flags in (1, 2), 'XFENCE dimensions')
            active[-1].append((signal, flags))
        elif line == 'XEND':
            require(active is not None and len(active[-1]) == active[3], 'XEND fence count')
            require([kind for _, kind in active[-1]] == [2] + [1]*(active[3]-1), 'signal/waits')
            require(len({signal for signal, _ in active[-1]}) == active[3], 'duplicate fence')
            result.append(active)
            active = None
    require(active is None and len(result) == 35, 'incomplete 35 request trace')
    # Reject a trace where the test would need to invent an earlier signal.
    signals = set()
    for i, row in enumerate(result, 1):
        signal = row[-1][0][0]
        require(signal not in signals and all(s in signals for s, _ in row[-1][1:]), 'unretired dependency')
        require(row[3] == (1 if i <= 4 else 4), 'fence count for phase')
        signals.add(signal)
    return result


def reject_malformed(lines):
    start = next(i for i, line in enumerate(lines) if line.startswith('XREQ '))
    fence = next(i for i, line in enumerate(lines) if line.startswith('XFENCE '))
    end = lines.index('XEND')
    corrupt = [
        lines[:end] + lines[end+1:],  # missing request terminator
        lines[:start] + [lines[start]] + lines[start:],  # nested request
        lines[:fence] + ['XFENCE 0 2'] + lines[fence+1:],  # invalid identifier
        lines[:fence] + [lines[fence]] + lines[fence:],  # extra duplicate fence
    ]
    for data in corrupt:
        try:
            parse(data)
        except ValueError:
            continue
        raise ValueError('malformed trace accepted')
    return len(corrupt)


def replay(executable, rows, refusal=0, action=None):
    data = ''.join(' '.join(map(str, row[:4] + [value for pair in row[4] for value in pair])) + '\n'
                   for row in rows)
    args = [str(executable), '--captured-file', str(refusal)]
    if action is not None:
        args.append(action)
    run = sp.run(args, input=data,
                 text=True, capture_output=True, check=False)
    expected = f'CAPTURED_FILE_METADATA=PASS requests={refusal-1 if refusal else 35} refusal={refusal} '
    require(run.returncode == 0 and run.stdout.startswith(expected)
            and run.stdout.endswith('MODEL_RETIREMENT=1 COMMAND_VALIDATION=NOT_RUN GPU=NOT_RUN\n')
            and not run.stderr, f'{run.args}: {run.returncode}: {run.stdout} {run.stderr}')


def main(root, executable):
    negative = malformed = 0
    for mode in ('uncompressed', 'cold-renew'):
        for scene in ('draw', 'texture'):
            for first in (1, 17):
                path = root/f'server16-{mode}-{scene}-{first}.txt'
                lines = path.read_text().splitlines()
                rows = parse(lines)
                malformed += reject_malformed(lines)
                replay(executable, rows)
                for seq in (5, 6, 35):
                    # All waits remain signaled in each mutation; their actual
                    # order/identity no longer attest the requested transition.
                    for action in ('switch-context', 'swap-waits', 'remove-wait', 'repeat-signal', 'reset', 'rebind'):
                        altered = copy.deepcopy(rows)
                        row = altered[seq-1]
                        if action == 'switch-context':
                            row[0] = 3-row[0]
                        elif action == 'swap-waits':
                            row[4][1], row[4][2] = row[4][2], row[4][1]
                        elif action == 'remove-wait':
                            row[4].pop()
                            row[3] -= 1
                        elif action == 'repeat-signal':
                            # Previously signaled ID not already in this wait list.
                            waits = {signal for signal, _ in row[4][1:]}
                            old = next(before[4][0][0] for before in altered[:seq-1]
                                       if before[4][0][0] not in waits)
                            row[4][0] = (old, 2)
                        replay(executable, altered, seq, action if action in ('reset', 'rebind') else None)
                        negative += 1
                print(f'FILE_TRACE {path.name} requests=35 seq5_reader_bytes={rows[4][1]} '
                      f'seq6_writer_bytes={rows[5][1]} METADATA_ONLY=1 GPU=NOT_RUN')
    print(f'CAPTURED_FILE_REPLAY=PASS traces=8 requests=280 refused={negative} malformed={malformed} '
          'MODEL_RETIREMENT=1 COMMAND_VALIDATION=NOT_RUN GPU=NOT_RUN')


if __name__ == '__main__':
    if len(sys.argv) != 3:
        raise SystemExit('usage: replay-file-traces.py IRIS_CAPTURE_DIRECTORY HOST_FILE_FIXTURE')
    main(Path(sys.argv[1]), Path(sys.argv[2]).resolve())
