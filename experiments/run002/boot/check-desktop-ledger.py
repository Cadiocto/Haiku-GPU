#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Inspect the actual x86_64 module table, not a string or the source list."""
import struct
import subprocess
import sys
from pathlib import Path


def check(path):
    data = path.read_bytes()
    if data[:6] != b'\x7fELF\x02\x01' or struct.unpack_from('<HH', data, 16) != (3, 62):
        raise ValueError('expected x86_64 ET_DYN')
    phoff, = struct.unpack_from('<Q', data, 32)
    step, count = struct.unpack_from('<HH', data, 54)
    segments = [struct.unpack_from('<IIQQQQ', data, phoff + i*step) for i in range(count)]

    def read(address, size):
        for kind, _, offset, va, _, length in segments:
            if kind == 1 and va <= address and address + size <= va + length:
                start = offset + address - va
                return data[start:start+size]
        raise ValueError('absent file-backed load segment')

    def lines(option):
        return subprocess.check_output(['readelf', '-W', option, path], text=True).splitlines()

    symbols = {}
    for line in lines('-s'):
        fields = line.split()
        if len(fields) == 8 and fields[3:5] == ['OBJECT', 'GLOBAL'] and fields[6] != 'UND':
            symbols[fields[7]] = (int(fields[1], 16), int(fields[2]))
    relocs = {}
    for line in lines('-r'):
        f = line.split()
        if len(f) == 4 and f[2] == 'R_X86_64_RELATIVE':
            relocs[int(f[0], 16)] = int(f[3], 16)
        elif len(f) == 7 and f[2] == 'R_X86_64_64' and f[5:] == ['+', '0']:
            relocs[int(f[0], 16)] = int(f[3], 16)
        elif len(f) > 2 and f[2].startswith('R_X86_64_'):
            relocs[int(f[0], 16)] = None

    def pointer(address):
        if address in relocs:
            if not relocs[address]:
                raise ValueError('unexpected relocation')
            return relocs[address]
        if read(address, 8) != bytes(8):
            raise ValueError('unrelocated nonzero pointer')
        return 0

    table, size = symbols['modules']
    entries = [pointer(table+i) for i in range(0, size, 8)]
    if not entries or entries[-1] or 0 in entries[:-1] or len(entries) != len(set(entries)):
        raise ValueError('malformed module table')
    name = b'generic/n150_offscreen_review/candidate_boot_exercise/v1\0'
    found = [addr for addr in entries[:-1] if read(pointer(addr), len(name)) == name]
    if len(found) != 1 or symbols.get('gN150BootReport') != (found[0], 40):
        raise ValueError('desktop needs exactly one read-only v1 ledger in modules[]')
    view = found[0]
    if not pointer(view+16) or pointer(view+24) or not pointer(view+32):
        raise ValueError('expected init and report callbacks without start_once')
    for symbol in ('gN150RenderService', 'gN150VideoEngine', 'gN150BootM2'):
        if symbols[symbol][0] not in entries[:-1]:
            raise ValueError('missing desktop module ' + symbol)
    service, length = symbols['gN150RenderService']
    media, size = symbols['gN150LiveMedia']
    tag = b'generic/n150_offscreen_review/media_port/v1\0'
    if length != 120 or size != 48 or media not in entries[:-1]:
        raise ValueError('missing media_port/v1 member or changed service/v7 size')
    if read(pointer(media), len(tag)) != tag or not pointer(media+16):
        raise ValueError('bad media port identifier or ops')
    if (struct.unpack('<II', read(media+24, 8)) != (1, 48)
            or pointer(media+32) != service or not pointer(media+40)):
        raise ValueError('media port is not paired with the v7 owner')
    for role in (b'iris_authority/v1', b'media_authority/v1'):
        marker = b'generic/n150_offscreen_review/' + role + b'\0'
        if marker not in data or any(read(pointer(x), len(marker)) == marker for x in entries[:-1]):
            raise ValueError('expected an external qualification provider for ' + role.decode())
    print('LIVE_PORTS=PASS v7_bytes=120 media_v1_bytes=48 FILE_POLICY=EXTERNAL GPU=NOT_RUN')
    print('PASS desktop ELF v1 ledger registered, start_once=NULL, report present, v7/VCS/M2 retained')


if __name__ == '__main__':
    try:
        check(Path(sys.argv[1]))
    except (ValueError, KeyError, struct.error) as error:
        sys.exit('FAIL desktop ELF: ' + str(error))
