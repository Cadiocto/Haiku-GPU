#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Inspect app_server, RAM playback or a synchronized scene trace offline."""
import argparse
import contextlib
import csv
import io
import json
from pathlib import Path
import re
import runpy
import tempfile

ROOT = Path(__file__).resolve().parents[2] / 'experiments/run002'
HD = runpy.run_path(str(ROOT / 'media/check-playback-hd.py'))
AU = runpy.run_path(str(Path(__file__).with_name('session.py')))
require = HD['require']
ENGINES = ('BCS0', 'RCS0', 'VCS')
CODECS = ('h264', 'hevc', 'vp9', 'av1')
BATCH = ('batches return_us main_cpu_total_us mode_us wake_to_return_us damage_n '
         'damage_to_return95_us gap95_us work_us wait_us retrace timeout other over long_gaps').split()
QUEUE = ('ioctl blt verified_px cpu_px failed upload_B read_B reused_B '
         'scrolls cached_px cpu_scroll_px dropped_scrolls').split()


def stats(values):
    seq = list(values)
    if not seq:
        return None
    # Keep exactly the same nearest ranks as check-playback-hd.
    p = HD['quantiles'](seq)
    return dict(n=len(seq), **dict(zip(('p50', 'p95', 'p99'), map(int, p.split('/')))), worst=max(seq))


def intervals(times):
    require(times == sorted(times), 'presentation clock reset')
    return stats(b - a for a, b in zip(times, times[1:]))


def percent(numerator, denominator):
    return round(100 * numerator / denominator, 4) if denominator else None


def playback(directory):
    # Reuse the original validator, including its corruption and replay tests.
    # Read the same immutable input twice without changing the pinned validator.
    with tempfile.TemporaryDirectory() as work:
        for name in ('frames.csv', 'control.log'):
            (Path(work) / name).write_bytes(AU['read'](directory / name, 16 << 20))
        source = Path(work) / 'frames.csv'
        with contextlib.redirect_stdout(io.StringIO()):
            HD['check'](source)
        with source.open(newline='') as stream:
            rows = [{k: int(v) if k != 'codec' else v for k, v in r.items()} for r in csv.DictReader(stream)]
    runs = []
    for track in HD['TRACKS']:
        for turn in range(3):
            part = [r for r in rows if r['codec'] == track and r['round'] == turn]
            shown = [r['shown_us'] for r in part if r['shown_us'] >= 0]
            elapsed = part[-1]['finish_us'] - part[0]['due_us']
            # No interval across a seek or a codec switch. Explicit user pauses
            # remain visible in raw RAM gaps and have their own duration below.
            runs.append(dict(track=track, round=turn, frames=len(part), shown_ram=len(shown),
                             dropped=len(part) - len(shown), injected_stalls=sum(r['stall'] for r in part),
                             pauses=[dict(frame=r['frame'], duration_us=r['pause_us']) for r in part if r['pause_us']],
                             late_frames=[dict(frame=r['frame'], pts_us=r['pts_us'],
                                               finish_late_us=r['finish_us'] - r['due_us'],
                                               reason='injected' if r['stall'] else 'deadline_miss')
                                          for r in part if r['shown_us'] < 0],
                             ram_gaps_us=intervals(shown), elapsed_us=elapsed,
                             decode_convert_cpu_pct=percent(sum(r['cpu_us'] for r in part), elapsed),
                             projected_pcm_abs_us=stats(abs(r['shown_us'] - r['due_us'] + r['pts_us'] - r['pcm_us'])
                                                        for r in part if r['shown_us'] >= 0)))
    return dict(scope='HOST_RAM', runs=runs, speaker='NOT_RUN', panel='NOT_RUN', engines='NOT_RUN')


def fields(row, names):
    tokens = row.split(' ')
    require([x.partition('=')[0] for x in tokens] == names, 'missing, reordered or duplicate fields')
    result = {}
    for key, token in zip(names, tokens):
        values = token.partition('=')[2].split('/')
        require(len(values) == (4 if key == 'wake_to_return_us' else 1), key)
        for n in values:
            require((n == '-1' and key == 'main_cpu_total_us') or
                    (re.fullmatch(r'0|[1-9][0-9]{0,19}', n) and int(n) < 2**64), 'bad ' + key)
        result[key] = list(map(int, values)) if len(values) > 1 else int(values[0])
    return result


def app(path, source):
    batches = []
    pending = False
    marker = 'app_server TL16 '
    last_cpu = -1
    for line in AU['read'](path, 64 << 20).decode('latin-1').split('\n'):
        if marker not in line:
            continue
        prefix, _, row = line.partition(marker)
        require(not prefix or prefix.endswith((' ', '\t')), 'damaged syslog prefix')
        if row.startswith('queue_total '):
            require(pending, 'orphan or duplicate queue')
            keys = QUEUE if ' scrolls=' in row else QUEUE[:8]
            current = fields(row[len('queue_total '):], keys)
            batches[-1]['queue'] = current
            if len(batches) > 1:
                previous = batches[-2]['queue']
                require(current.keys() == previous.keys() and all(current[k] >= previous[k] for k in current),
                        'counter reset or changed queue schema')
                batches[-1]['queue_delta'] = {k: current[k] - previous[k] for k in current}
            pending = False
            continue
        require(not pending, 'missing queue sample')
        sample = fields(row, BATCH)
        w = sample['wake_to_return_us']
        require(sample['batches'] == sum(sample[k] for k in ('retrace', 'timeout', 'other')) == 120
                and w == sorted(w) and sample['damage_n'] <= 120 and sample['over'] <= 120
                and sample['long_gaps'] <= 119 and (sample['mode_us'] or not (sample['over'] or sample['long_gaps']))
                and (sample['damage_n'] or not sample['damage_to_return95_us']), 'inconsistent batch')
        cpu = sample['main_cpu_total_us']
        require(cpu == -1 or cpu >= last_cpu, 'CPU counter reset')
        if cpu >= 0:
            last_cpu = cpu
        sample['compositor_cpu_pct'] = None
        if batches:
            prev = batches[-1]
            wall = sample['return_us'] - prev['return_us']
            require(wall > 0, 'clock reset or duplicate')
            if sample['mode_us'] == prev['mode_us'] and cpu >= 0 and prev['main_cpu_total_us'] >= 0:
                sample['compositor_cpu_pct'] = percent(cpu - prev['main_cpu_total_us'], wall)
        batches.append(sample)
        pending = True
    require(batches and not pending, 'missing complete app_server batch')
    return dict(scope='MODEL' if source == 'fixture' else 'TEXT_ONLY', batches=batches,
                panel='NOT_RUN', audio='NOT_RUN', engines='NOT_RUN', fallback_pct=None)


def schema(record, columns):
    require(type(record) is dict and set(record) == set(columns.split()), 'expected ' + columns)


def number(n, minimum=0):
    require(type(n) is int and minimum <= n < 2**63, 'invalid integer, timestamp or id')
    return n


def reason(value):
    require(type(value) is str and re.fullmatch('[a-z][a-z0-9_-]{0,63}', value), 'invalid reason')


def run_metrics(run, mode, start_after, scope):
    schema(run, 'codec path clip_sha256 pts_us start_us samples')
    codec, path = run['codec'], run['path']
    require(codec in CODECS and path in ('cpu', 'candidate'), 'unknown codec or path')
    require(re.fullmatch('[0-9a-f]{64}', run['clip_sha256']), 'clip fingerprint')
    pts = run['pts_us']
    require(type(pts) is list and len(pts) >= 2 and pts[0] == 0 and
            all(number(b) > number(a) for a, b in zip(pts, pts[1:])), 'PTS manifest')
    start = number(run['start_us'], start_after + 1)
    ticks = run['samples']
    require(type(ticks) is list and len(ticks) > 1, 'empty trace')
    latencies, skew, actions, dropped, late, stops, fallback, damaged = [], [], [], [], [], [], [], []
    ids = {e: set() for e in ENGINES}
    costs = {e: [] for e in ENGINES}
    shown, video, panel = [], [], []
    normal = due = missed = 0
    prev = None
    for tick in ticks:
        schema(tick, 'vblank at_us latch present frame screen_surface gl_surface video_surface '
                     'jobs cpu_us audio_pts_us action input_us reason integrity')
        require(tick['latch'] == ('synthetic' if scope == 'MODEL' else 'panel'), 'wrong latch source')
        t = number(tick['at_us'], start)
        frame = number(tick['frame'])
        require(frame < len(pts) and pts[frame] <= t - start, 'unknown or premature frame')
        while due + 1 < len(pts) and pts[due + 1] <= t - start:
            due += 1
        for key in ('vblank', 'present', 'screen_surface', 'gl_surface', 'video_surface', 'cpu_us'):
            number(tick[key], int(key.endswith('surface')))
        if prev:
            require(t > prev['at_us'] and tick['vblank'] == prev['vblank'] + 1
                    and tick['cpu_us'] >= prev['cpu_us'] and frame >= prev['frame']
                    and tick['audio_pts_us'] >= prev['audio_pts_us']
                    and tick['present'] - prev['present'] in (0, 1), 'lost sample or reversed counter')
        else:
            require(t - start < mode, 'missing first refresh')
        fresh = not prev or tick['present'] != prev['present']
        changed = not prev or frame != prev['frame']
        if not fresh:
            require(not changed and all(tick[k] == prev[k] for k in ('gl_surface', 'screen_surface')),
                    'different output under a repeated latch')
            missed += 1
        if not changed:
            require(tick['video_surface'] == prev['video_surface'], 'video surface changed on repeat')
            if frame == due:
                normal += 1
            else:
                late.append(dict(at_us=t, frame=frame, due=due, late_us=t - start - pts[due]))
        else:
            dropped.extend(range(prev['frame'] + 1 if prev else 0, frame))
            video.append(t)
        if fresh:
            shown.append(t)
        if tick['action'] is not None:
            action = tick['action']
            require(fresh and action in ('move', 'scroll', 'resize', 'fullscreen', 'restore'), 'invalid input target')
            actions.append(action)
            latencies.append(t - number(tick['input_us'], start))
            require(latencies[-1] >= 0, 'input after scanout')
        else:
            require(tick['input_us'] is None, 'orphan input')
        skew.append(pts[frame] - number(tick['audio_pts_us']))
        require(tick['integrity'] in ('ok', 'corrupt', 'unknown'), 'screen integrity')
        if tick['integrity'] != 'ok':
            damaged.append(dict(at_us=t, status=tick['integrity']))
        delayed = prev and 2 * (t - prev['at_us']) > 3 * mode
        if not fresh or delayed:
            reason(tick['reason'])
            if not stops or stops[-1]['resumed'] or stops[-1]['reason'] != tick['reason']:
                stops.append(dict(at_us=prev['at_us'], reason=tick['reason'], resumed=False))
            stops[-1]['duration_us'] = t - stops[-1]['at_us']
        else:
            require(tick['reason'] is None, 'orphan stop')
        if fresh and stops and not stops[-1]['resumed']:
            stops[-1].update(resumed=True, duration_us=t - stops[-1]['at_us'])
        required = (ENGINES if changed else ENGINES[:2]) if fresh else ()
        schema(tick['jobs'], ' '.join(required))
        completed = {}
        for engine, surface in zip(required, ('screen_surface', 'gl_surface', 'video_surface')):
            job = tick['jobs'][engine]
            if path == 'cpu':
                require(job == 'cpu', 'engine in CPU baseline')
            elif type(job) is str:
                reason(job)
                require(job.startswith('fallback_') and len(job) > 9, 'implicit fallback')
                fallback.append(dict(at_us=t, frame=frame, engine=engine, reason=job))
            else:
                schema(job, 'id surface submit_us done_us')
                job_id = number(job['id'], 1)
                sent = number(job['submit_us'], start)
                done = number(job['done_us'], sent)
                require(job_id not in ids[engine] and number(job['surface'], 1) == tick[surface]
                        and done <= t, 'duplicate, unlinked or unfinished job')
                ids[engine].add(job_id)
                costs[engine].append(done - sent)
                completed[engine] = done
        if 'BCS0' in completed:
            require(all(done <= tick['jobs']['BCS0']['submit_us'] for e, done in completed.items() if e != 'BCS0'),
                    'composite before producer completion')
        panel.append(t)
        prev = tick
    require(actions == ['move', 'scroll', 'resize', 'fullscreen', 'restore'], 'incomplete input sequence')
    require(pts[-1] <= panel[-1] - start, 'trace ends before final due time')
    dropped.extend(range(prev['frame'] + 1, len(pts)))
    elapsed = panel[-1] - panel[0]
    return dict(codec=codec, path=path, elapsed_us=elapsed, panel_hz=round((len(ticks) - 1) * 1e6 / elapsed, 4),
                present_hz=round((len(shown) - 1) * 1e6 / elapsed, 4),
                video_hz=round((len(video) - 1) * 1e6 / elapsed, 4),
                refresh_us=intervals(panel), present_us=intervals(shown), video_us=intervals(video),
                missed_updates=missed, stops=stops, integrity_issues=damaged,
                final_refresh_ok=bool(fresh and frame == due and prev['integrity'] == 'ok'),
                normal_video_repeats=normal, late_video_repeats=late, dropped_frames=dropped,
                input_to_panel_us=stats(latencies), av_abs_us=stats(map(abs, skew)), av_range_us=[min(skew), max(skew)],
                cpu_pct=percent(prev['cpu_us'] - ticks[0]['cpu_us'], elapsed),
                engine_us={e: stats(costs[e]) for e in ENGINES}, fallback=fallback,
                fallback_pct=percent(len(fallback), 2 * len(shown) + len(video)) if path == 'candidate' else None)


def unique(pairs):
    require(len(pairs) == len(dict(pairs)), 'duplicate JSON key')
    return dict(pairs)


def scene(path, scope, build, session):
    data = json.loads(AU['read'](path, 128 << 20), object_pairs_hook=unique)
    schema(data, 'scope build session resolution mode_us script_sha256 runs')
    require(scope == data['scope'] and data['build'] == build and data['session'] == session
            and re.fullmatch('[a-f0-9]{40}', build) and build != '0' * 40
            and re.fullmatch('[a-f0-9]{32}', session) and session != '0' * 32
            and (scope == 'MODEL') == (build == AU['MODEL']), 'wrong identity or provenance')
    require(data['resolution'] == '1920x1080' and re.fullmatch('[a-f0-9]{64}', data['script_sha256']),
            'wrong resolution or workload')
    mode = number(data['mode_us'], 1)
    runs = data['runs']
    require(type(runs) is list and len(runs) == 8, 'expected four matched pairs')
    pairs = {}
    end = -1
    for run in runs:
        result = run_metrics(run, mode, end, scope)
        end = run['samples'][-1]['at_us']
        pair = pairs.setdefault(run['codec'], {})
        require(run['path'] not in pair, 'duplicate path')
        if pair:
            require((run['clip_sha256'], run['pts_us']) == (pair['clip_sha256'], pair['pts_us']),
                    'unmatched CPU reference')
        else:
            pair.update(clip_sha256=run['clip_sha256'], pts_us=run['pts_us'])
        pair[run['path']] = result
    require(len({p['clip_sha256'] for p in pairs.values()}) == 4, 'clip repeated across codecs')
    for pair in pairs.values():
        del pair['pts_us']
        pair['cpu_delta_points'] = round(pair['candidate']['cpu_pct'] - pair['cpu']['cpu_pct'], 4)
    return dict(scope='MODEL' if scope == 'MODEL' else 'TEXT_ONLY', build=build, session=session, pairs=pairs,
                script_sha256=data['script_sha256'], mode_us=mode)


def main():
    parser = argparse.ArgumentParser(description=__doc__, allow_abbrev=False)
    sub = parser.add_subparsers(dest='operation', required=True)
    for operation in ('app', 'playback', 'scene'):
        cli = sub.add_parser(operation, allow_abbrev=False)
        cli.add_argument('path', type=Path)
        if operation == 'app':
            cli.add_argument('--source', choices=('fixture', 'syslog'), required=True)
        if operation == 'scene':
            cli.add_argument('--scope', choices=('MODEL', 'TRACE'), required=True)
            cli.add_argument('--expected-build', required=True)
            cli.add_argument('--session', required=True)
    args = parser.parse_args()
    try:
        if args.operation == 'app':
            result = app(args.path, args.source)
        elif args.operation == 'playback':
            result = playback(args.path)
        else:
            result = scene(args.path, args.scope, args.expected_build, args.session)
    except (ValueError, KeyError, TypeError, OSError, csv.Error, RecursionError) as exc:
        parser.exit(2, f'invalid {args.operation} evidence: {exc}\n')
    print(json.dumps(dict(hardware_verdict='NOT_DETERMINED', **result), indent=2))


if __name__ == '__main__':
    main()
