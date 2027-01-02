#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Read one RAM-panel ZIP and verify the recorded CPU return without running its contents."""
import argparse
import hashlib
from pathlib import Path
import re
import struct
import sys
import zlib


# N150SuiteArchive.h emits an ordered subset of STORE members. There are
# no extra fields, descriptors, directories, comments or OS-specific flags.
MEMBERS = """SUMMARY.txt BUILD.txt RESULTS.tsv
RENKU-N150-EARLY.txt RENKU-N150-RUN002.txt RENKU-N150-ROUTE.txt
activate.log restore.log returnview.log keepactive.log keepback.log
metrics.txt protocol.txt kernel.log before.log desktop.log after.log
view.log cpu.log server.log rcs.log vcs.log resume.log return.log
loader.log compute.log draw.log texture.log triangle.log blend.log depth.log
present.log av.log av24.log av30.log av60.log reference.log video.log
mixed.log mixed-kernel.log finish.log final.log
main.log mainback.log ten.log tenback.log mainclip.log tenclip.log hcp-kernel.log
vpzero.log vpzeroback.log vptwo.log vptwoback.log vpclip.log deepclip.log
vldready.log vld-start.log vld60.log vldback.log vld-kernel.log
video/SUMMARY.txt video/player.log video/window.log video/h264-ip.log
video/hevc-main.log video/hevc-main10.log video/vp9-8.log video/vp9-10.log
video/av1-8.log video/av1-10.log""".split()
REQUIRED = set(MEMBERS[:11]) | {'protocol.txt', 'before.log', 'desktop.log', 'kernel.log',
                              'finish.log', 'final.log'}
LIMIT = 128 * 1024 * 1024
MAX_ZIP = LIMIT + sum(76 + 2*len(name) for name in MEMBERS) + 22
ROUTE = 'owner_module pci_reserve n150_open attach ram_clone ram_start ram_bind ram_stop ram_resume'.split()
POS = r'[1-9][0-9]{0,17}'
NUM = r'(?:0|[1-9][0-9]{0,17})'
VIEW = ('TL18_VIEW_CHECK w=400 h=256 commands=16 samples=17 rgb_pixels=1740800 bad_rgb=0 '
        'bgr_fnv64=971b60326d5a6d41 scanout=UNMEASURED')


class Rejected(ValueError):
    pass


def require(condition, reason):
    if not condition:
        raise Rejected(reason)


def match(pattern, value, reason):
    parsed = re.fullmatch(pattern, value, flags=re.ASCII)
    require(parsed, reason)
    return parsed.groups()


def unpack(blob):
    # Reconstruct the expected central directory from the local entries
    # and payloads. Validate all CRCs, including unrelated logs.
    require(22 <= len(blob) <= MAX_ZIP, 'ZIP size')
    key, disk, first, n, count, size, offset, comment = struct.unpack('<I4H2IH', blob[-22:])
    require((key, disk, first, comment) == (0x06054b50, 0, 0, 0) and
            0 < n == count <= len(MEMBERS) and offset + size == len(blob)-22, 'ZIP end')
    files = {}
    central = bytearray()
    position = total = start = 0
    for _ in range(count):
        require(position + 30 <= offset, 'ZIP short local header')
        fields = struct.unpack_from('<I5H3I2H', blob, position)
        name_len = fields[-2]
        crc, length = fields[6:8]
        require(fields == (0x04034b50, 20, 0, 0, 0, 33, crc, length, length, name_len, 0),
                'ZIP noncanonical header')
        total += length
        begin = position + 30 + name_len
        require(length <= 32*1024*1024 and total <= LIMIT and begin+length <= offset,
                'ZIP member bounds')
        raw = blob[position+30:begin]
        name = raw.decode('ascii')
        require(name in MEMBERS[start:], 'ZIP unknown, duplicated or reordered member')
        start = MEMBERS.index(name) + 1
        data = blob[begin:begin+length]
        require(zlib.crc32(data) == crc, 'ZIP CRC '+name)
        central += struct.pack('<I6H3I5H2I', 0x02014b50, 20, *fields[1:], 0, 0, 0, 0, position)
        central += raw
        files[name] = data
        position = begin+length
    require(position == offset and central == blob[offset:-22], 'ZIP directory or offset mismatch')
    require(REQUIRED <= files.keys(), 'missing evidence '+','.join(sorted(REQUIRED-files.keys())))
    return files


def rows(files, name):
    data = files[name]
    require(data.endswith(b'\n') and b'\r' not in data and b'\0' not in data, 'text framing '+name)
    require(data.count(b'\n') <= 16000, 'excessive row count '+name)
    return data[:-1].decode('utf-8').split('\n')


# Pin the OS and the exact 17 entries produced by files_for_launcher().
# The candidate revision is checked independently of this immutable suffix.
MANIFEST_SHA = 'd34474f61843bd8334cfa53e6ea8c949d42f7b7020dc2183a0623bdec61c2a36'
# The exact published #165 image is retained for independent replay.
# Never accept its old launcher hash for a different build (or vice versa).
RAM165_BUILD = '8e9a7c07136daadcb377d836fd6af46d200866fb'
RAM165_MANIFEST_SHA = '964476834ca5ccc76cd635cd60333fd1ea38854c3b8d5b543ebc0d862c95e6ab'


def ledger(files, build):
    recorded, _, tail = files['BUILD.txt'].partition(b'\n')
    expected = RAM165_MANIFEST_SHA if build == RAM165_BUILD else MANIFEST_SHA
    require(recorded == build.encode() and hashlib.sha256(tail).hexdigest() == expected,
            'BUILD.txt candidate, OS or RAM suite mismatch')
    route = rows(files, 'RENKU-N150-ROUTE.txt')
    require(len(route) == 10, 'boot route length')
    sid, = match('candidate_session_v1=([a-f0-9]{32})', route[2], 'boot SID')
    halves = {sid[:16], sid[16:]}
    require(len(halves) == 2 and not halves & {'0'*16, 'f'*16}, 'reserved SID')
    tag = [f'candidate_telemetry=15 build={build} sid={sid}', route[2]]
    require(route == ['format=renku_desktop_1', *tag, *[f'route={s} status=0' for s in ROUTE[:5]],
                      'route_capture=complete', 'route_context=end'], 'boot route identity or order')
    early = rows(files, 'RENKU-N150-EARLY.txt')
    final = rows(files, 'RENKU-N150-RUN002.txt')
    probe = early[2:-3]
    require(early == ['capture_stage=early', 'n150_report_exit=0', *probe, *tag,
                      'candidate_early=NOT_RUN'], 'early ledger')
    require(final == [*probe, *tag, 'candidate_execution=NOT_RUN',
                      f'candidate_m2_v3=NOT_RUN build={build}',
                      f'desktop_profile_v1=active build={build} sid={sid}',
                      'capture_stage=final early=recorded session=v1', 'n150_report_exit=0',
                      'candidate_report_exit=0', 'capture=complete'], 'final ledger')
    require(probe and probe[0] == 'RENKU-N150 RUN002 read-only report v5' and
            probe[-1].startswith('probe_only submission_enabled=0 see_candidate_execution=1 '),
            'probe boundary')
    fixed = ['pci_8086_46d4_1e50_8039=confirmed source=pci.bus_manager matches=1 revision=0',
             'dmar=confirmed source=ACPICA stage=parsed status=0', 'DRHD=2 RMRR=1 address_bits=39',
             'boot_layout=confirmed boot_area=confirmed stride=4800 active_scanout=confirmed']
    inventory = [r for r in probe if r.startswith('efi_boot_inventory=')]
    require(len(inventory) == 1 and all(probe.count(r) == 1 for r in fixed), 'boot prerequisites')
    match(r'efi_boot_inventory=valid records=[1-9][0-9]* bytes=[1-9][0-9]* authority=none',
          inventory[0], 'EFI inventory')
    for r in probe:
        require('QUARANTINED' not in r and (r in fixed or not r.startswith(
            ('pci_', 'dmar=', 'DRHD=', 'boot_layout=', 'candidate_', 'capture',
             'n150_report_exit=', 'desktop_profile_', 'submission_'))), 'conflicting boot evidence')
    return sid


def returnview(files):
    identity = None
    for name, stage, old, new in (('keepactive.log', 'active', 'b007332e45e42725', '35a3b51d34d7e725'),
                                  ('keepback.log', 'returned', '35a3b51d34d7e725', '99707f5c8cbd8f25')):
        reports = rows(files, name)
        require(len(reports) == 1, 'retained window framing')
        key = match(rf'N150_RETAINED stage={stage} team=({POS}) thread=({POS}) '
                    'x=32 y=1056 w=96 h=64 samples=2 rgb_pixels=12288 bad_rgb=0 '
                    f'old_bgr_fnv64={old} new_bgr_fnv64={new} scanout=UNMEASURED',
                    reports[0], 'retained window RGB')
        require(max(map(int,key)) <= 2147483647 and identity in (None, key), 'window changed')
        identity = key
    view = rows(files, 'returnview.log')
    require(len(view) == 2 and view[0] == VIEW, 'returnview RGB result or framing')
    sync, read = match(r'TL18_VIEW_TIMES screen=1920x1200 sync_us=([0-9/]{31,143}) '
                       r'read_us=([0-9/]{33,152})', view[1], 'returnview screen or times')
    for group, n in ((sync, 16), (read, 17)):
        values = group.split('/')
        require(len(values) == n and all(re.fullmatch(r'0|[1-9][0-9]{0,7}', s) for s in values)
                and sum(map(int, values)) <= 60000000, 'returnview timing values')


def finish(files):
    require(files['activate.log'] == b'TL18_PANEL start ok=1\n', 'activation receipt')
    require(files['restore.log'] == b'TL18_PANEL stop ok=1\n', 'stop receipt')
    lines = rows(files, 'finish.log')
    require(len(lines) == 1, 'duplicate FINISH')
    done, gen, client, before = map(int, match(
        rf'TL18_QUAL op=65542 ok=1 completed=({POS}) elapsed_us=[0-9]{{1,9}} '
        rf'gen=({POS}) client=({POS}) completed_before=({POS})', lines[0], 'FINISH result'))
    require(before == done and client < 2**32, 'FINISH completion or client')
    return gen, client, done


def frame(row, sid):
    x4 = r'(?:0|[1-9][0-9]{0,3})'
    pub, gen, seq, stage, x, y, w, h, area = match(
        rf'N150_RAM_FRAME n150_sid={sid} publisher=({POS}) generation=({POS}) seq=({POS}) '
        rf'stage=(boot|active|full|dirty) x=({x4}) y=({x4}) w=({x4}) h=({x4}) '
        r'pixels=([1-9][0-9]{0,6}) CPU=1 end', row, 'frame identity or format')
    pub, gen, seq, x, y, w, h, area = map(int, (pub, gen, seq, x, y, w, h, area))
    require(x+w <= 1200 and y+h <= 1920 and w*h == area, stage+' frame bounds or area')
    if stage in ('boot', 'full'):
        require(seq == 1 and area == 2304000, stage+' first full frame')
    else:
        require(seq > 1 and (stage != 'dirty' or area < 2304000), stage+' sequence or size')
    return stage, (pub, gen, seq, area)


def snapshots(files, sid, owner):
    # Every captured snapshot starts at the same owner_module receipt.
    # An intact final.log ends after FINISH but before the stop command.
    gen, client, done = owner
    snaps = {}
    prev = b''
    for label in ('before', 'desktop', 'after', 'mixed-kernel', 'hcp-kernel',
                  'vld-start', 'vld-kernel', 'final', 'kernel'):
        name = label+'.log'
        if name in files:
            data = files[name]
            require(data.endswith(b'\n') and data.startswith(prev), 'snapshot chain '+name)
            snaps[label] = data.count(b'\n')
            prev = data
    require(snaps['kernel'] <= 16000, 'kernel log length')
    order = [*ROUTE[:5], 'boot', 'iris', 'media', 'pci', *ROUTE[5:7],
             'active', 'END', *ROUTE[7:], 'full', 'dirty']
    events = []
    frames = {}
    current = (0,)*6
    samples = [current+(0,)]
    layers = seen = pending = paired = 0
    total_re = re.compile(
        rf'app_server TL18 frame_total gen={gen} client={client} src={((client+1)<<32)-2} '
        rf'dst={((client+1)<<32)-1} submit=({POS}) complete=({POS}) ctl=[0-9]+ '
        rf'exec=[0-9]+ verified=({POS}) .* failed=0')
    layer_re = re.compile(
        rf'app_server TL18 frame_layers requests=({NUM}) verified=({NUM}) pixels=[0-9]+ '
        rf'gather_B=[0-9]+ complete=({NUM})')
    unsafe = ('<DROP>', '<TRUNC>', 'DMAR FAULT', 'N150_BCS_FAILED', 'N150_BCS_VD0_UNAVAILABLE',
              'stream_lost=1', 'binding_lost=1', ' returned=0', ' paused=1', ' pair_ok=0')
    work = ('N150_BCS_WORK', 'N150_HCP_', 'N150_RCS_IRIS', 'N150_IRIS_FILE',
            'N150_MEDIA_RETURN', 'N150_VCS_', 'N150_PEER ', 'N150_BOARD_BIND')
    for n, line in enumerate(rows(files, 'kernel.log'), 1):
        require(not any(k in line for k in unsafe), 'lost or failed work')
        if line.startswith(work):
            require('ram_bind' in events and 'END' not in events, 'work outside desktop session')
        if line.startswith('N150_BCS_'):
            require('END' not in events, 'BCS after FINISH')
        if 'N150_RAM_FRAME' in line:
            stage, fields = frame(line, sid)
            events.append(stage)
            frames[stage] = fields
        elif 'n150_route' in line or 'n150_sid' in line:
            stage, = match(rf'n150_sid={sid} n150_route stage=([a-z0-9_]+) status=0 end',
                           line, 'route identity or format')
            require(stage in ROUTE, 'route stage')
            events.append(stage)
            if stage == 'ram_bind':
                require(n <= snaps['before'], 'late bind')
            elif stage == 'ram_stop':
                require(n > snaps['final'], 'stop before final snapshot')
        elif line.startswith('N150_IRIS '):
            match(r'N150_IRIS authority=(absent|ready) delegated=0', line, 'Iris reservation')
            events.append('iris')
        elif line.startswith('N150_MEDIA '):
            if line != 'N150_MEDIA authority=absent delegated=0 profiles=0':
                mask, = match(r'N150_MEDIA authority=ready reference_profiles=([1-9][0-9]{0,3}) '
                              'delegated=0', line, 'media reservation')
                require(not int(mask) & ~1656 and int(mask) & 1536 in (0, 1536), 'media mask')
            events.append('media')
        elif 'N150_BCS_PCI' in line:
            publisher, epoch, cls, a, b = map(int, match(
                rf'N150_BCS_PCI publisher=({POS}) gen=({POS}) bus=0 slot=2 function=0 '
                r'class=([1-9][0-9]{0,5}) bar0_flags=([1-9][0-9]{0,2}) bar2_flags=([1-9][0-9]{0,2})',
                line, 'PCI identity'))
            require(publisher < epoch == gen and cls >> 16 == 3 and
                    all(v < 256 and v & 7 == 4 for v in (a, b)), 'PCI generation or flags')
            events.append('pci')
        elif 'N150_DESKTOP_END' in line:
            require(line == f'N150_DESKTOP_END gen={gen} client={client} seq={done} status=0 restored=1'
                    and max(v for k, v in snaps.items() if k not in ('final', 'kernel')) < n
                    <= snaps['final'], 'terminal receipt, owner or placement')
            events.append('END')
        elif 'N150_BCS_WORK' in line:
            values = tuple(map(int, match(
                rf'N150_BCS_WORK gen=({POS}) client=({POS}) seq=({POS}) fills=({NUM}) '
                rf'copies=({NUM}) regions=({NUM}) verified=1', line, 'BCS sample')))
            prior = current
            require(values[:2] == (gen, client) and prior[2] < values[2] <= done and
                    all(a <= b for a, b in zip(prior[3:], values[3:])), 'BCS sample progression')
            current = values
        elif line.startswith('app_server TL18 frame_total '):
            total = total_re.fullmatch(line)
            paired = 0
            if total and current[0] and len(set(total.groups())) == 1:
                paired = int(total[1])
        elif line.startswith('app_server TL18 frame_layers '):
            layer = layer_re.fullmatch(line)
            if paired and layer:
                requests, verified, complete = map(int, layer.groups())
                if complete == paired and seen <= verified <= min(complete, requests):
                    seen, pending = verified, complete
            paired = 0
        else:
            require(line.startswith(('app_server TL18 frame_', 'app_server TL18 compose_',
                                     'app_server N150_WINDOW_BLT ', 'N150_BCS_', 'N150_RCS_',
                                     'N150_HCP_', 'N150_VCS_', 'N150_IRIS_FILE', 'N150_IRIS_RETURN',
                                     'N150_IRIS_DECLINE', 'N150_MEDIA_RETURN ', 'N150_PEER ',
                                     'N150_PEER_SKIP ', 'N150_RENDER_PRE ', 'N150_BOARD_BIND ')),
                    'unknown kernel record')
        # Layer evidence becomes visible only once a BCS sample covers
        # the matching frame_total. The two sampling intervals differ.
        if pending and pending <= current[2]:
            layers, pending = seen, 0
        samples.append(current+(layers,))
        require(events == order[:len(events)], 'RAM or desktop event order')
    require(events == order and current[0], 'incomplete kernel evidence')
    boot, active, full, dirty = (frames[k] for k in ('boot', 'active', 'full', 'dirty'))
    require(all(v[0] == publisher for v in frames.values()), 'frame publisher differs from PCI')
    require(boot[1] == active[1] < full[1] == dirty[1], 'RAM generations')
    counters = {k: samples[n] for k, n in snaps.items()}
    require(counters['desktop'][2] > 0, 'missing desktop BCS samples')
    return frames, counters, samples


def protocol(files, build, sid, frames, counters, samples):
    lines = rows(files, 'protocol.txt')
    require(12 <= len(lines) <= 16000 and lines[0] == f'build={build} sid={sid} route=complete'
            and lines[-2] == 'results_index=v1', 'protocol header or index')
    end_time, = match(rf'finished seconds=({NUM}) stop=none', lines[-1], 'protocol footer')
    pub, returned = frames['full'][:2]
    special = {
        'TL18_PANEL start ok=1': 'started', 'TL18_PANEL stop ok=1': 'stopped',
        f'panel_frames publisher={pub} returned_generation={returned} full=2304000 dirty=1 '
        'CPU=1 scanout=UNMEASURED': 'frames',
        'panel_return proof=confirmed prior=none': 'confirmed'
    }
    # Keep command boundaries explicit. A repeated GUI readiness poll
    # does not authorize a repeated START, FINISH or STOP.
    commands, trace, latest = [], [], {}
    running = None
    clock = waits = last_seq = 0
    known = set(samples)
    for line in lines[1:-2]:
        if line.startswith(('begin ', 'end ', 'wait ')):
            action, label, status, seconds = match(
                rf'(begin|end|wait) ([a-z0-9]+)( rc=[0-9]{{1,3}}| gui=75)? seconds=({NUM})',
                line, 'command framing')
            require(clock <= int(seconds) <= int(end_time), 'protocol clock')
            clock = int(seconds)
            if action == 'begin':
                require(not running and not status and label not in commands
                        and label+'.log' in files, 'repeated or missing command '+label)
                running, waits = label, 0
                commands.append(label)
            elif action == 'end':
                require(label == running and status and status.startswith(' rc='), 'command pairing')
                if label in ('activate', 'view', 'server', 'finish', 'restore', 'keepactive', 'keepback', 'returnview'):
                    require(status == ' rc=0', 'failed command '+label)
                running = None
            else:
                waits += 1
                require(label == running and status == ' gui=75' and waits <= 3,
                        'invalid GUI readiness poll')
                continue
            trace.append(action+' '+label)
        elif line in special:
            require(not running, 'receipt during command')
            trace.append(special[line])
        elif line.split(' ', 1)[0] in counters:
            label, *vals = match(
                rf'([a-z0-9-]+) gen=({NUM}) client=({NUM}) seq=({NUM}) fills=({NUM}) '
                rf'copies=({NUM}) regions=({NUM}) layers=({NUM})', line, 'snapshot counters')
            sample = tuple(map(int, vals))
            require(sample in known and last_seq <= sample[2],
                    'protocol and BCS sample disagree')
            require(not running or (label == 'kernel' and running not in ('activate', 'finish', 'restore')),
                    'unexpected snapshot during command')
            if 'finish' in commands:
                require((label == 'final' and 'restore' not in commands) or
                        (label == 'kernel' and running == 'returnview'), 'snapshot after finish')
            last_seq = sample[2]
            latest[label] = sample
            if label != 'kernel':
                trace.append(label)
        else:
            match(r'(?:video_rc=[0-9]+ media_authority=(?:ready|absent) iris_authority=(?:ready|absent)'
                  r'|window_rgba gen=[0-9]+ client=[0-9]+ seq=[0-9]+/[0-9]+ blend=[0-9]+,[0-9]+ '
                  r'depth=[0-9]+,[0-9]+ bytes=131072/131072|vld60_pid=[0-9]+)',
                  line, 'unknown protocol record')
    require(not running and commands[:5] == ['activate', 'keepactive', 'cpu', 'view', 'server'] and
            commands[-8:] == ['finish', 'restore', 'keepback', 'returnview', 'av', 'av24', 'av30', 'av60'],
            'command order')
    start = ['begin activate', 'end activate', 'started', 'begin keepactive', 'end keepactive', 'begin cpu', 'end cpu',
             'before', 'begin view', 'end view', 'begin server', 'end server', 'desktop']
    tail = ['begin restore', 'end restore', 'stopped', 'begin keepback', 'end keepback', 'begin returnview', 'end returnview',
            'frames', 'confirmed', *[a+' '+cmd for cmd in commands[-4:] for a in ('begin', 'end')]]
    i = trace.index('begin finish')
    finals = trace[i+2:-len(tail)]
    require(trace[:len(start)] == start and trace[-len(tail):] == tail and
            1 <= len(finals) <= 6 and all(s == 'final' for s in finals) and
            not set(trace[len(start):i]) & ({'before', 'final'} | set(special.values())),
            'protocol receipts or timing')
    for label, expected in counters.items():
        if label != 'kernel':  # overwritten by the post-return snapshot
            require(latest.get(label) == expected, 'snapshot counters differ '+label)


def index(files, build, owner):
    summary = rows(files, 'SUMMARY.txt')
    table = rows(files, 'RESULTS.tsv')
    require(summary[0] == f'N150 {build[:10]}  |  scanout timing unmeasured' and
            table[0] == 'source\ttest\tlayer\tbackend\tresult\tlog\tdetail' and
            len(summary) == len(table), 'results index header or row count')
    gen, client, done = owner
    detail = f'gen={gen} client={client} seq={done} restored=1 CPU panel=returned'
    seen = set()
    for line, text in zip(table[1:], summary[1:]):
        fields = line.split('\t')
        require(len(fields) == 7 and fields[0] == build and fields[1] not in seen,
                'results format, build or duplicate')
        _, label, layer, backend, state, log, why = fields
        seen.add(label)
        status = {'CPU': 'SOFTWARE', 'NOT_RUN': 'NOT TESTED'}.get(state, state)
        require(label and log in files and text.startswith(label+' ') and
                status in ('PASS', 'SOFTWARE', 'NOT TESTED', 'BLOCKED', 'FAIL') and
                text[len(label):].lstrip(' ').replace('\t', ' ') == status+'  '+why,
                'summary/index mismatch')
        if label == 'Release':
            require(text == 'Release PASS  '+detail and fields[2:] ==
                    ['session', 'owner', 'PASS', 'finish.log', detail], 'release verdict')
    require('Release' in seen, 'release verdict missing')


def verify(blob, build):
    require(re.fullmatch('[a-f0-9]{40}', build) and build != '0'*40, 'expected full commit ID')
    files = unpack(blob)
    sid = ledger(files, build)
    owner = finish(files)
    returnview(files)
    frames, counters, samples = snapshots(files, sid, owner)
    protocol(files, build, sid, frames, counters, samples)
    index(files, build, owner)
    return (f'RAM_RETURN=CONSISTENT build={build} sid={sid} publisher={frames["boot"][0]} '
            f'boot_generation={frames["boot"][1]} active_seq={frames["active"][2]} '
            f'returned_generation={frames["full"][1]} dirty_seq={frames["dirty"][2]} '
            f'dirty_pixels={frames["dirty"][3]} sha256={hashlib.sha256(blob).hexdigest()} '
            'CPU=1 scanout=UNMEASURED hardware_verdict=NONE')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('archive', type=Path, help='original N150-Results.zip')
    parser.add_argument('--build', required=True, help='expected 40-digit lowercase Git commit ID')
    args = parser.parse_args()
    try:
        require(args.archive.is_file(), 'regular ZIP file required')
        with args.archive.open('rb') as f:
            print(verify(f.read(MAX_ZIP + 1), args.build))
    except (OSError, ValueError, struct.error) as error:
        print(f'RAM_RETURN=REJECTED reason={error}', file=sys.stderr)
        return 1
    return 0


if __name__ == '__main__':
    sys.exit(main())
