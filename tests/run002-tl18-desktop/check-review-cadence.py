#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Replay the Live syslog filter, reporter and ZIP writer without touching a device."""
import os
from pathlib import Path
import runpy
import subprocess as sp
import tempfile
import zipfile

HERE = Path(__file__).resolve().parent
APP = HERE.parents[1]/'experiments/run002/app_server'
evaluate = runpy.run_path(str(APP/'review-cadence.py'))['evaluate_capture']
sample = runpy.run_path(str(HERE/'check-suite-pacing.py'))
capture = ''.join(sample[key] for key in ('before', 'first', 'middle', 'last'))
if 'staged' in sample:
    capture = sample['staged']

with tempfile.TemporaryDirectory() as work:
    lab = Path(work)
    root = lab/'N150-Results'
    root.mkdir()
    source = (APP/'N150-Run.sh').read_text()
    start = source.index('snapshot() {')
    snapshot = source[start:source.index('\n}\n', start)+2]
    sid = 'f7'*16
    stages = 'owner_module pci_reserve n150_open attach desktop_start desktop_bind'.split()
    boot = [f'n150_sid={sid} n150_route stage={s} status=0 end' for s in stages]
    boot[4:4] = ['N150_IRIS authority=absent delegated=0', 'N150_MEDIA authority=absent delegated=0 profiles=0',
                 'N150_BCS_PCI publisher=71 gen=73 bus=0 slot=2 function=0 class=196608 bar0_flags=4 bar2_flags=12']
    (root/'syslog.1').write_text(''.join(f'KERN: {row}\n' for row in boot))
    # Exercise a sender boundary inside the new marker, plus the retained
    # syslog rotation. Both chunks carry their own daemon prefix.
    raw = capture.replace('frame_intervals ', 'frame_interKERN: vals ', 1).replace('frame_mode ', 'frame_mKERN: ode ', 1)
    (root/'syslog').write_text(''.join('KERN: '+line for line in raw.splitlines(True)))
    sp.run(['bash', '-c', snapshot+'\nlogdir=. fatal= board_seen= pci_epoch=0 session='+sid+'\nsnapshot desktop'],
           cwd=root, check=True, timeout=10)
    archived = (root/'desktop.log').read_text()
    assert archived.endswith(capture)
    (root/'before.log').write_text(archived[:-len(capture)])
    (root/'kernel.log').write_text(archived)
    for name in ('cpu', 'server', 'view'):
        (root/(name+'.log')).write_text(sample[name])
    for name in ('BUILD.txt', 'SUMMARY.txt'):
        (root/name).write_text('HOST_FIXTURE\n')
    code = (APP/'N150SuiteReport.cpp').read_text().replace('/boot/home/Desktop/N150-Results', str(root))
    tool = lab/'report'
    sp.run([os.environ.get('CXX', 'g++'), '-std=c++17', '-O2', '-Wall', '-Wextra', '-Werror', '-Wshadow',
            '-fno-exceptions', '-fno-rtti', '-no-pie', '-fsanitize='+os.environ.get('SANITIZE', 'undefined'),
            '-fno-sanitize-recover=all', '-I'+str(APP), '-x', 'c++', '-', '-o', tool],
           input=code, text=True, check=True)
    with (root/'metrics.txt').open('wb') as out:
        for cmd in ('cpu', 'server', 'pacing', 'traffic'):
            sp.run([tool, cmd], stdout=out, check=True, timeout=10)
    sp.run([tool, 'archive'], check=True, timeout=10)
    with zipfile.ZipFile(lab/'N150-Results.zip') as archive:
        assert archive.testzip() is None
        files = {item:archive.read(item) for item in archive.namelist()}
    for key in ('before.log', 'desktop.log', 'kernel.log', 'cpu.log', 'server.log', 'view.log', 'metrics.txt'):
        assert files[key] == (root/key).read_bytes()

result = evaluate(files)
assert result['status'] == 'RECORDED' and result['hardware_verdict'] is None
assert result['sync']['status'] == 'SYNC_RETURNS' and result['mode']['nominal_mHz'] == 60000
assert result['delivery']['status'] == 'CPU_ROTATED_STORES' and result['delivery']['late_gaps'] == 4
assert result['scanout'] == result['refresh'] == 'UNMEASURED'
assert result['screen']['scope'] == 'BSCREEN_LOGICAL'
for route in ('cpu_bitmap', 'view'):
    run = result['sync'][route]
    assert (run['gaps'], run['late_gaps'], run['longest_late_gap_run']) == (479, 4, 4)
    assert (run['app_cpu_us'], run['server_cpu_us']) == (123456, 245678)
assert result['delivery']['gaps'] == 119
if 'staged' not in sample:
    counters = result['delivery']['app_server']
    assert counters['completed'] == counters['requests'] == counters['accepted'] == 360
    assert counters['completed_fraction'] == 1 and counters['span_us'] == 6000000
    assert counters['read_B'] == counters['commit_B'] == 5760000
    assert counters['upload_B'] == counters['layer_gather_B'] == 2880000
    assert counters['front_store_B'] == 4320000
    # Three additional declines change request coverage, not store cadence.
    last = sample['last']
    changed = last.replace('requests=602', 'requests=605').replace('declined=2', 'declined=5')
    alt = {k:v.replace(last.encode(), changed.encode()) for k,v in files.items()}
    alt['metrics.txt'] = alt['metrics.txt'].replace(b'declined=0', b'declined=3')
    other = evaluate(alt)['delivery']
    assert other['app_server']['completed_fraction'] == 360/363
    assert other['app_server']['declined'] == 3 and other['late_gaps'] == 4
metrics = files['metrics.txt']
desktop = files['desktop.log']
for old in ({}, {'metrics.txt':b'HOST_FIXTURE\n'}, {'metrics.txt':b'N150_PACING status=BLOCKED\n'},
            {'metrics.txt':b''.join(row for row in metrics.splitlines(True) if
                                    not row.startswith((b'N150_SYNC', b'N150_MODE', b'N150_DELIVERY')))}):
    assert evaluate(old)['status'] == 'NOT_OBSERVED'
blocked = metrics[:metrics.index(b'N150_COPIES')]+b'N150_COPIES status=BLOCKED\n'
assert evaluate({**files,'metrics.txt':blocked})['delivery']['status'] == 'NOT_OBSERVED'
blocked = b'N150_PACING status=BLOCKED\n'+metrics[metrics.index(b'N150_COPIES'):]
assert evaluate({**files,'metrics.txt':blocked})['sync']['status'] == 'NOT_OBSERVED'
negatives = 0


def reject(changes):
    global negatives
    try:
        evaluate({**files, **changes})
    except ValueError:
        negatives += 1
        return
    raise AssertionError('accepted incorrect records in '+repr(list(changes)))


for key in ('cpu.log', 'server.log', 'view.log', 'desktop.log', 'metrics.txt', 'kernel.log'):
    reject({key:files[key][:-1]})
reject({'before.log':b'stale\n'})
reject({'metrics.txt':b'', 'desktop.log':b'app_server TL18 frame_mode bad\n'})
reject({'metrics.txt':metrics[:metrics.index(b'N150_COPIES')]})
reject({'view.log':files['view.log'].replace(b'971b6032', b'971a6032')})
reject({'cpu.log':files['cpu.log'].replace(b'period_us=16667', b'period_us=16666')})
reject({'server.log':files['server.log'].replace(b'start_us=10000000', b'start_us=10000001')})
bad = desktop+b'N150_BCS_WORK gen=1 client=4 seq=256 fills=7 copies=8 regions=241 verified=1\n'
reject({'desktop.log':bad, 'kernel.log':bad})
for row in metrics.splitlines(True):
    if row.startswith((b'N150_SYNC', b'N150_MODE', b'N150_DELIVERY', b'N150_PACING', b'N150_SCREEN', b'N150_COPIES', b'N150_FRONT')):
        for value in (b'', row+row, b'prefix '+row, row.replace(b'=', b'=0', 1)):
            reject({'metrics.txt':metrics.replace(row, value)})
for old, new in [(b'late_gaps=4 longest', b'late_gaps=0 longest'), (b'nominal_mHz=60000', b'nominal_mHz=59999'),
                 (b'first_n=32 ', b'first_n=31 '), (b'CPU_ROTATED_STORES', b'GPU_SCANOUT'),
                 (b'refresh=UNMEASURED', b'refresh=PASS'), (b'scanout=UNMEASURED', b'scanout=PASS')]:
    assert old in metrics
    reject({'metrics.txt':metrics.replace(old, new)})
for row in desktop.splitlines(True):
    if row.startswith((b'app_server TL18 frame_mode', b'app_server TL18 frame_intervals')):
        for variant in (b'', row+row, row[:-1]+b'0\n'):
            bad = desktop.replace(row, variant)
            reject({'desktop.log':bad, 'kernel.log':bad})
for old, new in [(b'client=4 ', b'client=1 '), (b'pitch_B=4800', b'pitch_B=8192'), (b'kHz=196474', b'kHz=1'),
                 (b'angle=270 panel=', b'angle=90 panel='), (b'first=17 ', b'first=18 ')]:
    assert old in desktop
    bad = desktop.replace(old, new)
    reject({'desktop.log':bad, 'kernel.log':bad})
if 'staged' not in sample:
    bad = desktop.replace(b'at_us=11500000 first=113 us=16667/16667/26000/26000/30000',
                          b'at_us=11500000 first=113 us=16667/16667/26000/30000/26000')
    assert bad != desktop
    reject({'desktop.log':bad, 'kernel.log':bad})
print(f'PASS cadence archive replay negatives={negatives} syslog_bytes={len(desktop)} CRC=OK GPU=NOT_RUN')
