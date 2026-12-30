#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Inspect a native TL18 client and its packaged app_server peer. Never run either."""
import argparse
import hashlib
import os
from pathlib import Path
import re
import subprocess
import sys

TOOL = 'bin/n150_desktop_run'
SERVER = 'servers/app_server'
SERVICE_MEMBERS = ('add-ons/kernel/drivers/bin/n150_render',
                   'add-ons/kernel/drivers/bin/intel_extreme_n150_candidate',
                   'add-ons/kernel/generic/n150_offscreen_review')
PEER_MEMBERS = ('add-ons/kernel/generic/n150_platform_46d4_contract',
                'add-ons/kernel/generic/n150_offscreen_review')


def require(ok, message):
    if not ok:
        raise ValueError(message)


def verify_elf(path, member):
    require(path.is_file() and not path.is_symlink(), 'not a regular ELF ' + member)
    data = path.read_bytes()
    require(data[:7] == b'\x7fELF\x02\x01\x01' and data[16:20] in (b'\x02\0>\0', b'\x03\0>\0'),
            'expected ELF64 x86_64 ' + member)
    env = dict(os.environ, LC_ALL='C')
    info = subprocess.check_output(['readelf', '-Wld', path], text=True, env=env)
    needed = re.findall(r'\(NEEDED\).*?\[([^]]+)\]', info)
    require(' DYNAMIC ' in info and ' LOAD ' in info and ' INTERP ' not in info
            and re.findall(r'\(SONAME\).*?\[([^]]+)\]', info) == ['_APP_']
            and {'libbe.so', 'libroot.so'} <= set(needed)
            and not any(lib.startswith(('libc.so', 'libpthread.so', 'ld-linux')) for lib in needed),
            'unexpected native dependencies ' + member)
    for marker in ('/boot/system/' + TOOL, 'n150.tl18.vcs', 'n150.tl18.rcs', 'n150.tl18.ip'):
        require(marker.encode()+b'\0' in data, 'missing ' + marker + ' in ' + member)
    names = subprocess.check_output(['nm', '-DuC', path], text=True, env=env)
    imports = {line.strip().split(None, 1)[1].split('@')[0] for line in names.splitlines()
               if len(line.split()) >= 2}
    for symbol in ('_get_next_image_info', 'fs_stat_dev', 'read_port_etc', 'write_port_etc'):
        require(symbol in imports, 'missing ' + symbol + ' in ' + member)
    if member == TOOL:
        for symbol in ('BView::CopyBits(BRect, BRect)', 'BView::FillRegion(BRegion*, pattern)',
                       'BView::Sync() const', 'BScreen::BScreen(BWindow*)',
                       'BScreen::ReadBitmap(BBitmap*, bool, BRect*)', 'BScreen::Frame()', 'BScreen::IsValid()',
                       'BApplication::BApplication(char const*, int*)', '_get_next_team_info',
                       'BAlert::Go()', 'posix_spawn', 'waitpid', 'pthread_create', 'pthread_join'):
            require(symbol in imports, 'missing ' + symbol)
        for marker in (b'/boot/system/servers/app_server', b'--qualify-vcs', b'--qualify-rcs', b'--qualify-vcs-ip',
                       b'/boot/home/Desktop/N150 GPU Test', b'/boot/home/config/settings/N150-Run.sh',
                       b'/boot/home/Desktop/N150-Results.zip', b'application/x-vnd.RenkuOS-N150GPUTest',
                       b'--present-gl', b'N150_GL_WINDOW w=', b'--check-view', b'TL18_VIEW_CHECK w=', b'TL18_VIEW_TIMES screen=',
                       b'TL18_QUAL op=', b'TL18_RUN route=', b'TL18_DONE app_cpu_us='):
            require(marker in data, 'missing desktop command ' + marker.decode())
        require(b'/dev/' not in data and not any(re.fullmatch(
                r'(?:__|_kern_)?(?:open|openat|ioctl)(?:64)?', name) for name in imports),
                'device access in desktop command')
    else:
        require('__ioctl' in imports and all(b'app_server TL18 '+key in data for key in
                (b'frame_clock', b'frame_layers', b'frame_front')), 'wrong app_server peer')
    print(member, 'SHA256='+hashlib.sha256(data).hexdigest(), 'NEEDED='+','.join(needed))
    return data


def verify_service(read):
    # The offscreen module itself still advertises /v5. Only its render
    # service and the two consumers must agree on /render_service/v7.
    prefix = b'generic/n150_offscreen_review/render_service/v'
    for member in SERVICE_MEMBERS:
        data = read(member)
        require(data[:7] == b'\x7fELF\x02\x01\x01' and data[18:20] == b'>\0',
                'expected x86_64 service ELF ' + member)
        require(0 < data.count(prefix) == data.count(prefix+b'7\0'),
                'missing or mixed render service v7 in ' + member)
    print('DESKTOP_RENDER_SERVICE=V7 MEMBERS=3')
    # Both modules dereference VcsParkReturn and RcsParkReturn. The
    # ordered serial and tag for both engines are mandatory in v3.
    prefix = b'generic/n150_platform_46d4_contract/peer/v'
    for member in PEER_MEMBERS:
        data = read(member)
        require(data[:7] == b'\x7fELF\x02\x01\x01' and data[18:20] == b'>\0',
                'expected x86_64 peer ELF ' + member)
        require(0 < data.count(prefix) == data.count(prefix+b'3\0'),
                'missing or mixed peer v3 in ' + member)
    print('DESKTOP_PEER_CONTROL=V3 MEMBERS=2')


def verify_package(package, binaries):
    matches = [name for name in package.entries if 'n150_desktop_run' in name.lower()]
    require(matches == [TOOL], 'unexpected desktop command membership')
    for member, data in binaries.items():
        perm = package.entries[member].get(2, 0o644)
        require(perm & 0o100 and not perm & 0o022 and package.file(member) == data,
                'wrong packaged permissions or bytes ' + member)
    for name in package.entries:
        if name.startswith(('boot/', 'data/launch/', 'data/user_launch/')):
            meta = package.entries[name]
            if meta.get(1, 0) == 0 and 13 in meta:
                require(b'n150_desktop_run' not in package.file(name), 'startup reference ' + name)
    print('DESKTOP_RUN_HPKG=MANUAL_ONLY')


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('command', type=Path)
    parser.add_argument('app_server', type=Path)
    parser.add_argument('--hpkg', type=Path)
    parser.add_argument('--native-dir', type=Path)
    args = parser.parse_args()
    binaries = {TOOL: verify_elf(args.command, TOOL), SERVER: verify_elf(args.app_server, SERVER)}
    if args.native_dir:
        verify_service(lambda member: (args.native_dir/Path(member).name).read_bytes())
    if args.hpkg:
        sys.path.insert(0, str(Path(__file__).resolve().parents[1]/'boot'))
        from anyboot_hpkg import Package
        package = Package(args.hpkg.read_bytes())
        verify_package(package, binaries)
        verify_service(package.file)
    print('TL18_DESKTOP_RUN_STATIC=PASS EXECUTION=NOT_RUN GPU=NOT_RUN')


if __name__ == '__main__':
    main()
