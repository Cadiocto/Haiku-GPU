#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Check an N150-Results.zip offline. No extraction, device access or hardware verdict.

Exit 0 = recorded claims agree, 1 = incomplete run or rejected evidence,
2 = invalid input. --build binds the collection to the expected source SHA.
"""
import argparse
import hashlib
import json
from pathlib import Path
import re
import stat
import struct
import sys
import zipfile

OS = '1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d'
CLIPS = '3655302473cde2817bab864aaa9a0dd57f3f2747c7cb50e4e46730c61a73c016'
PROFILES = {'h264-ip': 1024, 'hevc-main': 8, 'hevc-main10': 16, 'vp9-8': 32,
            'vp9-10': 64, 'av1-8': None, 'av1-10': None}
BOOT = ['RENKU-N150-'+n+'.txt' for n in ('EARLY', 'RUN002', 'ROUTE')]
STAGES = 'owner_module pci_reserve n150_open attach desktop_start desktop_bind'.split()
RUNS = 'cpu view server rcs resume vcs return loader reference compute draw texture triangle blend depth present video mixed main mainback ten tenback mainclip tenclip vpzero vpzeroback vptwo vptwoback vpclip deepclip vldready vld60 vldback finish av av24 av30 av60'.split()
GL_MODES = ('compute', 'draw', 'texture', 'triangle', 'blend', 'depth')
SCENES = {'triangle': (3032, 14), 'blend': (2192, 14), 'depth': (3984, 13)}
NAMES = {'SUMMARY.txt', 'RESULTS.tsv', 'BUILD.txt', *BOOT, 'metrics.txt', 'protocol.txt', 'video/SUMMARY.txt'}
NAMES.update(s+'.log' for s in RUNS + ['kernel', 'before', 'desktop', 'after', 'mixed-kernel', 'hcp-kernel', 'vld-start', 'vld-kernel', 'final'])
NAMES.update('video/'+s+'.log' for s in ['player', 'window', *PROFILES])
BOARD = 'pci_8086_46d4_1e50_8039=confirmed source=pci.bus_manager matches=1 revision=0'
N = r'(0|[1-9][0-9]{0,19})'
P = r'([1-9][0-9]{0,19})'
U64 = 2**64-1


def require(ok, message):
    if not ok:
        raise ValueError(message)


def one(lines, prefix):
    hits = [line for line in lines if line.startswith(prefix)]
    require(len(hits) == 1, 'expected one '+prefix)
    return hits[0]


def numbers(pattern, line, label):
    m = re.fullmatch(pattern, line)
    require(m, 'invalid '+label)
    values = tuple(map(int, m.groups()))
    require(all(v <= U64 for v in values), 'overflow in '+label)
    return values


def sha(data):
    return hashlib.sha256(data).hexdigest()


def read_zip(path):
    # Bound entry count before zipfile builds its index. The Live writer
    # never emits an archive comment, data descriptors or ZIP64 extensions.
    info = path.lstat()
    require(stat.S_ISREG(info.st_mode) and 22 <= info.st_size <= (128 << 20)+8192, 'archive size or type')
    with path.open('rb') as raw:
        raw.seek(-22, 2)
        magic, a, b, count, n, length, offset, comment = struct.unpack('<I4H2IH', raw.read(22))
        require(magic == 0x06054b50 and a == b == comment == 0 and 2 <= n == count <= len(NAMES)
                and offset+length+22 == info.st_size and length <= 4096, 'invalid ZIP32 directory')
        raw.seek(0)
        digest = hashlib.sha256()
        for block in iter(lambda: raw.read(1 << 20), b''):
            digest.update(block)
        files, total, pos = {}, 0, 0
        with zipfile.ZipFile(raw) as z:
            require(len(z.infolist()) == n, 'entry count')
            for entry in z.infolist():
                name = entry.filename
                require(name in NAMES and name not in files and entry.orig_filename == name
                        and not (entry.flag_bits or entry.comment or entry.extra)
                        and entry.compress_type == zipfile.ZIP_STORED
                        and not stat.S_ISLNK(entry.external_attr >> 16)
                        and entry.compress_size == entry.file_size <= 32 << 20
                        and entry.header_offset == pos, 'unexpected ZIP member')
                total += entry.file_size
                require(total <= 128 << 20, 'payload limit')
                raw.seek(pos)
                local = struct.unpack('<I5H3I2H', raw.read(30))
                require(local[0] == 0x04034b50 and local[2:4] == (0, 0) and
                        local[6:] == (entry.CRC, entry.file_size, entry.file_size, len(name), 0),
                        'local header mismatch')
                pos += 30+len(name)+entry.file_size
                data = z.read(entry)  # reads the complete member and checks CRC32
                minute = name in ('av24.log', 'av30.log', 'av60.log', 'vld60.log')
                require(len(data) == entry.file_size and b'\0' not in data and
                        (not minute or len(data) <= 12 << 20) and
                        data.count(b'\n') <= (70000 if minute else 20000),
                        'invalid log '+name)
                files[name] = data
            require(pos == offset and length == sum(46+len(s) for s in files), 'unexpected ZIP data')
    require({'SUMMARY.txt', 'BUILD.txt'} <= files.keys(), 'missing summary or build')
    return files, digest.hexdigest()


def lines(files, name):
    data = files.get(name, b'')
    require(data.endswith(b'\n') and b'\r' not in data, 'missing or truncated '+name)
    rows = data[:-1].decode('utf-8').split('\n')
    require(all(len(s) <= 8192 for s in rows), 'line length in '+name)
    return rows


def build_info(files, expected):
    rows = lines(files, 'BUILD.txt')
    build = rows[0]
    require(len(rows) == 19 and re.fullmatch('[a-f0-9]{40}', build) and build != '0'*40
            and rows[1] == OS and (expected is None or build == expected), 'source or OS revision')
    clips = sorted(k+ext for k in PROFILES for ext in ('.mkv', '.nvp'))
    names = sorted(clips+['run.sh', 'N150-Run.sh', 'SHA256SUMS'])
    hashes = {}
    for key, row in zip(names, rows[2:]):
        digest, _, name = row.partition('  ')
        require(key == name and re.fullmatch('[a-f0-9]{64}', digest) and digest != '0'*64, 'build manifest')
        hashes[key] = digest
    corpus = ''.join(hashes[k]+'  '+k+'\n' for k in clips).encode()
    require(sha(corpus) == CLIPS and
            sha(corpus+(hashes['run.sh']+'  run.sh\n').encode()) == hashes['SHA256SUMS'], 'video corpus')
    return dict(source=build, expected_source_checked=expected is not None, system=OS,
                manifest_sha256=sha(files['BUILD.txt']),
                reported_scripts={k: hashes[k] for k in ('N150-Run.sh', 'run.sh')})


def ledger(files, build, log):
    early, run, route = [lines(files, k) for k in BOOT]
    sid = one(route, 'candidate_session_v1=').split('=')[1]
    require(re.fullmatch('[0-9a-f]{32}', sid) and sid[:16] != sid[16:] and
            all(v not in ('0'*16, 'f'*16) for v in (sid[:16], sid[16:])), 'invalid session')
    tags = [f'candidate_telemetry=15 build={build} sid={sid}', 'candidate_session_v1='+sid]
    require(route == ['format=renku_desktop_1', *tags, *(f'route={s} status=0' for s in STAGES),
                      'route_capture=complete', 'route_context=end'], 'boot route')
    require(run.count(tags[0]) == 1, 'build tag')
    probe = run[:run.index(tags[0])]
    require(probe and probe[0] == 'RENKU-N150 RUN002 read-only report v5'
            and re.fullmatch('efi_boot_inventory=valid records='+P+' bytes='+P+' authority=none',
                             one(probe, 'efi_boot_inventory='))
            and one(probe, 'DRHD=') == 'DRHD=2 RMRR=1 address_bits=39'
            and one(probe, 'pci_') == BOARD
            and one(probe, 'dmar=') == 'dmar=confirmed source=ACPICA stage=parsed status=0'
            and one(probe, 'boot_layout=') ==
            'boot_layout=confirmed boot_area=confirmed stride=4800 active_scanout=confirmed'
            and probe[-1].startswith('probe_only submission_enabled=0 see_candidate_execution=1 ')
            and not any(s.startswith(('candidate_', 'capture', 'desktop_profile', 'submission_'))
                        or 'QUARANTINED' in s for s in probe), 'probe inventory')
    require(early == ['capture_stage=early', 'n150_report_exit=0', *probe, *tags, 'candidate_early=NOT_RUN']
            and run == [*probe, *tags, 'candidate_execution=NOT_RUN', f'candidate_m2_v3=NOT_RUN build={build}',
                        f'desktop_profile_v1=active build={build} sid={sid}',
                        'capture_stage=final early=recorded session=v1', 'n150_report_exit=0',
                        'candidate_report_exit=0', 'capture=complete'], 'mismatched boot ledger')
    routes = [s for s in log if s.startswith('n150_sid=')]
    wanted = [f'n150_sid={sid} n150_route stage={s} status=0 end' for s in STAGES]
    require(routes[:6] == wanted and all(s == wanted[-1] for s in routes[6:]), 'kernel route')
    return sid, log.index(wanted[3]), log.index(wanted[4])


def services(log, attach, start):
    iris, media = one(log, 'N150_IRIS '), one(log, 'N150_MEDIA ')
    require(attach < log.index(iris) < log.index(media) < start, 'authority ordering')
    m = re.fullmatch('N150_IRIS authority=(ready|absent) delegated=0', iris)
    require(m, 'Iris service')
    mask = 0
    if media != 'N150_MEDIA authority=absent delegated=0 profiles=0':
        mask, = numbers('N150_MEDIA authority=ready reference_profiles='+P+' delegated=0', media, 'media service')
        require(not mask & ~(8 | 16 | 32 | 64 | 1536) and mask & 1536 in (0, 1536), 'media profile mask')
    return dict(iris=m[1], media='ready' if mask else 'absent', reference_profiles=mask,
                delegated_at_reservation=0, client_authorized=None)


def measured_services(log, service, codes, claims):
    """Distinguish a pre-existing reservation from a verified transition."""
    if not any(row.startswith('N150_BOARD_BIND') for row in log):
        return
    row = one(log, 'N150_BOARD_BIND')
    at = log.index(row)
    gen, client, seq, iris, mask = numbers(
        f'N150_BOARD_BIND gen={P} client={P} seq={P} iris={N} profiles={N}', row, 'board bind')
    require(iris in (0, 1) and mask in (0, 1536) and client < 2**32
            and service['iris'] == service['media'] == 'absent' and at > 0
            and log[at-1].startswith(f'N150_BCS_WORK gen={gen} client={client} seq={seq} ')
            and 'rcs' in codes and 'vcs' in codes, 'unbound or repeated service transition')
    previous = 0
    for op, authorized, name in ((65538, iris, 'RCS0'), (65539, mask, 'VCS0 IP')):
        entry = one(log, f'N150_PEER op={op} ')
        m = re.fullmatch(f'N150_PEER op={op} rc=(0|-[1-9][0-9]*) paused=0 gen={gen} '
                         f'client={client} completed_before={P}', entry)
        require(m and (not authorized or m[1] == '0' and claims[name] == 'PASS'), 'unverified '+name)
        end = int(m[2])+1
        i = log.index(entry)
        first = next((r for r in log[i+1:at] if r.startswith('N150_BCS_WORK ')), '')
        require(previous < i < at and first.startswith(f'N150_BCS_WORK gen={gen} client={client} seq={end} ')
                and (op != 65539 or end == seq), 'missing BCS return before binding')
        previous = log.index(first)
    require(not any(s.startswith(('N150_MEDIA_RETURN ', 'N150_IRIS_FILE ')) for s in log[:at]),
            'client before service')
    service.update(measured=True, iris='ready' if iris else 'absent', media='ready' if mask else 'absent',
                   reference_profiles=mask, gen=gen, client=client, seq=seq)


def render_pci(log, start, gen):
    # Older captures have only the boot PCI identities. The software
    # publisher and display lease use consecutive monotonic generations
    # with possible intermediate probe leases. Neither grants a render file.
    if not any(row.startswith('N150_BCS_PCI') for row in log):
        require(not any(row.startswith('N150_RCS_TOPO') for row in log), 'topology without PCI owner')
        return None
    row = one(log, 'N150_BCS_PCI')
    publisher, epoch, category, bar0, bar2 = numbers(
        f'N150_BCS_PCI publisher={P} gen={P} bus=0 slot=2 function=0 class={N} bar0_flags={N} bar2_flags={N}',
        row, 'display PCI identity')
    require(log.index(one(log, 'N150_MEDIA ')) < log.index(row) < start and publisher < epoch
            and (not gen or gen == epoch) and category >> 16 == 3
            and all(b < 256 and b & 7 == 4 for b in (bar0, bar2)), 'display PCI provenance')
    return dict(gen=epoch, bdf='00:02.0', pci_class=category, bar0_flags=bar0, bar2_flags=bar2,
                iris_class_match=category == 0x030000)


def clock_source(log, gen, timing, cold=False):
    marker = "N150_RCS_COLD_RATE" if cold else "N150_RCS_RATE"
    # Recompute the nominal frequency independently of CPU timestamps.
    # A missing read or an unsupported source never becomes a clock guess.
    if not any(row.startswith(marker) for row in log):
        return None
    row = one(log, marker)
    epoch, c0, r0, c1, r1, reported = numbers(
        f'{marker} gen={P} ctc0={N} rpm0={N} ctc1={N} rpm1={N} nominal_hz={N}', row, 'RCS rate')
    require(epoch == gen and log.index(one(log, 'N150_BCS_PCI')) < log.index(row), 'RCS rate owner')
    missing = 2**32-1
    for mode, rpm in ((c0, r0), (c1, r1)):
        require(mode in (0, 1, missing) and (rpm == missing or mode == 0 and not rpm & ~62),
                'invalid clock selection')
    hz = 0
    if (c0, r0) != (c1, r1):
        state = 'UNSTABLE'
    elif c0 == 1:
        state = 'OVERRIDE_UNMAPPED'
    elif r0 == missing:
        state = 'UNAVAILABLE'
    elif r0 >> 3 >= 4:
        state = 'RESERVED'
    else:
        crystal = (24000000, 19200000, 38400000, 25000000)[r0 >> 3]
        hz = crystal // (8, 4, 2, 1)[(r0 >> 1) & 3]
        state = 'NOMINAL_ONLY'
    require(reported == hz, 'RCS nominal clock decode mismatch')
    if 'common_hz' in timing:
        target = 'N150_RCS_COLD_CLOCK gen='+str(gen)+' sample=0 ' if cold else 'N150_RENDER_PRE '
        require(log.index(row) < log.index(one(log, target)), 'late RCS clock source')
        if hz:
            lo, hi = timing['common_hz']
            state = 'IN_RANGE' if lo <= hz <= hi else 'OUT_OF_RANGE'
    return dict(status=state, nominal_hz=hz or None, authorization=False)


def clock(log, prefix='N150_RCS_CLOCK'):
    samples, intervals = [], []
    for line in log:
        if not line.startswith(prefix):
            continue
        gen, i, start, end, ticks = numbers(
            f'{prefix} gen={P} sample={N} begin_us={P} end_us={P} ticks={N} valid=1',
            line, 'RCS clock')
        require(i == len(samples) < 3 and start <= end < 2**63 and end-start <= 50
                and ticks >> 32 != 0xffffffff, 'RCS read bracket or sample order')
        if samples:
            a = samples[-1]
            lower, upper = start-a['end_us'], end-a['begin_us']
            diff = ticks-a['ticks']
            require(a['gen'] == gen and 10000 <= lower <= upper <= 1000000 and diff >= 1000,
                    'RCS generation, elapsed time or tick delta')
            # Invert both rounded inequalities in NativeRcsIrisMeasurements::rate.
            # Keep the one-microsecond quantization allowance at each bound.
            lo = max(1, (diff-1)*1000000//(upper+1)+1)
            hi = min(2**31-1, ((diff+1)*1000000-1)//(lower-1))
            require(lo <= hi, 'impossible RCS timestamp rate')
            intervals.append(dict(delta_ticks=diff, elapsed_us=[lower, upper],
                                  midpoint_hz=(diff*2000000+(lower+upper)//2)//(lower+upper),
                                  admissible_hz=[lo, hi]))
        samples.append(dict(gen=gen, sample=i, begin_us=start, end_us=end, ticks=ticks))
    if not samples:
        return dict(status='NOT_OBSERVED')
    require(len(samples) == 3, 'incomplete RCS clock')
    lo, hi = max(i['admissible_hz'][0] for i in intervals), min(i['admissible_hz'][1] for i in intervals)
    require(lo <= hi, 'disjoint RCS timestamp rates')
    return dict(status='CONSISTENT', samples=samples, intervals=intervals, common_hz=[lo, hi],
                authorization=False)


def cold_observations(log, owner, claims):
    """Cold engine telemetry is diagnostic. No RCS submission and no lease."""
    prefix = 'N150_RCS_COLD_'
    cold = [s for s in log if s.startswith(prefix)]
    if not cold:
        return None
    gen = owner['gen']
    require(claims.get('RCS0') == 'BLOCKED' and gen and not any(s.startswith(
        ('N150_RCS_DRAW ', 'N150_RCS_CLOCK', 'N150_RCS_TOPO', 'N150_RCS_RATE', 'N150_RENDER_PRE'))
        for s in log), 'cold and submitted RCS records conflict')
    entry = one(log, 'N150_RCS_ENTRY ')
    values = re.fullmatch(f'N150_RCS_ENTRY gen={gen} mi=([0-9a-f]{{8}}) gfx=([0-9a-f]{{8}}) '
                          r'el=([0-9a-f]{8}) ctl=00000000', entry)
    require(values, 'RCS cold entry')
    mi, gfx, el = (int(s, 16) for s in values.groups())
    require(mi != 0xffffffff and mi & 0x300 == 0x300 and gfx != 0xffffffff
            and el in (0, 1) and not (gfx & 8 and el == 1), 'RCS cold mode or STOP')
    reason = 'cold_el' if gfx & 8 else 'legacy'
    skip = one(log, 'N150_PEER_SKIP engine=1 ')
    before, = numbers(f"N150_PEER_SKIP engine=1 reason={reason} loaded=0 returned=1 gen={gen} "
                      f"client={owner['client']} completed_before={P}", skip, 'cold peer return')
    peer_row = one(log, 'N150_PEER op=65538 ')
    require(re.fullmatch(f"N150_PEER op=65538 rc=-[1-9][0-9]* paused=0 gen={gen} "
                         f"client={owner['client']} completed_before={before}", peer_row)
            and log.index(entry) < log.index(cold[0]) <= log.index(cold[-1]) < log.index(skip)
            < log.index(peer_row), 'inconsistent RCS skip')
    require(cold[0].startswith(prefix+'RATE '), 'missing cold clock source')
    topo = None
    i = 1
    if len(cold) > i and cold[i].startswith(prefix+'TOPO '):
        dss, disabled, slices, enabled, vcs, vecs = numbers(
            f'{prefix}TOPO gen={gen} dss_mask={P} eu_disable={N} slice_enable={N} '
            f'eu_mask_per_dss={P} vcs_mask={P} vecs_mask={N}', cold[i], 'cold topology')
        require(disabled < 2**32 and disabled & 255 != 255 and slices < 2**32
                and slices & 255 == 1 and dss <= 63 and vcs in (1, 5) and vecs <= 1
                and enabled == sum(3 << (j*2) for j in range(8) if not (disabled >> j) & 1),
                'invalid cold fuses')
        topo = dict(dss=dss, eu_per_dss_mask=enabled, vcs=vcs, vecs=vecs)
        i += 1
    timing = dict(status='NOT_OBSERVED')
    if len(cold) == i+1:
        absent = re.fullmatch(f'{prefix}NO_CLOCK gen={gen} reason=(preimage|deadline|unstable)', cold[i])
        require(absent and (topo or absent[1] == 'preimage'), 'invalid cold clock refusal')
        timing['reason'] = absent[1]
    else:
        require(topo and len(cold) == i+3 and all(s.startswith(prefix+'CLOCK ') for s in cold[i:]),
                'missing cold sample or duplicate')
        timing = clock(cold[i:], prefix=prefix+'CLOCK')
        require(timing['samples'][0]['gen'] == gen, 'cold sample generation')
    rate = clock_source(log, gen, timing, cold=True)
    return dict(observed_only=True, authorization=False, loaded=False, reason=reason,
                topology=topo, timing=timing, rate=rate)


def protocol(files, sid, build):
    records = lines(files, 'protocol.txt')
    require(records[0] == f'build={build} sid={sid} route=complete', 'protocol identity')
    end = re.fullmatch(r'finished seconds=[0-9]+ stop=([A-Za-z0-9_]+)', records[-1])
    require(end, 'incomplete protocol')
    codes, running, stamp = {}, None, 0
    for row in records[1:-1]:
        if not row.startswith(('begin ', 'end ')):
            continue
        m = re.fullmatch(r'(begin|end) ([a-z]+[0-9]*)(?: rc=([0-9]+))? seconds=([0-9]+)', row)
        require(m and m[2] in RUNS and int(m[4]) >= stamp, 'command order')
        stamp = int(m[4])
        if m[1] == 'begin':
            require(not running and not m[3] and m[2] not in codes, 'duplicate command')
            running = m[2]
        else:
            require(m[2] == running and m[3] and running+'.log' in files, 'unpaired command')
            codes[running] = int(m[3])
            running = None
    require(not running and list(codes) == [k for k in RUNS if k in codes], 'command sequence')
    return codes, end[1]


def summary(files, build):
    records = lines(files, 'SUMMARY.txt')
    require(records[0] == 'N150 '+build[:10]+'  |  scanout timing unmeasured', 'summary build')
    result = {}
    labels = ['2D / Layers', '2D', 'Layers', 'Window', 'CPU', 'RCS0', 'VCS0 IP', 'EGL reference',
              *('GL '+n for n in GL_MODES), 'GL window', 'Audio', 'Audio24', 'Audio30', 'Audio60', 'AVC60', 'Mixed', 'Release', 'HCP Main', 'HCP Main10', 'VP9 Profile0', 'VP9 Profile2', 'Video suite', *PROFILES]
    for line in records[1:]:
        m = re.fullmatch('('+'|'.join(labels)+') +(PASS|BLOCKED|SOFTWARE|FAIL|NOT TESTED) +(.+)', line)
        require(m and m[1] not in result, 'invalid or duplicate summary item')
        result[m[1]] = m[2]
    required = {'RCS0', 'VCS0 IP', 'EGL reference', *('GL '+n for n in GL_MODES), 'GL window', 'Audio', 'Audio24', 'Audio30', 'Audio60', *PROFILES}
    require(required <= result.keys() and ('2D / Layers' in result or {'2D', 'CPU', 'Layers'} <= result.keys()),
            'missing summary items')
    return result


def result_index(files, build, claims):
    marker = 'results_index=v1'
    count = lines(files, 'protocol.txt').count(marker)
    if 'RESULTS.tsv' not in files and not count:
        return None  # pre-index captures
    require(count == 1, 'result index marker')
    rows = lines(files, 'RESULTS.tsv')
    headers = 'source test layer backend result log detail'.split()
    require(len(rows) == len(claims)+1 and rows[0].split('\t') == headers, 'result index shape')
    layout = {'CPU': ('baseline', 'CPU', 'cpu.log'), '2D': ('desktop', 'BCS0', 'server.log'),
              'Layers': ('opaque_layers', 'BCS0', 'desktop.log'), 'Window': ('WindowBuffer', 'BCS0', 'desktop.log'),
              'RCS0': ('fixed_draw', 'RCS0', 'rcs.log'), 'VCS0 IP': ('fixed_avc', 'VCS0', 'vcs.log'),
              'EGL reference': ('EGL', 'CPU', 'reference.log'), 'HCP Main': ('decode', 'VCS0', 'mainclip.log'), 'HCP Main10': ('decode', 'VCS0', 'tenclip.log'),
              'VP9 Profile0': ('decode', 'VCS0', 'vpclip.log'), 'VP9 Profile2': ('decode', 'VCS0', 'deepclip.log'),
              'Audio': ('MediaKit_audio', 'CPU', 'av.log'),
              'Audio24': ('MediaKit_audio', 'CPU', 'av24.log'),
              'Audio30': ('MediaKit_audio', 'CPU', 'av30.log'),
              'AVC60': ('MediaKit_AVC', 'UNKNOWN', 'vld60.log'),
              'Audio60': ('MediaKit_audio', 'CPU', 'av60.log'),
              'Release': ('session', 'owner', 'finish.log'),
              'GL window': ('BScreen', 'CPU_upload', 'present.log'),
              'Mixed': ('MediaKit_windows', 'UNKNOWN', 'mixed.log'),
              'Video suite': ('loader', 'UNKNOWN', 'video.log')}
    layout.update({'GL '+n: ('OpenGL', 'Iris_RCS0', n+'.log') for n in GL_MODES})
    layout.update({n: ('decode', 'VCS0', 'video/'+n+'.log') for n in PROFILES})
    result = []
    for key, row, detail in zip(claims, rows[1:], lines(files, 'SUMMARY.txt')[1:]):
        require(key in layout, 'unknown indexed test')
        layer, backend, path = layout[key]
        if not files.get(path):
            path = 'protocol.txt'
        state = {'NOT TESTED': 'NOT_RUN', 'SOFTWARE': 'CPU'}.get(claims[key], claims[key])
        backend = dict(CPU='CPU', NOT_RUN='NONE', BLOCKED='UNKNOWN', FAIL='UNKNOWN').get(state, backend)
        expected = [build, key, layer, backend, state, path, detail[len(key):].strip()[len(claims[key]):].lstrip()]
        require(row.split('\t') == expected, 'result index mismatch: '+key)
        result.append(dict(zip(headers[1:], expected[1:])))
    return result


def snapshot(rows):
    prev = (0,)*6
    seen = covered = paired = pending = 0
    for line in rows:
        if line.startswith('N150_BCS_WORK'):
            current = numbers(f'N150_BCS_WORK gen={P} client={P} seq={P} fills={N} copies={N} regions={N} verified=1',
                              line, 'BCS work')
            require((not prev[0] or current[:2] == prev[:2]) and current[2] > prev[2] and
                    all(x >= y for x, y in zip(current[3:], prev[3:])), 'BCS owner or sequence changed')
            prev = current
        elif line.startswith('app_server TL18 frame_total '):
            paired = 0
            m = re.match(f'app_server TL18 frame_total gen={P} client={P} src={P} dst={P} submit={P} '
                         f'complete={P} ctl={N} exec={N} verified={P} ', line)
            if m:
                gen, client, src, dst, submit, complete, _, _, verified = map(int, m.groups())
                if (gen, client) == prev[:2] and (src, dst) == ((client+1)*2**32-2, (client+1)*2**32-1) \
                        and submit == complete == verified and line.endswith(' failed=0'):
                    paired = complete
        elif line.startswith('app_server TL18 frame_layers '):
            attempts, layers, _, _, complete = numbers(
                f'app_server TL18 frame_layers requests={N} verified={N} pixels={N} gather_B={N} complete={N}',
                line, 'layer counters')
            if paired and complete == paired and seen <= layers <= min(attempts, complete):
                pending, seen = paired, layers
            paired = 0
        if pending and pending <= prev[2]:
            covered, pending = seen, 0
    return dict(zip(('gen', 'client', 'seq', 'fills', 'copies', 'regions', 'layers', 'seen'), (*prev, covered, seen)))


def view(files, key):
    rows = lines(files, key+'.log')
    require(len(rows) == 2 and rows[0] ==
            'TL18_VIEW_CHECK w=400 h=256 commands=16 samples=17 rgb_pixels=1740800 bad_rgb=0 '
            'bgr_fnv64=971b60326d5a6d41 scanout=UNMEASURED', key+' image digest')
    m = re.fullmatch('TL18_VIEW_TIMES screen=1920x1200 sync_us=([0-9/]+) read_us=([0-9/]+)', rows[1])
    require(m, key+' orientation')
    for group, n in zip(m.groups(), (16, 17)):
        values = group.split('/')
        require(len(values) == n and all(re.fullmatch('0|[1-9][0-9]{0,7}', s) for s in values)
                and sum(map(int, values)) <= 60000000, key+' timings')


def window_checkpoint(files, logs):
    # The boot and CPU work and the small --check-view scene are all
    # cumulative. Locate the watermark *after* that scene and before the
    # benchmark. Old (#140) archives already contain this protocol record.
    rows = lines(files, 'protocol.txt')
    i = rows.index(one(rows, 'end view '))
    j = rows.index(one(rows, 'begin server '))
    row = one(rows[i+1:j], 'kernel gen=')
    checkpoint = numbers(f'kernel gen={N} client={N} seq={N} fills={N} copies={N} regions={N} layers={N}',
                         row, 'pre-window sample')[:6]
    samples = [numbers(f'N150_BCS_WORK gen={P} client={P} seq={P} fills={N} copies={N} regions={N} verified=1',
                       r, 'BCS work') for r in logs['desktop'] if r.startswith('N150_BCS_WORK ')]
    require(checkpoint in [(0,)*6, *samples] and checkpoint[2] >= snapshot(logs['before'])['seq'],
            'missing pre-window checkpoint')
    return checkpoint[2], [s for s in samples if s[2] > checkpoint[2]]


def compositor_samples(rows, gen, client, start, end, lower, upper, key):
    # system_time() in ReportDesktopTraffic and TL18_STEP is the same
    # monotonic clock. CPU-run layers cannot establish window-run work.
    total = (f'app_server TL18 frame_total gen={gen} client={client} src={(client+1)*2**32-2} '
             f'dst={(client+1)*2**32-1} submit={P} complete={P} ctl={N} exec={N} verified={P} '
             f'.* requests={P} .* failed=0')
    samples = []
    seq = stamp = pending = None
    for row in rows:
        if row.startswith('app_server TL18 frame_total '):
            seq = stamp = pending = None
            m = re.fullmatch(total, row)
            if m:
                submitted, complete, _, _, verified, requests = map(int, m.groups())
                if submitted == complete == verified <= upper['seq']:
                    seq = complete
        elif row.startswith('app_server TL18 frame_clock ') and seq:
            stamp = None
            m = re.fullmatch(f'app_server TL18 frame_clock at_us={P} angle=(90|270) '
                             f'requests={requests} complete={seq}', row)
            if m and start <= int(m[1]) <= end:
                stamp, angle = map(int, m.groups())
        elif row.startswith('app_server TL18 frame_layers ') and stamp:
            attempts, layers, pixels, _ = numbers(
                f'app_server TL18 frame_layers requests={N} verified={N} pixels={N} gather_B={N} complete={seq}',
                row, 'in-window layer counters')
            require(layers <= min(attempts, seq, pixels), 'impossible layer counters')
            samples.append([stamp, angle, seq, layers, pixels])
            pending, seq, stamp = seq, None, None
        elif row.startswith('app_server N150_WINDOW_BLT ') and pending and key == 'Window':
            counts = numbers(f'app_server N150_WINDOW_BLT gen={gen} client={client} seq={pending} '
                             f'fills={N} copies={N} batches={N} pixels={N}', row, 'window counters')
            require(sum(counts[:3])+samples[-1][3] <= pending, 'window/layer work overlaps')
            samples[-1].extend(counts)
            pending = None
    require(len(samples) >= 2, 'need two clocked in-window snapshots covered by BCS')
    first, last = samples[0], samples[-1]
    require(lower['seen'] <= first[3] and last[3] <= upper['layers'], 'uncovered layer count')
    for a, b in zip(samples, samples[1:]):
        require(a[0] < b[0] and a[1] == b[1] and all(x <= y for x, y in zip(a[2:], b[2:])) and
                b[3]-a[3] <= min(b[2]-a[2], b[4]-a[4]), 'reset or rotated desktop')
    data = dict(start_us=first[0], end_us=last[0], angle=first[1], samples=len(samples),
                seq_first=first[2], seq_last=last[2], layers=last[3]-first[3], layer_pixels=last[4]-first[4])
    if key == 'Window':
        require(all(len(s)==9 for s in samples), 'missing N150_WINDOW_BLT')
        f, c, b, px = [y-x for x, y in zip(first[5:], last[5:])]
        require(0 < f <= 120 and 0 < c <= 240 and 0 < b <= 120 and
                f+c+b+data['layers'] <= last[2]-first[2] and
                px == f*256*128+c*959*639+b*(379*32+923*48), 'invalid window operation or pixel delta')
        data.update(fills=f, copies=c, batches=b, pixels=px)
    return data


def desktop(files, codes, logs, key):
    require(codes.get('view') == codes.get('server') == 0, 'desktop command failed')
    view(files, 'view')
    rows = lines(files, 'server.log')
    require(len(rows) == 482, 'desktop count')
    period, = numbers('TL18_RUN route=view w=960 h=640 count=480 period_us='+P, rows[0], 'desktop route')
    require(1000 <= period <= 100000, 'invalid period')
    samples, prev, gaps = [], 0, []
    for i, line in enumerate(rows[1:-1]):
        op, pixels = ('copy', 959*639) if i % 2 == 0 else (
            ('fill', 256*128) if i % 4 == 1 else ('batch', 379*32+923*48))
        start, end = numbers(f'TL18_STEP n={i} op={op} pixels={pixels} start_us={N} end_us={N}', line, 'step')
        require(prev <= start <= end < 2**63, 'step clock')
        if not i:
            first = start
        else:
            gaps.append(end-prev)
        samples.append(end-start)
        prev = end
    app, server = numbers(f'TL18_DONE app_cpu_us={N} server_cpu_us={N} bad_rgb=0 moves=480 scanout=UNMEASURED',
                          rows[-1], 'desktop output')
    a, b = [snapshot(logs[k]) for k in ('before', 'desktop')]
    checkpoint, fresh = window_checkpoint(files, logs)
    require(fresh and prev > first, 'no verified BCS completion after the view check')
    # The first kernel sample can still include up to 15 old jobs.
    delta = {k: y-x for k, x, y in zip(('seq', 'fills', 'copies', 'regions'), fresh[0][2:], fresh[-1][2:])}
    extra = {}
    if key in ('Window', 'Layers'):
        data = compositor_samples(logs['desktop'], b['gen'], b['client'], first, prev, a, b, key)
        require(data['seq_last'] > checkpoint, 'stale app_server result')
        delta['layers'] = data['layers']
        extra['clocked'] = data
        if key == 'Window':
            fields = ' '.join(f'{k}={data[k]}' for k in ('fills', 'copies', 'batches', 'pixels'))
            require(one(lines(files, 'SUMMARY.txt'), 'Window ').split() == ['Window', 'PASS', *fields.split()],
                    'window summary disagrees')
    groups = dict(copy=samples[::2], fill=samples[1::4], batch=samples[3::4])
    samples.sort()
    gaps.sort()
    duration = prev-first
    def scaled(v):
        value = (v*1000+duration//2)//duration
        return f'{value//1000}.{value%1000:03d}'

    fps, ac, sc = scaled(480000000), scaled(100*app), scaled(100*server)
    expected = (f'N150_STATS route=view count=480 period_us={period} duration_us={duration} '
                f'fps={fps} p95_us={samples[455]} p99_us={samples[475]} app_cpu_us={app} '
                f'server_cpu_us={server} app_cpu_pct={ac} server_cpu_pct={sc} ')
    misses, late = sum(t > period for t in samples), sum(2*g > 3*period for g in gaps)
    def pct(sorted_times, q):
        return sorted_times[(len(sorted_times)*q+99)//100-1]
    expected += (f'deadline_misses={misses} late_gaps={late} gap_p95_us={pct(gaps,95)} '
                 f'gap_p99_us={pct(gaps,99)} moves=480 bad_rgb=0')
    for kind, values in groups.items():
        values.sort()
        expected += (f' {kind}_n={len(values)} {kind}_p95_us={pct(values,95)} '
                     f'{kind}_p99_us={pct(values,99)}')
    require(one(lines(files, 'metrics.txt'), 'N150_STATS route=view ') == expected, 'desktop metrics')
    return dict(gen=b['gen'], client=b['client'], delta=delta, duration_us=duration,
                fps=float(fps), p95_us=samples[455], p99_us=samples[475], timing='SYNC_RETURNS',
                deadline_misses=misses, late_gaps=late, app_cpu_pct=float(ac), server_cpu_pct=float(sc),
                scope={'2D': 'BCS_COUNTERS', 'Window': 'WINDOW_BUFFER_BLTS', 'Layers': 'OPAQUE_BATCHES'}[key],
                **extra)


def peer(files, codes, logs, owner, rcs, rates):
    op, command, redraw, proof = (
        (65538, 'rcs', 'resume', 'N150_RCS_DRAW rc=0 loaded=1 pixels=1024 returned=1') if rcs else
        (65539, 'vcs', 'return', 'N150_VCS_IP rc=0 loaded=1 verified=3 y_errors=0 uv_errors=0 stop=0 returned=1'))
    gen, client = owner['gen'], owner['client']
    require(gen and codes.get(command) == codes.get(redraw) == 0, command+' exit')
    view(files, redraw)
    ack = one(lines(files, command+'.log'), 'TL18_QUAL')
    count, elapsed, before = numbers(
        f'TL18_QUAL op={op} ok=1 completed={P} elapsed_us={P} gen={gen} client={client} completed_before={P}',
        ack, command+' reply')
    require(count == before and elapsed <= 15000000, 'reply watermark or deadline')
    log = logs['kernel']
    binding = f' gen={gen} client={client} completed_before={before}'
    engine = one(log, proof.split()[0])
    decision = one(log, f'N150_PEER op={op} ')
    require(engine == proof+binding and decision == f'N150_PEER op={op} rc=0 paused=0'+binding,
            command+' dispatch or return')
    i, j = log.index(engine), log.index(decision)
    require(len(logs['desktop']) <= i < j and snapshot(log[:i])['seq'] <= before, 'stale peer proof')
    first = next((s for s in log[j+1:] if s.startswith('N150_BCS_WORK ')), '')
    require(first.startswith(f'N150_BCS_WORK gen={gen} client={client} seq={before+1} '), 'no BCS resume')
    result = dict(op=op, gen=gen, client=client, elapsed_us=elapsed, completed_before=before, resumed=before+1)
    if rcs:
        require(rates.get('status') == 'CONSISTENT' and rates['samples'][0]['gen'] == gen,
                'missing or inconsistent RCS clock')
        pre = one(log, 'N150_RENDER_PRE ')
        dss, x, y, a, b = numbers(f'N150_RENDER_PRE gen={gen} backing=1 pat=3 wa=1 aux=1 '
                                  f'dss={P} eu1={N} eu2={N} slices1={P} slices2={P}', pre, 'RCS power')
        require(dss <= 63 and x == y < 2**32 and x & 255 != 255 and a == b < 2**32 and a & 255 == 1,
                'unstable RCS census')
        ticks = [k for k, s in enumerate(log) if s.startswith('N150_RCS_CLOCK ')]
        require(len(logs['desktop']) <= log.index(pre) < ticks[0] < ticks[-1] < i and
                rates['samples'][-1]['end_us']-rates['samples'][0]['begin_us'] <= elapsed, 'clock outside draw')
        if any(s.startswith('N150_BCS_PCI') for s in log):
            topo = one(log, 'N150_RCS_TOPO')
            eu, vcs, vecs = numbers(f'N150_RCS_TOPO gen={gen} dss_mask={dss} eu_mask_per_dss={P} '
                                    f'vcs_mask={N} vecs_mask={N}', topo, 'RCS topology')
            enabled = sum(1 << i for i in range(16) if not (x >> (i//2)) & 1)
            require(log.index(pre) < log.index(topo) < ticks[0] and eu == enabled
                    and vcs in (1, 5) and vecs <= 1, 'RCS topology disagrees with engine masks')
            result['topology'] = dict(dss_mask=dss, eu_mask_per_dss=eu, vcs_mask=vcs, vecs_mask=vecs)
    else:
        require(len(logs['after']) <= i, 'IP receipt already present')
    return result


def hcp(files, codes, claims, owner, mixed):
    """Continue the same VD0 STOP chain. Never upgrade the seven original clips."""
    import runpy
    require(mixed and mixed.get('parked_serial') == 19, 'missing AVC predecessor')
    previous = mixed['vd0']
    file_id = mixed['file']
    base, rows = lines(files, 'mixed-kernel.log'), lines(files, 'hcp-kernel.log')
    require(rows[:len(base)] == base and lines(files, 'final.log')[:len(rows)] == rows,
            'HCP snapshots disagree')
    gen, client = owner['gen'], owner['client']
    api = runpy.run_path(str(Path(__file__).resolve().parents[3]/'media/check-vd0-observation.py'))
    tags = ('N150_BCS_VD0_', 'N150_HCP_', 'N150_MEDIA_RETURN', 'N150_VCS_', 'N150_BCS_WORK',
            'N150_PEER', 'N150_IRIS_FILE', 'N150_RCS_IRIS', 'N150_BOARD_BIND')
    events = [s for s in rows[len(base):] if s.startswith(tags)]
    # A new AVC turn is permitted only with its own complete adjudication.
    if 'vld60' not in codes:
        require(not any(s.startswith(tags[:4]) for s in lines(files, 'final.log')[len(rows):]),
                'unreviewed VD0 after HCP')
    watermark = snapshot(base)['seq']

    def work(answer=None):
        nonlocal watermark
        while events and events[0].startswith('N150_BCS_WORK'):
            value, = numbers(f'N150_BCS_WORK gen={gen} client={client} seq={P} fills=[0-9]+ '
                             'copies=[0-9]+ regions=[0-9]+ verified=1', events.pop(0), 'HCP redraw')
            require(value > watermark and (answer is None or value == answer+1), 'HCP BCS sequence')
            watermark = value
            if answer is not None:
                return
        require(answer is None, 'BCS not resumed')

    def turn(profile, fd, count):
        nonlocal previous
        first = previous['serial']
        require(len(events) >= 7+count, 'incomplete HCP transfer')
        batch = events[:7+count]
        del events[:7+count]
        after = api['_observe'](batch[:3]+batch[-4:], previous)
        require(after['serial'] == after['csb_id'] == first+count, 'HCP STOP')
        last = 0
        for seq, row in enumerate(batch[3:-4], 1):
            tag = first+seq
            m = re.fullmatch(f'N150_HCP_SAMPLE gen={gen} profile={profile} file={fd} seq={seq} target={P} '
                             f'serial={tag} id={tag} csb=(?:2|8194) '
                             r'el=([0-9a-f]{8}) cabac=([0-9a-f]{8}) dec=([0-9a-f]{8})', row)
            require(m, 'HCP submission order')
            target = int(m[1])
            status, cabac, dec = (int(s, 16) for s in m.groups()[1:])
            require(target < 2**32-1 and target != last and (fd != client or target == (23 if profile < 32 else 15)-seq),
                    'HCP output alias')
            require(status & 1 and not status & ((1 << 30) | (1 << 7) | (15 << 1) | (15 << 17))
                    and (not status & 0xc000 or (status & 0x8000 and not status & 0x3000))
                    and not (cabac & 0x0879 or dec >> 18), 'HCP completion error')
            if seq == count:
                require(status == after['el_after'], 'HCP terminal EL_STATUS')
            last = target
        previous = after
        return after

    result = {}
    cold = None
    def probe(name, op, profile, mask, labels, remaining):
        nonlocal cold
        work()
        key = f'gen={gen} client={client} profile={profile}'
        reply = lines(files, name+'.log')
        require(len(reply) == 1 and codes.get(name+'back') == 0, 'HCP response count')
        ok, answer, elapsed, before = numbers(f'TL18_QUAL op={op} ok=([01]) completed={P} elapsed_us={N} '
                                             f'gen={gen} client={client} completed_before={P}', reply[0], 'HCP owner')
        require(codes.get(name) == 1-ok and watermark <= answer == before and elapsed <= 15000000,
                'HCP probe binding')
        view(files, name+'back')
        if not ok:
            if events and events[0].startswith('N150_HCP_AVC_READY'):
                base = {8: 19, 32: 41}.get(profile)
                require(base == previous['serial'] and
                        events.pop(0) == f'N150_HCP_AVC_READY {key} file={file_id} last={base} '
                        f'profiles={mask} completed_before={answer}', 'unconfirmed AVC predecessor')
                cold = dict(file=file_id, vd0=previous)
            require(events and events.pop(0) == f'N150_HCP_SKIP {key} loaded=0 completed_before={answer}',
                    'unsafe HCP refusal')
            work(answer)
            work()
            require(not events and not remaining.intersection(codes) and claims.get(labels[0]) == 'BLOCKED'
                    and all(claims.get(k) == 'NOT TESTED' for k in labels[1:]), 'continued after HCP refusal')
            return False
        proof = turn(profile, client, 3)
        stop = proof['serial']
        require(events and events.pop(0) == f'N150_HCP_PROBE {key} first={stop-2} last={stop} id={stop} '
                f'verified=3 y_errors=0 uv_errors=0 rc=0 stop=0 returned=1 completed_before={answer}', 'HCP probe')
        work(answer)
        require(events and events.pop(0) == f'N150_HCP_RESUME {key} completed={answer+1} profiles={mask}',
                'unconfirmed HCP profile')

        return True

    def stream(name, label, clip, profile, fmt):
        nonlocal file_id
        images = 8 if profile < 32 else 9
        work()
        require(codes.get(name) == 0 and claims.get(label) == 'PASS', 'missing HCP worker')
        raw = lines(files, name+'.log')
        pid, = numbers('suite_pid='+P, one(raw, 'suite_pid='), 'HCP worker')
        require(pid < 2**31 and raw[-1] == f'suite_pid={pid}' and
                not any(s.startswith('unresolved_pid=') for s in raw), 'HCP worker status')
        latency = numbers(f'VIDEO {clip} BLOCKED reason=VCS_receipt_missing path=VA format={fmt} '
                          f'decoded={images} synced={images} retired={images} pixels=OK close=OK drops=0 repeats={images-8} '
                          r'check_fps=[0-9]{1,12}\.[0-9]{2} cpu_pct=[0-9]{1,12}\.[0-9]{2} '
                          f'p95_us={N} p99_us={N}', one(raw, 'VIDEO '), 'HCP pixels')
        stop = previous['serial']+8
        require(len(events) >= 16 and latency[0] <= latency[1], 'HCP latency or count')
        fd, = numbers(f'N150_MEDIA_RETURN gen={gen} profile={profile} team={pid} file={P} last={stop} '
                      f'stop={stop} returned=1', events[15], 'HCP client')
        require(file_id < fd < 2**32, 'reused HCP file')
        file_id = fd
        proof = turn(profile, fd, 8)
        events.pop(0)
        counts = '8 pictures' if images == 8 else '9 pictures 8 submissions'
        require(one(lines(files, 'SUMMARY.txt'), label+' ') ==
                f'{label} PASS  {fmt} {counts} STOP={stop}', 'HCP summary')
        result[label] = dict(file=fd, team=pid, profile=profile, format=fmt, vd0=proof, samples=8, pictures=images,
                             p95_us=latency[0], p99_us=latency[1])

    stages = [
        (('main', 65543, 8, 1536), ('ten', 65544, 16, 1560),
         ('mainclip', 'HCP Main', 'hevc-main', 8, 'NV12'), ('tenclip', 'HCP Main10', 'hevc-main10', 16, 'P010')),
        (('vpzero', 65545, 32, 1560), ('vptwo', 65546, 64, 1656),
         ('vpclip', 'VP9 Profile0', 'vp9-8', 32, 'NV12'), ('deepclip', 'VP9 Profile2', 'vp9-10', 64, 'P010')),
    ]
    for i, stage in enumerate(stages):
        pending = [x for group in stages[i:] for x in group]
        labels = [x[1] for x in pending if type(x[1]) is str]
        for request in stage[:2]:
            pending.pop(0)
            remaining = {x[0] for x in pending} | {x[0]+'back' for x in pending if type(x[1]) is int}
            if not probe(*request, labels, remaining):
                return result, cold
        for clip in stage[2:]:
            stream(*clip)
    work()
    require(not events, 'trailing HCP evidence')
    return result, result['VP9 Profile2']



def avc_minute(files, codes, claims, owner, prior, release):
    """Join a single, fully returned AVC worker to the isolated player trace."""
    import runpy
    index = lines(files, 'protocol.txt')
    required = ('vldready', 'vld60', 'vldback')
    if not prior:
        require(not any(k in codes for k in required) and not any(k.startswith('vld') for k in files)
                and not any(s.startswith('vld60_pid=') for s in index)
                and claims.get('AVC60', 'NOT TESTED') == 'NOT TESTED', 'AVC minute without VD0 predecessor')
        return None
    base = prior['vd0']['serial']
    require(release and base in (19, 41, 63) and claims.get('AVC60') == 'BLOCKED'
            and codes.get('vldready') == codes.get('vldback') == 0 and 'vld60' in codes,
            'missing isolated AVC minute or desktop return')
    view(files, 'vldready')
    view(files, 'vldback')
    marker = one(index, 'vld60_pid=')
    player, = numbers('vld60_pid='+P, marker, 'player PID')
    at = index.index(marker)
    require(player < 2**31 and 0 < at < len(index)-1 and index[at-1].startswith('begin vld60 ')
            and index[at+1].startswith('end vld60 '), 'misplaced player PID')
    root = Path(__file__).resolve().parents[3]
    reader = runpy.run_path(str(root/'integration/review-av.py'))
    raw = lines(files, 'vld60.log')
    require(not any(bad in row for row in raw for bad in
                    ('VLD_MODEL', 'VLD_LOST', 'N150_VLD_FAILURE', 'unresolved_pid=')), 'invalid AVC route')
    av = reader['evaluate_capture'](files['vld60.log'], 60, vld=True)
    recorded = av['state'] == 'RECORDED'
    require(codes['vld60'] == (0 if recorded else 2), 'AVC exit status')
    if not recorded:
        # A refused audio route may be known before any file opens, or
        # only after the video worker has consumed part of the stream.
        if any('N150_MEDIAKIT' in row or ' VLD_' in row for row in raw):
            require(av['phase'] not in ('screen_or_roster', 'output', 'worker'), 'impossible AVC phase')
            parser = reader['playback']
            streams = parser.traces(raw, 65536, events=parser.EVENTS | {'VLD_OPEN', 'VLD_FRAME', 'VLD_CLOSE'})
            require(len(streams) == 1, 'AVC controller count')
            (av['pid'], av['controller']), rows = next(iter(streams.items()))
            av['worker'] = reader['vld_route'](raw, rows, av['pid'], complete=False)
    worker = av.get('worker')
    frames = worker['frames'] if worker else 0
    stop = base+frames
    require(one(lines(files, 'SUMMARY.txt'), 'AVC60 ') ==
            f"AVC60 BLOCKED  phase={av['phase']} frames={frames} STOP={stop} speaker and scanout unmeasured",
            'AVC capture summary')
    hcp_log, before, after, final = [lines(files, k+'.log')
                                      for k in ('hcp-kernel', 'vld-start', 'vld-kernel', 'final')]
    require(before[:len(hcp_log)] == hcp_log and after[:len(before)] == before
            and final[:len(after)] == after, 'AVC history changed')
    gen = owner['gen']
    bcs = 'N150_BCS_WORK '
    def events(rows):
        return [s for s in rows if s.startswith('N150_')]
    require(all(s.startswith(bcs) for s in events(before[len(hcp_log):])) and
            all(s.startswith((bcs, 'N150_DESKTOP_END ')) for s in events(final[len(after):])),
            'unreviewed engine before or after AVC')
    start = snapshot(before)['seq']
    end = snapshot(after)['seq']
    require(snapshot(hcp_log)['seq'] < start < end <= release['seq'], 'BCS work missing before or after AVC')
    rows = events(after[len(before):])
    require(rows and rows[-1].startswith(bcs), 'BCS not resumed after AVC')
    av.update(previous_stop=base, bcs_before=start, bcs_after=end, simultaneous_gpu_execution='NOT_MEASURED')
    if not worker:
        require(all(s.startswith(bcs) for s in rows), 'VD0 used after preflight refusal')
        return av
    require(not worker['model'] and player == av['pid'] and worker['pid'] < 2**31,
            'AVC player or worker identity')
    while rows and rows[0].startswith(bcs):
        rows.pop(0)
    while rows and rows[-1].startswith(bcs):
        rows.pop()
    seqs = [*range(1, min(16, frames)+1), *range(120, frames+1, 120)]
    require(len(rows) == 8+len(seqs), 'AVC transfer count')
    fd, = numbers(f"N150_MEDIA_RETURN gen={gen} profile=1024 team={worker['pid']} file={P} "
                  f'last={stop} stop={stop} returned=1', rows.pop(), 'AVC return')
    require(prior['file'] < fd < 2**32, 'reused file')
    parse = runpy.run_path(str(root/'media/check-vd0-observation.py'))['_observe']
    vd0 = parse(rows[:3]+rows[-4:], prior['vd0'])
    require(vd0['serial'] == stop, 'AVC STOP mismatch')
    last = 0
    for seq, row in zip(seqs, rows[3:-4]):
        serial = base+seq
        csb = (serial-1)%2046+1
        m = re.fullmatch(f'N150_VCS_SAMPLE gen={gen} file={fd} seq={seq} target={P} serial={serial} '
                         f'id={csb} csb=(?:2|8194) el=([a-f0-9]{{8}}) mfx=([a-f0-9]{{8}}) '
                         r'conceal=([a-f0-9]{8}) width=1920 height=1088', row)
        require(m and int(m[1]) < 2**32-1 and (seq > 16 or int(m[1]) != last), 'AVC picture tag')
        last = int(m[1])
        el, mfx, conceal = (int(s, 16) for s in m.groups()[1:])
        require(el & 1 and not el & ((1<<30)|(1<<7)|(15<<1)|(15<<17))
                and (not el & 0xc000 or (el & 0x8000 and not el & 0x3000))
                and not (mfx & 0xfbff or conceal & 0xffff)
                and (seq != frames or el == vd0['el_after']), 'AVC completion error')
    av.update(file=fd, vd0=vd0, samples=len(seqs))
    return av


def terminal(files, codes, claims, owner):
    require(claims.get('Release') == 'PASS' and codes.get('finish') == 0, 'missing release proof')
    gen, client = owner['gen'], owner['client']
    replies = lines(files, 'finish.log')
    require(len(replies) == 1, 'release count')
    seq, elapsed, before = numbers(f'TL18_QUAL op=65542 ok=1 completed={P} elapsed_us={N} '
                                   f'gen={gen} client={client} completed_before={P}', replies[0], 'release')
    # Bind the return to every captured engine phase, not just the
    # original or mixed-workload log. A diverging HCP/AVC snapshot must
    # never leave an apparently verified release in the independent report.
    last = lines(files, 'kernel.log')
    for name in ('mixed-kernel.log', 'hcp-kernel.log', 'vld-start.log', 'vld-kernel.log'):
        if name in files:
            current = lines(files, name)
            require(current[:len(last)] == last, 'release history changed '+name)
            last = current
    final = lines(files, 'final.log')
    require(final[:len(last)] == last and len(last) < len(final), 'stale terminal snapshot')
    stop = one(final, 'N150_DESKTOP_END')
    idx = final.index(stop)
    require(idx >= len(last) and stop == f'N150_DESKTOP_END gen={gen} client={client} seq={seq} status=0 restored=1'
            and not any(s.startswith('N150_') for s in final[idx+1:]), 'terminal owner or ordering')
    tail = snapshot(final)
    require(before == seq and 0 < tail['seq'] <= seq and tail['client'] == client and tail['gen'] == gen
            and not any(' returned=0' in s or ' paused=1' in s or s.startswith('N150_BCS_FAILED')
                        for s in final), 'release sequence')
    require(one(lines(files, 'SUMMARY.txt'), 'Release ') ==
            f'Release PASS  gen={gen} client={client} seq={seq} restored=1 CPU', 'release summary')
    return dict(gen=gen, client=client, seq=seq, elapsed_us=elapsed, restored=True)


def refused_iris(files, log, codes, claims, owner):
    # Reconstruct each refusal independently of the shell summary. Bind
    # every token to one file and forbid reuse across client processes.
    events = [row for row in log if row.startswith(('N150_IRIS_FILE', 'N150_IRIS_RETURN',
                                                    'N150_RCS_IRIS', 'N150_IRIS_DECLINE'))]
    gen, previous, results = owner['gen'], owner['client'], {}
    require(not any('state=lost' in row for row in events), 'uncertain Iris request')
    for name in GL_MODES:
        if name not in codes:
            continue
        rows = lines(files, name+'.log')
        ids = [numbers('IRIS_FD file='+P, s, 'client file')[0] for s in rows if s.startswith('IRIS_FD')]
        for fd in ids:
            require(previous < fd < 2**32, 'stale Iris file')
            previous = fd
        if codes[name] != 1:
            continue
        if name in ('blend', 'depth') and rows[-1] == 'FAIL picture transport':
            require(claims['GL '+name] == claims['GL window'] == 'FAIL' and 'present' not in codes,
                    'transport failure presented as success')
            gl(files, codes, name, True, gen, transport_failure=True)
            continue
        require(len(ids) == 1 and claims['GL '+name] == 'BLOCKED' and
                sum(s.startswith('FAIL ') for s in rows) == 1, 'ambiguous Iris refusal')
        fd = ids[0]
        issue = one([s for s in events if f' file={fd} ' in s], 'N150_IRIS_FILE')
        team, = numbers(f'N150_IRIS_FILE gen={gen} team={P} file={fd} measure=0 issued=1', issue, 'grant')
        first = events.index(issue)
        ret = f'N150_IRIS_RETURN gen={gen} team={team} file={fd} returned=1'
        require(team < 2**31 and events.count(ret) == 1, 'release of rejected file')
        last = events.index(ret)
        part = events[first+1:last]
        shared = name in ('draw', 'texture')
        require(0 < len(part) <= (6 if shared else 2 if name == 'compute' else 1) and
                events[first:last+1] == [s for s in events if f' file={fd} ' in s], 'refused file history')
        prefix = [(0, 448, 4), (1, 360, 4), (0, 2464 if name == 'draw' else 1624, 12),
                  (1, 360, 4), (0, 1288, 12)]
        for n, job in enumerate(part, 1):
            rejected = n == len(part)
            suffix = 'refused stage=(?:command|profile)' if rejected else 'completed stage=return'
            slot, size, objects = numbers(f'N150_RCS_IRIS gen={gen} team={team} file={fd} seq={n} slot=([01]) '
                                         f'bytes={P} objects={P} returned=1 state='+suffix, job, 'refusal')
            require((n > 2 or slot == n-1) and not size % 4 and size < 10**8 and objects < 10**5,
                    'invalid refused request')
            if not rejected:
                require((slot, size, objects) == prefix[n-1] if shared else size == 448,
                        'invalid completion before refusal')
        if len(part) >= 4:
            # One successful PBO accounts for three submissions after the
            # two reader initializers. Do not equate any prefix with a PASS.
            expected = [f'IRIS_FD file={fd}']
            if len(part) == 6:
                expected.append('IRIS_RCS_FRAME=1 completed=5 submitted=5 pixels=1024' if name == 'draw' else
                                'IRIS_RCS_TEXTURE=1 completed=5 submitted=5 pixels=16384 new_requests=3')
            require(rows == expected + ['FAIL unsupported Iris submission'], 'shared client refusal')
            require(one(lines(files, 'SUMMARY.txt'), 'GL '+name+' ') ==
                    f'GL {name} BLOCKED  Iris command rejected, file returned, rc=1', 'shared summary')
        else:
            require(not any(s.startswith(('IRIS_RCS_', 'SSBO_XOR', 'PASS', 'UNSUPPORTED')) for s in rows),
                    'unexpected receipt before refusal')
        results[name] = dict(file=fd, team=team, seq=n, slot=slot, stage=job.split('stage=')[-1],
                             completed=n-1, client_receipts=int(n == 6))
    require(sum('state=refused' in row for row in events) == len(results), 'unmatched refusal')
    return results


def iris_evidence(log, gen, name, ids, totals):
    board = log.index(one(log, 'N150_BOARD_BIND '))
    require(len(ids) == len(totals) == 2 and 0 < ids[0] < ids[1] < 2**32, 'two distinct Iris files')
    expected_team, previous, jobs = 0, board, []
    for fd, count in zip(ids, totals):
        issue = one([s for s in log if f' file={fd} ' in s], 'N150_IRIS_FILE ')
        team, = numbers(f'N150_IRIS_FILE gen={gen} team={P} file={fd} measure=0 issued=1', issue, 'Iris grant')
        require(team < 2**31 and (not expected_team or expected_team == team), 'Iris team')
        expected_team = team
        ret = one([s for s in log if f' file={fd} ' in s], 'N150_IRIS_RETURN ')
        require(ret == f'N150_IRIS_RETURN gen={gen} team={team} file={fd} returned=1', 'Iris return')
        first, last = log.index(issue), log.index(ret)
        require(previous < first < last, 'Iris open ordering')
        witness = [i for i, row in enumerate(log) if row.startswith('N150_RCS_IRIS') and f' file={fd} ' in row]
        require(len(witness) == count and (2 if name in SCENES or name == 'compute' else 3) <= count <= 2046
                and first < witness[0] and witness[-1] < last, 'Iris completion count')
        sizes, slots = [], []
        for n, i in enumerate(witness, 1):
            slot, size, objects = numbers(f'N150_RCS_IRIS gen={gen} team={team} file={fd} seq={n} slot=([01]) '
                                    f'bytes={P} objects={P} returned=1 state=completed stage=return',
                                    log[i], 'Iris completion')
            require(size < 10**8 and not size % 4 and objects < 10**5, 'Iris job shape')
            if name in SCENES:
                require(count == 2 and (size, objects) == (SCENES[name], (360, 4))[n-1], name+' batch')
            sizes.append(size)
            slots.append(slot)
        require(slots[:2] == [0, 1] and (sizes == [SCENES[name][0], 360] if name in SCENES else sizes[:2] == [448, 768] if name == 'compute'
                else sizes[:2] == [448, 360] and 0 in slots[2:]),
                'Iris initializer without workload')
        previous = last
        jobs.append(count)
    return dict(team=expected_team, files=ids, completions=jobs, independent_engine_trace=True)


def gl(files, codes, name, measured, gen, transport_failure=False):
    require(codes.get('loader') == 0 and codes.get(name) == int(transport_failure), 'Iris command status')
    require(lines(files, 'loader.log') == ['N150_MESA_LINK=PASS EGL=private DRM=private CONTEXT=none GPU=NOT_RUN'],
            'EGL loader')
    rows = lines(files, name+'.log')
    count = 2 if name in SCENES or name == 'compute' else 36 if name == 'texture' else 32
    workload = dict(depth='contexts=2 views=32 draws=2 exact_pixels=32768 depth=24 stale_refused=2',
                    blend='contexts=2 blends=2 exact_pixels=32768 turns=1,3 stale_refused=2',
                    triangle='contexts=2 triangles=2 exact_pixels=2048 stale_refused=2',
                    compute='compute=2 checked_words=6144',
                    draw='contexts=4 frames=32 exact_pixels=35840 resizes=6 stale_refused=32',
                    texture='contexts=4 texture_frames=32 exact_pixels=524288 panel_frames=4 panel_pixels=9216000 nv12=2 p010=2')[name]
    expected = ('FAIL picture transport' if transport_failure else
                f'PASS adapter=iris-46d4 cycles=2 {workload} rcs_receipts={count} scanout=NOT_RUN')
    require(rows.pop() == expected, 'Iris result')
    ids, totals = [], []
    if measured or any(s.startswith('IRIS_FD') for s in rows):
        stride = 2 if name == 'compute' else count//2
        for offset in (0, stride):
            require(len(rows) > offset, 'missing Iris fd')
            fd, = numbers(f'IRIS_FD file={P}', rows.pop(offset), 'Iris fd')
            ids.append(fd)
    if name == 'compute':
        require(len(rows) == 4 and rows[::2] == [f'SSBO_XOR word=1535 value=0x9e3{x}7c46 unchanged=3071 guards=2048'
                                              for x in (7, 6)], 'SSBO guards')
        for line in rows[1::2]:
            new, done = numbers(f'IRIS_RCS_COMPUTE new_requests={P} completed={P}', line, 'compute receipt')
            require(new <= done, 'compute delta')
            totals.append(done)
    elif name in SCENES:
        pixels = 1024 if name == 'triangle' else 16384
        require(rows == [f'IRIS_RCS_{name.upper()}={color} completed=2 submitted=2 pixels={pixels}'
                         for color in (1, 17)], name+' variant, PBO readback or retirement')
        totals = [2, 2]
    else:
        texture = name == 'texture'
        if texture:
            metric = rows.pop()
            require(metric.startswith('IRIS_TEXTURE_METRICS frames=32 ') and metric.endswith(' repeated=0')
                    and one(lines(files, 'metrics.txt'), 'IRIS_TEXTURE_METRICS ') == metric, 'texture stats')
        require(len(rows) == count, 'Iris receipt count')
        for i, row in enumerate(rows):
            if i % (18 if texture else 16) == 0:
                previous = 0
            marker = 'TEXTURE' if texture else 'FRAME'
            suffix = ' new_requests='+P if texture else ''
            done, submitted, pixels, *delta = numbers(
                f'IRIS_RCS_{marker}={i+1} completed={P} submitted={P} pixels={P}'+suffix, row, 'frame receipt')
            require(done == submitted and done-previous >= (delta or [1])[0]
                    and pixels == ((2304000 if i%18>=16 else 16384) if texture else (1024, 1280, 1152, 1024)[i % 16 // 4]), 'stale frame')
            previous = done
            if (i+1) % (count//2) == 0:
                totals.append(done)
    info = dict(client_receipts=count, readback=workload, independent_engine_trace=False)
    if measured:
        info.update(iris_evidence(lines(files, 'kernel.log'), gen, name, ids, totals))
    return info


def gl_window(files, codes, owner, evidence):
    # Bind the CPU upload and logical readback to both *retired* Iris pairs.
    # This never claims a GPU window compositor or panel scanout.
    require(codes.get('present') == 0, 'missing BScreen presentation')
    pairs = [evidence.get(key, {}) for key in ('GL blend', 'GL depth')]
    require(all(p.get('independent_engine_trace') for p in pairs), 'missing Iris pairs')
    blend, depth = [p['files'] for p in pairs]
    require(blend[-1] < depth[0], 'reused image pair')
    gen, client = owner['gen'], owner['client']
    kernel = lines(files, 'kernel.log')
    last = -1
    for fd in blend+depth:
        start = kernel.index(one([s for s in kernel if f' file={fd} ' in s], 'N150_IRIS_FILE '))
        require(last < start, 'interleaved Iris grants')
        last = kernel.index(one([s for s in kernel if f' file={fd} ' in s], 'N150_IRIS_RETURN '))
    protocol_rows = lines(files, 'protocol.txt')
    start = protocol_rows.index(one(protocol_rows, 'begin present '))
    end = protocol_rows.index(one(protocol_rows, 'end present '))
    require(0 < start < end == start+1 and end+2 < len(protocol_rows), 'missing window boundary')
    marker = one(protocol_rows, 'window_rgba ')
    before, after = numbers(f'window_rgba gen={gen} client={client} seq={P}/{P} '
                            f'blend={blend[0]},{blend[1]} depth={depth[0]},{depth[1]} bytes=131072/131072',
                            marker, 'ordered RGBA')
    require(before <= after <= owner['seq'] and marker == protocol_rows[end+2], 'window owner')
    for index, seq in ((start-1, before), (end+1, after)):
        fills, copies, regions, layers = numbers(
            f'kernel gen={gen} client={client} seq={seq} fills={N} copies={N} regions={N} layers={N}',
            protocol_rows[index], 'window snapshot')
        require(layers <= seq and kernel.count(
            f'N150_BCS_WORK gen={gen} client={client} seq={seq} fills={fills} copies={copies} '
            f'regions={regions} verified=1') == 1, 'missing BCS owner at upload')
    rows = lines(files, 'present.log')
    require(len(rows) == 1, 'extra window evidence')
    read_us, = numbers('N150_GL_WINDOW w=400 h=256 copies=4 rgba_pixels=65536 rgb_pixels=102400 '
                       'bad_rgb=0 bgr_fnv64=36d826607d192e25 read_us='+N+' upload=CPU scanout=UNMEASURED',
                       rows[0], 'GL logical window')
    require(read_us <= 60000000 and one(lines(files, 'SUMMARY.txt'), 'GL window ') ==
            'GL window PASS  BScreen 102400 RGB, CPU upload, scanout unmeasured', 'window summary')
    return dict(scope='BScreen', upload='CPU', scanout='UNMEASURED', read_us=read_us,
                files=blend+depth, rgb_pixels=102400, rgba_bytes=262144, bgr_fnv64='36d826607d192e25')


def loader_links(files, codes):
    # These are idle link probes. They cannot establish a decoded frame.
    markers = {
        'video/player.log': 'N150_PLAYER_LINK=PASS claim=idle kit=private ffmpeg=private factory=resolved '
                            'unloaded=1 decoder=NOT_RUN GPU=NOT_RUN',
        'video/window.log': 'N150_WINDOW_LINK=PASS EGL=private DRM=private VA=private FFmpeg=private '
                            'context=none hidden_view=1 bitmaps=2 VCS=NOT_RUN GPU=NOT_RUN',
        'loader.log': 'N150_MESA_LINK=PASS EGL=private DRM=private CONTEXT=none GPU=NOT_RUN',
    }
    result = {}
    for name, marker in markers.items():
        if name not in files:
            result[name] = 'NOT_OBSERVED'
            continue
        rows = lines(files, name)
        valid = rows.count(marker) == 1 and not any(
            row.startswith(('unresolved_pid=', 'loader_error ')) for row in rows)
        if name.startswith('video/'):
            valid = valid and 'video' in codes and sum(row.startswith('suite_pid=') for row in rows) == 1 \
                and re.fullmatch('suite_pid='+P, rows[-1])
        else:
            valid = valid and codes.get('loader') == 0
        result[name] = 'LINK_ONLY' if valid else 'INCONSISTENT'
    return result


def avc_samples(log, gen, client, worker):
    indices = [i for i, row in enumerate(log) if row.startswith('N150_VCS_SAMPLE')]
    rings = [i for i, row in enumerate(log) if row.startswith('N150_BCS_VD0_RING')]
    require(len(indices) == 11 and len(rings) == 4, 'incomplete per-picture observations')
    bind = log.index(one(log, 'N150_BOARD_BIND '))
    require(rings[1] < bind < rings[2] and rings[3] < log.index(one(log, 'N150_MEDIA_RETURN ')),
            'VD0 window ordering')
    for num, at in enumerate(indices, 1):
        turn = int(num > 3)
        fd, n, dim = (worker, num-3, '256 height=144') if turn else (client, num, '128 height=80')
        require(rings[2*turn] < at < rings[2*turn+1], 'picture outside VD0 turn')
        m = re.fullmatch(f'N150_VCS_SAMPLE gen={gen} file={fd} seq={n} target={P} serial={num} id={num} '
                         'csb=(2|8194) el=([a-f0-9]{8}) mfx=([a-f0-9]{8}) conceal=([a-f0-9]{8}) '
                         f'width={dim}', log[at])
        require(m and int(m[1]) < 2**32-1 and (turn or int(m[1]) == 21+n%2), 'AVC picture tag')
        el = int(m[3], 16)
        require(el & 1 and not el & ((1<<30)|(1<<7)|(15<<1)|(15<<17))
                and (not el & 0xc000 or (el & 0x8000 and not el & 0x3000))
                and not (int(m[4], 16) & 0xfbff or int(m[5], 16) & 0xffff), 'AVC status')
        if num in (3, 11):
            require(' el='+m[3]+' ' in log[rings[2*turn+1]], 'VD0 last status')
    return len(indices)


def video(files, codes, log, owner, service, key):
    profile = PROFILES[key]
    require(profile and service.get('reference_profiles', 0) & profile, 'unsupported or unadvertised profile')
    continued = service.get('measured') and profile == 1024
    require(codes.get('video') == 0 and (continued or 'vcs' not in codes), 'unresolved video run or VD0 conflict')
    rows = lines(files, 'video/SUMMARY.txt')
    require(len(rows) == 7 and rows == lines(files, 'video.log')
            and all(len([s for s in rows if s.startswith('VIDEO '+c+' ')]) == 1 for c in PROFILES),
            'video summary mismatch')
    row = one(rows, 'VIDEO '+key+' ')
    require(row == one(lines(files, 'metrics.txt'), 'VIDEO '+key+' '), 'missing video metrics')
    raw = lines(files, 'video/'+key+'.log')
    require(one(raw, 'VIDEO ') == row and not any(s.startswith('unresolved_pid=') for s in raw), 'worker output')
    pid, = numbers('suite_pid='+P, one(raw, 'suite_pid='), 'worker pid')
    require(pid < 2**31 and raw[-1] == f'suite_pid={pid}', 'invalid worker exit')
    fmt, n = ('P010' if key.endswith('10') else 'NV12'), (9 if key.startswith('vp9') else 8)
    pattern = (f'VIDEO {key} BLOCKED reason=VCS_receipt_missing path=VA format={fmt} decoded={n} synced={n} '
               f'retired={n} pixels=OK close=OK drops=0 repeats={n-8} '
               r'check_fps=([0-9]{1,12}\.[0-9]+) cpu_pct=([0-9]{1,12}\.[0-9]+) '
               f'p95_us={N} p99_us={N}')
    m = re.fullmatch(pattern, row)
    require(m and int(m[3]) <= int(m[4]) <= U64, 'decode, sync, pixels or latency')
    stop = 11 if continued else 8
    last = 11 if continued else 0 if profile == 1024 else 8
    receipt = one(log, 'N150_MEDIA_RETURN ')
    gen = owner['gen']
    serial, = numbers(f'N150_MEDIA_RETURN gen={gen} profile={profile} team={pid} file={P} last={last} '
                      f'stop={stop} returned=1', receipt, 'VCS return')
    require(serial != owner['client'] and serial < 2**32, 'video file serial')
    observed = avc_samples(log, gen, owner['client'], serial) if continued else None
    return dict(profile=profile, gen=gen, team=pid, file=serial, format=fmt, decoded=n, repeats=n-8,
                observed_with_bootstrap=observed,
                parked_serial=stop, last=last, check_fps=float(m[1]), cpu_pct=float(m[2]),
                p95_us=int(m[3]), p99_us=int(m[4]), presentation='NOT_MEASURED')


def review(path, expected=None):
    files, digest = read_zip(path)
    build = build_info(files, expected)
    claims = summary(files, build['source'])
    report = dict(scope='ARCHIVE_CONSISTENCY_ONLY', hardware_verdict=None, scanout='NOT_MEASURED',
                  authenticated=False, archive_sha256=digest, crc32='OK', members=len(files), build=build,
                  reported=claims, evidence={}, rejected={}, errors=[])
    errors = report['errors']
    log = lines(files, 'kernel.log') if 'kernel.log' in files else []
    try:
        report['rcs_clock'] = clock(log)
    except ValueError as exc:
        report['rcs_clock'] = dict(status='REJECTED', reason=str(exc))
        errors.append(str(exc))
    try:
        sid, attach, start = ledger(files, build['source'], log)
        report['sid'] = sid
        codes, stop = protocol(files, sid, build['source'])
        report.update(stop=stop, command_status=codes, loaders=loader_links(files, codes))
        if 'INCONSISTENT' in report['loaders'].values():
            errors.append('private loader evidence incomplete')
        service = report['services'] = services(log, attach, start)
        # A reserved engine cannot simultaneously run its fixed peer.
        if service['iris'] == 'ready':
            require('rcs' not in codes and not any(s.startswith(('N150_RCS_DRAW ', 'N150_RCS_TOPO', 'N150_PEER op=65538 '))
                                                    for s in log), 'private Iris conflicts with fixed draw')
        if service['media'] == 'ready':
            require('vcs' not in codes and not any(s.startswith(('N150_VCS_', 'N150_PEER op=65539 '))
                                                    for s in log), 'private VD0 conflicts with fixed video')
        measured_services(log, service, codes, claims)
        if claims['GL window'] != 'PASS':
            require(not any(s.startswith('window_rgba ') for s in lines(files, 'protocol.txt'))
                    and (claims['GL window'] == 'FAIL' or
                         ('present' not in codes and 'present.log' not in files)), 'unexpected window claim')
        if 'video' in codes:
            require(one(lines(files, 'protocol.txt'), 'video_rc=') ==
                    f"video_rc={codes['video']} media_authority={service['media']} iris_authority={service['iris']}",
                    'service reservation mismatch')
        logs = {}
        previous = []
        for key in ('before', 'desktop', 'after', 'kernel'):
            if key+'.log' in files:
                current = lines(files, key+'.log')
                require(current[:len(previous)] == previous, 'stale or rotated '+key+' snapshot')
                logs[key] = previous = current
        require(not any(s.startswith('N150_BCS_FAILED') or ' paused=1 ' in s or ' returned=0 ' in s
                        for s in log), 'owner failure or missing return')
        owner = report['owner'] = snapshot(log)
        if any(s == 'PASS' for s in claims.values()):
            report['release'] = terminal(files, codes, claims, owner)
        import runpy
        delivery = Path(__file__).resolve().parents[3]/'app_server/review-cadence.py'
        require(delivery.is_file(), 'missing window time reviewer')
        report['cadence'] = runpy.run_path(str(delivery))['evaluate_capture'](files)
        parser = Path(__file__).resolve().parents[3]/'integration/review-av.py'
        require(parser.is_file(), 'missing audio reviewer')
        evaluate = runpy.run_path(str(parser))['evaluate_capture']
        for suffix in ('','24','30','60'):
            label, key = 'Audio'+suffix, 'av'+suffix
            path = key+'.log'
            if claims.get('Release') != 'PASS':
                require(key not in codes and path not in files and claims[label] == 'NOT TESTED',
                        'audio before release')
                continue
            require(key in codes and path in files, 'missing audio capture')
            options = {'fps': int(suffix)} if suffix else {}
            av = report['audio'+suffix] = evaluate(files[path], **options)
            require((claims[label], codes[key]) ==
                    (('SOFTWARE', 0) if av['state'] == 'RECORDED' else ('BLOCKED', 2)), 'audio result')
            if av['state'] == 'BLOCKED':
                require(one(lines(files, 'SUMMARY.txt'), label+' ') == label+' BLOCKED  phase='+av['phase'],
                        'audio refusal phase')
        if service.get('measured') and service['iris'] == 'ready':
            report['iris_refused'] = refused_iris(files, log, codes, claims, owner)
        report['render_pci'] = render_pci(log, start, owner['gen'])
        report['rcs_rate'] = clock_source(log, owner['gen'], report['rcs_clock'])
        report['rcs_cold'] = cold_observations(log, owner, claims)
        if 'samples' in report['rcs_clock']:
            require(owner['gen'] == report['rcs_clock']['samples'][0]['gen'], 'foreign RCS clock')
        if any(s == 'PASS' for s in claims.values()):
            require(owner['gen'] and owner['client'] < 2**32 and {'before', 'desktop'} <= logs.keys()
                    and (not ({'rcs', 'vcs'} & codes.keys()) or 'after' in logs), 'missing desktop owner')
            for key in ('before', 'desktop', 'after'):
                if key not in logs:
                    continue
                totals = snapshot(logs[key])
                stamp = key+' '+' '.join(f'{k}={totals[k]}' for k in
                                          ('gen', 'client', 'seq', 'fills', 'copies', 'regions', 'layers'))
                records = [r for r in lines(files, 'protocol.txt') if r.startswith(key+' ')]
                require(records and records[-1] == stamp, key+' counters disagree')
        if stop != 'none':
            errors.append('suite stopped: '+stop)
        if 'FAIL' in claims.values():
            errors.append('reported test failure')
    except ValueError as exc:
        errors.append(str(exc))
        report['rejected'] = {k: str(exc) for k, s in claims.items() if s == 'PASS'}
        report['status'] = 'REJECTED' if report['rejected'] else 'INCOMPLETE'
        return report

    if any(s.startswith('N150_RENDER_PRE ') for s in log):
        try:
            fields = ('gen', 'backing', 'pat', 'wa', 'aux', 'dss', 'eu1', 'eu2', 'slices1', 'slices2')
            pattern = 'N150_RENDER_PRE '+' '.join(key+'='+N for key in fields)
            report['render_pre'] = dict(zip(fields, numbers(pattern, one(log, 'N150_RENDER_PRE '), 'render precheck')))
        except ValueError as exc:
            errors.append(str(exc))
    for key, state in claims.items():
        if state != 'PASS' or key in ('HCP Main', 'HCP Main10', 'VP9 Profile0', 'VP9 Profile2'):
            continue
        try:
            if key == 'Release':
                data = report['release']
            elif key in ('2D', 'Layers', 'Window'):
                if key == 'Window':
                    require(claims.get('2D') == 'PASS', 'window without 2D receipts')
                data = desktop(files, codes, logs, key)
                need = ['layers'] if key == 'Layers' else ['fills', 'copies', 'regions']
                require(all(data['delta'][k] > 0 for k in need), 'insufficient verified BCS deltas')
            elif key in ('RCS0', 'VCS0 IP'):
                require('after' in logs, 'missing peer snapshot')
                engine = 1 if key == 'RCS0' else 2
                require(not any(s.startswith(f'N150_PEER_SKIP engine={engine} ') for s in log),
                        'preflight refusal conflicts with completion')
                if key == 'VCS0 IP':
                    require(service.get('measured') or service['media'] == 'absent', 'VD0 already reserved')
                data = peer(files, codes, logs, owner, key == 'RCS0', report['rcs_clock'])
            elif key == 'GL window':
                data = gl_window(files, codes, owner, report['evidence'])
            elif key.startswith('GL '):
                require(service['iris'] == 'ready' and
                        (('RCS0' in report['evidence']) if service.get('measured') else claims['RCS0'] == 'BLOCKED'),
                        'Iris without an exclusive service reservation')
                data = gl(files, codes, key[3:], service.get('measured'), owner['gen'])
            elif key in PROFILES:
                require(all(report['loaders'][key] == 'LINK_ONLY' for key in ('video/player.log', 'video/window.log')),
                        'missing private video loader receipts')
                # With both private services reserved neither fixed peer
                # runs, so the latest retained snapshot is desktop.log.
                require((('VCS0 IP' in report['evidence']) if service.get('measured') else claims['VCS0 IP'] == 'BLOCKED')
                        and not any(s.startswith('N150_MEDIA_RETURN ') for s in logs.get('after', logs['desktop'])),
                        'stale or conflicting media receipt')
                data = video(files, codes, log, owner, service, key)
            else:
                raise ValueError('software or unrecognized hardware claim')
            if key == 'VCS0 IP' or key in PROFILES:
                import runpy
                parser = Path(__file__).resolve().parents[3]/'media/check-vd0-observation.py'
                if not parser.is_file():
                    raise ValueError('missing VD0 observation parser')
                api = runpy.run_path(str(parser))
                pair = service.get('measured') and service['reference_profiles'] and any(
                    r.startswith('N150_MEDIA_RETURN ') for r in log)
                if pair:
                    initial, final = api['observe_pair'](log)
                    observed = initial if key == 'VCS0 IP' else final
                    require(log.index(one(log, 'N150_MEDIA_RETURN ')) >
                            max(i for i, r in enumerate(log) if r.startswith('N150_BCS_VD0_BACK ')),
                            'file returned before VD0')
                else:
                    observed = api['observe'](log)
                require(observed['epoch'] == owner['gen'] and
                        observed['serial'] == (3 if key == 'VCS0 IP' else data['parked_serial']),
                        'VD0 submission mismatch')
                data['vd0'] = observed
            report['evidence'][key] = data
        except ValueError as exc:
            report['rejected'][key] = str(exc)
    # The last window job is never part of the proof for the preceding
    # codec suite. Its log extends the exact previous snapshot.
    if 'mixed' in codes or 'mixed-kernel.log' in files or 'mixed.log' in files:
        import runpy
        try:
            require('mixed' in codes and 'Mixed' in claims and codes.get('video') == 0,
                    'mixed command outside the suite')
            module = Path(__file__).with_name('mixed.py')
            require(module.is_file(), 'missing mixed playback reviewer')
            extended = lines(files, 'mixed-kernel.log')
            detail = runpy.run_path(str(module))['review_mixed'](
                lines(files, 'mixed.log'), log, extended, owner['gen'], owner['client'], codes['mixed'])
            if detail['request'] == 'avc-copy':
                previous = report['evidence'].get('h264-ip')
                require(previous and previous['file'] == detail['prior_file']
                        and previous['team'] == detail['prior_worker']
                        and previous['observed_with_bootstrap'] == 11 and claims['Mixed'] == 'BLOCKED',
                        'unproven AVC predecessor or mixed hardware claim')
            else:
                require(claims['Mixed'] == 'SOFTWARE' and service['media'] == 'absent',
                        'unconfirmed mixed CPU result')
            detail['bcs_work_samples'] = sum(r.startswith('N150_BCS_WORK ') for r in extended[len(log):])
            detail['simultaneous_gpu_execution'] = 'NOT_MEASURED'
            report['mixed'] = detail
        except ValueError as exc:
            if codes.get('mixed') or stop != 'none':
                errors.append('mixed playback incomplete: '+str(exc))
            else:
                report['rejected']['Mixed'] = str(exc)
    elif claims.get('Mixed') == 'SOFTWARE':
        report['rejected']['Mixed'] = 'missing CPU run'
    vld_prior = None
    if {'main', 'mainback', 'ten', 'tenback', 'mainclip', 'tenclip', 'vpzero', 'vpzeroback', 'vptwo', 'vptwoback', 'vpclip', 'deepclip'} & codes.keys() or 'hcp-kernel.log' in files:
        try:
            hcp_evidence, vld_prior = hcp(files, codes, claims, owner, report.get('mixed'))
            report['evidence'].update(hcp_evidence)
        except ValueError as exc:
            report['rejected']['HCP'] = str(exc)
    elif any(claims.get(k) == 'PASS' for k in ('HCP Main', 'HCP Main10', 'VP9 Profile0', 'VP9 Profile2')) or any(
            row.startswith('N150_HCP_') for row in (lines(files, 'final.log') if 'final.log' in files else [])):
        report['rejected']['HCP'] = 'missing HCP proof'
    try:
        report['avc60'] = avc_minute(files, codes, claims, owner, vld_prior, report.get('release'))
    except ValueError as exc:
        report['rejected']['AVC60'] = str(exc)
    try:
        report['result_index'] = result_index(files, build['source'], claims)
    except ValueError as exc:
        report['rejected']['RESULTS.tsv'] = str(exc)
    if report['rejected']:
        report['status'] = 'REJECTED'
    elif errors or not report['evidence']:
        report['status'] = 'INCOMPLETE'
    else:
        report['status'] = 'CONSISTENT'
    return report


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('archive', type=Path)
    parser.add_argument('--build', help='expected 40-digit Git revision')
    args = parser.parse_args()
    try:
        report = review(args.archive, args.build)
    except (OSError, ValueError, zipfile.BadZipFile, struct.error, EOFError, NotImplementedError) as exc:
        print(json.dumps(dict(status='INVALID_INPUT', hardware_verdict=None, error=str(exc))))
        return 2
    print(json.dumps(report, indent=2, sort_keys=True))
    return 0 if report['status'] == 'CONSISTENT' else 1


if __name__ == '__main__':
    sys.exit(main())
