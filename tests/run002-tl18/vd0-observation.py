#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Synthetic archive checks. Never feed an issuer or declare GPU success."""
from io import BytesIO
from pathlib import Path
import runpy
import warnings
import zipfile

ROOT = Path(__file__).resolve().parents[2] / 'experiments/run002'
api = runpy.run_path(str(ROOT / 'media/check-vd0-observation.py'))
prefix = api['PREFIX']
assert 'N150_BCS_*' in (ROOT / 'app_server/N150-Run.sh').read_text()
assert 'N150_BCS_VD0_CACHE ' in (ROOT / 'kernel/CandidateEngineOwner.cpp').read_text()
assert 'N150_BCS_VD0_RING ' in (ROOT / 'kernel/NativeEnginePark.cpp').read_text()
fixture = [
    'RING gen=41 phase=0 mi=00000300 gfx=00000008 el=00000001 ctl=00000000 serial=0 id=0',
    *(f'CACHE gen=41 phase={i//2} sample={i%2} mocs3=00000005 l3=00100030 '
      'pat=00000003/00000001/00000002/00000000 index=3 aux=00000000 pair_ok=1' for i in range(4)),
    'RING gen=41 phase=1 mi=00000300 gfx=00000008 el=00008001 ctl=00000000 serial=3 id=3',
    'BACK gen=41 proof=1 serial=3 id=3',
]
rows = [prefix + line for line in fixture]


def archive(lines, duplicate=False):
    data = BytesIO()
    with zipfile.ZipFile(data, 'w') as bundle, warnings.catch_warnings():
        warnings.simplefilter('ignore', UserWarning)
        for _ in range(1 + int(duplicate)):
            bundle.writestr('kernel.log', '\n'.join(lines)+'\n')
    return data


count = 0


def refused(lines, duplicate=False):
    global count
    try:
        api['read'](archive(lines, duplicate))
    except ValueError:
        count += 1
        return
    raise AssertionError(lines)


values = api['read'](archive(rows))
assert values['epoch'] == 41 and values['serial'] == values['csb_id'] == 3 and values['samples'] == 4
refused(rows, True)
refused([])
for i in range(len(rows)):
    refused(rows[:i] + rows[i+1:])
    refused(rows[:i] + [rows[i]] + rows[i:])
    refused(rows[:i] + [rows[i].replace('gen=41', 'gen=42')] + rows[i+1:])
    refused(rows[:i] + ['user: '+rows[i]] + rows[i+1:])
    for old, new in [
            ('mi=00000300', 'mi=00000200'), ('gfx=00000008', 'gfx=00000000'),
            ('el=00008001', 'el=00008081'), ('ctl=00000000', 'ctl=00000001'),
            ('serial=3', 'serial=2'), ('id=3', 'id=4'), ('proof=1', 'proof=0'),
            ('mocs3=00000005', 'mocs3=00000037'), ('l3=00100030', 'l3=00170013'),
            ('pat=00000003', 'pat=00000000'), ('index=3', 'index=2'),
            ('aux=00000000', 'aux=00000001'), ('pair_ok=1', 'pair_ok=0')]:
        if old in rows[i]:
            refused(rows[:i] + [rows[i].replace(old, new)] + rows[i+1:])
print(f'PASS VD0 observation parser synthetic=1 negative={count} hardware_verdict=NONE')
