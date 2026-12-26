#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Linux host regression for unpacked kernel identity, no device or target execution."""
from pathlib import Path
import hashlib
import runpy
import struct
import sys
import tempfile

root = Path(__file__).resolve().parents[2]
boot = root / 'experiments/run002/boot'
check = runpy.run_path(str(boot/'check-gop-kernel.py'))['verify']
debug = (Path(sys.argv[1])/'src/system/kernel/debug/debug.cpp').read_text()
markers = [b'renku/n150/scanout-gate/v3\0', b'renku/n150/ggtt-gate/v3\0']
for phase in ('post_vm', 'post_modules'):
    text = 'N150_GOP_V3 ' + phase + ' status=%d'
    assert debug.count(text + r'\n') == 1
    assert debug.count(f'n150ConsoleStatus = frame_buffer_console_init_{phase}(args);') == 1
    assert debug.count('if (n150ConsoleStatus != B_OK)') == 2
    markers.append(text.encode() + b'\n\0')
assert all(m[:-1] in (boot.parent/'owner/ScanoutGate.h').read_bytes() for m in markers[:2])

# Synthetic program headers; no program is loaded or run.
markers.extend([b'_boot_efi n150_gop_exit_v1\0', b'renku/n150/session/v1\0',
           b'n150 GGTT inventory UC\0'])
raw = b''.join(markers)
ident = b'\x7fELF\x02\x01\x01'
header = struct.pack('<16sHHIQQQIHHHHHH', ident, 2, 62, 1, 0x401000, 64, 0, 0,
                     64, 56, 1, 0, 0, 0)
segment = struct.pack('<IIQQQQQQ', 1, 5, 120, 0x401000, 0, len(raw), len(raw), 1)
sample = header + segment + raw
with tempfile.TemporaryDirectory() as tmp:
    kernel = Path(tmp)/'kernel_x86_64'
    manifest = Path(tmp)/'KERNEL-SHA256'

    def probe(data, expected, digest_of=None):
        kernel.write_bytes(data)
        digest = hashlib.sha256(data if digest_of is None else digest_of).hexdigest()
        manifest.write_text(digest + '  kernel_x86_64\n')
        try:
            actual = check(kernel, manifest)
        except ValueError as err:
            if not expected or expected not in str(err):
                raise
        else:
            assert not expected and actual == digest

    probe(sample, None)
    probe(sample.replace(markers[1], b'renku/n150/ggtt-gate/v2\0'), 'markers')
    probe(sample + b'renku/n150/ggtt-gate/v2\0', 'markers')
    probe(sample, 'SHA-256', b'other build')
    probe(sample[:18] + b'\x03\0' + sample[20:], 'header')
    probe(sample[:-1], 'segment')
    for tag in markers:
        altered = sample.replace(tag, b'?' * len(tag))
        probe(altered, 'markers')
        probe(altered + tag, 'markers')
    kernel.unlink()
    kernel.symlink_to(manifest)
    try:
        check(kernel, manifest)
    except ValueError as err:
        assert 'non-regular' in str(err)
    else:
        raise AssertionError('symlink accepted')
print('GOP package: synthetic matching ELF and 20 negative controls passed')
