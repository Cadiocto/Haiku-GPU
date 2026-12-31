#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Exercise the fixed H.264 playback transcript and the 3, 11, 19 ticket chain."""
from pathlib import Path
import runpy

review = runpy.run_path(str(Path(__file__).with_name('mixed.py')))['review_mixed']


def player(mode, lag=0):
    rows = []
    if mode == 'avc-copy':
        rows.append('N150_MEDIAKIT open=OK codec=AVC_IP worker=200 output=RAM submit=NOT_RUN')
    rows.append('BMediaTrack::ReadFrames: decoder returned error (end of stream)')
    if mode == 'avc-copy':
        rows.append('N150_MEDIAKIT source=private-va frames=8 ram_bytes=442368 close=OK')
    for i, pts in enumerate((0, 33000, 67000, 100000, 133000, 167000, 200000, 233000)):
        due = 211000+pts
        sync = due+(lag if i == 7 else i)
        second = max(due+16667, sync+200)
        rows.append(f'N150_PLAYER_FRAME n={i} pts_us={pts} read_us={due-10100-i} decoded_us={due-10000} '
                    f'move_us={due-500} due_us={due} sync_us={sync} checked_us={sync+100} '
                    f'second_us={second} done_us={second+300} bgr_fnv64={1000+i:016x}')
    rows += [f'N150_PLAYER_WINDOW clip=h264-ip request={mode} frames=8 eof=1 release=1 closed=1 '
             'moves=16 copies=8 fills=4 batches=4 video_rgb=294912 desktop_rgb=4915200 bad_rgb=0 '
             f'late={int(lag > 33333)} begin_us=200000 end_us=510000 scanout=UNMEASURED hardware_verdict=NONE',
             'suite_pid=199']
    return rows


def turn(file_id, first, last):
    before = 0x8001 if first else 1
    rows = [f'N150_BCS_VD0_RING gen=73 phase=0 mi=00000300 gfx=00000008 el={before:08x} '
            f'ctl=00000000 serial={first} id={first}']
    for phase in (0, 1):
        for i in (0, 1):
            rows.append(f'N150_BCS_VD0_CACHE gen=73 phase={phase} sample={i} mocs3=00000005 '
                        'l3=00100030 pat=00000003/00000001/00000002/00000000 index=3 aux=00000000 pair_ok=1')
        if phase == 0:
            for n in range(1, last-first+1):
                target = 100+n%4 if first else 21+n%2
                dim = '256 height=144' if first else '128 height=80'
                rows.append(f'N150_VCS_SAMPLE gen=73 file={file_id} seq={n} target={target} '
                            f'serial={first+n} id={first+n} csb=8194 el=00008001 '
                            f'mfx=00000000 conceal=00000000 width={dim}')
    rows += ['N150_BCS_VD0_RING gen=73 phase=1 mi=00000300 gfx=00000008 el=00008001 '
             f'ctl=00000000 serial={last} id={last}', f'N150_BCS_VD0_BACK gen=73 proof=1 serial={last} id={last}']
    return rows


def bcs(n):
    return f'N150_BCS_WORK gen=73 client=4 seq={n} fills={n} copies=1 regions={n} verified=1'


cpu, va = player('cpu'), player('avc-copy')
kernel = [bcs(1)] + turn(4, 0, 3) + [bcs(100), 'N150_BOARD_BIND gen=73 client=4 seq=100 iris=1 profiles=1536']
kernel += turn(90, 3, 11) + ['N150_MEDIA_RETURN gen=73 profile=1024 team=120 file=90 last=11 stop=11 returned=1']
new = turn(97, 11, 19) + ['N150_MEDIA_RETURN gen=73 profile=1024 team=200 file=97 last=19 stop=19 returned=1']
full = kernel + new + [bcs(128)]
a = review(cpu, kernel, kernel+[bcs(128)], 73, 4, 0)
assert a['request'] == 'cpu' and a['path'] == 'CPU' and a['worker'] is None and 'vd0' not in a
assert review(cpu, [bcs(1)], [bcs(1)], 73, 4, 0)['pid'] == 199
b = review(va, kernel, full, 73, 4, 0)
assert b['request'] == 'avc-copy' and b['worker'] == 200 and b['file'] == 97 and b['prior_file'] == 90
assert b['vd0']['serial'] == b['parked_serial'] == 19 and b['samples'] == 8
assert b['read_frames_us'] == {'p50': 103, 'p95': 107, 'p99': 107} and b['late'] == 0
assert review(player('cpu', 33333), kernel, kernel, 73, 4, 0)['late'] == 0
assert review(player('cpu', 33334), kernel, kernel, 73, 4, 0)['late'] == 1
assert review(va, kernel, kernel+[r.replace('csb=8194', 'csb=2') for r in new]+[bcs(128)], 73, 4, 0) == b
assert b['bcs_snapshot']['extension_delta'] == dict(seq=28, fills=28, copies=0, regions=28)
assert b['bcs_snapshot']['observations_after_return'] == 1
assert b['bcs_snapshot']['gpu_overlap'] == 'NOT_MEASURED'
assert b['max_sync_gap_us'] == 34001
assert a['bcs_snapshot']['after_return_delta'] is None
before = review(va, kernel, kernel + [bcs(115)] + new + [bcs(128)], 73, 4, 0)['bcs_snapshot']
assert before['observations_before_media'] == before['observations_after_return'] == 1
assert before['observed_before_media_delta']['seq'] == 15 and before['after_return_delta']['seq'] == 13
zero = review(va, kernel, kernel+new, 73, 4, 0)['bcs_snapshot']
assert zero['extension_delta']['seq'] == zero['observations_before_media'] == zero['observations_after_return'] == 0
count = 0


def reject(rows=va, base=kernel, extended=full, gen=73, client=4, status=0):
    global count
    try:
        review(rows, base, extended, gen, client, status)
    except ValueError:
        count += 1
        return
    raise AssertionError((rows, base, extended, gen, client, status))


def replace(rows, old, bad):
    changed = '\n'.join(rows).replace(old, bad, 1).split('\n')
    assert changed != rows, old
    return changed


reject(rows=cpu, base=['no owner'], extended=['no owner'])
reject(rows=cpu, extended=kernel+['app_server TL18 frame_total gen=73 client=4 failed=3'])
reject(rows=cpu, extended=kernel+['app_server N150_WINDOW_BLT gen=72 client=4 seq=1'])
reject(rows=cpu, extended=kernel+['N150_BCS_VD0_UNAVAILABLE gen=73 phase=1'])
reject(rows=cpu, extended=kernel+['N150_MEDIA_RETURN gen=73 profile=1024 team=201 file=97 last=19 stop=19 returned=1'])
reject(rows=cpu, extended=kernel+[bcs(128).replace('client=4', 'client=99')])
reject(rows=cpu, extended=kernel+[bcs(128).replace('verified=1', 'verified=0')])
reject(status=1)
reject(status=124)
reject(status=False)
reject(gen=74)
reject(client=3)
reject(rows=cpu)
reject(extended=kernel)
reject(extended=new)
reject(rows=cpu, extended=kernel[1:])
reject(extended=full+[bcs(128)])
reject(extended=kernel+new[:5]+[bcs(120)]+new[5:])
reject(rows=cpu, extended=kernel+['N150_VCS_IDR rc=0'])
reject(rows=cpu, extended=kernel+['N150_PEER op=65539'])
reject(rows=cpu, extended=kernel+['app_server TL18 compose_cpu stream_lost=1'])
reject(rows=va+['unresolved_pid=199'])
reject(rows=va[:2]+['N150_MEDIAKIT source=cpu reason=unsupported-format codec=h264']+va[2:])
for i, line in enumerate(va):
    if not line.startswith('BMediaTrack'):
        for replacement in ([], [line, line], ['user: '+line], [line+' ']):
            reject(rows=va[:i]+replacement+va[i+1:])
for old, bad in (('worker=200', 'worker=201'), ('worker=200', 'worker=199'), ('suite_pid=199', 'suite_pid=120'),
                 ('suite_pid=199', 'suite_pid=0'), ('suite_pid=199', 'suite_pid=2147483648'),
                 ('close=OK', 'close=FAIL'), ('442368', '442369'), ('pts_us=33000', 'pts_us=33333'),
                 ('read_us=200900', 'read_us=0200900'), ('decoded_us=201000', 'decoded_us=201001'),
                 ('move_us=210500', 'move_us=211001'), ('sync_us=211000', 'sync_us=210999'),
                 ('checked_us=211100', 'checked_us=210999'), ('second_us=227667', 'second_us=227666'),
                 ('done_us=227967', 'done_us=235000'), ('late=0', 'late=1'), ('eof=1', 'eof=0'),
                 ('bad_rgb=0', 'bad_rgb=1'), ('end_us=510000', 'end_us=10200000'),
                 ('00000000000003e9', '00000000000003e8'), ('avc-copy', 'cpu')):
    reject(rows=replace(va, old, bad))
for earlier, part in ((True, kernel), (False, new)):
    def malformed(changed):
        if earlier:
            reject(base=changed, extended=changed+new)
        else:
            reject(extended=kernel+changed)
    for i, row in enumerate(part):
        if row.startswith('N150_BCS_WORK'):
            continue
        malformed(part[:i]+part[i+1:])
        malformed(part[:i]+[row]+part[i:])
        malformed(part[:i]+['prefix '+row]+part[i+1:])
        if i and not part[i-1].startswith('N150_BCS_WORK'):
            malformed(part[:i-1]+[row, part[i-1]]+part[i+1:])
    for old, bad in (('csb=8194', 'csb=1'), ('mfx=00000000', 'mfx=00000001'),
                     ('conceal=00000000', 'conceal=00000001'), ('pair_ok=1', 'pair_ok=0'),
                     ('width=256', 'width=128'), ('seq=1 target=101', 'seq=1 target=102'),
                     ('target=101', 'target=4294967295'), ('returned=1', 'returned=0'),
                     ('id=11', 'id=10'), ('serial=11', 'serial=8'), ('el=00008001', 'el=00008081')):
        malformed(replace(part, old, bad))
for old, bad in (('team=200', 'team=120'), ('el=00008001', 'el=00000001'),
                 ('stop=19', 'stop=18'), ('last=19', 'last=11'), ('serial=19', 'serial=11'),
                 ('id=19', 'id=18'), ('serial=19 id=19 csb=8194 el=00008001',
                                     'serial=19 id=19 csb=8194 el=00000001')):
    reject(extended=kernel+replace(new, old, bad))
reject(extended=kernel+[s.replace('file=97', 'file=90') for s in new])
print(f'PASS mixed transcript model CPU and AVC copy, negatives={count} GPU=NOT_RUN')
