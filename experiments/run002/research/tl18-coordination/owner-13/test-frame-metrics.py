#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Replay CPU-only archive and cadence samples. No device or hardware verdict."""
from pathlib import Path
import json
import os
import runpy
import subprocess as sp
import sys
import tempfile
import zipfile

HERE = Path(__file__).resolve().parent
FIX = runpy.run_path(str(HERE/'test-review-suite.py'))
BUILD = FIX['BUILD']


def fixture(work):
    # Same canonical corpus and Live writer as test-review-suite.py.
    FIX['MODEL']['prepare'](work)
    kit = work/'payload'
    sp.run([sys.executable, '-B', HERE.parent/'video-139/prepare.py', kit], check=True)
    (kit/'N150-Run.sh').write_bytes((FIX['MODEL']['APP']/'N150-Run.sh').read_bytes())
    inventory = ''.join(FIX['API']['sha'](f.read_bytes())+'  '+f.name+'\n' for f in sorted(kit.iterdir()))
    (work/'manifest').write_text(BUILD+'\n'+FIX['API']['OS']+'\n'+inventory)
    return FIX['produce'](work, 'vld_complete')


CLI = HERE/'frame-metrics.py'
API = runpy.run_path(str(CLI))
CAD = API['CAD']


def snapshot(seq, slow):
    # Three rolling windows, the second overlaps and the third has a hole.
    times = [10000000 + i*16667 + sum(k <= i for k in slow)*12000 for i in range(seq-119, seq+1)]
    at = times[-1]+1000
    gaps = [b-a for a,b in zip(times,times[1:])]
    p = '/'.join(map(str, CAD['ranks'](gaps)))
    rows = [
        f'total gen=73 client=4 src=21474836478 dst=21474836479 submit={seq} complete={seq} '
        f'ctl={seq} exec={seq} verified={seq} fill=7 copy=8 batch={seq-15} pixels={seq*4000} '
        f'upload_B={seq*8000} read_B={seq*16000} commit_B={seq*16000} requests={seq+2} '
        'declined=2 invalid=0 offline=0 failed=0',
        f'timing sampled={seq} total_us={seq*600} n=120 p50_us=551 p95_us=881 p99_us=900 max_us=928',
        f'clock at_us={at} angle=270 requests={seq+2} complete={seq}',
        f'layers requests={seq-14} verified={seq-15} pixels={(seq-15)*2000} gather_B={(seq-15)*8000} complete={seq}',
        f'front at_us={at} epoch=22 angle=270 accepted={seq} failed=1 empty=2 fallback=1 '
        f'pixels={seq*3000} partial=2 n=120 first_us={times[0]} last_us={times[-1]} '
        f'cost_us=40/50/60 gap_us={p}',
        f'mode at_us={at} epoch=22 angle=270 panel=1200x1920 logical=1920x1200 pitch_B=4800 '
        'rgb32=1 flip=0 active=1200x1920 totals=1648x1987 kHz=196474 interlaced=0 scanout=UNMEASURED']
    rows.extend(f'intervals at_us={at} first={i+1} us='+'/'.join(map(str,gaps[i:i+16]))
                for i in range(0,len(gaps),16))
    return [CAD['FRAME']+s for s in rows]


def refuse(fn, *args):
    try:
        fn(*args)
    except ValueError:
        return
    raise AssertionError('bad input accepted')


def groups():
    slow = [101,102,120,121,209,210,222,223,224]
    rows = sum((snapshot(i, slow) for i in (120,210,341)), [])
    bounds = (9005000,16900000,16667)
    _, mode, latest = CAD['stores'](rows, bounds)
    assert latest['gaps'] == 119 and latest['late_gaps'] == 2
    merged = API['store_series'](rows, 9600000, bounds[1], mode)
    gaps = merged['gaps']
    assert merged['observed'] == 330 and merged['duplicate_observations'] == 30
    assert merged['missing_observations'] == 11 and merged['unobserved_intervals'] == 12
    assert gaps['us']['n'] == 328 and gaps['late'] == 8 and gaps['runs'] == 4 and gaps['longest'] == 2
    assert gaps['fraction'] == 8/328 and not merged['continuous_minute']
    cropped = API['store_series'](rows, merged['first_us']+1, bounds[1], mode)
    assert cropped['observed'] == 329 and cropped['first_seq'] == 2
    assert API['store_series'](rows, bounds[1], bounds[1], mode)['status'] == 'NOT_OBSERVED'
    changed = snapshot(120,slow)+snapshot(210,[100, *slow[1:]])+snapshot(341,slow)
    refuse(API['store_series'], changed, bounds[0], bounds[1], mode)
    refuse(CAD['stores'], changed, bounds)
    refuse(CAD['stores'], rows[:-1], bounds)
    refuse(API['store_series'], rows, bounds[0], bounds[1], dict(mode, angle=90))
    steps = [dict(n=i, op='copy', start_us=i*20000, end_us=i*20000+t)
             for i, t in enumerate((10000,5000,10001,10002,10000))]
    block = API['phase'](steps, 10000)
    assert block['sync']['late'] == 2 and block['sync']['longest_range'] == [2,3]
    assert block['gaps']['late'] == 3 and block['gaps']['longest'] == 3
    assert block['op_us']['fill'] == {'n':0}
    print('PASS CPU store windows unique=330 overlap=30 unobserved_intervals=12 late=8 runs=4 boundary=checked negative=4')


def player_minutes(work):
    # Reuse the suite's mock Media Kit headers with its regular CPU fixture.
    root = API['ROOT']
    source = FIX['REPO']/'tests/run002-tl18-desktop/av-session.cpp'
    target = work/'cpu-minute'
    sp.run([os.environ.get('CXX', 'g++'), '-std=c++17', '-Wall', '-Wextra', '-Werror',
            '-I'+str(work), '-I'+str(root/'integration'), source, '-o', target], check=True)
    reader = runpy.run_path(str(root/'integration/review-av.py'))['evaluate_capture']
    for mode, fps in [('ok',24), ('delay',30), ('phase_delay',30), ('ok',60)]:
        run = sp.run([target, mode, str(fps)], check=True, capture_output=True)
        log = run.stderr + run.stdout
        item = reader(log, fps)
        key = 'audio'+str(fps)
        data = API['player']({'av'+str(fps)+'.log':log}, key, {key:item})
        assert data['frames']['expected'] == 60*fps and data['decode'] == 'CPU'
        assert data['offset']['us']['max'] == (40000 if mode == 'phase_delay' else 0)
        if mode == 'delay':
            assert data['frames']['missing_ids'] == 3 and data['repeated_ids'] == 1
            assert data['frames']['missing_fraction'] == 3/1800 and data['gaps']['longest'] == 2
        if mode == 'phase_delay':
            assert data['offset']['longest'] == 3 and data['offset']['fraction'] == 3/1800
    print('PASS CPU player fps=24/30/60 missing=3/1800 repeats=1 consecutive_late=3 MODEL=1')


def test_capture(work):
    path = fixture(work)
    player_minutes(work)
    result = API['analyze'](path, BUILD)
    assert result['status'] == 'RECORDED' and result['hardware_verdict'] is None
    assert not result['sync']['view']['steady_minute'] and result['panel_drops'] is None
    assert result['sync']['view']['steady']['gaps']['us']['n'] == 447
    assert result['sync']['cpu_bitmap']['steady']['op_us']['copy']['n'] == 224
    assert result['stores']['status'] == 'NOT_OBSERVED' and result['scanout'] == 'UNMEASURED'
    assert result['players']['audio60']['status'] == 'BLOCKED'
    cpu24 = result['players']['audio24']
    assert cpu24['status'] == 'VIEW_SYNC' and cpu24['decode'] == 'CPU' and cpu24['fps'] == 24
    assert cpu24['frames']['expected'] == cpu24['frames']['distinct_ids'] == 1440
    av = result['players']['avc60']
    assert av['frames']['missing_ids'] == 0 and av['frames']['expected'] == 3600
    assert av['worker_frames'] == 3780 and av['gaps']['us']['n'] == 3599 and av['av']['pairs'] == 3600
    assert '0.00%' in API['owner'](result)
    refuse(API['analyze'], path, '1'*40)
    baseline, _ = FIX['API']['read_zip'](path)
    for name, old, new in (('metrics.txt',b'first_n=32',b'first_n=33'),
                           ('server.log',b'n=42 ',b'n=43 '),
                           ('protocol.txt',b'results_index=v1',b'results_index=v0'),
                           ('RESULTS.tsv',b'\t2D\t',b'\t3D\t'),
                           ('vld60.log',b'views=3600',b'views=3599')):
        assert old in baseline[name], name
        copy = work/'changed.zip'
        with zipfile.ZipFile(copy, 'w') as archive:
            for key, data in baseline.items():
                archive.writestr(key, data.replace(old,new,1) if key == name else data)
        refuse(API['analyze'], copy, BUILD)
    path.write_bytes(path.read_bytes()[:-1])
    p = sp.run([sys.executable,'-B',CLI,path,'--build',BUILD], text=True, capture_output=True)
    assert p.returncode == 2 and json.loads(p.stdout)['status'] == 'REJECTED' and not p.stderr
    print('PASS N150-Results.zip model steady=448 AVC60=3600 worker=3780 negative=7 GPU=NOT_RUN PANEL=NOT_RUN')


if __name__ == '__main__':
    groups()
    with tempfile.TemporaryDirectory() as name:
        test_capture(Path(name))
