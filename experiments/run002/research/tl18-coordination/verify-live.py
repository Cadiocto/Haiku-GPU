#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Cross-check a TL18 desktop ISO and offline evidence against a specific git tree."""
import argparse
import hashlib
from pathlib import Path
import re
import subprocess
import sys

OS = "1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d"
RC2 = {
    "intel_extreme.accelerant": "6ba2e02dde047ccac5dee55b73acf85a7b796a5b412feba6409b74a4f2d095f7",
    "intel_extreme_n150.accelerant": "6f279a1acce635da39331988c823aee0a705e9792f02d3ee63207db784820ef4",
}


def require(ok, message):
    if not ok:
        raise ValueError(message)


def digest(path):
    h = hashlib.sha256()
    with path.open('rb') as f:
        for chunk in iter(lambda: f.read(4 << 20), b''):
            h.update(chunk)
    return h.hexdigest()


def fields(path, expected):
    lines = path.read_text().splitlines()
    for key, value in expected.items():
        rows = [s for s in lines if s.startswith(key+'=')]
        require(rows == [key+'='+str(value)], f'{path.name} inconsistent {key}')


def verify(d, sha, number, run, iso, ram=False):
    require(re.fullmatch('[a-f0-9]{40}', sha) and number > 0 and run > 0, 'invalid build identity')
    tree = subprocess.check_output(['git', 'rev-parse', sha+'^{tree}'], text=True).strip()
    common = dict(RENKUOS_SOURCE_SHA=OS, RUN_ID=run)
    fields(d/'BCS0-BUILD.txt', dict(common, BUILD_SOURCE_SHA=sha, SOURCE_TREE=tree, RUN_NUMBER=number))
    result = d/'CP37D-BCS0-RESULT.txt'
    fields(result, dict(common, SOURCE_SHA=sha, BOOT_PROFILE='TL18_RAM_SESSION' if ram else 'TL18_DESKTOP_SESSION',
                        OFFLINE_BCS0_PIPELINE='PASS', HOST_QUALIFICATION='PASS', CP35_BASELINE_REPLAY='PASS',
                        NATIVE_BCS0_BUILD='PASS', NATIVE_OUTPUT_RC2='PASS', STATIC_HPKG='PASS', EFI_ESP='PASS',
                        APP_SERVER='TL18_FRAME_CLIENT', KERNEL_RENDER_SERVICE='V7_DESKTOP',
                        PRIVATE_VA_ISO='PASS', MEDIAKIT='FFMPEG6_CPU', MEDIAPLAYER='INCLUDED',
                        LIVE_ISO_GENERATION='PASS', QEMU_OVMF='PASS', USER_QEMU='SECOND_DISPOSABLE_COPY',
                        PHYSICAL_GPU='NOT_RUN', RCS='NOT_RUN', VCS='NOT_RUN', IRIS_HW='NOT_RUN',
                        DESKTOP_GPU='NOT_RUN', HARDWARE_ACCEPTANCE='NOT_CLAIMED'))
    hpkg = d/'package-static'
    paths = (hpkg/'HPKG-PATHS.txt').read_text().splitlines()
    for name in ('servers/app_server', 'apps/MediaPlayer', 'bin/n150_desktop_run',
                 'add-ons/kernel/generic/n150_offscreen_review', 'add-ons/kernel/drivers/bin/n150_render',
                 'data/n150-va/iris-client', 'data/n150-va/libEGL_n150.so.1', 'data/n150-va/libdrm.so.2',
                 'data/n150-va/libva.so.2', 'data/n150-va/libavcodec.so.60', 'add-ons/va/renku_iHD_drv_video.so',
                 'data/n150-direct/N150Player', 'data/n150-direct/ffmpeg', 'data/n150-direct/lib/libmedia.so'):
        require(paths.count(name) == 1, 'missing or duplicate package member '+name)
    native = d/'native'
    for name, pin in RC2.items():
        require(digest(native/name) == pin, 'RC2 mismatch '+name)
        require(pin+'  add-ons/accelerants/'+name in (hpkg/'RC2-BASELINE-COMPARISON.txt').read_text().splitlines(),
                'missing RC2 comparison '+name)
    desktop = (native/'DESKTOP-RUN.sha256').read_bytes()
    require(desktop == (hpkg/'DESKTOP-RUN.sha256').read_bytes() and desktop in result.read_bytes(),
            'desktop component mismatch')
    require((digest(native/'n150_desktop_run')+'  bin/n150_desktop_run').encode() in desktop.splitlines(),
            'desktop client mismatch')
    for file in ('BCS0-QEMU-VERIFY.log', 'USER-QEMU-VERIFY.log'):
        fields(d/file, dict(M2_GUEST_BUILD=sha, CP37D_QEMU_OVMF_USB_FOREIGN_GPU='PASS'))
    require('BCS0_GUEST_REPORT=PASS (OVMF USB, foreign VGA, strict NOT_RUN, 0/0)' in
            (d/'BCS0-QEMU-VERIFY.log').read_text().splitlines(), 'wrong first boot')
    boot = (d/'USER-QEMU-VERIFY.log').read_text().splitlines()
    probes = [s for s in boot if s.startswith('QEMU_PROBES=')]
    script = subprocess.check_output(['git', 'show', sha+':experiments/run002/boot/media/guest_probes.py'])
    cpu_suite = b'--verify-cpu-corpus' in script
    cold_gl = b'--blend-software' in script
    depth = b'--depth-software' in script
    codes = ','.join(['0']*(13 if depth else 12 if cold_gl else 10 if cpu_suite else 9))
    prefix = f'QEMU_PROBES=PASS build={sha} rc={codes} DIRECT_LOADERS=PASS VCS=NOT_RUN GPU=NOT_RUN REPORT_SHA256='
    require(len(probes) == 1 and re.fullmatch(re.escape(prefix)+'[a-f0-9]{64}', probes[0]), 'second boot probes')
    probes_path = d/'USER-QEMU-PROBES.txt'
    require(probes[0] == prefix+digest(probes_path), 'QEMU report digest')
    raw = probes_path.read_text()
    if cold_gl:
        workloads = ['triangles=2 exact_pixels=2048', 'blends=2 exact_pixels=32768 turns=1,3']
        if depth:
            workloads.append('views=32 draws=2 exact_pixels=32768 depth=24')
        for workload in workloads:
            expected = ('PASS adapter=softpipe cycles=2 contexts=2 '+workload
                        +' stale_refused=2 rcs_receipts=NOT_RUN scanout=NOT_RUN')
            require(raw.splitlines().count(expected) == 1, 'QEMU cold GL '+workload)
    if cpu_suite:
        clips = [s for s in raw.splitlines() if s.startswith('N150_CPU_CLIP')]
        expected = []
        for clip in ('h264-ip', 'hevc-main', 'hevc-main10', 'vp9-8', 'vp9-10', 'av1-8', 'av1-10'):
            fmt = 'P010' if clip.endswith('10') else 'NV12'
            repeats = int(clip.startswith(('vp9-', 'av1-')))
            expected.append(f'N150_CPU_CLIP {clip} format={fmt} frames={8+repeats} repeats={repeats} '
                            'pixels=OK pts=OK GPU=NOT_RUN')
        require(clips == expected, 'QEMU software video input, format, frames, repeats, PTS or pixels')
        print('QEMU_CPU_CLIPS=7 pictures=60 show_existing=4 NV12=34 P010=26 GPU=NOT_RUN')
    for marker in ('TL18_VIEW_CHECK w=400 h=256 commands=16 samples=17 rgb_pixels=1740800 bad_rgb=0',
                   'PASS adapter=softpipe cycles=2 contexts=4 frames=32 exact_pixels=35840'):
        require(marker in raw, 'missing '+marker)
    declared = (d/'RenkuOS-N150-BCS0-Live.iso.sha256').read_text().split()
    require(len(declared) == 2 and re.fullmatch('[a-f0-9]{64}', declared[0])
            and Path(declared[1]).name == 'RenkuOS-N150-BCS0-Live.iso', 'bad ISO digest record')
    lines = (d/'VA-ISO.log').read_text().splitlines()
    # Historic images predate the unified suite. Use the actual source tree.
    suite = 'experiments/run002/boot/media/suite_live.py'
    if subprocess.check_output(['git', 'ls-tree', '--name-only', sha, '--', suite]):
        assets = ['BUILD.txt', 'N150-Run.sh', 'SHA256SUMS', 'run.sh', 'n150_suite_report']
        for profile in ('h264-ip', 'hevc-main', 'hevc-main10', 'vp9-8', 'vp9-10', 'av1-8', 'av1-10'):
            assets += [profile+'.mkv', profile+'.nvp']
        actual = [p for p in paths if p.startswith('data/n150-test/') and p != 'data/n150-test/']
        require(sorted(actual) == sorted('data/n150-test/'+n for n in assets), 'unexpected suite inventory')
        receipts = [row for row in lines if row.startswith('N150_SUITE_ISO=')]
        require(len(receipts) == 1 and re.fullmatch(
            r'N150_SUITE_ISO=PASS FILES=19 REPORT_SHA256=[0-9a-f]{64}'+(' RAM=1' if ram else ''), receipts[0]), 'suite verification')
        tool = (d/'native/n150_desktop_run').read_bytes()
        for token in (b'--suite\0', b'/boot/home/Desktop/N150 GPU Test\0',
                      b'application/x-vnd.RenkuOS-N150GPUTest\0'):
            require(token in tool, 'missing launcher')
        kernel = (d/'native/n150_offscreen_review').read_bytes()
        for token in (b'N150_BCS_WORK ', b'N150_PEER ', b'N150_RCS_CLOCK ', b'N150_MEDIA_RETURN '):
            require(token in kernel, 'missing hardware measurement')
    # Require instrumentation only once its source has landed. Keep replay
    # of older evidence strict to its own profile.
    def contains(path):
        return bool(subprocess.check_output(['git', 'ls-tree', '--name-only', sha, '--',
                                             'experiments/run002/'+path]))
    if ram:
        require(paths.count('data/n150-test/n150_suite_report') == 1, 'missing RAM report helper')
        marker = 'RAM_PANEL_ELF=PASS START=LINKED PROBE=LINKED STOP=LINKED CPU_RETURN=LINKED EXECUTED=0'
        require((hpkg/'DESKTOP-ELF.txt').read_text().splitlines().count(marker) == 1
                and (native/'RAM-DESKTOP-ELF.txt').read_text().splitlines().count(marker) == 1,
                'missing RAM lifecycle ELF evidence')
        for token in (b'--start-desktop', b'--stop-desktop', b'--retained-active', b'--retained-returned'):
            require(token in (native/'n150_desktop_run').read_bytes(), 'missing RAM control command')
    if contains('app_server/desktop-window.patch'):
        window = (hpkg/'DESKTOP-ELF.txt').read_text().splitlines()
        require(window.count('WINDOW_BUFFER_ELF=PASS CALL=FrameClient::submit EXECUTED=0') == 1,
                'missing or duplicated WindowBuffer ELF confirmation')
    if contains('kernel/NativeLiveQualification.h'):
        bound = (native/'n150_offscreen_review').read_bytes()
        for event in ('BOARD_BIND', 'IRIS_FILE', 'RCS_IRIS', 'IRIS_RETURN', 'VCS_SAMPLE'):
            require(('N150_'+event+' gen=').encode() in bound, 'missing native trace '+event)
    if contains('kernel/NativeBoardAuthorities.h'):
        subprocess.run(['python3', '-B', str(Path(__file__).resolve().parents[2]/'boot/check-desktop-ledger.py'),
                        native/'n150_offscreen_review', native/'n150_platform_46d4_contract'], check=True)
    if contains('media/ffmpeg-native/build-dav1d.sh'):
        for name in ('dav1d-COPYING', 'dav1d.tar.gz'):
            require(paths.count('data/n150-va/'+name) == 1, 'missing private AV1 source or license')
        for component, tokens in {
            'n150_display_owner': ('N150_BCS_PCI',),
            'n150_platform_46d4_contract': ('N150_RCS_ENTRY', 'N150_RCS_RATE', 'N150_BCS_VD0_RING'),
            'n150_offscreen_review': ('N150_BCS_VD0_CACHE', 'N150_BCS_VD0_BACK', 'N150_PEER_SKIP',
                                      'N150_RCS_COLD_RATE', 'N150_RCS_COLD_TOPO',
                                      'N150_RCS_COLD_CLOCK', 'N150_RCS_COLD_NO_CLOCK')
        }.items():
            data = (native/component).read_bytes()
            for token in tokens:
                require((token+' ').encode() in data, 'missing '+token+' in '+component)
    for row in (f'DIRECT_LIVE_INPUT=PASS SOURCE={sha} PRIVATE_ELF=4 AUTOSTART=0',
                'DIRECT_LIVE_ROUTES=PASS STOCK_MEDIAKIT=UNCHANGED DIRECT_ELF=4 AUTOSTART=0 GPU=NOT_RUN',
                f'PRIVATE_VA_ISO=PASS ISO_SHA256={declared[0]} AUTOSTART=0 TARGET_EXECUTION=0 VCS=UNTESTED'):
        require(lines.count(row) == 1, 'missing or duplicate '+row)
    if iso is not None:
        require(iso.stat().st_size == int((d/'BCS0-ISO-SIZE-BYTES.txt').read_text()), 'ISO size mismatch')
        require(digest(iso) == declared[0], 'ISO digest mismatch')
    print(f'EVIDENCE=PASS build={sha} run={number} ISO={"PASS" if iso else "NOT_CHECKED"} '
          f'SHA256={declared[0]} OVMF=2 GPU=NOT_RUN')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('evidence', type=Path)
    parser.add_argument('commit')
    parser.add_argument('number', type=int)
    parser.add_argument('run', type=int)
    parser.add_argument('iso', nargs='?', type=Path)
    parser.add_argument('--ram-profile', action='store_true')
    args = parser.parse_args()
    try:
        verify(args.evidence, args.commit, args.number, args.run, args.iso, ram=args.ram_profile)
    except (OSError, ValueError, subprocess.CalledProcessError) as exc:
        sys.exit('EVIDENCE=FAIL '+str(exc))
