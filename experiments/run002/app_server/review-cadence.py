# SPDX-License-Identifier: MIT
"""Rebuild the TL18 desktop timing evidence from unmodified ZIP member bytes.

No target executable, Python test helper or reviewer is imported. A return from
Sync and a fenced, rotated CPU store are separate events. Neither is scanout.
"""
import re

N = r'(0|[1-9][0-9]{0,18})'
FRAME = 'app_server TL18 frame_'
SUMMARY = ('N150_SYNC', 'N150_MODE', 'N150_DELIVERY')
RAW = (FRAME+'mode', FRAME+'intervals')


def require(condition, reason):
    if not condition:
        raise ValueError('desktop cadence: '+reason)


def rows(files, name):
    payload = files.get(name, b'')
    require(payload.endswith(b'\n') and b'\r' not in payload and b'\0' not in payload,
            'missing or truncated '+name)
    return payload[:-1].decode('utf-8').split('\n')


def read(pattern, line, label):
    match = re.fullmatch(pattern, line)
    require(match, 'invalid '+label)
    values = tuple(map(int, match.groups()))
    require(all(v < 2**63 for v in values), 'out of range '+label)
    return values


def ranks(values, maximum=False):
    data = sorted(values)
    result = [data[(len(data)*p+99)//100-1] if data else 0 for p in (50, 95, 99)]
    return result+[data[-1]] if maximum else result


def joined(values):
    return '/'.join(map(str, values))


def late_gaps(gaps, period):
    total = longest = run = 0
    for gap in gaps:
        if gap*2 > period*3:
            total += 1
            run += 1
            longest = max(longest, run)
        else:
            run = 0
    return total, longest


def command_run(log, route):
    require(len(log) == 482, 'step count')
    period, = read(f'TL18_RUN route={route} w=960 h=640 count=480 period_us='+N, log[0], route)
    require(1000 <= period <= 100000, 'step period')
    work, gaps, last = [], [], 0
    for i, line in enumerate(log[1:-1]):
        op, pixels = [('copy', 959*639), ('fill', 256*128), ('copy', 959*639),
                      ('batch', 379*32+923*48)][i%4]
        start, end = read(f'TL18_STEP n={i} op={op} pixels={pixels} start_us={N} end_us={N}', line, 'step')
        require(last <= start <= end, 'step order')
        if i:
            gaps.append(end-last)
        else:
            first = start
        last = end
        work.append(end-start)
    require(first < last, 'empty run')
    app_cpu, server_cpu = read(f'TL18_DONE app_cpu_us={N} server_cpu_us={N} bad_rgb=0 moves=480 scanout=UNMEASURED', log[-1], 'end')
    early, rest = ranks(work[:32], True), ranks(work[32:], True)
    late, longest = late_gaps(gaps, period)
    sync = (f'N150_SYNC route={route} max_us={max(work)} max_gap_us={max(gaps)} first_n=32 '
            f'first_us={joined(early)} steady_n=448 steady_us={joined(rest)} ranks=50/95/99/max scanout=UNMEASURED')
    pacing = (f'N150_PACING route={route} count=480 period_us={period} longest_late_gap_run={longest}'
              f' sync_us={joined(ranks(work))} gap_us={joined(ranks(gaps))} copy_us={joined(ranks(work[::2]))}'
              f' fill_us={joined(ranks(work[1::4]))} batch_us={joined(ranks(work[3::4]))} ranks=50/95/99 scanout=UNMEASURED')
    return (first, last, period), [pacing, sync], dict(
        first_32_us=early, steady_448_us=rest, max_us=max(work), max_gap_us=max(gaps),
        gap_us=ranks(gaps, True), gaps=len(gaps), late_gaps=late, longest_late_gap_run=longest,
        span_us=last-first, app_cpu_us=app_cpu, server_cpu_us=server_cpu)


def screen_metrics(log):
    require(len(log) == 2 and log[0] == 'TL18_VIEW_CHECK w=400 h=256 commands=16 samples=17 '
            'rgb_pixels=1740800 bad_rgb=0 bgr_fnv64=971b60326d5a6d41 scanout=UNMEASURED', 'view image')
    data = read('TL18_VIEW_TIMES screen=1920x1200 sync_us='+'/'.join([N]*16)+' read_us='+'/'.join([N]*17),
                log[1], 'view samples')
    require(sum(data[:16]) <= 60000000 and sum(data[16:]) <= 60000000, 'view sample duration')
    sync, reads = ranks(data[:16]), ranks(data[16:])
    return ('N150_SCREEN logical=1920x1200 sample=400x256 sync_n=16 read_n=17 '
            f'sync_us={joined(sync)} read_us={joined(reads)} ranks=50/95/99 '
            'rgb32_read_B=6963200 bad_rgb=0 scanout=UNMEASURED'), dict(sync_us=sync, read_us=reads)


def front_window(stream, at, angle):
    epoch, seq, failed, empty, fallback, written, partial, count, first, last, *cost = read(
        f'front at_us={at} epoch={N} angle={angle} accepted={N} failed={N} empty={N} fallback={N} '
        f'pixels={N} partial={N} n={N} first_us={N} last_us={N} cost_us={N}/{N}/{N} gap_us={N}/{N}/{N}',
        next(stream, ''), 'front')
    require(epoch > 0 and angle in (90, 270) and seq <= written and count == min(seq, 120)
            and first <= last <= at and cost[0] <= cost[1] <= cost[2] <= last
            and (count or written == last == 0), 'front sample')
    h, v, khz = read(f'mode at_us={at} epoch={epoch} angle={angle} panel=1200x1920 logical=1920x1200 '
                     f'pitch_B=4800 rgb32=1 flip=0 active=1200x1920 totals={N}x{N} kHz={N} '
                     'interlaced=0 scanout=UNMEASURED', next(stream, ''), 'mode')
    require(1200 <= h < 65536 and 1920 <= v < 65536 and 0 < khz < 2**32
            and 1000 <= (h*v*1000+khz//2)//khz <= 100000, 'mode period')
    gaps = []
    for i in range(1, count, 16):
        gaps.extend(read(f'intervals at_us={at} first={i} us='+'/'.join([N]*min(16, count-i)),
                         next(stream, ''), 'intervals'))
    require(next(stream, None) is None, 'duplicate front data')
    require(first+sum(gaps) == last and ranks(gaps) == cost[3:], 'front endpoints or gap ranks')
    return epoch, seq, failed, empty, fallback, written, partial, count, first, last, cost, h, v, khz, gaps


def stores(log, bounds=None):
    if bounds:
        start, end, period = bounds
    # Match the exact chronological groups in ReportDesktopTraffic. Other
    # compositor messages and the kernel can interleave with the snapshot.
    labels = ('total', 'timing', 'clock', 'layers', 'front', 'mode', 'intervals')
    prefixes = tuple(FRAME+key for key in labels)
    groups, owners = [], set()
    for line in log:
        if line.startswith('N150_BCS_WORK '):
            hit = re.match(f'N150_BCS_WORK gen={N} client={N} ', line)
            require(hit, 'invalid kernel identity')
            owners.add(tuple(map(int, hit.groups())))
        if line.startswith(prefixes):
            row = line[len(FRAME):]
            if row.startswith('total '):
                groups.append([])
            require(groups, 'orphan front record')
            groups[-1].append(row)
        else:
            require(not any(key in line for key in RAW), 'malformed front marker')
    old, previous, identity = {}, None, None
    samples = []
    last_clock = -1
    for group in groups:
        require(len(group) >= 3, 'incomplete snapshot')
        total, timing, clock = group[:3]
        at, angle, requests, complete = read(f'clock at_us={N} angle={N} requests={N} complete={N}', clock, 'clock')
        require(last_clock < at and timing.startswith('timing '), 'snapshot order')
        last_clock = at
        # Outside the run the compositor can have no rotated stores yet.
        # Check any available raw data, but never include it in the verdict.
        selected = bounds is not None and start <= at <= end
        if not selected:
            if len(group) > 4:
                front_window(iter(group[4:]), at, angle)
            continue
        require(len(group) >= 6, 'incomplete front snapshot')
        layers = group[3]
        (epoch, seq, failed, empty, fallback, written, partial, count,
         first, last, cost, h, v, khz, gaps) = front_window(iter(group[4:]), at, angle)
        keys = ('gen client src dst submit complete ctl exec verified fill copy batch pixels '
                'upload_B read_B commit_B requests declined invalid offline failed').split()
        counters = dict(zip(keys, read('total'+''.join(' '+k+'='+N for k in keys), total, 'owner')))
        gen, client = counters['gen'], counters['client']
        dest = (client+1)*2**32-1
        require(gen > 0 and 0 < client < 2**32 and (counters['src'], counters['dst']) == (dest-1, dest)
                and counters['submit'] == complete == counters['complete'] == counters['verified']
                and complete <= counters['exec'] <= counters['ctl'] and counters['failed'] == 0
                and counters['fill']+counters['copy']+counters['batch'] == complete
                and complete+counters['declined'] == requests == counters['requests']
                and counters['upload_B'] <= counters['commit_B'] == counters['read_B'] == counters['pixels']*4
                and counters['pixels'] >= complete, 'owner or transfer counters')
        elapsed, p50, p95, p99, maximum = read(
            f'timing sampled={complete} total_us={N} n={min(120, complete)} p50_us={N} p95_us={N} '
            f'p99_us={N} max_us={N}', timing, 'transfer timing')
        require(p50 <= p95 <= p99 <= maximum <= elapsed <= at, 'transfer durations')
        asked, done, pixels, gather = read(f'layers requests={N} verified={N} pixels={N} gather_B={N} '
                                           f'complete={complete}', layers, 'layers')
        require(done <= asked <= requests and done <= complete and done <= pixels <= counters['pixels']
                and gather%4 == 0, 'layer counts')
        require((h*v*1000+khz//2)//khz == period, 'mode and command period disagree')
        current = gen, client, epoch, angle, h, v, khz
        require(identity is None or identity == current, 'mapping, owner or timing changed')
        identity = current
        counters.update(accepted=seq, written=written, failed_stores=failed, fallback=fallback,
                        empty=empty, partial=partial, elapsed=elapsed, gather=gather, at=at)
        if previous:
            require(previous['at'] < at and all(previous[key] <= counters[key] for key in counters)
                    and elapsed-previous['elapsed'] <= at-previous['at']
                    and written-previous['written'] >= seq-previous['accepted'], 'counter change')
        times, t = {}, first
        for offset in range(count):
            if offset:
                t += gaps[offset-1]
            key = seq-count+offset+1
            require(old.get(key, t) == t and (not previous or key in old or t >= previous['at']),
                    'changed or stale front timestamps')
            times[key] = t
        old, previous = times, counters
        samples.append(counters)
    if bounds is None:
        return
    require(len(samples) >= 2, 'missing snapshots')
    require(not owners or owners == {(gen, client)}, 'foreign kernel owner')
    base = samples[0]
    diff = {k: counters[k]-value for k, value in base.items()}
    require(diff['complete'] >= 120 and diff['accepted'] >= 120 and first >= base['at'], 'insufficient recent data')
    millihz = (khz*1000000+h*v//2)//(h*v)
    late, longest = late_gaps(gaps, period)
    expected = [
        f'N150_COPIES scope=app_server gen={gen} client={client} seq={base["complete"]}/{complete} '
        f'snapshots={len(samples)} span_us={diff["at"]} upload_B={diff["upload_B"]} read_B={diff["read_B"]} '
        f'commit_B={diff["commit_B"]} layer_gather_B={diff["gather"]} front_store_B={4*diff["written"]} '
        f'declined={diff["declined"]} client_total_us={diff["elapsed"]} client_last_120_us={p50}/{p95}/{p99} ranks=50/95/99',
        f'N150_FRONT epoch={epoch} angle={angle} accepted={diff["accepted"]} failed={diff["failed_stores"]} '
        f'fallback={diff["fallback"]} empty={diff["empty"]} partial_px={diff["partial"]} recent_n=120 '
        f'cost_us={joined(cost[:3])} gap_us={joined(cost[3:])} ranks=50/95/99 scanout=UNMEASURED',
        f'N150_MODE epoch={epoch} angle={angle} panel=1200x1920 logical=1920x1200 pitch_B=4800 rgb32=1 '
        f'totals={h}x{v} kHz={khz} nominal_mHz={millihz} period_us={period} refresh=UNMEASURED scanout=UNMEASURED',
        f'N150_DELIVERY scope=CPU_ROTATED_STORES recent_n=120 first_us={first} last_us={last} '
        f'max_gap_us={max(gaps)} late_gaps={late} longest_late_gap_run={longest} scanout=UNMEASURED']
    # Counter deltas cover all app_server clients of this desktop owner
    # during the sampled interval. The 120 recent stores are a separate set.
    transfers = dict(span_us=diff['at'], requests=diff['requests'], completed=diff['complete'],
                     completed_fraction=diff['complete']/diff['requests'], declined=diff['declined'],
                     invalid=diff['invalid'], offline=diff['offline'], upload_B=diff['upload_B'],
                     read_B=diff['read_B'], commit_B=diff['commit_B'], layer_gather_B=diff['gather'],
                     front_store_B=4*diff['written'], accepted=diff['accepted'],
                     failed_stores=diff['failed_stores'], fallback=diff['fallback'])
    return expected, dict(status='NOMINAL', epoch=epoch, angle=angle, panel=[1200, 1920], logical=[1920, 1200],
                          pitch_B=4800, totals=[h, v], pixel_kHz=khz, nominal_mHz=millihz, period_us=period), dict(
        status='CPU_ROTATED_STORES', gen=gen, client=client, recent_n=120, first_us=first, last_us=last,
        gap_us=cost[3:], max_gap_us=max(gaps), late_gaps=late, longest_late_gap_run=longest,
        gaps=len(gaps), app_server=transfers)


def evaluate_capture(files):
    """Use only the independent desktop run, ignoring any later mixed workload."""
    report = dict(status='NOT_OBSERVED', hardware_verdict=None, scanout='UNMEASURED', refresh='UNMEASURED',
                  sync=dict(status='NOT_OBSERVED'), mode=dict(status='NOT_OBSERVED'),
                  delivery=dict(status='NOT_OBSERVED'))
    payload = files.get('metrics.txt', b'')
    raw = files.get('desktop.log', b'')
    marked = any(key.encode() in raw for key in RAW)
    if not any(key.encode() in payload for key in SUMMARY) and not marked:
        return report
    metrics = rows(files, 'metrics.txt') if payload else []
    for row in metrics:
        require(all(marker not in row or row.startswith(marker+' ') for marker in SUMMARY), 'malformed summary')
    sync = [row for row in metrics if row.startswith(('N150_PACING', 'N150_SYNC', 'N150_SCREEN'))]
    front = [row for row in metrics if row.startswith(('N150_COPIES', 'N150_FRONT', 'N150_MODE', 'N150_DELIVERY'))]
    # The Live command may legitimately decline one half. Partial successful
    # summaries, duplicates and a simultaneous success and refusal are errors.
    has_sync = bool(sync and sync != ['N150_PACING status=BLOCKED'])
    has_front = bool(front and front != ['N150_COPIES status=BLOCKED'])
    require([row for row in metrics if row.startswith(('N150_PACING', 'N150_SYNC', 'N150_SCREEN',
                                                       'N150_COPIES', 'N150_FRONT', 'N150_MODE', 'N150_DELIVERY'))]
            == sync+front, 'summary order')
    if marked and not has_front:
        stores(rows(files, 'desktop.log'))
    if not has_sync and not has_front:
        return report
    bounds, view_rows, view = command_run(rows(files, 'server.log'), 'view')
    if has_sync:
        (begin, end, period), cpu_rows, cpu = command_run(rows(files, 'cpu.log'), 'cpu_bitmap')
        require(begin < end < bounds[0] and period == bounds[2], 'overlapping runs or mismatched periods')
        screen, rgb = screen_metrics(rows(files, 'view.log'))
        require(sync == cpu_rows+view_rows+[screen], 'Sync metrics mismatch')
        require(not marked or front, 'missing delivery result')
        report['screen'] = dict(scope='BSCREEN_LOGICAL', ranks=['p50', 'p95', 'p99'], **rgb)
        report['sync'] = dict(status='SYNC_RETURNS', period_us=period, ranks=['p50', 'p95', 'p99', 'max'],
                              cpu_bitmap=cpu, view=view)
    if has_front:
        require(sync, 'missing pacing result')
        if 'before.log' in files:
            require(raw.startswith(files['before.log']), 'desktop prefix')
        if 'kernel.log' in files:
            require(files['kernel.log'].startswith(raw), 'kernel prefix')
        expected, mode, delivery = stores(rows(files, 'desktop.log'), bounds)
        require(front == expected, 'front metrics mismatch')
        report.update(mode=mode, delivery=delivery)
    report['status'] = 'RECORDED'
    return report
