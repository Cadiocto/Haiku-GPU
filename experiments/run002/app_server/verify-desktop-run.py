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
    for marker in ('/boot/system/' + TOOL, 'n150.tl18.vcs', 'n150.tl18.rcs'):
        require(marker.encode()+b'\0' in data, 'missing ' + marker + ' in ' + member)
    names = subprocess.check_output(['nm', '-DuC', path], text=True, env=env)
    imports = {line.strip().split(None, 1)[1].split('@')[0] for line in names.splitlines()
               if len(line.split()) >= 2}
    for symbol in ('_get_next_image_info', 'fs_stat_dev', 'read_port_etc', 'write_port_etc'):
        require(symbol in imports, 'missing ' + symbol + ' in ' + member)
    if member == TOOL:
        for symbol in ('BView::CopyBits(', 'BView::FillRegion(', 'BScreen::ReadBitmap('):
            require(any(name.startswith(symbol) for name in imports), 'missing ' + symbol)
        for marker in (b'/boot/system/servers/app_server', b'--qualify-vcs', b'--qualify-rcs',
                       b'--check-view', b'TL18_VIEW_CHECK w=', b'TL18_VIEW_TIMES screen=',
                       b'TL18_QUAL op=', b'TL18_RUN route=', b'TL18_DONE app_cpu_us='):
            require(marker in data, 'missing desktop command ' + marker.decode())
        require(b'/dev/' not in data and not any(re.fullmatch(
                r'(?:__|_kern_)?(?:open|openat|ioctl)(?:64)?', name) for name in imports),
                'device access in desktop command')
    else:
        require('__ioctl' in imports and b'app_server TL18 frame_clock' in data,
                'wrong app_server peer')
    print(member, 'SHA256='+hashlib.sha256(data).hexdigest(), 'NEEDED='+','.join(needed))
    return data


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
    args = parser.parse_args()
    binaries = {TOOL: verify_elf(args.command, TOOL), SERVER: verify_elf(args.app_server, SERVER)}
    if args.hpkg:
        sys.path.insert(0, str(Path(__file__).resolve().parents[1]/'boot'))
        from anyboot_hpkg import Package
        verify_package(Package(args.hpkg.read_bytes()), binaries)
    print('TL18_DESKTOP_RUN_STATIC=PASS EXECUTION=NOT_RUN GPU=NOT_RUN')


if __name__ == '__main__':
    main()
