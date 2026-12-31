#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Use the staged app_server fixture. All PTS, teams, peer states and times are synthetic."""
from dataclasses import replace
from pathlib import Path
import runpy
import sys

api = runpy.run_path(str(Path(__file__).with_name('window-timeline.py')))
owner = dict(gen=7, client=3)
rows = Path(sys.argv[1]).read_text().splitlines()
dispatches = list(api['events'](rows, owner))
total = api['summarize'](dispatches, 480)
assert total['verified'] == 37 and total['deferred'] == 16 and total['covered_by_kernel_sequence'] == 36
assert total['cpu_selected'] == len(rows)-37 and total['dispatch_us']['p95'] == 1
jobs = [e for e in dispatches if e.verified and e.seq <= 16]
assert len(jobs) == 16
pts = api['mixed']['PTS']
player, samples = [], []
for i, stamp in enumerate(pts):
    due = 211000+stamp
    player.append(f'N150_PLAYER_FRAME n={i} pts_us={stamp} read_us={due-10500} decoded_us={due-10000} '
                  f'move_us={due-500} due_us={due} sync_us={due} checked_us={due+100} '
                  f'second_us={due+16667} done_us={due+17000} bgr_fnv64={1000+i:016x}')
    for j, at in enumerate((due-1000, due+1000)):
        samples.append(replace(jobs[2*i+j], start=at, end=at+10))
player += ['N150_PLAYER_WINDOW clip=h264-ip request=cpu frames=8 eof=1 release=1 closed=1 '
           'moves=16 copies=8 fills=4 batches=4 video_rgb=294912 desktop_rgb=4915200 bad_rgb=0 '
           'late=0 begin_us=200000 end_us=510000 scanout=UNMEASURED hardware_verdict=NONE',
           'suite_pid=73']


def analyze(events):
    return api['match_player'](player, events, 0, 8)


stats = analyze(samples)
assert stats['verified'] == 16 and stats['covered_by_kernel_sequence'] == 8 and stats['cpu_selected'] == 0
assert stats['cpu_selected_ops_fraction'] == stats['cpu_selected_pixels_fraction'] == 0
assert stats['dispatch_max_us'] == 10 and stats['cpu_utilization'] == 'NOT_MEASURED_BY_ROUTE'
busy = [replace(e, verified=0, cpu=1, deferred=1, seq=7) for e in samples]
stats = analyze(busy)
assert stats['verified'] == stats['covered_by_kernel_sequence'] == 0 and stats['cpu_selected'] == stats['deferred'] == 16
assert stats['cpu_selected_ops_fraction'] == stats['cpu_selected_pixels_fraction'] == 1
mixed_stats = api['summarize'](samples[:1] + busy[1:], 8)
assert mixed_stats['cpu_selected_ops_fraction'] == 15/16
assert mixed_stats['cpu_selected_pixels'] == sum(e.pixels for e in busy[1:])
assert mixed_stats['cpu_selected_pixels_fraction'] == mixed_stats['cpu_selected_pixels']/mixed_stats['route_pixels']
empty = api['summarize']([], 0)
assert empty['cpu_selected_ops_fraction'] is empty['cpu_selected_pixels_fraction'] is empty['dispatch_max_us'] is None
pacing = [f'app_server TL18 frame_pacing at_us={t} main_cpu_us=200 n=120 mode_us=16667 '
          'wake_us=40/60/80 gap95_us=100 over=0 long_gaps=0 retrace=75 timeout=45 other=0'
          for t in (1000, 2000, 3000, 4000)]
assert [r['return_us'] for r in api['pacing'](pacing, 1900, 3700)] == [3000]


def reject(fn, *args):
    try:
        fn(*args)
    except ValueError:
        return
    raise AssertionError('accepted invalid event')


reject(analyze, samples[:-1])
reject(analyze, samples+samples[:1])
for field, value in dict(team=74, pixels=4096, kind='batch', sample=2, start=1).items():
    reject(analyze, [replace(samples[0], **{field:value}), *samples[1:]])
reject(analyze, [samples[0], replace(samples[1], seq=1), *samples[2:]])
for text in [rows+rows, [rows[0]+' trailing'], [next(r for r in rows if 'verified=1' in r).replace('cpu=0', 'cpu=1')]]:
    reject(lambda: list(api['events'](text, owner)))
reject(lambda: list(api['events'](rows, dict(gen=8, client=3))))
reject(api['pacing'], pacing[::-1], 0, 5000)
reject(api['pacing'], [pacing[0].replace('timeout=45', 'timeout=44')], 0, 5000)
print('PASS staged window markers, refusal accounting, two dispatch intervals per picture, invalid joins rejected GPU=NOT_RUN')

front = api['front_updates']
capture = []
for i in range(1, 4):
    at = i*1000
    capture.extend([
        'app_server TL18 frame_total gen=7 client=3 src=17179869182 dst=17179869183 '
        f'submit={i} complete={i} ctl={i+1} exec={i} verified={i} read_B=0 failed=0',
        f'app_server TL18 frame_clock at_us={at} angle=270 requests={i} complete={i}',
        f'app_server TL18 frame_layers requests={i} verified={i} pixels={5120*i} gather_B=0 complete={i}',
        f'app_server TL18 frame_front at_us={at} epoch=5 angle=270 accepted={i} failed=0 '
        f'empty=0 fallback={i} pixels={i*100} partial=0 n={i} first_us=800 last_us={at-200} '
        'cost_us=50/80/80 gap_us='+('0/0/0' if i == 1 else '1000/1000/1000')])
report = front(capture, 500, 3000, owner)
assert report['status'] == 'CPU_FRONT_BUFFER_ONLY' and report['totals']['accepted'] == 2
assert report['totals']['fallback'] == 2 and report['recent']['cost_us']['p95'] == 80
assert front(capture, 1500, 3000, owner)['recent'] is None
assert front(capture, 2100, 3000, owner)['status'] == 'INSUFFICIENT_SAMPLES'
reject(front, capture, 500, 3000, dict(gen=2, client=3))
reject(front, [capture[0].replace('src=17179869182', 'src=1'), *capture[1:]], 500, 3000, owner)
reject(front, [capture[0].replace('complete=1', 'complete=2'), *capture[1:]], 500, 3000, owner)
reject(front, capture[:-1]+[capture[-1].replace('angle=270', 'angle=90')], 500, 3000, owner)
reject(front, capture[:-1]+[capture[-1].replace('fallback=3', 'fallback=1')], 500, 3000, owner)
print('PASS CPU front store timing, fallback accounting, stale ring and owner remap checks scanout=UNMEASURED')
