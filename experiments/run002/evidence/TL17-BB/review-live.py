#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Recheck a downloaded TL17 image without mounting it or executing guest code."""
import argparse
import hashlib
import mmap
import posixpath
import re
import runpy
import struct
import subprocess
import sys
import tempfile
import zipfile
from pathlib import Path, PurePosixPath

ISO = 'RenkuOS-N150-BCS0-Live.iso'
REF = '1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d'
TARGETS = {
    'intel_extreme.accelerant', 'intel_extreme_n150.accelerant',
    'intel_extreme_n150_candidate', 'n150_run002', 'n150_offscreen_review',
    'n150_platform_46d4_contract', 'n150_display_owner', 'n150-report',
    'n150-candidate-report'
}
def require(test, name):
    if not test:
        raise ValueError(name)

def h(data):
    return hashlib.sha256(data).hexdigest()

def validate_zip(z):
    names = z.namelist()
    require(len(names) == len(set(names)) and z.testzip() is None, 'duplicate or CRC error')
    for n in names:
        require(not n.startswith('/') and '..' not in PurePosixPath(n).parts, 'invalid path')

def manifest(a, d):
    for n in set(a.namelist()) & set(d.namelist()):
        require(a.read(n) == d.read(n), 'archives disagree '+n)
    seen = set()
    for line in a.read('SHA256SUMS').decode().splitlines():
        digest, n = line.split('  ', 1)
        require(n.startswith('out/') and n not in seen, 'invalid or duplicate manifest entry')
        seen.add(n)
        key = n[4:]
        z = a if key in a.namelist() else d
        require(h(z.read(key)) == digest, 'manifest '+n)
    for n in (ISO, ISO+'.sha256', 'BCS0-BUILD.txt', 'CP37D-BCS0-RESULT.txt',
              'BCS0-QEMU-GUEST-REPORT.txt', 'native/BCS0-NATIVE-INVENTORY.txt'):
        require('out/'+n in seen, 'unlisted '+n)
    print('PASS ZIP CRC, duplicated members agree, manifest', len(seen))

def check_build(data, args):
    fields = {}
    for line in data.decode().splitlines():
        k, v = line.split('=', 1)
        require(k not in fields, 'duplicate build field '+k)
        fields[k] = v
    expected = dict(BUILD_SOURCE_SHA=args.build, RUN_ID=args.run, RENKUOS_SOURCE_SHA=REF,
                    IMAGE_TARGET='@minimum-anyboot', NATIVE_TARGETS='9' if args.control else '10')
    if not args.control:
        expected.update(SOURCE_TREE=args.tree, RUN_ATTEMPT=args.attempt)
    for k, v in expected.items():
        require(v and fields.get(k) == v, k)
    return fields

def compare_inventory(d, joined):
    inventory = d.read('native/BCS0-NATIVE-INVENTORY.txt').decode().splitlines()
    binaries = [s.split()[-1] for s in inventory if s.startswith('ELF64_X86_64 PASS ')]
    expected = sorted(TARGETS | ({'n150_render'} if joined else set()))
    require(sorted(binaries) == expected, 'unexpected ELF set')
    if joined:
        for name in ('JAM-TARGETS.txt', 'ELF-TARGETS.txt'):
            require(d.read(name).decode().splitlines() == expected, name)
        require('NATIVE_TARGET_COUNT=10' in inventory, 'count')
    return expected

def review(args):
    src = args.source.resolve()/'experiments/run002'
    parser = runpy.run_path(str(src/'evidence/TL17-L/inspect-live.py'))
    guest = runpy.run_path(str(src/'boot/verify-guest-report-bcs0.py'))['verify']
    with zipfile.ZipFile(args.archive) as a, zipfile.ZipFile(args.diag) as d:
        for z in (a, d):
            validate_zip(z)
        manifest(a, d)
        info = check_build(a.read('BCS0-BUILD.txt'), args)
        print('PASS BUILD', args.build, 'run', args.run, 'number', info['RUN_NUMBER'])
        results = a.read('CP37D-BCS0-RESULT.txt').decode().splitlines()
        for key in ['OFFLINE_BCS0_PIPELINE=PASS', 'CP35_BASELINE_REPLAY=PASS',
                    'NATIVE_OUTPUT_RC2=PASS', 'STATIC_HPKG=PASS', 'EFI_ESP=PASS',
                    'QEMU_OVMF=PASS', 'PHYSICAL_GPU=NOT_RUN', 'DESKTOP_GPU=NOT_RUN',
                    'OWNER_APPROVAL=REQUIRED_FOR_ANY_PHYSICAL_ATTEMPT']:
            prefix = key.partition('=')[0]+'='
            require([line for line in results if line.startswith(prefix)] == [key], key)
        require(guest(d.read('BCS0-QEMU-GUEST-REPORT.txt').decode('ascii'), args.build), 'guest')
        binary = compare_inventory(d, not args.control)
        with args.disk.open('rb') as f, mmap.mmap(f.fileno(), 0, access=mmap.ACCESS_READ) as disk:
            digest = h(disk)
            require(digest == h(a.read(ISO)) == d.read(ISO+'.sha256').decode().split()[0], 'ISO')
            print('PASS ISO', len(disk), digest)
            require(disk[510:512] == bytes.fromhex('55aa') and disk[32769:32774] == b'CD001', 'MBR+ISO')
            parts = {}
            for pos in range(446, 510, 16):
                kind = disk[pos+4]
                if not kind:
                    continue
                x, n = struct.unpack_from('<II', disk, pos+8)
                require(x*n and (x+n)*512 <= len(disk) and kind not in parts, 'partition')
                parts[kind] = (x*512, (x+n)*512)
            image = lambda kind: disk[slice(*parts[kind])]
            loader = parser['efi'](image(0xef))
            require(h(loader) == d.read('BCS0-EFI-LOADER.txt').decode().splitlines()[1].split()[0], 'EFI')
            package, startup = parser['bfs'](image(0xeb))
        capture = (src/'kernel/live-capture-bcs0.sh').read_bytes().rstrip()
        require(startup.count(b'CP37D_BCS0_CAPTURE_BEGIN') == 1 and startup.endswith(capture+b'\n'), 'capture')
        files = parser['hpkg'](package)
        require(sorted(files) == sorted(d.read('package-static/HPKG-PATHS.txt').decode().splitlines()), 'paths')
        launch = bytes(files['data/user_launch/user'][13])
        require(launch.count(b'~/config/settings/boot/UserBootscript') == 1
                and re.search(rb'UserBootscript\s+on initial_volumes_mounted', launch), 'launch')
        require(h(files['kernel_x86_64'][13]) == d.read('native/KERNEL-SHA256').decode().split()[0], 'kernel')
        for b in binary:
            path, = [p for p in files if p.endswith('/'+b) and 13 in files[p]]
            data = bytes(files[path][13])
            require(data[:6] == b'\x7fELF\x02\x01' and data == d.read('native/'+b), path)
            if b in ('n150-candidate-report', 'n150_offscreen_review'):
                require(args.build.encode() in data, 'embedded build')
            if not args.control and b in ('n150_offscreen_review', 'n150_render'):
                require(b'generic/n150_offscreen_review/render_service/v3\0' in data, 'service ABI')
            print('PASS native', path, h(data))
        for line in (src/'evidence/RC2-image.sha256').read_text().splitlines():
            digest, member = line.split()
            require(h(d.read('package-static/'+member+'.baseline')) == digest, member)
            if member.endswith('.accelerant'):
                require(h(files['add-ons/accelerants/'+member][13]) == digest, member)
        require('add-ons/kernel/drivers/bin/intel_extreme' not in files, 'competing owner')
        alias = 'add-ons/kernel/drivers/dev/graphics/intel_extreme_n150_candidate'
        require(files[alias][14] == '../../bin/intel_extreme_n150_candidate', 'graphics alias')
        if not args.control:
            alias = 'add-ons/kernel/drivers/dev/misc/n150_render'
            link = files[alias][14]
            require(not link.startswith('/') and
                    posixpath.normpath(posixpath.join(posixpath.dirname(alias), link))
                    == 'add-ons/kernel/drivers/bin/n150_render', 'render alias')
        with tempfile.TemporaryDirectory() as work:
            app = Path(work)/'app_server'
            app.write_bytes(files['servers/app_server'][13])
            out = subprocess.check_output([sys.executable, '-B', src/'boot/verify-live-desktop.py', app])
            require(out == d.read('package-static/DESKTOP-ELF.txt'), 'desktop')
            print(out.decode().strip())
            if not args.control:
                target = Path(work)/'notices'
                subprocess.run([sys.executable, '-B', src/'boot/check-live-closure.py',
                                args.disk, '--notices', target], check=True)
                for name in ('ISC.haiku', 'ISC.libass', 'Speex.speex', 'Speex.speexdsp'):
                    require((target/name).read_bytes() == d.read('package-static/ISC/'+name), name)
        print('PASS ISO + ESP + HPKG + ABI + RC2 + single launch + foreign QEMU NOT_RUN')
        print('PHYSICAL_GPU=NOT_RUN')

if __name__ == '__main__':
    p = argparse.ArgumentParser()
    for name in ('disk', 'archive', 'diag', 'source'):
        p.add_argument(name, type=Path)
    p.add_argument('build')
    p.add_argument('run')
    p.add_argument('--tree')
    p.add_argument('--attempt', default='1')
    p.add_argument('--control', action='store_true', help='historical nine-target ISO without the joined driver')
    review(p.parse_args())
