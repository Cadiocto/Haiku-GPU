#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Model two VD0 turns in one desktop epoch. No hardware verdict."""
from io import BytesIO
from pathlib import Path
import runpy
import zipfile

api = runpy.run_path(str(Path(__file__).with_name('check-vd0-observation.py')))
observe, pair = api['observe'], api['observe_pair']


def turn(first, last, before, after):
    return [
        f'N150_BCS_VD0_RING gen=73 phase=0 mi=00000300 gfx=00000008 el={before:08x} '
        f'ctl=00000000 serial={first} id={first}',
        *(f'N150_BCS_VD0_CACHE gen=73 phase={i//2} sample={i%2} mocs3=00000005 l3=00100030 '
          'pat=00000003/00000001/00000002/00000000 index=3 aux=00000000 pair_ok=1'
          for i in range(4)),
        f'N150_BCS_VD0_RING gen=73 phase=1 mi=00000300 gfx=00000008 el={after:08x} '
        f'ctl=00000000 serial={last} id={last}',
        f'N150_BCS_VD0_BACK gen=73 proof=1 serial={last} id={last}',
    ]


bind = 'N150_BOARD_BIND gen=73 client=1 seq=100 iris=1 profiles=1536'
probe = turn(0, 3, 1, 0x8001)
avc = turn(3, 11, 0x8001, 1)
rows = probe + [bind] + avc
a, b = pair(iter(rows))
assert a == observe(probe) and a['serial'] == a['csb_id'] == 3
assert b['serial'] == b['csb_id'] == 11 and b['el_before'] == a['el_after'] == 0x8001
assert b['samples'] == a['samples'] == 4 and b['epoch'] == a['epoch'] == 73
assert observe(turn(0, 8, 1, 1))['serial'] == 8
assert pair([s for row in rows for s in ('unrelated kernel record', row)]) == (a, b)
for client, seq in [(7, 2), (2**32-1, 2**64-1)]:
    board = f'N150_BOARD_BIND gen=73 client={client} seq={seq} iris=0 profiles=1536'
    assert pair(probe + [board] + avc) == (a, b)
assert pair(turn(0, 3, 1, 1) + [bind] + turn(3, 11, 1, 1))[1]['el_before'] == 1
archive = BytesIO()
with zipfile.ZipFile(archive, 'w') as bundle:
    bundle.writestr('kernel.log', '\n'.join(rows) + '\n')
assert api['read'](archive, pair=True) == (a, b)

count = 0


def refused(lines, check=pair):
    global count
    try:
        check(lines)
    except ValueError:
        count += 1
        return
    raise AssertionError(lines)


for last in (2046,2047,4092,4093,0xfffffffe):
    tag = (last-1) % 2046+1
    def receipt(ident):
        return [s.replace(f'id={last}', f'id={ident}') for s in turn(0, last, 1, 1)]
    assert observe(receipt(tag))['csb_id'] == tag
    refused(receipt(tag % 2046+1), observe)
for last in (0xffffffff, 2**32, 2**64-1):
    refused(receipt((last-1) % 2046+1), observe)
refused(rows, observe)
refused(avc, observe)
refused(archive, api['read'])
for lines in ([], probe, avc, rows * 2, rows + avc, probe + [bind] + probe, avc + [bind] + probe,
              rows + ['N150_BCS_VD0_UNAVAILABLE'], [bind] + rows, rows + [bind],
              probe + [bind] + [s.replace('gen=73', 'gen=74') for s in avc],
              probe + [bind] + turn(0, 11, 1, 1), probe + [bind] + turn(3, 11, 1, 1)):
    refused(lines)
for wrong in (1, 2, 4, 8, 10, 12, 2046):
    # Reject even mutually consistent receipts for a different workload.
    refused(turn(0, wrong, 1, 1) + [bind] + turn(wrong, wrong+8, 1, 1))
    refused(probe + [bind] + turn(3, wrong, 0x8001, 1))
for i, line in enumerate(rows):
    refused(rows[:i] + rows[i+1:])
    refused(rows[:i] + [line] + rows[i:])
    if i:
        refused(rows[:i-1] + [line, rows[i-1]] + rows[i+1:])
    for old, new in (('N150_', 'user: N150_'), ('gen=73', 'gen=74'),
                     ('client=1', 'client=0'), ('client=1', 'client=01'),
                     ('client=1', f'client={2**32}'), ('seq=100', f'seq={2**64}'),
                     ('seq=100', 'seq=0'), ('seq=100', 'seq=1'), ('iris=1', 'iris=2'),
                     ('profiles=1536', 'profiles=512'), ('profiles=1536', 'profiles=1536 extra=1'),
                     ('serial=', 'serial=9'), ('id=', 'id=9'), ('proof=1', 'proof=0'),
                     ('mi=00000300', 'mi=00000200'), ('gfx=00000008', 'gfx=00000000'),
                     ('ctl=00000000', 'ctl=00000001'), ('el=0000', 'el=4000'),
                     ('mocs3=00000005', 'mocs3=00000037'), ('l3=00100030', 'l3=00170013'),
                     ('pat=00000003', 'pat=00000000'), ('index=3', 'index=2'),
                     ('aux=00000000', 'aux=00000001'), ('pair_ok=1', 'pair_ok=0')):
        if old in line:
            refused(rows[:i] + [line.replace(old, new)] + rows[i+1:])
print(f'PASS VD0 pair parser synthetic=1 negative={count} hardware_verdict=NONE')
