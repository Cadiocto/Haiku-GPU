#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Offline controls. Every scene sample is synthetic, including the latch."""
import argparse
import copy
import json
from pathlib import Path
import runpy
import subprocess
import sys
import tempfile

if not __debug__:
    raise SystemExit('enable assertions')
TOOL = Path(__file__).with_name('metrics.py')
API = runpy.run_path(str(TOOL))
EVIDENCE = API['ROOT'] / 'evidence'
MODEL = API['AU']['MODEL']
SID = '1234567890abcdef' * 2


def model_run(index, codec, path):
    start = (index + 1) * 1000000
    run = dict(codec=codec, path=path, start_us=start, clip_sha256=str(index // 2 + 1) * 64,
               pts_us=[0, 41667, 83334, 125001, 166668], samples=[])
    candidate = path == 'candidate'
    actions = {0: 'move', 1: 'scroll', 2: 'resize', 8: 'fullscreen', 11: 'restore'}
    last = -1
    for i, frame in enumerate([0, 0, 0, 1, 1, 2, 2, 2, 3, 3, 4, 4]):
        if candidate and frame == 2:
            frame = 1
        at = start + i * 16667 + 100
        hold = candidate and i == 5
        present = i + 1 - int(candidate and i >= 5)
        screen, gl, video = present + 100, present + 200, frame + 1
        jobs = {}
        if not hold:
            for e, surface, delta in [('RCS0', gl, 70), ('VCS', video, 80), ('BCS0', screen, 35)]:
                if e == 'VCS' and frame == last:
                    continue
                jobs[e] = dict(id=i + 1, surface=surface, submit_us=at - delta, done_us=at - delta + 20)
                if not candidate:
                    jobs[e] = 'cpu'
                elif i == 8 and e == 'VCS':
                    jobs[e] = 'fallback_timeout'
        run['samples'].append(dict(vblank=index * 60 + i, at_us=at, latch='synthetic', present=present,
                                   frame=frame, screen_surface=screen, gl_surface=gl, video_surface=video,
                                   jobs=jobs, cpu_us=i * (4000 if candidate else 8000), audio_pts_us=at - start,
                                   action=actions.get(i), input_us=at - 95 if i in actions else None,
                                   reason='queue_wait' if hold else None,
                                   integrity='corrupt' if hold else 'ok'))
        last = frame
    return run


def model():
    data = dict(scope='MODEL', build=MODEL, session=SID, resolution='1920x1080',
                mode_us=16667, script_sha256='5' * 64, runs=[])
    for codec in API['CODECS']:
        for path in ('cpu', 'candidate'):
            data['runs'].append(model_run(len(data['runs']), codec, path))
    return data


def cli(*args, reject=False):
    p = subprocess.run([sys.executable, '-B', TOOL, *args], text=True, capture_output=True)
    if reject:
        assert p.returncode == 2 and not p.stdout and p.stderr.startswith('invalid '), p
        return
    assert p.returncode == 0, p.stderr
    result = json.loads(p.stdout)
    assert result['hardware_verdict'] == 'NOT_DETERMINED'
    return result


def app_controls(tmp, fixture):
    original = EVIDENCE / 'TL17-AX/app-fixture.log'
    lines = original.read_text().splitlines()
    if fixture:
        assert [x for x in fixture.read_text().splitlines() if x.startswith('app_server TL16 ')] == lines
    a = cli('app', fixture or original, '--source', 'fixture')
    assert a['scope'] == 'MODEL' and a['panel'] == 'NOT_RUN' and a['fallback_pct'] is None
    samples = a['batches']
    assert [s['mode_us'] for s in samples] == [20000, 16667] and not samples[1]['compositor_cpu_pct']
    assert samples[1]['wake_to_return_us'] == [60, 16563, 16563, 16563] and samples[1]['timeout'] == 40
    path = tmp / 'app.log'
    expanded = lines + [lines[2].replace('1316939', '1416939').replace('total_us=100', 'total_us=25100'),
                        lines[3].replace('cpu_scroll_px=0', 'cpu_scroll_px=512')]
    path.write_text(''.join('syslog: ' + x + '\n' for x in expanded))
    b = cli('app', path, '--source', 'syslog')
    assert b['scope'] == 'TEXT_ONLY' and b['batches'][-1]['compositor_cpu_pct'] == 25
    assert b['batches'][-1]['queue_delta']['cpu_scroll_px'] == 512
    old = [x.partition(' scrolls=')[0] for x in lines]
    path.write_text('\n'.join(old) + '\n')
    assert 'scrolls' not in cli('app', path, '--source', 'syslog')['batches'][0]['queue']
    broken = [lines[:-1], lines[1:], lines + lines[-1:], lines * 2, lines[:2] + old[2:],
              [x.replace('timeout=40', 'timeout=41') for x in lines],
              [lines[0], lines[1].replace('ioctl=0', 'ioctl=1'), *lines[2:]],
              [x.replace('60/16563', '17000/16563') for x in lines]]
    for data in broken:
        path.write_text('\n'.join(data) + '\n')
        cli('app', path, '--source', 'fixture', reject=True)
    print(f'PASS staged app_server fixture, 2 x 120 returns, no panel claim, old queue accepted, {len(broken)} rejected')


def scene_controls(tmp, save):
    data = model()
    source = tmp / 'scene.json'
    args = ('scene', source, '--scope', 'MODEL', '--expected-build', MODEL, '--session', SID)
    source.write_text(json.dumps(data) + '\n')
    if save:
        save.write_bytes(source.read_bytes())
    report = cli(*args)
    assert report['scope'] == 'MODEL' and len(report['pairs']) == 4
    for pair in report['pairs'].values():
        cpu, candidate = pair['cpu'], pair['candidate']
        assert cpu['normal_video_repeats'] == 7 and not cpu['dropped_frames'] and cpu['fallback_pct'] is None
        assert cpu['engine_us']['BCS0'] is None and pair['cpu_delta_points'] == -23.9995
        assert candidate['panel_hz'] == 59.9988 and candidate['present_us']['worst'] == 33334
        assert candidate['normal_video_repeats'] == 5 and len(candidate['late_video_repeats']) == 3
        assert candidate['dropped_frames'] == [2] and candidate['missed_updates'] == 1
        assert candidate['stops'][0]['duration_us'] == 33334 and candidate['stops'][0]['resumed']
        assert candidate['final_refresh_ok'] and len(candidate['integrity_issues']) == 1
        assert candidate['input_to_panel_us']['p95'] == 95 and candidate['av_abs_us']['p99'] == 75102
        assert candidate['fallback_pct'] == 3.8462 and candidate['engine_us']['VCS']['n'] == 3
    mutations = [
        ('missing AV1', lambda d, r, s: d['runs'].pop()),
        ('wrong profile', lambda d, r, s: d.update(scope='TRACE')),
        ('wrong session', lambda d, r, s: d.update(session='a' * 32)),
        ('forged PASS', lambda d, r, s: d.update(hardware='PASS')),
        ('unmatched clip', lambda d, r, s: r.update(clip_sha256='8' * 64)),
        ('bad PTS', lambda d, r, s: r['pts_us'].__setitem__(1, 0)),
        ('vblank hole', lambda d, r, s: s.pop(2)),
        ('fake latch', lambda d, r, s: s[0].update(latch='panel')),
        ('lost timeout', lambda d, r, s: s[8]['jobs'].update(VCS='cpu')),
        ('unbound surface', lambda d, r, s: s[0].update(video_surface=77)),
        ('missing completion', lambda d, r, s: s[0]['jobs']['VCS'].pop('done_us')),
        ('stale job', lambda d, r, s: s[1]['jobs']['BCS0'].update(id=1)),
        ('premature submit', lambda d, r, s: s[0]['jobs']['BCS0'].update(submit_us=r['start_us'])),
        ('after latch', lambda d, r, s: s[1]['jobs']['BCS0'].update(done_us=s[2]['at_us'])),
        ('lost input', lambda d, r, s: s[1].update(input_us=None)),
        ('CPU reset', lambda d, r, s: s[8].update(cpu_us=0)),
        ('audio reset', lambda d, r, s: s[7].update(audio_pts_us=0)),
        ('lost stop', lambda d, r, s: s[5].update(reason=None)),
        ('incomplete trace', lambda d, r, s: s.__delitem__(slice(9, None))),
    ]
    for label, change in mutations:
        broken = copy.deepcopy(data)
        run = broken['runs'][1]
        change(broken, run, run['samples'])
        source.write_text(json.dumps(broken) + '\n')
        cli(*args, reject=True)
    source.write_text('{"scope":"MODEL",' + json.dumps(data)[1:] + '\n')
    cli(*args, reject=True)
    print(f'PASS MODEL 4 codec pairs, 24/60 cadence, 1 missed latch, 1 drop, 3 late repeats, '
          f'1/26 fallback, {len(mutations) + 1} rejected')


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--app-log', type=Path)
    parser.add_argument('--write-model', type=Path)
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as work:
        tmp = Path(work)
        app_controls(tmp, args.app_log)
        r = cli('playback', EVIDENCE / 'TL17-AN')
        runs = r['runs']
        assert r['scope'] == 'HOST_RAM' and r['speaker'] == r['panel'] == r['engines'] == 'NOT_RUN'
        assert len(runs) == 21 and sum(x['frames'] for x in runs) == 4410 and sum(x['dropped'] for x in runs) == 285
        assert sum(len(x['pauses']) for x in runs) == 7 and sum(x['injected_stalls'] for x in runs) == 7
        print('PASS HOST_RAM validated TL17-AN, 21 runs, 4410 frames, 285 drops, 7 pauses, 7 injected stalls')
        assert all(len(run['late_frames']) == run['dropped'] for run in runs)
        summary = {k: v for k, v in runs[0].items() if k != 'late_frames'}
        print('HOST_RAM h264_8 round 0', json.dumps(summary, sort_keys=True))
        scene_controls(tmp, args.write_model)


if __name__ == '__main__':
    main()
