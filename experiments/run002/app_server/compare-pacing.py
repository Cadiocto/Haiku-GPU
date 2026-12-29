#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Compare identical BView workloads, or measure video cadence on a validated TL17 scene."""
import argparse
from bisect import bisect_right
import json
from pathlib import Path
import re
import runpy

HERE = Path(__file__).resolve().parent
DESK = runpy.run_path(str(HERE/'compare-desktop.py'))
AX = runpy.run_path(str(HERE.parents[2]/'tests/run002-tl17/metrics.py'))
require = DESK['require']
COUNTERS = ('accepted', 'failed', 'empty', 'fallback', 'pixels', 'partial')
SPLIT = ('batches', 'cpu_rects', 'cpu_opaque_px')
REUSE = ('keeps', 'kept_px', 'guard_frames', 'guard_B', 'cleared_B')


def check_reuse(values, verified):
    keeps, pixels, frames, guards, clear = (values[k] for k in REUSE)
    size = 1920*1200*4
    require(0 <= 2049*keeps <= pixels <= size//4*keeps
            and 0 <= frames <= verified and 0 <= clear <= (2*size//3)*verified
            and (2*size-2*size//3)*frames <= guards <= (2*size-4)*frames
            and guards+clear >= 2*size*frames and guards % 4 == clear % 4 == 0,
            'impossible layer reuse counts')


def check_split(values, verified):
    batches, rects, pixels = (values[k] for k in SPLIT)
    require(0 <= batches <= verified and batches <= rects <= 240*batches
            and rects <= pixels <= 1920*1200*batches, 'impossible fragmented layer counts')


def front_log(log, begin, end):
    rows = []
    marker = 'app_server TL18 frame_front '
    clock = layers = split = reuse = None
    for line in log.splitlines():
        if 'app_server TL18 frame_clock ' in line:
            clock = DESK['fields'](line.split('app_server TL18 frame_clock ', 1)[1],
                                   'at_us angle requests complete')
            layers = split = reuse = None
        elif 'app_server TL18 frame_layers ' in line:
            layers = DESK['fields'](line.split('app_server TL18 frame_layers ', 1)[1],
                                    'requests verified pixels gather_B complete')
        elif 'app_server TL18 frame_split ' in line:
            require(split is None and layers is not None, 'duplicate or orphan split report')
            split = DESK['fields'](line.split('app_server TL18 frame_split ', 1)[1],
                                   'batches cpu_rects cpu_opaque_px complete')
        elif 'app_server TL18 frame_reuse ' in line:
            require(reuse is None and split is not None, 'duplicate or orphan reuse report')
            reuse = DESK['fields'](line.split('app_server TL18 frame_reuse ', 1)[1],
                                   'keeps kept_px guard_frames guard_B cleared_B complete')
        elif marker in line:
            row = DESK['fields'](line.split(marker, 1)[1],
                                 'at_us epoch angle accepted failed empty fallback pixels partial '
                                 'n first_us last_us cost_us gap_us', ('cost_us', 'gap_us'))
            if not begin <= row['at_us'] <= end:
                clock = layers = split = reuse = None
                continue
            require(clock and layers and clock['at_us'] == row['at_us']
                    and row['angle'] == clock['angle'] and clock['complete'] == layers['complete']
                    and 0 <= layers['verified'] <= layers['requests'] <= clock['requests']
                    and layers['verified'] <= clock['complete'] <= clock['requests']
                    and layers['pixels'] >= layers['verified'] and layers['gather_B'] >= 0,
                    'orphan or mismatched front report')
            require(row['epoch'] > 0 and row['angle'] in (90, 270)
                    and all(row[k] >= 0 for k in COUNTERS) and row['pixels'] >= row['accepted']
                    and 0 <= row['first_us'] <= row['last_us'] <= row['at_us']
                    and row['n'] == min(row['accepted'], 120), 'front identity or counts')
            for k in ('cost_us', 'gap_us'):
                text = row[k]
                require(re.fullmatch(r'[0-9]{1,20}/[0-9]{1,20}/[0-9]{1,20}', text), 'quantiles')
                values = list(map(int, text.split('/')))
                require(values == sorted(values) and values[-1] <= row['last_us']
                        and (row['n'] >= (2 if k == 'gap_us' else 1) or not any(values)),
                        'invalid quantiles')
                row[k] = dict(zip(('p50', 'p95', 'p99'), values))
            row['layers'] = layers
            if split is not None:
                require(split['complete'] == layers['complete'], 'mismatched split sequence')
                check_split(split, layers['verified'])
            row['split'] = split
            if reuse is not None:
                require(reuse['complete'] == layers['complete']
                        and (not reuse['keeps'] or layers['verified']), 'mismatched reuse sequence')
                check_reuse(reuse, layers['verified'])
            row['reuse'] = reuse
            row['window_begins_before_test'] = bool(row['n'] and row['first_us'] < begin)
            if rows:
                old = rows[-1]
                require((split is None) == (old['split'] is None), 'missing split report')
                require((reuse is None) == (old['reuse'] is None), 'missing reuse report')
                if reuse is not None:
                    check_reuse({k: reuse[k] - old['reuse'][k] for k in REUSE},
                                layers['verified'] - old['layers']['verified'])
                if split is not None:
                    check_split({k: split[k] - old['split'][k] for k in SPLIT},
                                layers['verified'] - old['layers']['verified'])
                require(row['at_us'] > old['at_us'] and row['angle'] == old['angle']
                        and row['epoch'] == old['epoch']
                        and all(row[k] >= old[k] for k in COUNTERS + ('first_us', 'last_us'))
                        and all(layers[k] >= old['layers'][k] for k in layers)
                        and row['pixels'] - old['pixels'] >= row['accepted'] - old['accepted'],
                        'reversed counters, remap or rotation change')
                if row['accepted'] == old['accepted']:
                    require(all(row[k] == old[k] for k in ('pixels', 'first_us', 'last_us', 'cost_us', 'gap_us')),
                            'samples changed without a completed store')
                elif row['accepted'] - old['accepted'] >= 120:
                    require(row['first_us'] >= old['at_us'], 'stale front window')
            rows.append(row)
            clock = layers = split = reuse = None
    require(len(rows) >= 2, 'need two complete front reports during the candidate run')
    first, last = rows[0], rows[-1]
    elapsed = last['at_us'] - first['at_us']
    delta = {k: last[k] - first[k] for k in COUNTERS}
    # Older captures have no split counters. Do not invent a zero CPU cost.
    remainder = None if first['split'] is None else {
        k: last['split'][k] - first['split'][k] for k in SPLIT}
    reused = None if first['reuse'] is None else {
        k: last['reuse'][k] - first['reuse'][k] for k in REUSE}
    return dict(front_buffer_updates_hz=round(delta['accepted'] * 1000000 / elapsed, 4),
                span_us=elapsed, totals=delta, windows=rows, split_delta=remainder, reuse_delta=reused,
                layers_delta={k: last['layers'][k] - first['layers'][k] for k in last['layers']})


def pixels(rc2, candidate):
    require(not rc2.samefile(candidate), 'two separate pixel reports required')
    parse = runpy.run_path(str(HERE/'view-report.py'))['parse']

    def report(path):
        with path.open('rb') as stream:
            return parse(stream.read(1024).decode('ascii'))

    base, new = report(rc2), report(candidate)
    same = all(base[k] == new[k] for k in ('width', 'height'))
    return dict(scope='BVIEW_RGB_TEXT_ONLY', scanout='UNMEASURED', matching_rgb_reports=True,
                samples_per_run=17, pixels_per_run=1740800, bgr_fnv64='971b60326d5a6d41',
                rc2=base, candidate=new, same_dimensions=same,
                sync_delta_us={k: new['sync_us'][k]-base['sync_us'][k] for k in base['sync_us']} if same else None)


def desktop(rc2, candidate, log):
    # Both sides must use --server. --cpu can still pass through the
    # compositor on a candidate and cannot stand in for the installed RC2.
    _, base = DESK['run'](rc2, 'view')
    steps, new = DESK['run'](candidate, 'view')
    require(all(base[k] == new[k] for k in ('w', 'h', 'count', 'period_us')), 'unmatched modes or scenes')
    front = front_log(log, steps[0]['start_us'], steps[-1]['end_us'])
    waits = DESK['snapshots'](log, steps[0]['start_us'], steps[-1]['end_us'], new['period_us'])
    require([a[0]['at_us'] for a in waits] == [r['at_us'] for r in front['windows']],
            'missing compositor or front reports')
    identity = ('gen', 'client', 'src', 'dst')
    previous = None
    for item, window in zip(waits, front['windows']):
        t = item[2]
        require(all(0 <= t[k] <= t['return_us'] for k in ('work_us', 'wait_us'))
                and t['work_us'] + t['wait_us'] <= t['return_us']
                and all(0 <= t[k] <= 120 for k in ('timeout', 'other', 'retrace', 'damage_n', 'over'))
                and 0 <= t['long_gaps'] <= 119, 'inconsistent wake batch')
        window['compositor_cpu_pct_one_core'] = None
        if previous is not None:
            v, old = item[1], previous[1]
            now, before = t['return_us'], previous[2]['return_us']
            require(now > before and t['work_us'] + t['wait_us'] <= now - before
                    and all(v[k] >= old[k] for k in v if k not in identity)
                    and all(old[k] == 0 or old[k] == v[k] for k in identity)
                    and all(item[3][k] >= x for k, x in previous[3].items()),
                    'reversed counters, overlapping batches or changed frame binding')
            cpu, last_cpu = t['main_cpu_total_us'], previous[2]['main_cpu_total_us']
            if min(cpu, last_cpu) >= 0:
                require(cpu >= last_cpu, 'compositor CPU reset')
                window['compositor_cpu_pct_one_core'] = DESK['percent'](cpu - last_cpu, now - before)
        previous = item
        window['compositor_wait_us_last_120'] = item[2]['wait_us']
        window['compositor_work_us_last_120'] = item[2]['work_us']
        window['wait_timeout_last_120'] = item[2]['timeout']
        window['wake_to_return_us_last_120'] = list(map(int, t['wake_to_return_us'].split('/')))
        window['over_period_last_120'] = t['over']
        window['gap95_us_last_120'] = t['gap95_us']
    front['frame_control_delta'] = {k: waits[-1][1][k]-waits[0][1][k] for k in waits[0][1] if k not in identity}
    front['queue_delta'] = {k: waits[-1][3][k]-waits[0][3][k] for k in waits[0][3]}
    return dict(scope='BVIEW_AND_FRONT_BUFFER_TEXT_ONLY', scanout='UNMEASURED',
                rc2=base, candidate=new, candidate_front=front,
                sync_delta_us={k: new['sync_us'][k] - base['sync_us'][k] for k in base['sync_us']})


def cadence(pts, stamps, shown):
    """stamps relative to the first PTS. Every index denotes exactly one refresh."""
    require(pts and pts[0] == 0 and all(a < b for a, b in zip(pts, pts[1:])), 'PTS timeline')
    require(stamps and len(shown) == len(stamps) and stamps[0] >= 0 and stamps[-1] >= pts[-1]
            and all(a < b for a, b in zip(stamps, stamps[1:]))
            and all(a <= b for a, b in zip(shown, shown[1:])), 'incomplete timeline or seek')
    due = [bisect_right(pts, t) - 1 for t in stamps]
    require(all(0 <= actual <= target for actual, target in zip(shown, due)), 'early or invalid frame')
    eligible = set(due)
    displayed = set(shown)
    stale = [a < b for a, b in zip(shown, due)]
    repeats = [False] + [a == b for a, b in zip(shown, shown[1:])]
    # A new frame can also be late. Count first appearances after their
    # earliest eligible refresh, even if the frame has caught up by then.
    first_slot = {}
    first_show = {}
    for i, t in enumerate(stamps):
        first_slot.setdefault(due[i], t)
        first_show.setdefault(shown[i], t)
    late = [first_show[i] - first_slot[i] for i in eligible & displayed if first_show[i] > first_slot[i]]
    missing = [i not in displayed for i in sorted(eligible)]
    return dict(source_pictures=len(pts), displayed_pictures=len(displayed), refreshes=len(stamps),
                normal_holds=sum(r and not s for r, s in zip(repeats, stale)),
                late_holds=sum(r and s for r, s in zip(repeats, stale)),
                stale_refreshes=sum(stale), max_stale_refresh_streak=DESK['streak'](stale),
                missed_eligible_frames=sum(missing), max_missed_frame_streak=DESK['streak'](missing),
                no_refresh_slot=len(pts)-len(eligible), late_first_appearances=len(late),
                first_appearance_delay_us=AX['stats'](late),
                content_lag_us=AX['stats'](pts[d]-pts[a] for a, d in zip(shown, due)))


def scene(path, scope, build, session):
    # Bind validation and cadence to a single immutable file snapshot.
    import tempfile
    raw = AX['AU']['read'](path, 128 << 20)
    with tempfile.TemporaryDirectory() as work:
        source = Path(work)/'scene.json'
        source.write_bytes(raw)
        output = AX['scene'](source, scope, build, session)
    for run in json.loads(raw)['runs']:
        data = output['pairs'][run['codec']][run['path']]
        data['cadence'] = cadence(run['pts_us'], [r['at_us']-run['start_us'] for r in run['samples']],
                                 [r['frame'] for r in run['samples']])
    return output


def main():
    parser = argparse.ArgumentParser(description=__doc__, allow_abbrev=False)
    sub = parser.add_subparsers(dest='kind', required=True)
    view = sub.add_parser('desktop')
    for name in ('rc2', 'candidate', 'candidate_log'):
        view.add_argument(name, type=Path)
    view.add_argument('--checks', type=Path, nargs=2, metavar=('RC2_CHECK', 'CANDIDATE_CHECK'))
    pair = sub.add_parser('pixels')
    pair.add_argument('rc2', type=Path)
    pair.add_argument('candidate', type=Path)
    trace = sub.add_parser('scene')
    trace.add_argument('source', type=Path)
    trace.add_argument('--scope', choices=('MODEL', 'TRACE'), required=True)
    trace.add_argument('--expected-build', required=True)
    trace.add_argument('--session', required=True)
    args = parser.parse_args()
    try:
        if args.kind == 'scene':
            data = scene(args.source, args.scope, args.expected_build, args.session)
        elif args.kind == 'pixels':
            data = pixels(args.rc2, args.candidate)
        else:
            data = desktop(args.rc2.read_text(), args.candidate.read_text(),
                           args.candidate_log.read_text(encoding='latin-1'))
            if args.checks:
                pair = pixels(*args.checks)
                require(pair['same_dimensions'] and pair['rc2']['width'] == 1920
                        and pair['rc2']['height'] == 1200, 'unmatched check screen')
                data['pixel_check'] = pair
    except (ValueError, KeyError, TypeError, RecursionError, OSError) as exc:
        parser.exit(2, f'invalid pacing input: {exc}\n')
    print(json.dumps(dict(hardware_verdict='NOT_DETERMINED', **data), indent=2))


if __name__ == '__main__':
    main()
