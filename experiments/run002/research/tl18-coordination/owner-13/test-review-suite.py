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
PROBE = '''RENKU-N150 RUN002 read-only report v5
efi_boot_inventory=valid records=10 bytes=4096 authority=none
pci_8086_46d4_1e50_8039=confirmed source=pci.bus_manager matches=1 revision=0
dmar=confirmed source=ACPICA stage=parsed status=0
table_bytes=136 revision=2 flags=05 header_checksum=23
DRHD=2 RMRR=1 address_bits=39
firmware_scope_0000_00_02_0=confirmed source=DMAR (not an OS attachment)
drhd[0]: segment=0 endpoint=1 include_all=0 vtd_sample=confirmed VER=00000010 GSTS=80000000
drhd[1]: segment=0 endpoint=0 include_all=1 vtd_sample=confirmed VER=00000010 GSTS=80000000
vtd_snapshot=confirmed identity_dma_candidate=unknown
boot_layout=confirmed boot_area=confirmed stride=4800 active_scanout=confirmed
protected_dma_ranges=unknown dma_owner=unknown ggtt_owner=unknown bcs_owner=unknown bcs_context_46d4=unknown
ggtt_scanout_sample=unknown table_kib=0 pages=0 runs=0 (not ownership)
native_pin_selftest=0 display_owner_module=0 display_owner_state=0 (no GPU DMA)
probe_only submission_enabled=0 see_candidate_execution=1 blocker_code=6'''
PRE = 'N150_RENDER_PRE gen=73 backing=1 pat=3 wa=1 aux=1 dss=3 eu1=0 eu2=0 slices1=1 slices2=1'
CLOCK = [f'N150_RCS_CLOCK gen=73 sample={i} begin_us={1000000+11250*i} end_us={1000002+11250*i} '
         f'ticks={5000+216000*i} valid=1' for i in range(3)]


def produce(work, mode):
    MODEL['run'](work, mode)
    dest = work/'boot/home/Desktop/N150-Results.zip'
    folder = dest.with_suffix('')
    # suite-system uses a short test build, simplified PCI-only records
    # and no clock. Supply explicit synthetic values before archiving.
    (folder/'BUILD.txt').write_bytes((work/'manifest').read_bytes())
    for path in folder.glob('RENKU-N150-*.txt'):
        path.write_text(path.read_text().replace(API['BOARD'], PROBE))
    for name in ('before', 'desktop', 'after', 'kernel'):
        path = folder/(name+'.log')
        rows = path.read_text().splitlines()
        # The real kernel reserves both authorities between attach and desktop_start.
        assert rows[6].startswith('N150_IRIS ') and rows[7].startswith('N150_MEDIA ')
        rows = rows[:4]+rows[6:8]+rows[4:6]+rows[8:]
        for i, line in enumerate(rows):
            if line.startswith('N150_RCS_DRAW '):
                rows[i:i] = [PRE, *CLOCK]
                break
        path.write_text('\n'.join(rows)+'\n')
    ack = folder/'rcs.log'
    if ack.exists():
        ack.write_text(ack.read_text().replace('elapsed_us=723', 'elapsed_us=25999'))
    dest.rename(work/(mode+'-original.zip'))
    sp.run([work/'boot/system/data/n150-test/n150_suite_report', 'archive'], check=True)
    return dest


def main(work):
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
        assert old in baseline[member], (member, old)
        path = work/'changed.zip'
        with zipfile.ZipFile(path, 'w') as archive:
            for name, data in baseline.items():
                archive.writestr(name, data.replace(old, new) if name == member else data)
        report = cli(path, status)
        if key:
            assert key in report['rejected'] and key not in report['evidence'], (key, report)
        rejected += 1

    for mode in ('normal', 'iris', 'media', 'avc_ok', 'vp9_ok', 'between_layers'):
        path = produce(work, mode)
        result = cli(path, 0)
        assert result['status'] == 'CONSISTENT' and result['crc32'] == 'OK'
        checks = result['evidence']
        assert {'2D', 'Layers'} <= checks.keys()
        freq = result['rcs_clock']
        if mode == 'iris':
            assert freq['status'] == 'NOT_OBSERVED' and 'RCS0' not in checks
        else:
            assert 'RCS0' in checks
            assert [x['midpoint_hz'] for x in freq['intervals']] == [19200000]*2
            assert freq['common_hz'][0] < 19200000 < freq['common_hz'][1]
        with zipfile.ZipFile(path) as z:
            baseline = {k: z.read(k).decode() for k in z.namelist()}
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
            change('draw.log', 'completed=2 submitted=2', 'completed=1 submitted=1', 'GL draw')
            change('texture.log', 'new_requests=1', 'new_requests=0', 'GL texture')
            change('texture.log', 'pixels=2304000', 'pixels=16384', 'GL texture')
            change('texture.log', 'panel_pixels=9216000', 'panel_pixels=9215999', 'GL texture')
            change('texture.log', 'nv12=2 p010=2', 'nv12=4 p010=0', 'GL texture')
        if mode != 'normal':
            continue
        for old, new in (('sample=1', 'sample=0'), ('end_us=1000002', 'end_us=1000051'),
                         ('valid=1', 'valid=0'), ('ticks=221000', 'ticks=5999'),
                         ('ticks=437000', 'ticks=837000'), ('ticks=437000', 'ticks=5000'),
                         ('begin_us=1011250', 'begin_us=1009999'), (CLOCK[1]+'\n', ''),
                         ('gen=73 sample=1', 'gen=74 sample=1'), ('eu2=0', 'eu2=1'),
                         ('N150_PEER op=65538 rc=0', 'N150_PEER op=65538 rc=-1')):
            change('kernel.log', old, new, 'RCS0')
        change('kernel.log', 'verified=3 y_errors=0', 'verified=3 y_errors=1', 'VCS0 IP')
        change('return.log', '1920x1200', '1200x1920', 'VCS0 IP')
        change('view.log', '971b6032', '971b6033', '2D')
        change('server.log', 'route=view', 'route=cpu_bitmap', '2D')
        change('metrics.txt', 'route=view', 'route=cpu_bitmap', '2D')
        change('before.log', 'seq=16', 'seq=17', '2D')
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
    print(f'PASS review-suite archives=6 negative={rejected} rate_boundaries=12 MODEL=1 GPU=NOT_RUN')


if __name__ == '__main__':
    with tempfile.TemporaryDirectory() as root:
        main(Path(root).resolve())
