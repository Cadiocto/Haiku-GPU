#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Compile the Live reporter, cross-check synthetic samples and damaged logs."""
import os
from pathlib import Path
import runpy
import subprocess as sp
import tempfile

app = Path(__file__).resolve().parents[2]/'experiments/run002/app_server'
reference = runpy.run_path(str(app/'compare-desktop.py'))['run']
screen = runpy.run_path(str(app/'view-report.py'))
view = (screen['RGB'] + '\nTL18_VIEW_TIMES screen=1920x1200 sync_us=' +
        '/'.join(map(str, range(16, 0, -1))) + ' read_us=' + '/'.join(map(str, range(17))) + '\n')


def window(route, start):
    rows = [f'TL18_RUN route={route} w=960 h=640 count=480 period_us=16667']
    for i in range(480):
        op, pixels = [('copy', 612801), ('fill', 32768), ('copy', 612801), ('batch', 56432)][i % 4]
        end = start + (i*37) % (911 if route == 'view' else 723)
        rows.append(f'TL18_STEP n={i} op={op} pixels={pixels} start_us={start} end_us={end}')
        start += 33334 if 5 <= i <= 8 else 16667
    rows.append('TL18_DONE app_cpu_us=123456 server_cpu_us=245678 bad_rgb=0 moves=480 scanout=UNMEASURED')
    log = '\n'.join(rows)+'\n'
    _, meta = reference(log, route)
    labels = dict(sync=meta['sync_us'], gap=meta['return_gap_us'], **meta['op_us'])
    fields = ' '.join(key+'_us='+'/'.join(str(labels[key]['p'+str(p)]) for p in (50, 95, 99))
                      for key in ('sync', 'gap', 'copy', 'fill', 'batch'))
    return log, (f'N150_PACING route={route} count=480 period_us=16667 '
                 f'longest_late_gap_run={meta["longest_gap_streak"]} {fields} ranks=50/95/99 scanout=UNMEASURED\n')


def report(at, seq):
    tag = 'app_server TL18 frame_'
    return (f'{tag}total gen=73 client=4 src=21474836478 dst=21474836479 submit={seq} complete={seq} '
            f'ctl={seq+1} exec={seq} verified={seq} fill=7 copy=8 batch={seq-15} pixels={seq*4000} '
            f'upload_B={seq*8000} read_B={seq*16000} commit_B={seq*16000} requests={seq+2} '
            f'declined=2 invalid=0 offline=0 failed=0\n'
            f'{tag}timing sampled={seq} total_us={seq*600} n=120 p50_us=551 p95_us=881 p99_us=900 max_us=928\n'
            f'{tag}clock at_us={at} angle=270 requests={seq+2} complete={seq}\n'
            f'{tag}layers requests={seq-14} verified={seq-15} pixels={(seq-15)*2000} '
            f'gather_B={(seq-15)*8000} complete={seq}\n'
            f'{tag}moves batches=0 rects=0 pixels=0 complete={seq}\n'
            f'{tag}front at_us={at} epoch=22 angle=270 accepted={seq} failed=1 empty=2 fallback=1 '
            f'pixels={seq*3000} partial=2 n=120 first_us={at-2080000} last_us={at-60000} '
            f'cost_us=40/50/60 gap_us=16667/18000/19000\n')


with tempfile.TemporaryDirectory() as work:
    root = Path(work)
    code = (app/'N150SuiteReport.cpp').read_text().replace('/boot/home/Desktop/N150-Results/', work+'/')
    tool = root/'report'
    sp.run([os.environ.get('CXX', 'g++'), '-std=c++17', '-O2', '-Wall', '-Wextra', '-Werror', '-Wshadow',
            '-fno-exceptions', '-fno-rtti', '-no-pie', '-fsanitize='+os.environ.get('SANITIZE', 'undefined'),
            '-fno-sanitize-recover=all', '-I'+str(app), '-x', 'c++', '-', '-o', tool],
           input=code, text=True, check=True)
    cpu, one = window('cpu_bitmap', 2000)
    server, two = window('view', 10000000)
    before, first, last = report(9000000, 120), report(11000000, 240), report(17000000, 600)
    desktop = before + first + 'N150_BCS_WORK gen=73 client=4 seq=256 fills=7 copies=8 regions=241 verified=1\n' + last
    for name, value in [('cpu', cpu), ('server', server), ('view', view), ('desktop', desktop)]:
        (root/(name+'.log')).write_text(value)

    def invoke(command, rc=0):
        proc = sp.run([tool, command], text=True, capture_output=True, timeout=10)
        assert proc.returncode == rc and not proc.stderr, (proc, rc)
        return proc.stdout

    checked = screen['parse'](view)
    assert checked['sync_us']['p50'] == checked['read_us']['p50'] == 8
    assert invoke('pacing') == (one + two + 'N150_SCREEN logical=1920x1200 sample=400x256 sync_n=16 '
        'read_n=17 sync_us=8/16/16 read_us=8/16/16 ranks=50/95/99 rgb32_read_B=6963200 bad_rgb=0 scanout=UNMEASURED\n')
    assert invoke('traffic') == ('N150_COPIES scope=app_server gen=73 client=4 seq=240/600 snapshots=2 '
        'span_us=6000000 upload_B=2880000 read_B=5760000 commit_B=5760000 layer_gather_B=2880000 '
        'front_store_B=4320000 declined=0 client_total_us=216000 client_last_120_us=551/881/900 ranks=50/95/99\n'
        'N150_FRONT epoch=22 angle=270 accepted=360 failed=0 fallback=0 empty=0 partial_px=0 '
        'recent_n=120 cost_us=40/50/60 gap_us=16667/18000/19000 ranks=50/95/99 scanout=UNMEASURED\n')
    assert not invoke('mixed', 2)
    negatives = 0

    def reject(command, name, bad):
        global negatives
        path = root/(name+'.log')
        original = path.read_text()
        assert bad != original
        path.write_text(bad)
        assert not invoke(command, 1)
        path.write_text(original)
        negatives += 1

    for bad in [view[:-1], view*2, view.replace('1920', '1200'), view.replace('971b', '971a'),
                view.replace('read_us=0', 'read_us=00'), view.replace('=16/', '=60000000/'),
                view.replace('bad_rgb=0', 'bad_rgb=1'), view.replace('/15/', '/')]:
        reject('pacing', 'view', bad)
    reject('pacing', 'cpu', server)
    reject('pacing', 'cpu', cpu.replace('period_us=16667', 'period_us=16666'))
    for mode in ('pacing', 'traffic'):
        reject(mode, 'server', cpu)
        reject(mode, 'server', server.replace('moves=480', 'moves=479'))
    for bad in (desktop[:-1], desktop+last, first, before+last, last+first, first+report(17000000, 359)):
        reject('traffic', 'desktop', bad)
    for i, line in enumerate(last.splitlines(True)):
        if 'frame_moves' not in line:
            for replacement in ('', line*2, 'prefix ' + line):
                reject('traffic', 'desktop', first+last.replace(line, replacement))
    for old, new in (('gen=73', 'gen=74'), ('client=4', 'client=1'), ('epoch=22', 'epoch=23'),
                     ('angle=270', 'angle=90'), ('submit=600', 'submit=0'), ('sampled=600', 'sampled=500'),
                     ('complete=600', 'complete=0600'), ('failed=0', 'failed=1'), ('p95_us=881', 'p95_us=81'),
                     ('read_B=9600000', 'read_B=1'), ('gather_B=4680000', 'gather_B=11'),
                     ('first_us=14920000', 'first_us=10999999'), ('n=120', 'n=121'), ('empty=2', 'empty=1'),
                     ('cost_us=40', 'cost_us=51'), ('gap_us=16667', 'gap_us=9223372036854775808')):
        assert old in last
        reject('traffic', 'desktop', first+last.replace(old, new))
    print(f'PASS suite pacing + traffic synthetic=1 negatives={negatives} hardware_verdict=NONE')
