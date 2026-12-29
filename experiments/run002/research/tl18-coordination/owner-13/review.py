#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Offline review of a filtered Live collection. Never return a hardware verdict or raw log."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import runpy
import subprocess
import sys

BOOT = ['RENKU-N150-' + n + '.txt' for n in ('RUN002', 'EARLY', 'ROUTE')] + ['syslog']
SCENES = {'full': (1920, 1200, 720), 'window': (960, 640, 720), 'long': (1920, 1200, 2400)}
MEDIA = {f'{c}-{fps}' for c in ('h264', 'hevc', 'hevc10', 'vp9', 'av1') for fps in (24, 30, 60)}
GPU = {'qual-vcs', 'qual-ip', 'qual-rcs'}
LOAD = {
    'mesa-loader': 'N150_MESA_LINK=PASS EGL=private DRM=private CONTEXT=none GPU=NOT_RUN',
    'player-loader': 'N150_PLAYER_LINK=PASS claim=idle kit=private ffmpeg=private factory=resolved '
                     'unloaded=1 decoder=NOT_RUN GPU=NOT_RUN',
    'window-loader': 'N150_WINDOW_LINK=PASS EGL=private DRM=private VA=private FFmpeg=private '
                     'context=none hidden_view=1 bitmaps=2 VCS=NOT_RUN GPU=NOT_RUN',
    'mesa-images': 'PASS adapter=softpipe cycles=2 independent_contexts=4 images=8 '
                   'formats=R8UI,RG8UI,R16UI,RG16UI exact_bytes=6534 updates=4 after_destroy=8 '
                   'rejected=24 cpu_upload=1 cpu_readback=1 rcs_receipts=NOT_RUN scanout=NOT_RUN',
}
DRAW = 'cycles=2 contexts=4 frames=32 exact_pixels=35840 resizes=6 stale_refused=32'
COMPUTE = 'cycles=2 compute=2 checked_words=6144'
XOR = [f'SSBO_XOR word=1535 value=0x9e3{x}7c46 unchanged=3071 guards=2048' for x in (7, 6)]
LABELS = MEDIA | GPU | LOAD.keys() | {'view-check', 'mesa-sw', 'mesa-compute-sw',
                                    'iris-draw', 'iris-compute'}
LABELS |= {x + '-' + y for x in ('cpu', 'view') for y in SCENES}


def require(ok):
    if not ok:
        raise ValueError('inconsistent observation')


def small_file(p, limit):
    require(p.is_file() and not p.is_symlink())
    with p.open('rb') as f:
        data = f.read(limit + 1)
    require(0 < len(data) <= limit and data.endswith(b'\n') and b'\0' not in data)
    return data


def inputs(root):
    require(root.is_dir() and not root.is_symlink())
    manifest = small_file(root/'SHA256SUMS', 65536).decode('ascii')
    files = {f.name for f in root.iterdir()} - {'SHA256SUMS'}
    have = {k for k in LABELS if k + '.txt' in files}
    needed = set(BOOT) | {'collection.txt'}
    if have:
        needed.add('boot.sha256')
    for k in have:
        needed.update(k + '.' + x for x in ('txt', 'rc'))
        if k in GPU:
            needed.update((k + '.before', k + '.after'))
    require(files == needed and not {'qual-vcs', 'qual-ip'} <= have)
    rows = {}
    total = 0
    for line in manifest.splitlines():
        digest, _, name = line.partition('  ')
        require(name in needed and name not in rows)
        limit = (16 << 20 if name == 'syslog' or name.endswith(('.before', '.after'))
                 else 16384 if name in BOOT else 4 if name.endswith('.rc') else 4 << 20)
        data = small_file(root/name, limit)
        total += len(data)
        require(total <= 160 << 20 and hashlib.sha256(data).hexdigest() == digest)
        rows[name] = data
    require(rows.keys() == needed)
    require(re.fullmatch(rb'format=TL18-2\nfiltered=1\naccelerant=(intel_extreme_n150|intel_extreme|'
                         rb'framebuffer|vesa|mixed|unknown)\nincomplete=0\n', rows['collection.txt']))
    if have:
        expected = ''.join(hashlib.sha256(rows[k]).hexdigest()+'  '+k+'\n'
                           for k in (BOOT[1], BOOT[0], BOOT[2]))
        require(rows['boot.sha256'] == expected.encode('ascii'))
    return rows, have


def gl(name, lines):
    gpu = name.startswith('iris-')
    compute = 'compute' in name
    target = 'iris-46d4' if gpu else 'softpipe'
    receipts = ('2' if compute else '32') if gpu else 'NOT_RUN'
    require(lines and lines[-1] == f'PASS adapter={target} {COMPUTE if compute else DRAW} '
            f'rcs_receipts={receipts} scanout=NOT_RUN')
    if compute:
        require(lines[:-1:2 if gpu else 1] == XOR)
        if gpu:
            require(len(lines) == 5)
            for row in lines[1:4:2]:
                m = re.fullmatch(r'IRIS_RCS_COMPUTE new_requests=([1-9]\d{0,19}) completed=([1-9]\d{0,19})', row)
                require(m and 1 <= int(m[1]) <= int(m[2]) < 2**64)
    elif gpu:
        require(len(lines) == 33)
        for i, row in enumerate(lines[:-1]):
            m = re.fullmatch(r'IRIS_RCS_FRAME=(\d+) completed=([1-9]\d{0,19}) submitted=(\d+) pixels=(\d+)', row)
            if i % 16 == 0:
                completed = 0
            require(m and int(m[1]) == i + 1 and completed < int(m[2]) == int(m[3]) < 2**64
                    and int(m[4]) == (1024, 1280, 1152, 1024)[i % 16 // 4])
            completed = int(m[2])
    else:
        require(len(lines) == 1)
    return dict(adapter=target, workload='compute' if compute else 'draw',
                client_receipts=receipts, scanout='NOT_RUN', independent_gpu_evidence=False)


TRAFFIC = ('frames VA_bytes GL_bytes bitmap_bytes VA_reads VA_read_bytes VA_upload_bytes '
           'new_pairs updated_pairs').split()
COUNT = r'(0|[1-9]\d{0,19})'
WORKER = re.compile(r'N150_WINDOW result=(0|-?[1-9]\d{0,9}) ' +
                    ' '.join(k + '=' + COUNT for k in TRAFFIC) + ' scanout=UNTESTED')
BVIEW_FIELDS = 'published retained source_px n publish_p95_us publish_p99_us'.split()
BVIEW = re.compile('N150_BVIEW ' + ' '.join(k + '=' + COUNT for k in BVIEW_FIELDS) + ' scanout=UNTESTED')
CLOSE = re.compile(r'N150_MEDIAKIT source=private-va frames=' + COUNT + ' ram_bytes=' + COUNT +
                   r' close=(OK|FAIL)')
FALLBACK = re.compile(r'N150_MEDIAKIT source=cpu reason=(direct-unavailable|unsupported-format) '
                      r'codec=[A-Za-z0-9_]{1,48}')


def bview(record):
    # Every newly allocated bitmap is fully presented at least once.
    # Retention is possible only after both initial publications.
    values = list(map(int, record.groups()))
    published, kept, px, n, p95, p99 = values
    full = min(2, published)
    require(max(values) < 2**64 and kept <= published-full)
    require(full*960*600 + published-kept-full <= px <= (published-kept)*960*600)
    require(n <= min(published, 120) and p95 <= p99 <= 2**63-1)
    if not n:
        require(not p99)
    elif (95*n+99)//100 == (99*n+99)//100:
        require(p95 == p99)
    return dict(zip(BVIEW_FIELDS, values))


def media(lines):
    # A direct worker reports before its parent has reaped it and written
    # source=private-va. A seek may stop/reopen the worker more than once.
    # Neither a zero RAM transfer at the socket nor a GL draw proves VCS.
    require(0 < len(lines) <= 4096)
    out = dict(source='UNKNOWN', VCS='NOT_VERIFIED', scanout='UNTESTED', window_sessions=0,
               close_records=0, failed_workers=0, failed_closes=0, cpu_fallbacks=0,
               decoded_by_client=0, ram_bytes=0, video_timing_verified=False, bview_sessions=[],
               codec_and_profile_verified=False)
    if lines == ['missing_worker_telemetry=1']:
        return out
    totals = dict.fromkeys(TRAFFIC, 0)
    pending = view = None
    reasons = set()
    for row in lines:
        report = BVIEW.fullmatch(row)
        if report:
            require(view is None and pending is None)
            view = bview(report)
            continue
        if view is not None:
            require(WORKER.fullmatch(row))
        fallback = FALLBACK.fullmatch(row)
        if fallback:
            require(pending is None or pending[0] != 0)
            pending = None
            out['cpu_fallbacks'] += 1
            reasons.add(fallback[1])
            continue
        close = CLOSE.fullmatch(row)
        if close:
            n, ram = map(int, close.groups()[:2])
            require(max(n, ram) < 2**64)
            if pending is not None:
                # Direct sends only metadata. Skipped frames can increase
                # received relative to actual window copies.
                require(not ram and n >= pending[1] and (pending[0] == 0 or close[3] == 'FAIL'))
            out['close_records'] += 1
            out['failed_closes'] += close[3] == 'FAIL'
            out['decoded_by_client'] += n
            out['ram_bytes'] += ram
            pending = None
            continue
        worker = WORKER.fullmatch(row)
        require(worker and pending is None)
        rc = int(worker[1])
        values = list(map(int, worker.groups()[1:]))
        require(-(2**31) <= rc < 2**31 and max(values) < 2**64)
        n, va, gl, bitmap, reads, moved, staged, new, updates = values
        # Failed transfers may have read a VA image without uploading or
        # publishing it. A completed worker must account for both paths.
        require(n <= new+updates <= reads and va <= moved and gl <= staged <= moved
                and 0 <= bitmap <= n*960*600*4 and not bitmap % 4)
        if not rc:
            require(n == reads == new+updates and va == moved and gl == staged
                    and new == int(n > 0) and (not n or 0 < gl <= va)
                    and (n or not (va or gl)) and bitmap >= min(n,2)*960*600*4)
        if view is not None:
            require(view['published'] <= n and (rc or view['published'] == n))
            out['bview_sessions'].append(view)
            view = None
        out['failed_workers'] += int(rc != 0)
        out['window_sessions'] += 1
        pending = rc, n
        for key, value in zip(TRAFFIC, values):
            totals[key] += value
    # Legacy workers had no BView line. A new transcript must contain
    # one per worker. Per-session percentiles cannot be averaged.
    require(view is None and len(out['bview_sessions']) in (0, out['window_sessions']))
    require(max(totals.values()) < 2**64 and max(out['decoded_by_client'], out['ram_bytes']) < 2**64)
    out.update(totals)
    out['fallback_reasons'] = sorted(reasons)
    if out['cpu_fallbacks']:
        out['source'] = 'CPU_FALLBACK'
    elif out['failed_workers'] or out['failed_closes']:
        out['source'] = 'WORKER_FAILED'
    elif out['window_sessions']:
        out['source'] = ('DIRECT_COUNTERS' if out['frames'] and not pending and not out['ram_bytes']
                         and out['window_sessions'] == out['close_records'] else 'WINDOW_COUNTERS_ONLY')
    elif out['ram_bytes']:
        out['source'] = 'PRIVATE_VA_RAM'
    elif out['close_records']:
        out['source'] = 'METADATA_ONLY'
    return out


DESKTOP_STAGES = 'owner_module pci_reserve n150_open attach desktop_start desktop_bind'.split()
PRE_DESKTOP = 'cf885fd629e5c62f1627120dd35f82fc81490bf9'
BOARD = 'pci_8086_46d4_1e50_8039=confirmed source=pci.bus_manager matches=1 revision=0'


def probe_profile(blobs, source, model):
    # The Linux M2 fixture supplies only PCI and a synthetic probe marker.
    # Require the full ordered, typed v5 inventory for a real desktop.
    lines = blobs[0].decode('ascii').splitlines()
    end = next(i for i, line in enumerate(lines) if line.startswith("candidate_telemetry="))
    records = lines[:end]
    if model and len(records) == 3:
        return {'inventory': 'MODEL_SHORT'}
    fields = ['RENKU-N150 ', 'efi_boot_inventory=', 'pci_', 'dmar=', 'table_bytes=', 'DRHD=',
              'firmware_scope_', 'drhd[0]:', 'drhd[1]:', 'vtd_snapshot=', 'boot_layout=',
              'protected_dma_ranges=', 'ggtt_scanout_sample=', 'native_pin_selftest=', 'probe_only ']
    require(len(records) == len(fields) and all(line.startswith(prefix)
                                                for line, prefix in zip(records, fields)))
    require(re.fullmatch('efi_boot_inventory=valid records=[1-9][0-9]{0,9} bytes=[1-9][0-9]{0,9} authority=none',
                         records[1]))
    require(records[2] == BOARD and records[3] == 'dmar=confirmed source=ACPICA stage=parsed status=0'
            and re.fullmatch('table_bytes=136 revision=2 flags=05 header_checksum=[0-9a-f]{2}', records[4])
            and records[5] == 'DRHD=2 RMRR=1 address_bits=39'
            and records[6] == 'firmware_scope_0000_00_02_0=confirmed source=DMAR (not an OS attachment)')
    require(records[10] == 'boot_layout=confirmed boot_area=confirmed stride=4800 active_scanout=confirmed')
    require(records[14] == 'probe_only submission_enabled=0 see_candidate_execution=1 blocker_code=6')
    # This helper reads probe rows from the exact complete capture.
    inspector = runpy.run_path(str(source/'experiments/run002/kernel/classify-report.py'))['_probe']
    inspector(blobs[0].decode('ascii'))
    pin = re.fullmatch(r'native_pin_selftest=(\d+) display_owner_module=(\d+) display_owner_state=(\d+) '
                       r'\(no GPU DMA\)', records[13])
    require(pin)
    return dict(inventory='N150_V5', stride=4800, vtd_snapshot=records[9].split()[0].split('=')[1],
                translation_candidate=records[9].split()[1].split('=')[1], pin_test=int(pin[1]),
                owner_module=int(pin[2]), ownership='NOT_PROVED_BY_INVENTORY')


def authorities(log, sid):
    # startDesktop calls reserveIris, then reserveMedia, after successful
    # attach and before panelTrace("desktop_start"). Absence of a message
    # is not evidence that an authority was present or a file was granted.
    phase = False
    result = dict(iris='NOT_OBSERVED', media='NOT_OBSERVED', reference_profiles=None,
                  delegated_at_reservation=None, client_authorized=None)
    route = f'n150_sid={sid} n150_route stage='
    for line in log.splitlines():
        if line.endswith(route+'attach status=0 end'):
            phase = True
        if route+'desktop_start ' in line:
            phase = False
        if not re.search(r'N150_(IRIS|MEDIA)\s', line, re.I):
            continue
        m = re.fullmatch(r'(?:\d{4}-\d\d-\d\d \d\d:\d\d:\d\d )?KERN: (N150_(?:IRIS|MEDIA) .+)', line)
        require(phase and m and result['media'] == 'NOT_OBSERVED')
        body = m[1]
        if body == 'N150_IRIS authority=ready delegated=0':
            require(result['iris'] == 'NOT_OBSERVED')
            result['iris'] = 'REFERENCE_READY'
        elif body == 'N150_IRIS authority=absent delegated=0':
            require(result['iris'] == 'NOT_OBSERVED')
            result['iris'] = 'ABSENT'
        elif body == 'N150_MEDIA authority=absent delegated=0 profiles=0':
            result.update(media='ABSENT', reference_profiles=0)
        else:
            ready = re.fullmatch(r'N150_MEDIA authority=ready reference_profiles=([1-9]\d{0,3}) delegated=0', body)
            require(ready)
            mask = int(ready[1])
            # MediaReference::valid, with native VP9. AVC IDR and I/P
            # form one inseparable private profile. AV1 is not qualified.
            require(not (mask & ~(8 | 16 | 32 | 64 | 1536)) and (mask & 1536) in (0, 1536))
            result.update(media='REFERENCE_READY', reference_profiles=mask)
        result['delegated_at_reservation'] = 0
    return result


def desktop_report(blobs, build, model):
    # The desktop does not register start_once. Its M2 ledger must be empty.
    # Require correlated evidence of the separate canary and first clone.
    run, early, route = [data.decode('ascii').splitlines() for data in blobs[:3]]
    log = blobs[3].decode('latin-1')
    require(run and run[0] == 'RENKU-N150 RUN002 read-only report v5')
    ids = [row for row in run if row.startswith('candidate_session_v1=')]
    require(len(ids) == 1 and re.fullmatch('candidate_session_v1=[a-f0-9]{32}', ids[0]))
    sid = ids[0].partition('=')[2]
    require(sid != '0'*32)
    tag = f'candidate_telemetry=15 build={build} sid={sid}'
    probe = run[:run.index(tag)]
    require(probe.count(BOARD) == 1 and sum(row.startswith('pci_') for row in probe) == 1)
    require(re.fullmatch('probe_only submission_enabled=0 see_candidate_execution=1 blocker_code=[0-9]+',
                         probe[-1]))
    require(not any(row.startswith(('candidate_', 'desktop_', 'capture', 'submission_', 'm2_'))
                    for row in probe))
    require(early == ['capture_stage=early', 'n150_report_exit=0', *probe, tag, ids[0],
                      'candidate_early=NOT_RUN'])
    require(not re.search(r'tl17_(?:scope|service|poll)|n150_session_refused|n150_render:|kernel panic|'
                          r'vt-d fault|dmar fault|<drop>|last message repeated', log, re.I))
    status = []
    for line in log.splitlines():
        if 'n150_sid=' not in line:
            continue
        m = re.fullmatch(r'(?:\d{4}-\d\d-\d\d \d\d:\d\d:\d\d )?KERN: n150_sid=' + sid +
                         r' n150_route stage=([a-z0-9_]+) status=(-?[1-9]\d{0,9}|0) end', line)
        require(m and -(2**31) <= int(m[2]) < 2**31)
        if len(status) >= 6 and m[1] == 'desktop_bind' and m[2] == '0':
            continue
        status.append((m[1], int(m[2])))
    passed = status == [(name, 0) for name in DESKTOP_STAGES]
    legacy = build == PRE_DESKTOP
    if legacy:
        # #136 only bound an empty M2 ledger. No automatic promotion, even
        # if the screen appeared and six route events can be found.
        require(not any(row.startswith(('desktop_profile_', 'm2_job=', 'submission_v1='))
                        for row in run))
        require(all(row.split()[0] == 'candidate_execution=NOT_RUN' for row in run
                    if row.startswith('candidate_execution=')))
        require(route[0] in ('format=renku_route_3', 'format=renku_route_4')
                and 'route_capture=incomplete' in route and route[-1] == 'route_context=end')
        require(all(row in (tag, ids[0]) for row in route if row.startswith('candidate_')))
        complete = False
    else:
        body = [*probe, tag, ids[0], 'candidate_execution=NOT_RUN',
                f'candidate_m2_v3=NOT_RUN build={build}',
                f'desktop_profile_v1=active build={build} sid={sid}']
        require(run[:len(body)] == body)
        trailer = run[len(body):]
        normal = ['capture_stage=final early=recorded session=v1', 'n150_report_exit=0',
                  'candidate_report_exit=0', 'capture=complete']
        require(route[:3] == ['format=renku_desktop_1', tag, ids[0]]
                and route[-1] == 'route_context=end' and route[-2] in
                ('route_capture=complete', 'route_capture=incomplete'))
        complete = route[-2] == 'route_capture=complete'
        if complete:
            require(passed and trailer == normal)
        else:
            require(trailer == normal or trailer == ['n150_report_exit=0', 'candidate_report_exit=0',
                                                    'capture=failed (desktop observation incomplete)'])
        quoted = [f'route={k} status={v}' for k, v in status]
        require(route[3:-2] == (quoted if complete else quoted[:len(route)-5]))
    codes = {stage: n for stage, n in status if stage in DESKTOP_STAGES}
    return dict(scope='MODEL' if model else 'TEXT_ONLY', profile='desktop-136' if legacy else 'desktop-v1',
                hardware_verdict='NOT_DETERMINED', M2='NOT_RUN', desktop_route=codes,
                authorities=authorities(log, sid),
                route_complete=complete, canary_inferred_from_start=codes.get('desktop_start') == 0,
                cleanup='NOT_OBSERVED', session=sid, build=build)


def classify(blobs, build, s):
    if (build == PRE_DESKTOP or b'desktop_profile_' in blobs[0]
            or blobs[2].startswith(b'format=renku_desktop_')):
        return desktop_report(blobs, build, build == s['MODEL'])
    # Historical four-job M2 images only. Keep the original verifier intact.
    return s['check'](blobs, build, 'joined')


def composition(log, boot):
    # The marker is emitted after verified restore, before compose_start.
    # A deferred manual rotation is not usable until compose_turn. Do not
    # export per-client identifiers even for a successfully matched sample.
    activation = dict(probe_records=log.count('app_server TL18 compose_probe '),
                      starts=log.count('app_server TL18 compose_start verified=1 enabled=1\n'),
                      waits=log.count('app_server TL18 compose_wait '),
                      turns=log.count('app_server TL18 compose_turn '),
                      fallback_records=log.count('app_server TL18 compose_cpu '),
                      hardware_verdict='NOT_DETERMINED', matched_sequence=False)
    if not boot.get('route_complete'):
        return activation, None
    markers = [(i, s.partition('KERN: app_server TL18 ')[2]) for i, s in enumerate(log.splitlines())
               if 'KERN: app_server TL18 compose_' in s]
    if len(markers) not in (2, 3) or markers[1][1] != 'compose_start verified=1 enabled=1':
        return activation, None
    bound = next((i for i, s in enumerate(log.splitlines())
                  if s.endswith('n150_route stage=desktop_bind status=0 end')), -1)
    if not 0 <= bound < markers[0][0]:
        return activation, None
    ids = r' epoch=([1-9]\d{0,19}) gen=([1-9]\d{0,19}) client=([1-9]\d{0,19})'
    first = markers[0][1]
    direct = re.fullmatch(r'compose_probe angle=(90|270)' + ids +
                          r' completed=1 verified_px=256 restored_B=1024 panel_B=0', first)
    late = re.fullmatch('compose_wait angle=0' + ids +
                        ' completed=1 offscreen_px=256 back_B=0 panel_B=0', first)
    if len(markers) == 2 and direct:
        angle, epoch, gen, client = map(int, direct.groups())
    elif len(markers) == 3 and late:
        turn = re.fullmatch(r'compose_turn angle=(90|270)' + ids + r' completed=([1-9]\d{0,19})',
                            markers[2][1])
        if not turn:
            return activation, None
        angle, epoch, gen, client, completed = map(int, turn.groups())
        before, g, c = map(int, late.groups())
        if not (before < epoch and 1 < completed < 2**64 and g == gen and c == client):
            return activation, None
    else:
        return activation, None
    if max(epoch, gen, client) >= 2**64-1:
        return activation, None
    activation.update(matched_sequence=True, angle=angle)
    return activation, (angle, epoch, gen, client, markers[-1][0])


def evaluate(rows, labels, source, build, strict, raw=None, compute_trace=None, require_composition=False):
    tests, base = source/'tests', source/'experiments/run002'
    s = runpy.run_path(str(tests/'run002-tl17/session.py'))
    view = runpy.run_path(str(base/'app_server/view-report.py'))
    desktop = runpy.run_path(str(base/'app_server/compare-desktop.py'))
    pace = runpy.run_path(str(base/'app_server/compare-pacing.py'))
    engine = runpy.run_path(str(base/'media/check-vcs-idr.py'))
    boot = classify([rows[name] for name in BOOT], build, s)
    require(boot.pop('build') == build)
    # Ephemeral session ID stays on the owner's machine.
    del boot['session']
    if raw is not None:
        full = classify([rows[name] for name in BOOT[:3]] + [small_file(raw, 16 << 20)], build, s)
        del full['build'], full['session']
        require(full == boot)
    log = rows['syslog'].decode('ascii')
    if boot.get('profile') == 'desktop-v1' and boot.get('route_complete'):
        boot['probe'] = probe_profile([rows[name] for name in BOOT], source, build == s['MODEL'])
    observed = {}
    scene_text = {}
    intervals = []
    issues = []
    accelerant = rows['collection.txt'].decode('ascii').splitlines()[2].partition('=')[2]
    boot['accelerant'] = accelerant
    if accelerant not in ('unknown', 'intel_extreme_n150'):
        issues.append('accelerant')
    probe = boot.get('probe', {})
    if probe.get('inventory') == 'N150_V5' and (probe['vtd_snapshot'] != 'confirmed'
            or probe['owner_module'] != 1 or probe['pin_test'] != 1):
        issues.append('probe')
    if not boot.get('route_complete', boot.get('offscreen_BCS0') == 'PASS'):
        issues.append('boot')
    for name in sorted(labels):
        text = rows[name+'.txt'].decode('ascii')
        rc = rows[name+'.rc']
        require(re.fullmatch(rb'(0|[1-9][0-9]{0,2})\n', rc) and int(rc) <= 255)
        if rc != b'0\n':
            observed[name] = dict(exit_code=int(rc), result='UNSUPPORTED' if int(rc) == 77 else 'FAILED')
            issues.append(name)
        elif name == 'view-check':
            data = view['parse'](text)
            require((data['width'], data['height']) == (1920, 1200))
            observed[name] = data
        elif name in GPU:
            before, after = rows[name+'.before'], rows[name+'.after']
            require(rows['syslog'].startswith(after))
            check = engine['check'](before, after, rows[name+'.txt'], rc, name[5:])
            del check['gen'], check['client']
            observed[name] = check
        elif name in LOAD:
            require(text == LOAD[name] + '\n')
            observed[name] = 'LOADER_ONLY' if 'loader' in name else 'CPU_TEXTURE'
        elif name in MEDIA:
            item = media(text.splitlines())
            observed[name] = item
            if item['source'] != 'DIRECT_COUNTERS':
                issues.append(name)
        elif name.startswith(('iris-', 'mesa-')):
            observed[name] = gl(name, text.splitlines())
        else:
            route, scene = name.split('-')
            data, meta = desktop['run'](text, 'cpu_bitmap' if route == 'cpu' else 'view')
            require((meta['w'], meta['h'], meta['count']) == SCENES[scene])
            start, end = data[0]['start_us'], data[-1]['end_us']
            if 'start_us' in boot:
                require(start >= boot['start_us'] + boot['elapsed_us'])
            intervals.append((start, end))
            meta['operations_hz'] = round(len(data) * 1e6 / (end - start), 3)
            observed[name] = meta
            scene_text[name] = text
    auth = boot.get('authorities', {})
    if auth.get('iris') == 'ABSENT' and any(
            observed.get(k, {}).get('adapter') == 'iris-46d4' for k in ('iris-draw', 'iris-compute')):
        issues.append('iris-authority-absent')
    if auth.get('media') == 'ABSENT' and any(
            observed[k].get('source') == 'DIRECT_COUNTERS' for k in MEDIA & labels):
        issues.append('media-authority-absent')
    if compute_trace is not None:
        require('iris-compute' in observed and 'iris-compute' not in issues)
        trace = runpy.run_path(str(tests/'run002-iris/check-trace.py'))
        lines = small_file(compute_trace, 16 << 20).decode('ascii').splitlines()
        jobs, count = trace['check'](lines)
        requested = sum(map(int, re.findall(rb'new_requests=(\d+)', rows['iris-compute.txt'])))
        require(count == 2 and len(jobs) >= requested)
        observed['iris-compute'].update(metadata_pairs=count, metadata_request_count=len(jobs))
    intervals.sort()
    require(all(b <= c for (_, b), (c, _) in zip(intervals, intervals[1:])))
    activation, bound = composition(log, boot)
    pairs = {}
    for kind in SCENES:
        cpu, target = 'cpu-' + kind, 'view-' + kind
        if not (cpu in scene_text and target in scene_text):
            if cpu in labels or target in labels or (strict and kind == 'full'):
                issues.append('pair-' + kind)
            continue
        a, b = scene_text[cpu], scene_text[target]
        metrics = desktop['compare'](a, b, log, log)
        isolated = metrics['cpu_no_frame_or_tile_blt_in_sampled_span']
        verified = metrics['view_server']['verified_workload']
        if strict and not (isolated and verified):
            issues.append('receipts-' + kind)
        pair = dict(cpu_isolated=isolated, matched_frame_receipts=verified,
                    sync_delta_us=metrics['view_minus_cpu_sync_us'], scanout='UNMEASURED')
        for side in ('cpu_server', 'view_server'):
            details = metrics[side]
            pair[side] = {k: details[k] for k in ('reports', 'sampled_span_us', 'angle', 'frame_control',
                                                 'tile_and_cpu_queue', 'verified_elapsed_us') if k in details}
        if kind == 'long':
            pair['more_than_2046_executions'] = bool(verified and
                    metrics['view_server']['frame_control']['exec'] > 2046)
            if strict and not pair['more_than_2046_executions']:
                issues.append('queue-long')
        steps, _ = desktop['run'](b, 'view')
        start, end = steps[0]['start_us'], steps[-1]['end_us']
        if sum(start <= int(t) <= end for t in re.findall(r' TL18 frame_front at_us=(\d+) ', log)) >= 2:
            front = pace['front_log'](log, start, end)
            recent = front.pop('windows')[-1]
            pair['front'] = dict(front, last_cost_us=recent['cost_us'], last_gap_us=recent['gap_us'])
            binding = metrics['view_server'].get('binding', {})
            ident = recent['angle'], recent['epoch'], binding.get('gen'), binding.get('client')
            first = next((i for i, line in enumerate(log.splitlines())
                          if f'frame_clock at_us={recent["at_us"]-front["span_us"]} ' in line), -1)
            totals, layers = front['totals'], front['layers_delta']
            pair['matched_composition'] = bool(bound and ident == bound[:4] and bound[4] < first
                    and 0 < layers['verified'] <= layers['complete'] and layers['pixels'] >= layers['verified']
                    and totals['accepted'] > 0 and totals['failed'] == totals['fallback'] == 0)
        pairs[kind] = pair
    if activation['fallback_records'] or 'compose_start verified=0' in log or 'verified=1 enabled=0' in log:
        issues.append('composition-fallback')
    if require_composition and not any(p.get('matched_composition') for p in pairs.values()):
        issues.append('composition')
    return dict(build=build, scope=boot.pop('scope'), raw_boot_crosscheck=raw is not None,
                hardware_verdict='NOT_DETERMINED', boot=boot, activation=activation,
                measured=observed, pairs=pairs, missing=sorted(LABELS-labels), issues=issues,
                panel_fps=None, gpu_utilization=None, av_sync_ms=None, dropped_frames=None, repeated_frames=None,
                media_counters_only=sorted(n for n in MEDIA & labels if observed[n].get('source') == 'DIRECT_COUNTERS'),
                physical_acceptance='UNVERIFIED',
                unmeasured=['GPU busy', 'panel timing and repeats', 'audio vs scanout',
                            'decoded frame references for each codec', 'concurrent BCS/RCS/VCS execution',
                            'final resource release and VT-d return'])


def main():
    parser = argparse.ArgumentParser(description=__doc__, allow_abbrev=False)
    parser.add_argument('directory', type=Path)
    parser.add_argument('--source', required=True, type=Path, help='trusted source of the Live build')
    parser.add_argument('--build', required=True, help='expected 40-digit Git revision from the build package')
    parser.add_argument('--raw-log', type=Path, help='additional private boot cross-check, never exported')
    parser.add_argument('--compute-trace', type=Path, help='optional private trace for two Iris compute cycles')
    parser.add_argument('--require-suite', action='store_true',
                        help='require all client routes and paired counter windows, still not physical acceptance')
    parser.add_argument('--require-receipts', action='store_true', help='require full desktop pair + isolated CPU')
    parser.add_argument('--require-composition', action='store_true',
                        help='require desktop probe, activation and matched layer/front deltas in a pair')
    args = parser.parse_args()
    try:
        require(re.fullmatch('[a-f0-9]{40}', args.build) and args.build != '0'*40)
        rows, labels = inputs(args.directory)
        result = evaluate(rows, labels, args.source.resolve(), args.build, args.require_receipts or args.require_suite,
                          args.raw_log, args.compute_trace, args.require_composition or args.require_suite)
        if args.require_suite:
            needed = set(LABELS) - GPU - {'mesa-compute-sw'}
            absent = sorted(needed - labels)
            if result['boot'].get('authorities', {}).get('media') != 'REFERENCE_READY':
                absent.append('media-reference')
            for label in sorted(MEDIA & labels):
                sessions = result['measured'][label].get('bview_sessions', [])
                if not sessions or not any(v['n'] for v in sessions):
                    absent.append(label+'-bview')
            if args.compute_trace is None:
                absent.append('compute-trace')
            if result['boot'].get('accelerant') != 'intel_extreme_n150':
                absent.append('accelerant-identity')
            if result['boot'].get('profile') != 'desktop-v1' or result['scope'] == 'MODEL':
                absent.append('desktop-v1-physical-text')
            if absent:
                result['issues'].append('missing-suite')
            result['suite_missing'] = absent
        print(json.dumps(result, indent=2, sort_keys=True, allow_nan=False))
        return 1 if result['issues'] else 0
    except (OSError, ValueError, IndexError, KeyError, TypeError, StopIteration, subprocess.TimeoutExpired):
        print('Rejected. Check collection integrity, source, build and capture consistency offline.', file=sys.stderr)
        return 2


if __name__ == '__main__':
    sys.exit(main())
