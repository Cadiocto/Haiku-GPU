#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Compile the Live reporter, cross-check synthetic samples and damaged logs."""
import os
from pathlib import Path
import runpy
import sys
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
    steps, meta = reference(log, route)
    work = [step["end_us"]-step["start_us"] for step in steps]
    gaps = [b["end_us"]-a["end_us"] for a, b in zip(steps, steps[1:])]

    def ranks(samples):
        ordered = sorted(samples)
        return '/'.join(str(ordered[(len(samples)*p+99)//100-1]) for p in (50, 95, 99, 100))
    labels = dict(sync=meta['sync_us'], gap=meta['return_gap_us'], **meta['op_us'])
    fields = ' '.join(key+'_us='+'/'.join(str(labels[key]['p'+str(p)]) for p in (50, 95, 99))
                      for key in ('sync', 'gap', 'copy', 'fill', 'batch'))
    return log, (f'N150_PACING route={route} count=480 period_us=16667 '
                 f'longest_late_gap_run={meta["longest_gap_streak"]} {fields} ranks=50/95/99 scanout=UNMEASURED\n'
                 f'N150_SYNC route={route} max_us={max(work)} max_gap_us={max(gaps)} first_n=32 '
                 f'first_us={ranks(work[:32])} steady_n=448 steady_us={ranks(work[32:])} '
                 f'ranks=50/95/99/max scanout=UNMEASURED\n')


def report(at, seq):
    tag = 'app_server TL18 frame_'
    gaps = [16667]*114+[26000, 26000, 30000, 30000, 7962]
    assert len(gaps) == 119 and sum(gaps) == 2020000
    data = ''.join(f'{tag}intervals at_us={at} first={i+1} us='+'/'.join(map(str, gaps[i:i+16]))+'\n'
                   for i in range(0, len(gaps), 16))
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
            f'cost_us=40/50/60 gap_us=16667/16667/30000\n'
            f'{tag}mode at_us={at} epoch=22 angle=270 panel=1200x1920 logical=1920x1200 pitch_B=4800 '
            'rgb32=1 flip=0 active=1200x1920 totals=1648x1987 kHz=196474 interlaced=0 scanout=UNMEASURED\n'
            +data)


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
        'recent_n=120 cost_us=40/50/60 gap_us=16667/16667/30000 ranks=50/95/99 scanout=UNMEASURED\n'
        'N150_MODE epoch=22 angle=270 panel=1200x1920 logical=1920x1200 pitch_B=4800 rgb32=1 '
        'totals=1648x1987 kHz=196474 nominal_mHz=60000 period_us=16667 refresh=UNMEASURED scanout=UNMEASURED\n'
        'N150_DELIVERY scope=CPU_ROTATED_STORES recent_n=120 first_us=14920000 last_us=16940000 '
        'max_gap_us=30000 late_gaps=4 longest_late_gap_run=4 scanout=UNMEASURED\n')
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
    # Both files are internally valid, but cannot describe independent,
    # sequential runs if the CPU scene starts after or overlaps BView.
    reject('pacing', 'cpu', window('cpu_bitmap', 10000000)[0])
    reject('pacing', 'cpu', window('cpu_bitmap', 9000000)[0])
    reject('pacing', 'cpu', window('cpu_bitmap', 20000000)[0])
    # Equality at the boundary is also rejected by review-cadence.py.
    initial = reference(cpu, 'cpu_bitmap')[0]
    shift = 10000000 - initial[-1]['end_us']
    reject('pacing', 'cpu', window('cpu_bitmap', 2000 + shift)[0])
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
    for old, new in (('pitch_B=4800', 'pitch_B=8192'), ('logical=1920x1200', 'logical=1200x1920'),
                     ('active=1200x1920', 'active=1920x1200'), ('rgb32=1', 'rgb32=0'), ('flip=0', 'flip=1'),
                     ('kHz=196474', 'kHz=196473'), ('kHz=196474', 'kHz=0'), ('totals=1648', 'totals=1199'),
                     ('interlaced=0', 'interlaced=1'), ('scanout=UNMEASURED', 'scanout=PASS'),
                     ('first=113', 'first=112'), ('first=17', 'first=018'), ('first=1 ', 'first=2 '),
                     ('/7962', '/7963'), ('/7962', '/7961'), ('/7962', '/7962/0'),
                     ('/30000/30000', '/29000/31000'), ('/16667/16667', '/01111/22223')):
        assert old in last
        reject('traffic', 'desktop', first+last.replace(old, new))
    # A legitimate rolling overlap, followed by changed historical intervals
    # with unchanged percentiles and first/last timestamps.
    middle = report(11500000, 240).replace('first_us=9420000 last_us=11440000',
                                         'first_us=8920000 last_us=10940000')
    (root/'desktop.log').write_text(first+middle+last)
    assert 'snapshots=3 ' in invoke('traffic')
    reject('traffic', 'desktop', first+middle.replace('26000/30000', '30000/26000')+last)
    timeline = runpy.run_path(str(Path(__file__).resolve().parents[1]/'run002-desktop-load/window-timeline.py'))
    sync = timeline['sync_returns'](cpu.splitlines(), server.splitlines(), invoke('pacing').splitlines())
    assert sync['live_report'] and sync['period_us'] == 16667

    def check(log, metrics):
        return timeline['front_updates'](log.splitlines(), 10000000, 18000000, dict(gen=73, client=4),
                                         16667, metrics.splitlines())['delivery']

    def must_reject(function, *args):
        global negatives
        try:
            function(*args)
        except ValueError:
            negatives += 1
            return
        raise AssertionError('accepted incorrect delivery data')
    must_reject(timeline['sync_returns'], cpu.splitlines(), server.splitlines(), one.splitlines())
    metrics = invoke('traffic')
    assert check(first+middle+last, metrics)['longest_late_gap_run'] == 4
    must_reject(check, first+middle.replace('26000/30000', '30000/26000')+last, metrics)
    must_reject(check, first+last, metrics.replace('late_gaps=4', 'late_gaps=0'))
    must_reject(check, first+last.replace('first=17 ', 'first=15 '), metrics)
    must_reject(check, first+last.replace('pitch_B=4800', 'pitch_B=8192'), metrics)
    if len(sys.argv) > 1:
        staged = Path(sys.argv[1]).read_text()
        (root/'desktop.log').write_text(staged)
        metrics = invoke('traffic')
        assert 'seq=120/420 snapshots=4 ' in metrics and 'gap_us=16667/16667/33334 ' in metrics
        assert 'first_us=14916767 last_us=16966808 max_gap_us=33334 late_gaps=4 longest_late_gap_run=4 ' in metrics
        result = check(staged, metrics)
        assert result['status'] == 'CPU_ROTATED_STORES' and result['live_report']
        assert result['nominal_mHz'] == 60000 and result['longest_late_gap_run'] == 4
        assert result['refresh'] == result['scanout'] == 'UNMEASURED'
        print('PASS staged app_server → Live reporter → independent Python replay n=420 scanout=UNMEASURED')
    print(f'PASS suite pacing + traffic synthetic=1 negatives={negatives} hardware_verdict=NONE')
