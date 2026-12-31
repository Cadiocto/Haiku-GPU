# SPDX-License-Identifier: MIT
"""Check one private N150Player two-window run and its kernel log extension.

The result describes consistency and CPU-side intervals only. Neither screen
readback nor completion samples establish scanout or independent Y/UV accuracy.
"""
from pathlib import Path
import re
import runpy

PTS = (0, 33000, 67000, 100000, 133000, 167000, 200000, 233000)
N = r'(0|[1-9][0-9]{0,19})'
P = r'([1-9][0-9]{0,9})'
HEX = '([0-9a-f]{8})'
FRAME = re.compile('N150_PLAYER_FRAME n=([0-7]) pts_us='+N+' read_us='+N+' decoded_us='+N
                   +' move_us='+N+' due_us='+N+' sync_us='+N+' checked_us='+N
                   +' second_us='+N+' done_us='+N+' bgr_fnv64=([0-9a-f]{16})')
WINDOW = re.compile('N150_PLAYER_WINDOW clip=h264-ip request=(cpu|avc-copy) frames=8 eof=1 '
                    'release=1 closed=1 moves=16 copies=8 fills=4 batches=4 video_rgb=294912 '
                    'desktop_rgb=4915200 bad_rgb=0 late=([0-8]) begin_us='+N+' end_us='+N
                    +' scanout=UNMEASURED hardware_verdict=NONE')
VD0 = ('N150_BCS_VD0_', 'N150_VCS_SAMPLE', 'N150_BOARD_BIND', 'N150_MEDIA_RETURN')


def require(ok, reason):
    if not ok:
        raise ValueError('mixed: '+reason)


def ranks(values):
    ordered = sorted(values)
    return {'p'+str(q): ordered[(q*len(values)+99)//100-1] for q in (50, 95, 99)}


def player(rows):
    # The pinned BMediaTrack writes its normal end-of-stream status to
    # stderr. Preserve unrelated diagnostics outside the player records.
    trailer = re.fullmatch('suite_pid='+P, rows[-1])
    require(trailer and int(trailer[1]) < 2**31 and
            not any('suite_pid=' in s or 'unresolved_pid=' in s for s in rows[:-1]),
            'ambiguous or unresolved player process')
    pid = int(trailer[1])
    data = [s for s in rows if 'N150_' in s]
    require(len(data) in (9, 11), 'extra or missing player record')
    final = WINDOW.fullmatch(data[-1])
    require(final, 'missing window result')
    mode, late, begin, end = final.groups()
    late, begin, end = map(int, (late, begin, end))
    require(begin < end < 2**63 and end-begin < 10000000, 'session deadline')
    worker = None
    if mode == 'avc-copy':
        opened = re.fullmatch('N150_MEDIAKIT open=OK codec=AVC_IP worker='+P+' output=RAM submit=NOT_RUN',
                              data[0])
        require(len(data) == 11 and opened and int(opened[1]) < 2**31 and int(opened[1]) != pid
                and data[1] == 'N150_MEDIAKIT source=private-va frames=8 ram_bytes=442368 close=OK',
                'private copy worker not confirmed')
        worker = int(opened[1])
    else:
        require(len(data) == 9, 'media worker during CPU run')
    last = begin
    hashes, reads, syncs, offsets, checks = set(), [], [], [], []
    for i, line in enumerate(data[-9:-1]):
        row = FRAME.fullmatch(line)
        require(row, 'malformed frame')
        n, pts, read, decoded, move, due, sync, checked, second, done = map(int, row.groups()[:-1])
        if not i:
            origin = decoded+10000
        require(n == i and pts == PTS[i] and due == origin+pts, 'frame order, PTS or deadline')
        require(last <= read <= decoded <= move <= sync <= checked <= second <= done <= end
                and sync >= due and second >= due+16667, 'frame clock or desktop interval')
        last = done
        hashes.add(row[11])
        reads.append(decoded-read)
        syncs.append(sync)
        offsets.append(sync-due)
        checks.append(checked-sync)
    require(len(hashes) == 8 and late == sum(x > 33333 for x in offsets), 'repeated RGB or late count')
    return dict(request=mode, path='CPU' if mode == 'cpu' else 'VA', pid=pid, worker=worker,
                frames=8, moves=16, copies=8, fills=4, batches=4, bad_rgb=0, late=late,
                video_rgb=294912, desktop_rgb=4915200, observed_only=True,
                begin_us=begin, end_us=end, duration_us=end-begin, scanout='UNMEASURED',
                read_frames_us=ranks(reads), sync_delay_us=ranks(offsets),
                video_readback_us=ranks(checks), sync_gap_us=ranks([b-a for a, b in zip(syncs, syncs[1:])]),
                max_read_frames_us=max(reads), max_sync_delay_us=max(offsets),
                max_readback_us=max(checks), max_sync_gap_us=max(b-a for a, b in zip(syncs, syncs[1:])))


def pictures(turn, gen, file_id, start, stop, proof):
    # RING 0, CACHE 0/0 and 0/1, pictures, CACHE 1/0 and 1/1, RING 1, BACK.
    require(len(turn) == 7+stop-start and proof['epoch'] == gen
            and proof['serial'] == proof['csb_id'] == stop, 'VD0 turn or serial')
    dim = '256 height=144' if start else '128 height=80'
    previous = None
    for i, line in enumerate(turn[3:-4], 1):
        serial = start+i
        m = re.fullmatch(f'N150_VCS_SAMPLE gen={gen} file={file_id} seq={i} target={P} '
                         f'serial={serial} id={serial} csb=(2|8194) el={HEX} mfx={HEX} '
                         f'conceal={HEX} width={dim}', line)
        require(m, 'AVC sample order, dimensions or tag')
        target = int(m[1])
        require(target < 2**32-1 and target != previous and (start or target == 21+i%2),
                'invalid or overlapping AVC target')
        previous = target
        el, error, concealed = (int(s, 16) for s in m.groups()[2:])
        require(el & 1 and not el & ((1 << 30) | (1 << 7) | (15 << 1) | (15 << 17))
                and (not el & 0xc000 or (el & 0x8000 and not el & 0x3000))
                and not (error & 0xfbff or concealed & 0xffff), 'AVC completion status')
        if serial == stop:
            require(el == proof['el_after'], 'AVC terminal status differs from STOP')


def returned(line, gen, stop):
    m = re.fullmatch(f'N150_MEDIA_RETURN gen={gen} profile=1024 team={P} file={P} '
                     f'last={stop} stop={stop} returned=1', line)
    require(m and int(m[1]) < 2**31 and int(m[2]) < 2**32, 'media release')
    return tuple(map(int, m.groups()))


def continuation(kernel, fresh, gen, client, player_pid, worker):
    path = Path(__file__).resolve().parents[3]/'media/check-vd0-observation.py'
    require(path.is_file(), 'missing VD0 parser')
    api = runpy.run_path(str(path))
    probe, old = api['observe_pair'](kernel)
    prior = [s for s in kernel if any(tag in s for tag in VD0)]
    require(len(prior) == 27 and prior[10].startswith(f'N150_BOARD_BIND gen={gen} client={client} '),
            'wrong board or missing prior samples')
    old_pid, old_file = returned(prior[-1], gen, 11)
    pid, file_id = returned(fresh[-1], gen, 19)
    require(pid == worker and old_pid not in (pid, player_pid) and client < old_file < file_id,
            'worker mismatch or reused media file')
    # Reuse the production STOP/cache decoder with the retained receipt
    # from the first two turns. A cold third turn must never be accepted.
    new = api['_observe']([r for r in fresh if api['PREFIX'] in r], old)
    pictures(prior[:10], gen, client, 0, 3, probe)
    pictures(prior[11:-1], gen, old_file, 3, 11, old)
    pictures(fresh[:-1], gen, file_id, 11, 19, new)
    return dict(file=file_id, prior_file=old_file, prior_worker=old_pid, parked_serial=19,
                samples=8, profile=1024, ram_bytes=442368, vd0=new)


def review_mixed(rows, kernel, extended, gen, client, status):
    """Return observed request, worker and nearest-rank window timings or raise ValueError."""
    require(type(status) is int and status == 0, 'nonzero player exit')
    require(type(gen) is int and 0 < gen < 2**64 and type(client) is int and 0 < client < 2**32,
            'invalid display identity')
    for lines in (rows, kernel, extended):
        require(isinstance(lines, (tuple, list)) and 0 < len(lines) <= 20000 and all(
            isinstance(s, str) and len(s) <= 8192 and not any(c in s for c in '\0\n\r')
            for s in lines), 'invalid input lines')
    require(list(extended[:len(kernel)]) == list(kernel), 'kernel log discontinuity')
    result = player(rows)
    fresh = []
    previous = (0, 0, 0, 0)
    baseline = previous
    before_media = previous
    samples_before = samples_after = 0
    require(any(s.startswith('N150_BCS_WORK ') for s in kernel), 'missing original BCS owner')
    for i, row in enumerate(extended):
        if 'N150_BCS_WORK' in row:
            m = re.fullmatch(f'N150_BCS_WORK gen={gen} client={client} seq={N} fills={N} '
                             f'copies={N} regions={N} verified=1', row)
            require(m, 'BCS owner changed')
            counters = tuple(map(int, m.groups()))
            require(counters[0] > previous[0] and all(a <= b < 2**64 for a, b in zip(previous, counters)),
                    'BCS sequence or counters reversed')
            require(not fresh or fresh[-1].startswith('N150_MEDIA_RETURN '), 'BCS during VD0 handoff')
            previous = counters
            if i < len(kernel):
                baseline = before_media = counters
            elif not fresh:
                before_media = counters
                samples_before += 1
            else:
                samples_after += 1
        elif i >= len(kernel):
            if any(tag in row for tag in VD0):
                fresh.append(row)
            else:
                require(not any(tag in row for tag in ('N150_VCS', 'N150_MEDIA', 'N150_PEER',
                        'N150_RCS', 'N150_IRIS', 'N150_BCS', 'N150_RENDER', 'DMAR FAULT',
                        'stream_lost=1', 'binding_lost=1', 'paused=1', 'returned=0')),
                        'unexpected peer, owner change or fault')
                if row.startswith(('app_server TL18 frame_total', 'app_server N150_WINDOW_BLT')):
                    binding = f' gen={gen} client={client} '
                    require((row.startswith('app_server TL18 frame_total'+binding)
                             and row.endswith(' failed=0'))
                            or row.startswith('app_server N150_WINDOW_BLT'+binding),
                            'display binding mismatch')
    result.update(gen=gen, client=client)
    # BCS_WORK is an untimestamped cumulative receipt sampled between two
    # immutable kernel logs. Pre- and post-turn deltas are observations of
    # the snapshot extension, not independently timed work or attribution
    # to this player's 16 operations. No concurrent GPU claim is made.
    fields = ('seq', 'fills', 'copies', 'regions')
    def counters(values):
        return dict(zip(fields, values))
    def delta(start, end):
        return counters(tuple(b-a for a, b in zip(start, end)))
    result['bcs_snapshot'] = dict(scope='UNTIMESTAMPED_CUMULATIVE_RECEIPTS',
        baseline=counters(baseline), final=counters(previous),
        extension_delta=delta(baseline, previous),
        observations_before_media=samples_before, observations_after_return=samples_after,
        observed_before_media_delta=delta(baseline, before_media) if fresh else None,
        after_return_delta=delta(before_media, previous) if fresh else None,
        gpu_overlap='NOT_MEASURED', player_attribution='NOT_MEASURED')
    if result['request'] == 'cpu':
        require(not fresh, 'fresh VD0 activity during CPU run')
    else:
        require(len(fresh) == 16, 'missing or repeated VD0 turn')
        result.update(continuation(kernel, fresh, gen, client, result['pid'], result['worker']))
    return result
