#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Counterexamples for grouped updates and video cadence. No real panel measurements."""
import json
from pathlib import Path
import runpy
import subprocess
import sys
import tempfile

if not __debug__:
    raise SystemExit('enable assertions')
ROOT = Path(__file__).resolve().parents[2]
TOOL = ROOT/'experiments/run002/app_server/compare-pacing.py'
API = runpy.run_path(str(TOOL))


def reject(fn, *args):
    try:
        fn(*args)
    except ValueError:
        return
    raise AssertionError('malformed input accepted')


def cli(*args):
    p = subprocess.run([sys.executable, '-B', TOOL, *args], text=True, capture_output=True)
    assert p.returncode == 0, p.stderr
    obj = json.loads(p.stdout)
    assert obj['hardware_verdict'] == 'NOT_DETERMINED'
    return obj


def view(cost):
    rows = ['TL18_RUN route=view w=1920 h=1200 count=480 period_us=16667']
    sizes = dict(copy=1919*1199, fill=256*128, batch=379*32+(1920-37)*48)
    for n in range(480):
        op = ('copy', 'fill', 'copy', 'batch')[n % 4]
        start = 16667*n
        rows.append(f'TL18_STEP n={n} op={op} pixels={sizes[op]} start_us={start} end_us={start+cost}')
    rows.append('TL18_DONE app_cpu_us=123 server_cpu_us=456 bad_rgb=0 moves=0 scanout=UNMEASURED')
    return '\n'.join(rows)+'\n'


def desktop(tmp):
    # The C++ test calls the real staged traffic reporter, without a running
    # compositor. Supply its companion 120-wake rows from the same test clock.
    rows = []
    n = 0
    for line in Path(sys.argv[1]).read_text().splitlines():
        if line.startswith('app_server TL16 queue_total '):
            n += 1
            at = n*120*16667+74
            rows.append(f'app_server TL16 batches=120 return_us={at-30} main_cpu_total_us={at//3} '
                        'mode_us=16667 wake_to_return_us=100/900/950/1000 damage_n=120 '
                        'damage_to_return95_us=950 gap95_us=16667 work_us=13000 wait_us=30000 '
                        'retrace=120 timeout=0 other=0 over=0 long_gaps=0')
        rows.append(line)
    assert n == 3
    base, candidate, log = view(600), view(700), '\n'.join(rows)
    paths = [tmp/k for k in ('rc2.view', 'candidate.view', 'candidate.syslog')]
    for path, data in zip(paths, (base, candidate, log)):
        path.write_text(data)
    obj = cli('desktop', *paths)
    assert obj['scanout'] == 'UNMEASURED' and obj['sync_delta_us']['p95'] == 100
    # Exercise the documented paired check before the longer timed run.
    sample = runpy.run_path(str(TOOL.with_name('view-report.py')))['RGB']
    checks = [tmp/'rc2.check', tmp/'candidate.check']
    for path, cost in zip(checks, ('25', '42')):
        path.write_text(sample+'\nTL18_VIEW_TIMES screen=1920x1200 sync_us='+'/'.join([cost]*16)
                        +' read_us='+'/'.join(['100']*17)+'\n')
    pair = cli('desktop', *paths, '--checks', *checks)
    assert pair['pixel_check']['sync_delta_us']['p95'] == 17
    checks[1].write_text(checks[1].read_text().replace('1920x1200', '640x480'))
    rejected = subprocess.run([sys.executable, '-B', TOOL, 'desktop', *paths, '--checks', *checks], capture_output=True)
    assert rejected.returncode == 2 and b'unmatched check screen' in rejected.stderr
    front = obj['candidate_front']
    assert front['totals']['accepted'] == 240 and front['totals']['pixels'] == 240*556
    assert front['front_buffer_updates_hz'] == 59.9988 and len(front['windows']) == 3
    assert front['windows'][0]['compositor_cpu_pct_one_core'] is None
    assert front['windows'][2]['compositor_cpu_pct_one_core'] == 33.333
    assert not front['frame_control_delta']['verified'] and not front['queue_delta']['ioctl']
    for r in front['windows']:
        assert r['cost_us']['p95'] == 74 and r['gap_us']['p99'] == 16667
        assert r['compositor_wait_us_last_120'] == 30000 and r['compositor_work_us_last_120'] == 13000
    assert front['split_delta'] == dict(batches=0, cpu_rects=0, cpu_opaque_px=0)
    parse = API['front_log']
    assert front['reuse_delta'] == dict(keeps=0, kept_px=0, guard_frames=0, guard_B=0, cleared_B=0)
    split_only = '\n'.join(line for line in rows if 'frame_reuse' not in line)
    assert parse(split_only, 0, 9000000)['reuse_delta'] is None
    legacy = '\n'.join(line for line in split_only.splitlines() if 'frame_split' not in line)
    assert parse(legacy, 0, 9000000)['split_delta'] is None
    updated = []
    for line in rows:
        if 'frame_clock ' in line:
            n = len([s for s in updated if 'frame_clock ' in s])+1
            line = line.replace('requests=0 complete=0', f'requests={n} complete={n}')
        if 'frame_layers ' in line:
            line = (f'app_server TL18 frame_layers requests={n} verified={n} pixels={n*7380} '
                    f'gather_B={n*25680} complete={n}')
        if 'frame_split ' in line:
            line = (f'app_server TL18 frame_split batches={n} cpu_rects={n*8} '
                    f'cpu_opaque_px={n*480} complete={n}')
        if 'frame_reuse ' in line:
            line = (f'app_server TL18 frame_reuse keeps={n} kept_px={n*7380} guard_frames={n} '
                    f'guard_B={n*(2*9216000-55200)} cleared_B={n*55200} complete={n}')
        updated.append(line)
    series = '\n'.join(updated)
    assert parse(series, 0, 9000000)['split_delta'] == dict(batches=2, cpu_rects=16, cpu_opaque_px=960)
    for a, b in [('frame_split batches=2', 'lost'), ('cpu_rects=16', 'cpu_rects=8'),
                 ('cpu_opaque_px=960', 'cpu_opaque_px=480'), ('cpu_rects=8', 'cpu_rects=241'),
                 ('cpu_opaque_px=960 complete=2', 'cpu_opaque_px=960 complete=1'),
                 ('frame_split batches=3', 'frame_split batches=2')]:
        assert a in series
        reject(parse, series.replace(a, b, 1), 0, 9000000)
    assert parse(series, 0, 9000000)['reuse_delta'] == dict(
        keeps=2, kept_px=14760, guard_frames=2, guard_B=2*(2*9216000-55200), cleared_B=110400)
    for a, b in [('frame_reuse keeps=2', 'lost'), ('kept_px=14760', 'kept_px=9380'),
                 ('guard_frames=2', 'guard_frames=0'), ('guard_B=36753600', 'guard_B=36753601'),
                 ('cleared_B=110400 complete=2', 'cleared_B=110400 complete=1'),
                 ('cleared_B=110400', 'cleared_B=55200')]:
        assert a in series
        reject(parse, series.replace(a, b, 1), 0, 9000000)
    ordinary = '\n'.join('app_server TL18 frame_split batches=0 cpu_rects=0 cpu_opaque_px=0 '
                         + line[line.index('complete='):] if 'frame_split ' in line else line
                         for line in updated)
    assert parse(ordinary, 0, 9000000)['reuse_delta']['keeps'] == 2
    assert parse(ordinary, 0, 9000000)['split_delta']['batches'] == 0
    reject(parse, log.replace('frame_reuse keeps=0 kept_px=0',
                              'frame_reuse keeps=1 kept_px=7380'), 0, 9000000)
    print('PASS ordinary opaque repeats, no keeps without a verified layer')
    print('PASS exact keeps and scratch guards, legacy captures, six inconsistent reuse reports rejected')
    print('PASS fragmented layer deltas, old reports, six inconsistent split sequences rejected')
    run = API['desktop']
    reject(run, base.replace('route=view', 'route=cpu'), candidate, log)
    reject(run, base, candidate.replace('bad_rgb=0', 'bad_rgb=1'), log)
    reject(run, base, candidate.replace('period_us=16667', 'period_us=20000'), log)
    for a, b in [('epoch=1', 'epoch=2'), ('accepted=240', 'accepted=119'),
                 ('pixels=133440', 'pixels=66721'), ('gap_us=16667/16667/16667', 'gap_us=6/5/7'),
                 ('frame_front at_us=2000114', 'frame_front at_us=2000115'),
                 ('frame_layers ', 'absent '), ('frame_front ', 'absent '),
                 ('work_us=13000', 'work_us=-1'), ('timeout=0', 'timeout=1'),
                 ('mode_us=16667', 'mode_us=0'), ('first_us=2016781', 'first_us=2000113'),
                 ('main_cpu_total_us=1333384', 'main_cpu_total_us=1'), ('first_us=16741', 'first_us=2000115')]:
        assert a in log, a
        reject(run, base, candidate, log.replace(a, b, 1))
    print('PASS 3 staged front reports, reference/candidate comparison, 16 invalid pairs rejected')


def scene(tmp):
    model = runpy.run_path(str(ROOT/'tests/run002-tl17/metrics-test.py'))['model']()
    path = tmp/'model.json'
    path.write_text(json.dumps(model)+'\n')
    obj = cli('scene', path, '--scope', 'MODEL', '--expected-build', model['build'], '--session', model['session'])
    assert obj['scope'] == 'MODEL' and len(obj['pairs']) == 4
    for p in obj['pairs'].values():
        base, cand = p['cpu']['cadence'], p['candidate']['cadence']
        assert base['normal_holds'] == 7 and base['missed_eligible_frames'] == 0
        assert cand['normal_holds'] == 5 and cand['late_holds'] == 3
        assert cand['missed_eligible_frames'] == 1 and cand['max_stale_refresh_streak'] == 3
    reject(API['scene'], path, 'TRACE', model['build'], model['session'])
    print('PASS 4 paired TL17 scenes, late and regular holds, synthetic latch rejected as hardware')


def rates():
    analyze = API['cadence']
    stamps = [i*1000000//60 for i in range(36000)]
    for num in (24000, 30000, 60000, 120000):
        den = 1001*1000000
        ideal = [t*num//den for t in stamps]
        pts = [(i*den+num-1)//num for i in range(ideal[-1]+1)]
        clean = analyze(pts, stamps, ideal)
        assert not any(clean[k] for k in ('late_holds', 'missed_eligible_frames', 'stale_refreshes'))
        assert (clean['no_refresh_slot'] > 0) == (num == 120000)
        frozen = ideal[:100]+[ideal[99]]*12+ideal[112:]
        bad = analyze(pts, stamps, frozen)
        assert 10 <= bad['late_holds'] == bad['max_stale_refresh_streak'] <= 12
        assert bad['max_missed_frame_streak'] == bad['missed_eligible_frames'] > 0
    delayed = analyze([0, 100, 200], [0, 100, 150, 200], [0, 0, 1, 2])
    assert delayed['late_first_appearances'] == 1 and delayed['first_appearance_delay_us']['p50'] == 50
    reject(analyze, [0, 1], [0, 1], [1, 1])
    reject(analyze, [0, 1], [0, 1, 2], [0, 1, 0])
    reject(analyze, [0, 1], [0, 1, 1], [0, 1, 1])
    reject(analyze, [0, 2], [0, 1], [0, 0])
    print('PASS 4 x 36000 synthetic refreshes, fractional rates, high-fps slot skips, stalls and seeks')


with tempfile.TemporaryDirectory() as work:
    desktop(Path(work))
    scene(Path(work))
rates()
