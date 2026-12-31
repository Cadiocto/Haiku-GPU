#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Relate sampled app_server window receipts to the manual tests in N150-Results.zip.

This supplements review-suite.py. Times end at the dispatch return, before any
CPU fallback and before scanout. Never infer concurrent engines or frame rate.
"""
import argparse
from dataclasses import dataclass
import json
from pathlib import Path
import re
import runpy
import struct
import zipfile

ROOT = Path(__file__).resolve().parents[2]
OWNER = ROOT/'experiments/run002/research/tl18-coordination/owner-13'
suite = runpy.run_path(str(OWNER/'review-suite.py'))
mixed = runpy.run_path(str(OWNER/'mixed.py'))
require, lines, N, P = (suite[key] for key in ('require', 'lines', 'N', 'P'))
ROUTE = 'app_server TL18 frame_window_route '
PACING = 'app_server TL18 frame_pacing '
FORMAT = re.compile(ROUTE + f'team={P} sample={P} start_us={N} end_us={N} kind=(copy|fill|batch|move) '
                    f'pixels={P} gen={N} client={N} complete={N} verified=([01]) deferred=([01]) cpu=([01])')
PACE = re.compile(PACING + f'at_us={P} main_cpu_us=(-1|0|[1-9][0-9]{{0,18}}) n=120 mode_us={N} '
                  f'wake_us={N}/{N}/{N} gap95_us={N} over={N} long_gaps={N} retrace={N} timeout={N} other={N}')


@dataclass(frozen=True)
class Event:
    team: int
    sample: int
    start: int
    end: int
    kind: str
    pixels: int
    gen: int
    client: int
    seq: int
    verified: int
    deferred: int
    cpu: int


def events(rows, owner):
    used = set()
    for row in rows:
        if not row.startswith(ROUTE.rstrip()):
            continue
        match = FORMAT.fullmatch(row)
        require(match, 'malformed window marker')
        event = Event(*(s if i == 4 else int(s) for i, s in enumerate(match.groups())))
        e = event
        require(e.team < 2**31 and e.sample < 2**32 and (e.sample <= 32 or not e.sample % 120)
                and e.start <= e.end < 2**63 and 4096 <= e.pixels <= 16*1920*1200
                and e.cpu+e.verified == 1 and e.deferred <= e.cpu, 'invalid route or timing')
        bound = (e.gen, e.client) == (owner['gen'], owner['client']) and 0 < e.seq < 2**64
        require(bound or (e.cpu and not e.deferred and not (e.gen or e.client or e.seq)),
                'window binding mismatch')
        if e.verified:
            require(e.seq not in used, 'reused completion')
            used.add(e.seq)
        yield event


def summarize(batch, covered):
    pixels = sum(e.pixels for e in batch)
    cpu = sum(e.cpu for e in batch)
    cpu_pixels = sum(e.pixels for e in batch if e.cpu)
    costs = [e.end-e.start for e in batch]
    return dict(samples=len(batch), verified=sum(e.verified for e in batch),
                covered_by_kernel_sequence=sum(e.verified and e.seq <= covered for e in batch),
                cpu_selected=cpu, deferred=sum(e.deferred for e in batch),
                route_pixels=pixels, cpu_selected_pixels=cpu_pixels,
                cpu_selected_ops_fraction=cpu/len(batch) if batch else None,
                cpu_selected_pixels_fraction=cpu_pixels/pixels if pixels else None,
                # Route selection is not measured CPU utilization: even
                # verified engine operations retain CPU housekeeping.
                cpu_utilization='NOT_MEASURED_BY_ROUTE',
                dispatch_us=mixed['ranks'](costs) if costs else None,
                dispatch_max_us=max(costs) if costs else None)


def pacing(rows, begin, end):
    selected, previous = [], 0
    for row in rows:
        if not row.startswith(PACING.rstrip()):
            continue
        match = PACE.fullmatch(row)
        require(match, 'malformed pacing marker')
        at, cpu, mode, p50, p95, p99, gap, over, gaps, retrace, timeout, other = map(int, match.groups())
        require(previous < at < 2**63 and cpu < 2**63 and p50 <= p95 <= p99 <= at
                and mode < 2**63 and gap <= at and over <= 120 and gaps <= 120
                and retrace+timeout+other == 120, 'invalid pacing')
        # A first snapshot in the interval may include 119 earlier wakes.
        if begin <= previous < at <= end:
            selected.append(dict(return_us=at, main_cpu_us=cpu, mode_us=mode,
                                 wake_us=[p50, p95, p99], gap95_us=gap, over=over,
                                 long_gaps=gaps, retrace=retrace, timeout=timeout, other=other))
        previous = at
    return selected


def sync_returns(cpu, view, metrics):
    # Rebuild from TL18_STEP endpoints, independently of the Live binary.
    parse = runpy.run_path(str(ROOT/'experiments/run002/app_server/compare-desktop.py'))['run']
    reported = [row for row in metrics if row.startswith('N150_SYNC')]
    expected, result, period = [], {}, None
    for route, log in [('cpu_bitmap', cpu), ('view', view)]:
        steps, meta = parse('\n'.join(log), route)
        require(len(steps) == 480 and (period is None or period == meta['period_us']), 'desktop count or period')
        period = meta['period_us']
        work = [step['end_us']-step['start_us'] for step in steps]
        gaps = [b['end_us']-a['end_us'] for a, b in zip(steps, steps[1:])]

        def ranks(values):
            ordered = sorted(values)
            return [ordered[(len(values)*p+99)//100-1] for p in (50, 95, 99, 100)]
        first, rest = ranks(work[:32]), ranks(work[32:])
        expected.append(f'N150_SYNC route={route} max_us={max(work)} max_gap_us={max(gaps)} '
                        f'first_n=32 first_us={"/".join(map(str, first))} steady_n=448 '
                        f'steady_us={"/".join(map(str, rest))} ranks=50/95/99/max scanout=UNMEASURED')
        result[route] = dict(max_us=max(work), max_gap_us=max(gaps), first_32_us=first, steady_448_us=rest)
    require(not reported or reported == expected, 'Sync metrics mismatch')
    return dict(period_us=period, ranks=['p50', 'p95', 'p99', 'max'], live_report=bool(reported), **result)


def delivery(rows, windows, period, metrics):
    """Match each row of the ring to its chronological endpoints and mode."""
    prefix = 'app_server TL18 frame_'
    mode = re.compile(prefix + f'mode at_us={P} epoch={P} angle={P} panel=1200x1920 logical=1920x1200 '
                      f'pitch_B=4800 rgb32=1 flip=0 active=1200x1920 totals={P}x{P} kHz={P} '
                      'interlaced=0 scanout=UNMEASURED')
    observed = [row for row in metrics if row.startswith(('N150_MODE', 'N150_DELIVERY'))]
    raw = []
    for row in rows:
        if row.startswith((prefix+'mode', prefix+'intervals')):
            time = re.match(prefix + '(?:mode|intervals) at_us='+P+' ', row)
            require(time and int(time[1]) < 2**63, 'malformed front timestamp')
            if windows[0]['at_us'] <= int(time[1]) <= windows[-1]['at_us']:
                raw.append(row)
    if not raw:
        require(not observed, 'display summary without records')
        return dict(status='NOT_OBSERVED')
    stream = iter(raw)
    previous = {}
    previous_time = 0
    timing = None
    for window in windows:
        at, epoch, angle = window['at_us'], window['epoch'], window['angle']
        found = mode.fullmatch(next(stream, ''))
        require(found, 'missing or malformed display mode')
        stamp, generation, rotation, h, v, khz = map(int, found.groups())
        require((stamp, generation, rotation) == (at, epoch, angle) and 1200 <= h < 65536
                and 1920 <= v < 65536 and 0 < khz < 2**32 and (h*v*1000+khz//2)//khz == period,
                'mode identity or display period')
        require(timing is None or timing == (h, v, khz), 'mode changed')
        timing = h, v, khz
        count, seq = window['n'], window['accepted']
        gaps = []
        for i in range(1, count, 16):
            size = min(count-i, 16)
            fields = re.fullmatch(prefix + f'intervals at_us={at} first={i} us=' + '/'.join([N]*size),
                                  next(stream, ''))
            require(fields, 'incomplete interval data')
            gaps.extend(map(int, fields.groups()))
        t = window['first_us']
        current = {}
        for i in range(count):
            if i:
                t += gaps[i-1]
            key = seq-count+1+i
            require(previous.get(key, t) == t and (key in previous or t >= previous_time), 'stale front store')
            current[key] = t
        require(t == window['last_us'], 'incorrect final front timestamp')
        ordered = sorted(gaps)
        for p in (50, 95, 99):
            rank = ordered[(len(gaps)*p+99)//100-1] if gaps else 0
            require(rank == window['gap_us']['p'+str(p)], 'front quantile mismatch')
        previous, previous_time = current, at
    require(next(stream, None) is None, 'duplicate front data')
    millihz = (khz*1000000+h*v//2)//(h*v)
    result = dict(total=[h, v], pixel_khz=khz, nominal_mHz=millihz, pitch_B=4800,
                  refresh='UNMEASURED', scanout='UNMEASURED', live_report=bool(observed))
    if (seq-windows[0]['accepted'] < 120 or window['first_us'] < windows[0]['at_us']
            or window['layers']['complete']-windows[0]['layers']['complete'] < 120):
        require(not observed, 'insufficient recent samples')
        return dict(status='INSUFFICIENT_SAMPLES', **result)
    late = streak = longest = 0
    for gap in gaps:
        if gap > period+period//2:
            late += 1
            streak += 1
            longest = max(streak, longest)
        else:
            streak = 0
    first, last = window['first_us'], window['last_us']
    expected = [
        f'N150_MODE epoch={epoch} angle={angle} panel=1200x1920 logical=1920x1200 pitch_B=4800 rgb32=1 '
        f'totals={h}x{v} kHz={khz} nominal_mHz={millihz} period_us={period} refresh=UNMEASURED scanout=UNMEASURED',
        f'N150_DELIVERY scope=CPU_ROTATED_STORES recent_n=120 first_us={first} last_us={last} '
        f'max_gap_us={max(gaps)} late_gaps={late} longest_late_gap_run={longest} scanout=UNMEASURED']
    require(not observed or expected == observed, 'display summary mismatch')
    return dict(status='CPU_ROTATED_STORES', max_gap_us=max(gaps), late_gaps=late,
                longest_late_gap_run=longest, recent_n=120, **result)


def front_updates(rows, begin, end, owner, period=None, metrics=()):
    # Independent checks of front, layer, split and reuse counters already
    # exist for the long desktop run. Reuse them without treating a 120-entry
    # ring overlapping the start as percentiles for this interval.
    sequences = []
    destination = (owner['client']+1)*2**32-1
    total = re.compile(f"app_server TL18 frame_total gen={owner['gen']} client={owner['client']} "
                       f"src={destination-1} dst={destination} submit={P} complete={P} ctl={N} "
                       f"exec={N} verified={P} .* failed=0")
    bound = None
    for row in rows:
        if row.startswith('app_server TL18 frame_total '):
            bound = total.fullmatch(row)
        if row.startswith('app_server TL18 frame_front '):
            stamp = re.match('app_server TL18 frame_front at_us='+N+' ', row)
            require(stamp, 'malformed front timestamp')
            if begin <= int(stamp[1]) <= end:
                require(bound, 'foreign or unpaired front sample')
                submit, complete, controls, issued, verified = map(int, bound.groups())
                require(submit == complete == verified == issued <= controls < 2**64, 'incomplete front binding')
                sequences.append(complete)
            bound = None
    if len(sequences) < 2:
        return dict(status='INSUFFICIENT_SAMPLES', samples=len(sequences))
    parse = runpy.run_path(str(ROOT/'experiments/run002/app_server/compare-pacing.py'))['front_log']
    report = parse('\n'.join(rows), begin, end)
    windows = report.pop('windows')
    require([entry['layers']['complete'] for entry in windows] == sequences, 'ambiguous front reports')
    last = windows[-1]
    measured = None
    if last['n'] >= 2 and not last['window_begins_before_test']:
        measured = dict(n=last['n'], first_us=last['first_us'], last_us=last['last_us'],
                        cost_us=last['cost_us'], gap_us=last['gap_us'])
    if period is not None:
        report['delivery'] = delivery(rows, windows, period, metrics)
    return dict(status='CPU_FRONT_BUFFER_ONLY', samples=len(sequences), epoch=last['epoch'],
                angle=last['angle'], recent=measured, **report)


def match_player(rows, samples, previous_seq, covered):
    # Reuse the independent PTS, RGB hash, readback and worker checks, then
    # pair the two actual desktop.step() calls with their own Sync intervals.
    player = mixed['player'](rows)
    team = player['pid']
    sequence = previous_seq
    ordered = []
    for row in rows:
        frame = mixed['FRAME'].fullmatch(row)
        if not frame:
            continue
        i = int(frame[1])
        for a, b, op, size in [(4, 5, 'copy', 959*639),
                               (8, 9, 'batch' if i % 2 else 'fill',
                                379*32+923*48 if i % 2 else 256*128)]:
            begin, end = int(frame[a]), int(frame[b])
            hits = [e for e in samples if e.team == team and begin <= e.start <= e.end <= end
                    and e.kind == op and e.pixels == size]
            require(len(hits) == 1, 'missing or ambiguous player window event')
            e = hits[0]
            require(not ordered or (ordered[-1].end <= e.start and ordered[-1].sample+1 == e.sample),
                    'player event order')
            if e.seq:
                require(e.seq >= sequence+e.verified, 'stale window sequence')
                sequence = e.seq
            ordered.append(e)
    require(len(ordered) == 16, 'missing window operations')
    return dict(team=team, request=player['request'], **summarize(ordered, covered))


def bounds(files, name):
    rows = lines(files, name)
    require(len(rows) == 482, 'step count')
    a = re.fullmatch(f'TL18_STEP n=0 op=copy pixels={959*639} start_us={N} end_us={N}', rows[1])
    b = re.fullmatch(f'TL18_STEP n=479 op=batch pixels={379*32+923*48} start_us={N} end_us={N}', rows[-2])
    require(a and b and int(a[1]) <= int(a[2]) < int(b[1]) <= int(b[2]) < 2**63, 'step timing')
    return int(a[1]), int(b[2])


def analyze(path, build):
    audit = suite['review'](path, build)
    files, digest = suite['read_zip'](path)
    require(audit['archive_sha256'] == digest, 'archive changed')
    require('owner' in audit and audit['owner']['gen'] > 0, 'missing verified owner')
    owner = audit['owner']
    cpu, cpu_end = bounds(files, 'cpu.log')
    start, end = bounds(files, 'server.log')
    require(cpu_end < start, 'stale desktop interval')
    kernel = lines(files, 'kernel.log')
    initial = lines(files, 'before.log')
    desktop = lines(files, 'desktop.log')
    require(desktop[:len(initial)] == initial and kernel[:len(desktop)] == desktop, 'log continuity')
    window = list(events(kernel, owner))
    ordinary = [e for e in window if start <= e.start <= e.end <= end]
    require(ordinary, 'no window dispatches during the desktop run')
    metrics = lines(files, 'metrics.txt')
    sync = sync_returns(lines(files, 'cpu.log'), lines(files, 'server.log'), metrics)
    result = dict(archive_sha256=digest, review_suite=audit['status'], hardware_verdict=None,
                  scanout='NOT_MEASURED', simultaneous_gpu_execution='NOT_MEASURED',
                  click_time='NOT_RECORDED', scope='SAMPLED_DISPATCH_ONLY',
                  before_first_cpu_step=summarize([e for e in window if e.end < cpu], owner['seq']),
                  server_interval=summarize(ordinary, owner['seq']),
                  compositor_120_wake_batches=pacing(kernel, start, end),
                  sync_returns=sync, rotated_front=front_updates(kernel, start, end, owner, sync['period_us'], metrics))
    if 'mixed.log' in files or 'mixed-kernel.log' in files:
        try:
            require('mixed' in audit, 'independent review did not accept the mixed transcript')
            extended = lines(files, 'mixed-kernel.log')
            require(extended[:len(kernel)] == kernel, 'mixed log discontinuity')
            tail = list(events(extended[len(kernel):], owner))
            result['player_interval'] = match_player(lines(files, 'mixed.log'), tail, owner['seq'],
                                                     suite['snapshot'](extended)['seq'])
        except ValueError as exc:
            # Keep separately valid desktop results if the player was blocked.
            result['player_interval'] = dict(status='INCOMPLETE', error=str(exc))
    return result


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('archive', type=Path)
    parser.add_argument('--build')
    args = parser.parse_args()
    try:
        report = analyze(args.archive, args.build)
    except (OSError, ValueError, zipfile.BadZipFile, struct.error, EOFError, NotImplementedError) as exc:
        print(json.dumps(dict(status='INCOMPLETE', error=str(exc), hardware_verdict=None)))
        raise SystemExit(2)
    print(json.dumps(report, indent=2, sort_keys=True))
    complete = report['review_suite'] == 'CONSISTENT' and 'error' not in report.get('player_interval', {})
    raise SystemExit(0 if complete else 1)
