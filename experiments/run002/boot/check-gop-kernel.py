#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Check the actual revisioned x86_64 kernel extracted from the candidate HPKG."""
import hashlib
import os
from pathlib import Path
import struct
import sys

MARKERS = (b'_boot_efi n150_gop_exit_v1\0', b'renku/n150/session/v1\0',
           b'n150 GGTT inventory UC\0',
           b'renku/n150/scanout-gate/v3\0', b'renku/n150/ggtt-gate/v4\0',
           b'N150_GOP_V3 post_vm status=%d\n\0',
           b'N150_GOP_V3 post_modules status=%d\n\0')


def require(ok, message):
    if not ok:
        raise ValueError(message)


def verify(kernel, manifest):
    require(kernel.name == 'kernel_x86_64' and kernel.is_file()
            and not kernel.is_symlink(), 'missing or non-regular kernel')
    data = kernel.read_bytes()
    digest = hashlib.sha256(data).hexdigest()
    require(manifest.read_text(encoding='ascii').splitlines() ==
            [digest + '  kernel_x86_64'], 'revisioned kernel SHA-256 mismatch')
    require(len(data) >= 64 and data[:7] == b'\x7fELF\x02\x01\x01',
            'expected a little-endian ELF64 kernel')
    hdr = struct.unpack_from('<16sHHIQQQIHHHHHH', data)
    require(hdr[1] in (2, 3) and hdr[2:4] == (62, 1)
            and hdr[8:10] == (64, 56), 'invalid x86_64 kernel header')
    entry, off, count = hdr[4], hdr[5], hdr[10]
    require(count and off >= 64 and off + 56*count <= len(data),
            'invalid program headers')
    require(b'renku/n150/ggtt-gate/v2\0' not in data, 'legacy GGTT markers')
    require(b'renku/n150/ggtt-gate/v3\0' not in data, 'legacy GGTT markers')
    desktop = os.environ.get('N150_CHECK_DESKTOP')=='1'
    before, after = b'renku/n150/scanout-gate/v3\0', b'renku/n150/scanout-gate/v4\0'
    require((before if desktop else after) not in data, 'mixed scanout ABI')
    markers = tuple(after if desktop and m==before else m for m in MARKERS)
    rcs = b'renku/n150/rcs-grant/v1\0'
    vcs = b'renku/n150/vcs-grant/v1\0'
    if desktop:
        markers += (rcs, vcs, b'renku/n150/early-stop/v1\0', b'N150_BEFORE_SHUTDOWN reboot=')
    else:
        require(rcs not in data and vcs not in data, 'unexpected engine grant in the M2 control')
    pending = set(markers)
    executable = False
    for i in range(count):
        kind, flags, start, va, _, size, memory, _ = struct.unpack_from(
            '<IIQQQQQQ', data, off + 56*i)
        if kind != 1:   # PT_LOAD
            continue
        require(size <= memory and start + size <= len(data),
                'invalid loadable segment')
        if flags & 1 and va <= entry < va + size:
            executable = True
        if flags & 4:
            pending.difference_update(m for m in markers
                                      if data.find(m, start, start + size) >= 0)
    require(executable, 'no executable kernel entry')
    require(not pending, 'missing loadable GOP markers: ' + repr(sorted(pending)))
    return digest


if __name__ == '__main__':
    if len(sys.argv) != 3:
        raise SystemExit('usage: check-gop-kernel.py kernel_x86_64 KERNEL-SHA256')
    try:
        sha = verify(Path(sys.argv[1]), Path(sys.argv[2]))
    except (OSError, ValueError, struct.error) as error:
        raise SystemExit('GOP_KERNEL_STATIC=FAIL ' + str(error))
    print('KERNEL_SHA256=' + sha)
    print('GOP_KERNEL_STATIC=PASS')
    print('GOP_REAL_REGISTRATION=NOT_TESTED')
