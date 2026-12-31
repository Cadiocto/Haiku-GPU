#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Replay the Live shell fixture, then challenge the independent archive reader."""
import json
from pathlib import Path
import runpy
import subprocess as sp
import sys
import tempfile
import zipfile

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[4]
CLI = HERE/'review-suite.py'
MODEL = runpy.run_path(str(REPO/'tests/run002-tl18-desktop/suite-system.py'))
API = runpy.run_path(str(CLI))
BUILD = MODEL['BUILD']
PRE = 'N150_RENDER_PRE gen=73 backing=1 pat=3 wa=1 aux=1 dss=3 eu1=0 eu2=0 slices1=1 slices2=1'
PCI = 'N150_BCS_PCI publisher=71 gen=73 bus=0 slot=2 function=0 class=196608 bar0_flags=4 bar2_flags=12'
RATE = 'N150_RCS_RATE gen=73 ctc0=0 rpm0=14 ctc1=0 rpm1=14 nominal_hz=19200000'
TOPO = 'N150_RCS_TOPO gen=73 dss_mask=33 eu_mask_per_dss=64572 vcs_mask=5 vecs_mask=1'
CLOCK = [f'N150_RCS_CLOCK gen=73 sample={i} begin_us={1000000+11250*i} end_us={1000002+11250*i} '
         f'ticks={5000+216000*i} valid=1' for i in range(3)]


def produce(work, mode):
    MODEL['run'](work, mode)
    dest = work/'boot/home/Desktop/N150-Results.zip'
    folder = dest.with_suffix('')
    # Supply the complete manifest. Do not repair or reorder any Live records.
    (folder/'BUILD.txt').write_bytes((work/'manifest').read_bytes())
    for name in ('before', 'desktop', 'after', 'kernel'):
        rows = (folder/(name+'.log')).read_text().splitlines()
        assert rows[4].startswith('N150_IRIS ') and rows[5].startswith('N150_MEDIA ')
        if mode != 'between_layers':
            assert rows[6] == PCI
        if any(line.startswith('N150_RCS_DRAW ') for line in rows):
            pre = PRE.replace('dss=3 eu1=0 eu2=0', 'dss=33 eu1=25 eu2=25')
            expected = [PRE, *CLOCK] if mode == 'between_layers' else [RATE, pre, TOPO, *CLOCK]
            i = rows.index(expected[0])
            assert rows[i:i+len(expected)] == expected
    dest.rename(work/(mode+'-original.zip'))
    sp.run([work/'boot/system/data/n150-test/n150_suite_report', 'archive'], check=True)
    return dest


def test_cold():
    entry = 'N150_RCS_ENTRY gen=73 mi=00000300 gfx=00000000 el=00000000 ctl=00000000'
    topo = 'N150_RCS_COLD_TOPO gen=73 dss_mask=33 eu_disable=25 slice_enable=1 eu_mask_per_dss=64572 vcs_mask=5 vecs_mask=1'
    skip = 'N150_PEER_SKIP engine=1 reason=legacy loaded=0 returned=1 gen=73 client=4 completed_before=48'
    back = 'N150_PEER op=65538 rc=-7 paused=0 gen=73 client=4 completed_before=48'
    rate, *ticks = [r.replace('N150_RCS_', 'N150_RCS_COLD_') for r in [RATE, *CLOCK]]
    rows = [PCI, entry, rate, topo, *ticks, skip, back]

    def read(lines):
        return API['cold_observations'](lines, dict(gen=73, client=4), dict(RCS0='BLOCKED'))

    result = read(rows)
    assert not result['loaded'] and not result['authorization'] and result['rate']['status'] == 'IN_RANGE'
    assert read([PCI, entry, rate, 'N150_RCS_COLD_NO_CLOCK gen=73 reason=preimage', skip, back])['topology'] is None
    assert read([PCI, entry, rate, topo, 'N150_RCS_COLD_NO_CLOCK gen=73 reason=deadline', skip, back])['timing']['reason']=='deadline'
    bad = [rows[:i]+rows[i+1:] for i in range(len(rows))]
    bad.extend([rows+[CLOCK[0]], rows+[rate], [*rows[:3], topo.replace('64572','65535'), *rows[4:]],
                rows[:-1]+[back.replace('paused=0','paused=1')], [PCI,entry,rate,*ticks,topo,skip,back]])
    for lines in bad:
        try:
            read(lines)
        except ValueError:
            continue
        raise AssertionError(lines)
    print(f'PASS cold RCS restored or no timestamp, negative={len(bad)} GPU=NOT_RUN')


def main(work):
    test_cold()
    MODEL['prepare'](work)
    kit = work/'payload'
    sp.run([sys.executable, '-B', HERE.parent/'video-139/prepare.py', kit], check=True)
    (kit/'N150-Run.sh').write_bytes((MODEL['APP']/'N150-Run.sh').read_bytes())
    inventory = ''.join(API['sha'](f.read_bytes())+'  '+f.name+'\n' for f in sorted(kit.iterdir()))
    (work/'manifest').write_text(BUILD+'\n'+API['OS']+'\n'+inventory)
    rejected = 0

    def cli(path, status, build=BUILD):
        p = sp.run([sys.executable, '-B', CLI, path, '--build', build], text=True, capture_output=True,
                   cwd=work, timeout=10)
        assert not p.stderr and p.returncode == status, (p.returncode, status, p.stdout, p.stderr)
        result = json.loads(p.stdout)
        assert result['hardware_verdict'] is None
        return result

    def change(member, old, new, key='', status=1):
        nonlocal rejected
        members = ('desktop.log', 'after.log', 'kernel.log') if member == 'snapshots' else (member,)
        assert all(old in baseline[k] for k in members), (member, old)
        # Keep later cumulative snapshots identical for a focused mutation.
        if 'kernel.log' in members:
            members += ('mixed-kernel.log', 'hcp-kernel.log', 'final.log')
        elif 'mixed-kernel.log' in members:
            members += ('hcp-kernel.log', 'final.log')
        if 'hcp-kernel.log' in members:
            members += ('vld-start.log', 'vld-kernel.log')
        if 'vld-kernel.log' in members:
            members += ('final.log',)
        path = work/'changed.zip'
        with zipfile.ZipFile(path, 'w') as archive:
            for name, data in baseline.items():
                archive.writestr(name, data.replace(old, new) if name in members else data)
        report = cli(path, status)
        if key:
            assert key in report['rejected'] and key not in report['evidence'], (key, report)
        rejected += 1

    # Long captures can contain a clock, audio and video row for every
    # delivery. Only the four one-minute traces get the extended line budget.
    for key, n, expected in (('av.log',20001,False), ('av24.log',70000,True), ('av30.log',70000,True),
                             ('vld60.log',70001,False), ('av60.log',70001,False), ('av60.log',0,False)):
        archive = work/'bounds.zip'
        with zipfile.ZipFile(archive, 'w') as stream:
            for label in ('BUILD.txt', 'SUMMARY.txt'):
                stream.writestr(label, 'x')
            stream.writestr(key, b'x\n'*n if n else b'x'*((12<<20)+1))
        try:
            API['read_zip'](archive)
        except ValueError as exc:
            assert not expected and str(exc) == 'invalid log '+key
            rejected += 1
        else:
            assert expected
    # A transport failure may preserve independent evidence, but can never
    # produce a GL window or completion for that client.
    failed = cli(produce(work, 'pbo_closed'), 1)
    assert failed['status'] == 'INCOMPLETE' and failed['release']['restored']
    assert {'h264-ip', 'GL blend'} <= failed['evidence'].keys()
    assert not {'GL depth', 'GL window'} & failed['evidence'].keys()
    for jobs in (3,4,5):
        partial = cli(produce(work, f'reject_shared{jobs}'), 0)
        assert partial['release']['restored'] and 'h264-ip' in partial['evidence']
        for name in ('draw','texture'):
            record = partial['iris_refused'][name]
            assert record['completed'] == jobs and record['client_receipts'] == int(jobs==5)
            assert 'GL '+name not in partial['evidence']
    for refused, key in (('pbo_refused', 'depth'), ('pbo_noblend', 'blend')):
        rejected_pair = cli(produce(work, refused), 0)
        assert rejected_pair['iris_refused'][key]['stage'] == 'command'
        assert 'GL window' not in rejected_pair['evidence'] and 'h264-ip' in rejected_pair['evidence']
    for mode in ('normal', 'iris', 'media', 'avc_ok', 'vp9_ok', 'between_layers', 'measured', 'reject_trace'):
        path = produce(work, mode)
        result = cli(path, 0)
        assert result['status'] == 'CONSISTENT' and result['crc32'] == 'OK'
        checks = result['evidence']
        assert {'2D', 'Layers'} <= checks.keys()
        assert checks['2D']['scope'] == 'BCS_COUNTERS' and checks['2D']['timing'] == 'SYNC_RETURNS'
        assert checks['Layers']['clocked']['layers'] == 2
        if mode == 'between_layers':
            assert 'Window' not in checks
        else:
            assert checks['Window']['clocked']['pixels'] == 1314802
        if mode == 'between_layers':
            assert result['render_pci'] is None and 'topology' not in checks['RCS0']
        else:
            assert result['render_pci']['iris_class_match'] and result['render_pci']['gen'] == 73
            if mode != 'iris':
                assert result['rcs_rate'] == dict(status='IN_RANGE', nominal_hz=19200000, authorization=False)
                assert checks['RCS0']['topology'] == dict(dss_mask=33, eu_mask_per_dss=64572, vcs_mask=5, vecs_mask=1)
        freq = result['rcs_clock']
        if mode == 'iris':
            assert freq['status'] == 'NOT_OBSERVED' and 'RCS0' not in checks
        else:
            assert 'RCS0' in checks
            assert [x['midpoint_hz'] for x in freq['intervals']] == [19200000]*2
            assert freq['common_hz'][0] < 19200000 < freq['common_hz'][1]
        with zipfile.ZipFile(path) as z:
            baseline = {k: z.read(k).decode() for k in z.namelist()}
        if mode == 'between_layers':
            # Pre-window-telemetry archives have no Window summary item.
            old = next(s for s in baseline['SUMMARY.txt'].splitlines(True) if s.startswith('Window '))
            with zipfile.ZipFile(work/'legacy.zip', 'w') as archive:
                for name, data in baseline.items():
                    if name == 'RESULTS.tsv':
                        continue
                    if name == 'protocol.txt':
                        data = data.replace('results_index=v1\n', '')
                    archive.writestr(name, data.replace(old, '') if name == 'SUMMARY.txt' else data)
            assert 'Window' not in cli(work/'legacy.zip', 0)['reported']
        if mode == 'reject_trace':
            assert result['iris_refused']['draw']['slot'] == 0 and 'GL draw' not in checks
            assert 'GL texture' in checks and 'h264-ip' in checks
            change('kernel.log', 'state=refused stage=profile', 'state=refused stage=bind')
            change('kernel.log', 'file=53 returned=1', 'file=54 returned=1')
            change('kernel.log', 'file=53 seq=3', 'file=53 seq=2')
        if mode == 'measured':
            assert result['release']['restored']
            assert result['avc60']['phase'] == 'output' and 'worker' not in result['avc60']
            change('vld60.log', 'decode=NONE requested=PRIVATE_VLD', 'decode=CPU', 'AVC60')
            assert checks['HCP Main']['vd0']['serial'] == 33 and checks['HCP Main10']['vd0']['serial'] == 41
            for old, new in (('cabac=00000000', 'cabac=00000001'), ('dec=00000000', 'dec=00040000'),
                             ('profiles=1560', 'profiles=1536'), ('file=101 seq=4', 'file=101 seq=5'),
                             ('first=20 last=22', 'first=21 last=22'), ('serial=33 id=33', 'serial=33 id=32'),
                             ('last=41 stop=41', 'last=40 stop=41'), ('profile=8 completed=51', 'profile=8 completed=52')):
                change('hcp-kernel.log', old, new, 'HCP')
            assert checks['VP9 Profile0']['vd0']['serial'] == 55 and checks['VP9 Profile2']['vd0']['serial'] == 63
            assert checks['VP9 Profile2']['pictures'] == 9 and checks['VP9 Profile2']['samples'] == 8
            for old, new in (('profiles=1656', 'profiles=1560'), ('target=14 serial=42', 'target=22 serial=42'),
                             ('last=63 stop=63', 'last=62 stop=63'), ('file=102 seq=4', 'file=101 seq=4')):
                change('hcp-kernel.log', old, new, 'HCP')
            change('vpclip.log', 'repeats=1', 'repeats=0', 'HCP')
            change('deepclip.log', 'synced=9', 'synced=8', 'HCP')
            change('tenclip.log', 'format=P010', 'format=NV12', 'HCP')
            change('mainclip.log', 'pixels=OK', 'pixels=BAD', 'HCP')
            change('final.log', ' restored=1', ' restored=0', 'Release')
            change('final.log', 'N150_DESKTOP_END gen=73', 'N150_DESKTOP_END gen=74', 'Release')
            change('finish.log', ' client=4 ', ' client=5 ', 'Release')
            # Diverge only one later phase. Historically terminal()
            # validated just mixed-kernel.log and could report restoration
            # even when a later HCP/AVC capture contradicted final.log.
            for checkpoint in ('hcp-kernel.log','vld-start.log','vld-kernel.log'):
                changed = work/'diverging-release.zip'
                rows = baseline[checkpoint].splitlines(True)
                assert rows and rows[0].strip()
                rows[0] = rows[0].rstrip('\n')+' stale_snapshot=1\n'
                with zipfile.ZipFile(changed, 'w') as archive:
                    for name, data in baseline.items():
                        archive.writestr(name, ''.join(rows) if name==checkpoint else data)
                bad = cli(changed, 1)
                assert 'release' not in bad and 'Release' in bad['rejected'], (checkpoint,bad)
                rejected += 1
            change('kernel.log', 'slot=0 bytes=2464', 'slot=1 bytes=2464')
            assert checks['VCS0 IP']['vd0']['serial'] == 3 and checks['h264-ip']['vd0']['serial'] == 11
            assert 'RCS0' in checks and 'GL compute' in checks and result['services']['measured']
            assert checks['GL triangle']['files'] == [57, 58] and result['audio']['state'] == 'BLOCKED'
            assert checks['GL blend']['files'] == [59,60]
            assert checks['GL depth']['files'] == [61,62]
            window = checks['GL window']
            assert window['files'] == [59,60,61,62] and window['scope'] == 'BScreen'
            assert window['upload'] == 'CPU' and window['scanout'] == 'UNMEASURED'
            change('depth.log', 'DEPTH=17', 'DEPTH=1', 'GL depth')
            change('depth.log', 'depth=24', 'depth=16', 'GL window')
            change('depth.log', 'file=62', 'file=60', 'GL depth')
            change('kernel.log', 'bytes=3984 objects=13', 'bytes=3984 objects=14', 'GL depth')
            change('kernel.log', 'file=62 returned=1', 'file=61 returned=1', 'GL window')
            change('kernel.log', 'file=62 seq=2 slot=1', 'file=62 seq=2 slot=0', 'GL depth')
            for old, new in (('copies=4', 'copies=3'), ('36d826607d192e25', '36d826607d192e24'),
                             ('read_us=11', 'read_us=60000001'), ('upload=CPU', 'upload=GPU'),
                             ('scanout=UNMEASURED', 'scanout=PASS'), ('bad_rgb=0', 'bad_rgb=1'),
                             ('N150_GL_WINDOW', 'extra\nN150_GL_WINDOW')):
                change('present.log', old, new, 'GL window')
            change('protocol.txt', 'depth=61,62', 'depth=62,61', 'GL window')
            change('protocol.txt', 'bytes=131072/131072', 'bytes=131071/131073', 'GL window')
            change('protocol.txt', 'end present rc=0', 'end present rc=1', 'GL window')
            change('RESULTS.tsv', 'BScreen\tCPU_upload', 'BScreen\tIris_RCS0', 'RESULTS.tsv')
            change('blend.log', 'BLEND=17', 'BLEND=1', 'GL blend')
            change('blend.log', 'pixels=16384', 'pixels=1024', 'GL blend')
            change('blend.log', 'file=60', 'file=57', 'GL blend')
            change('kernel.log', 'bytes=2192 objects=14', 'bytes=3032 objects=14', 'GL blend')
            change('triangle.log', 'TRIANGLE=17', 'TRIANGLE=1', 'GL triangle')
            change('triangle.log', 'pixels=1024', 'pixels=1023', 'GL triangle')
            change('triangle.log', 'file=58', 'file=57', 'GL triangle')
            change('kernel.log', 'bytes=3032 objects=14', 'bytes=3032 objects=13', 'GL triangle')
            change('kernel.log', 'bytes=3032 objects=14', 'bytes=3024 objects=14', 'GL triangle')
            change('av.log', 'phase=output', 'phase=complete', 'Release')
            change('av.log', 'decode=CPU', 'decode=GPU', 'Release')
            change('av24.log', 'closed=1', 'closed=0', 'Release')
            change('av30.log', 'closed=1', 'closed=0', 'Release')
            change('av60.log', 'scanout=UNMEASURED', 'scanout=OK', 'Release')
            assert checks['GL compute']['completions'] == [2, 2] and checks['GL texture']['files'] == [55, 56]
            assert checks['h264-ip']['observed_with_bootstrap'] == 11
            assert result['mixed']['parked_serial'] == 19 and result['mixed']['prior_file'] == 90
            change('mixed-kernel.log', 'last=19 stop=19', 'last=19 stop=11', 'Mixed')
            change('mixed-kernel.log', 'file=99 seq=1', 'file=90 seq=1', 'Mixed')
            change('mixed.log', 'moves=16', 'moves=15', 'Mixed')
            change('mixed.log', 'request=avc-copy', 'request=cpu', 'Mixed')
            change('mixed.log', 'pts_us=67000', 'pts_us=66000', 'Mixed')
            for old, new in (('file=90 seq=4', 'file=90 seq=3'), ('target=22 serial=1', 'target=21 serial=1'),
                             ('mfx=00000000', 'mfx=00000001'), ('conceal=00000000', 'conceal=00000002'),
                             ('csb=8194', 'csb=3'), ('width=256 height=144', 'width=128 height=80'),
                             ('id=10 csb=', 'id=9 csb=')):
                change('kernel.log', old, new, 'h264-ip')
            change('compute.log', 'IRIS_FD file=52', 'IRIS_FD file=51', 'GL compute')
            for old, new in (('file=51 seq=2', 'file=51 seq=3'), ('file=52 returned=1', 'file=50 returned=1'),
                             ('file=53 seq=3', 'file=54 seq=3'), ('bytes=768', 'bytes=360'),
                             ('bytes=2464', 'bytes=2463'), ('issued=1', 'issued=0'), ('stage=return', 'stage=clock'),
                             ('seq=50 iris=', 'seq=49 iris='), ('iris=1 profiles=', 'iris=0 profiles='),
                             ('profiles=1536', 'profiles=1552'), ('last=11 stop=11', 'last=8 stop=8'),
                             ('serial=3 id=3', 'serial=0 id=0'), ('serial=11 id=11', 'serial=10 id=10')):
                change('kernel.log', old, new)
        if mode in MODEL['MEDIA']:
            clip, profile, _, last, _ = MODEL['MEDIA'][mode]
            assert checks[clip]['profile'] == profile and checks[clip]['last'] == last
            assert 'VCS0 IP' not in checks
            change('kernel.log', ' stop=8 ', ' stop=7 ', clip)
            change('kernel.log', ' team=', ' team=7', clip)
            change('kernel.log', f' last={last} ', ' last=1 ', clip)
            change('video/'+clip+'.log', 'pixels=OK', 'pixels=BAD', clip)
            change('video/player.log', 'GPU=NOT_RUN', 'GPU=UNKNOWN', clip)
            change('video/'+clip+'.log', 'suite_pid=', 'suite_pid=4\nsuite_pid=', clip)
            change('SUMMARY.txt', 'av1-8 SOFTWARE', 'av1-8 PASS', 'av1-8')
        else:
            assert checks['VCS0 IP']['resumed'] == 50
        if mode == 'iris':
            assert checks['GL texture']['client_receipts'] == 36
            change('compute.log', '0x9e377c46', '0x9e377c47', 'GL compute')
            change('draw.log', 'completed=4 submitted=4', 'completed=3 submitted=3', 'GL draw')
            change('texture.log', 'new_requests=1', 'new_requests=0', 'GL texture')
            change('texture.log', 'pixels=2304000', 'pixels=16384', 'GL texture')
            change('texture.log', 'panel_pixels=9216000', 'panel_pixels=9215999', 'GL texture')
            change('texture.log', 'nv12=2 p010=2', 'nv12=4 p010=0', 'GL texture')
        if mode != 'normal':
            continue
        change('RESULTS.tsv', 'OpenGL\tUNKNOWN', 'OpenGL\tIris_RCS0', 'RESULTS.tsv')
        change('RESULTS.tsv', 'av1-10\tdecode\tCPU', 'av1-10\tdecode\tVCS0', 'RESULTS.tsv')
        for old, new in (('sample=1', 'sample=0'), ('end_us=1000002', 'end_us=1000051'),
                         ('valid=1', 'valid=0'), ('ticks=221000', 'ticks=5999'),
                         ('ticks=437000', 'ticks=837000'), ('ticks=437000', 'ticks=5000'),
                         ('begin_us=1011250', 'begin_us=1009999'), (CLOCK[1]+'\n', ''),
                         ('gen=73 sample=1', 'gen=74 sample=1'), ('eu2=25', 'eu2=1'),
                         ('rpm0=14', 'rpm0=15'), ('ctc1=0', 'ctc1=1'), ('gen=73 ctc0=', 'gen=74 ctc0='),
                         ('nominal_hz=19200000', 'nominal_hz=1'), (RATE, RATE+'\n'+RATE),
                         (TOPO+'\n', ''), (TOPO, TOPO+'\n'+TOPO), ('dss_mask=33', 'dss_mask=3'),
                         ('eu_mask_per_dss=64572', 'eu_mask_per_dss=65535'), ('vcs_mask=5', 'vcs_mask=3'),
                         ('vecs_mask=1', 'vecs_mask=2'), ('gen=73 dss_mask=', 'gen=74 dss_mask='),
                         ('N150_PEER op=65538 rc=0', 'N150_PEER op=65538 rc=-1')):
            change('kernel.log', old, new, 'RCS0')
        change('kernel.log', 'verified=3 y_errors=0', 'verified=3 y_errors=1', 'VCS0 IP')
        change('return.log', '1920x1200', '1200x1920', 'VCS0 IP')
        change('view.log', '971b6032', '971b6033', '2D')
        change('server.log', 'route=view', 'route=cpu_bitmap', '2D')
        change('metrics.txt', 'route=view', 'route=cpu_bitmap', '2D')
        change('before.log', 'seq=16', 'seq=17', '2D')
        change('metrics.txt', 'deadline_misses=0', 'deadline_misses=1', '2D')
        change('metrics.txt', 'copy_n=240', 'copy_n=0', '2D')
        change('protocol.txt', 'kernel gen=73 client=4 seq=16 fills=16 copies=16 regions=4',
               'kernel gen=73 client=4 seq=32 fills=32 copies=32 regions=8', '2D')
        for replacement in ('at_us=1 angle=90', 'at_us=10000000 angle=270', 'at_us=16000000 angle=90'):
            change('snapshots', 'at_us=10000000 angle=90', replacement, 'Layers')
        change('snapshots', 'verified=1 pixels=1024 gather_B=4096',
               'verified=3 pixels=3072 gather_B=12288', 'Layers')
        change('SUMMARY.txt', 'pixels=1314802', 'pixels=1', 'Window')
        for old, new in (('pixels=3887974', 'pixels=3887973'), ('copies=6 batches=2', 'copies=6 batches=1'),
                         ('client=4 seq=48 fills=3', 'client=5 seq=48 fills=3'),
                         ('client=4 seq=48 fills=3', 'client=4 seq=47 fills=3'),
                         ('N150_WINDOW_BLT', 'NO_WINDOW_BLT')):
            change('snapshots', old, new, 'Window')
        change('RENKU-N150-EARLY.txt', MODEL['SID'], MODEL['SID'][::-1], '2D')
        change('kernel.log', 'N150_IRIS authority=', 'N150_IRIS authority=ready delegated=0\nN150_IRIS authority=', 'RCS0')
        change('BUILD.txt', API['OS'], '0'*40, status=2)
        change('BUILD.txt', 'av1-10.nvp', 'av1-8.nvp', status=2)
        cli(path, 2, '0'*40)
        corrupt = work/'broken.zip'
        data = bytearray(path.read_bytes())
        data[data.index(b'BCS0')] ^= 1
        corrupt.write_bytes(data)
        cli(corrupt, 2)
        with zipfile.ZipFile(path, 'a') as z:
            z.writestr('../extra.log', 'outside')
        cli(path, 2)
        rejected += 3
    # Linux-only clock/worker and system-log model. The real recorder,
    # ZIP32 writer and two independent readers process the full minute.
    for mode, base, file_id, failed in (('vld_cold_main', 19, 99, 'HCP Main'),
                                        ('vld_cold_vp9', 41, 101, 'VP9 Profile0')):
        path = produce(work, mode)
        report = cli(path, 0)
        av = report['avc60']
        assert report['reported'][failed] == 'BLOCKED' and failed not in report['evidence']
        assert av['state'] == 'RECORDED' and av['previous_stop'] == base and av['vd0']['serial'] == base+3780
        assert av['vd0']['csb_id'] == base+3780-2046 and av['file'] > file_id
        assert av['samples'] == 47 and report['release']['restored']
        with zipfile.ZipFile(path) as z:
            baseline = {k: z.read(k).decode() for k in z.namelist()}
        ready = next(s for s in baseline['hcp-kernel.log'].splitlines(True) if s.startswith('N150_HCP_AVC_READY '))
        change('hcp-kernel.log', ready, '', 'AVC60')
        change('hcp-kernel.log', ready, ready*2, 'HCP')
        change('hcp-kernel.log', ready, ready.replace(f'file={file_id}', 'file=98'), 'HCP')
        change('hcp-kernel.log', ready, ready.replace(f'last={base}', 'last=11'), 'HCP')
        change('hcp-kernel.log', ready, ready.replace('profiles=', 'profiles=0'), 'HCP')
    for mode in ('vld_first_hevc', 'vld_first_vp9'):
        skipped = cli(produce(work, mode), 0)
        assert skipped['avc60'] is None and skipped['release']['restored']
        assert 'vld60' not in skipped['command_status']
    partial = cli(produce(work, 'vld_partial'), 0)
    assert partial['avc60']['phase'] == 'incomplete' and partial['avc60']['decode'] == 'NONE'
    assert partial['avc60']['worker']['frames'] == 3780 and partial['release']['restored']
    assert 'metrics' not in partial['avc60']
    path = produce(work, 'vld_complete')
    report = cli(path, 0)
    minute = report['avc60']
    assert report['reported']['AVC60'] == 'BLOCKED' and minute['state'] == 'RECORDED'
    assert minute['pid'] != minute['worker']['pid'] and minute['worker']['frames'] == 3780
    assert minute['file'] == 104 and minute['samples'] == 47 and minute['vd0']['serial'] == 3843
    assert minute['vd0']['csb_id'] == 1797 and minute['metrics']['paired'] == 3600
    assert minute['bcs_before'] == 55 and minute['bcs_after'] == 56
    assert minute['hardware_verdict'] == 'NONE' and minute['simultaneous_gpu_execution'] == 'NOT_MEASURED'
    cpu24 = report['audio24']
    assert report['reported']['Audio24'] == 'SOFTWARE' and cpu24['state'] == 'RECORDED'
    assert cpu24['decode'] == 'CPU' and cpu24['fps'] == 24
    assert cpu24['analysis']['frames']['distinct_ids'] == cpu24['metrics']['paired'] == 1440
    with zipfile.ZipFile(path) as z:
        baseline = {k: z.read(k).decode() for k in z.namelist()}
    for old, new in (('fps=24', 'fps=25'), ('views=1440', 'views=1439'),
                     ('paired=1440', 'paired=1439'), ('decode=CPU', 'decode=GPU')):
        change('av24.log', old, new, 'Release')
    missing = work/'missing24.zip'
    with zipfile.ZipFile(missing, 'w') as archive:
        for name, body in baseline.items():
            if name != 'av24.log':
                archive.writestr(name, body)
    assert 'Release' in cli(missing, 1)['rejected']
    rejected += 1
    for old, new in (('serial=2103 id=57', 'serial=2103 id=58'),
                     ('serial=3843 id=1797', 'serial=3843 id=1798'),
                     ('file=104 last=3843', 'file=103 last=3843'), ('stop=3843', 'stop=3842'),
                     ('seq=120 target=100', 'seq=121 target=100'),
                     ('width=1920 height=1088', 'width=1920 height=1080'),
                     ('file=104 seq=1 ', 'file=105 seq=1 '),
                     ('conceal=00000000 width=1920', 'conceal=00000001 width=1920'),
                     ('N150_BCS_WORK gen=73 client=4 seq=56', 'lost')):
        change('vld-kernel.log', old, new, 'AVC60')
    for old, new in (('VLD_FRAME', 'VLD_CLOSE'), ('paired=3600', 'paired=3599'),
                     ('mixer=3 output=2 clock=2', 'mixer=3 output=1 clock=2'),
                     ('decode=PRIVATE_VLD', 'decode=CPU'), ('ram_bytes=11757312000', 'ram_bytes=11757312001'),
                     ('N150_MEDIAKIT open=', 'VLD_MODEL cpu_pixels=1\nN150_MEDIAKIT open=')):
        change('vld60.log', old, new, 'AVC60')
    change('protocol.txt', 'vld60_pid='+str(minute['pid']), 'vld60_pid='+str(minute['worker']['pid']), 'AVC60')
    change('vldready.log', 'bad_rgb=0', 'bad_rgb=2', 'AVC60')
    change('vldback.log', 'w=400', 'w=300', 'AVC60')
    for old, new in (('bus=0', 'bus=1'), ('slot=2', 'slot=1'), ('bar0_flags=4', 'bar0_flags=5'),
                     ('gen=73', 'gen=74'), ('publisher=71', 'publisher=73')):
        try:
            API['render_pci'](['N150_MEDIA ', PCI.replace(old, new)], 2, 73)
        except ValueError:
            rejected += 1
        else:
            raise AssertionError((old, new))
    missing = 2**32-1
    for m, r, other, hz, state in ((0, 14, 14, 19200000, 'IN_RANGE'), (0, 6, 6, 24000000, 'OUT_OF_RANGE'),
                                  (1, missing, missing, 0, 'OVERRIDE_UNMAPPED'), (0, 32, 32, 0, 'RESERVED'),
                                  (0, 14, 20, 0, 'UNSTABLE'), (0, missing, missing, 0, 'UNAVAILABLE'),
                                  (missing, missing, missing, 0, 'UNAVAILABLE')):
        line = f'N150_RCS_RATE gen=73 ctc0={m} rpm0={r} ctc1={m} rpm1={other} nominal_hz={hz}'
        value = API['clock_source']([PCI, line, PRE], 73, API['clock'](CLOCK))
        assert value == dict(status=state, nominal_hz=hz or None, authorization=False)
    assert API['clock_source']([PCI, RATE], 73, {})['status'] == 'NOMINAL_ONLY'
    assert API['clock_source']([PRE, *CLOCK], 73, API['clock'](CLOCK)) is None
    # Inversion of NativeRcsIrisMeasurements::rate must include
    # exactly the passing integer endpoints, even at the 50-us limit.
    for width in (0, 1, 50):
        clock = [f'N150_RCS_CLOCK gen=7 sample={i} begin_us={1+11250*i} end_us={1+11250*i+width} '
                 f'ticks={5000+216000*i} valid=1' for i in range(3)]
        lo, hi = API['clock'](clock)['common_hz']
        for hz in (lo-1, lo, hi, hi+1):
            accepted = ((11250-width-1)*hz//1000000 <= 216000 <=
                        ((11250+width+1)*hz+999999)//1000000)
            assert accepted == (lo <= hz <= hi)
    print(f'PASS review-suite archives=14 negative={rejected} rate_boundaries=12 MODEL=1 GPU=NOT_RUN')


if __name__ == '__main__':
    with tempfile.TemporaryDirectory() as root:
        main(Path(root).resolve())
