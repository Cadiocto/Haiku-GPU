#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""End-to-end tests, using a synthetic MBR, BFS, B+ trees and two-chunk HPKG."""
import hashlib
import json
import runpy
import struct
import subprocess
import sys
import tempfile
import unittest
import zlib
from pathlib import Path

CHECK = Path(__file__).with_name('check-live-evidence.py')
SPEC = runpy.run_path(str(CHECK))
KEY = 'kernel_x86_64'
KERNEL = b'fixture' * 10000
PACKAGE = 'haiku-fixture.hpkg'


def digest(data):
    return hashlib.sha256(data).hexdigest()


def manifest(items):
    return ''.join(f'{digest(data)}  {name}\n' for name, data in items.items())


def uleb(n):
    return bytes([n]) if n < 128 else bytes([128 | n % 128]) + uleb(n >> 7)


def hpkg(files):
    tree, heap = {}, bytearray()
    for path, value in files.items():
        *dirs, name = path.split('/')
        node = tree
        for d in dirs:
            node = node.setdefault(d, {})
        node[name] = value

    def toc(node):
        records = bytearray()
        for name, item in node.items():
            records += uleb(1409) + name.encode() + b'\0'  # dir:entry, children
            if isinstance(item, dict):
                records += uleb(258) + b'\1' + toc(item)
            elif isinstance(item, str):
                records += uleb(258) + b'\2' + uleb(399) + item.encode() + b'\0\0'
            else:
                records += uleb(2574) + uleb(len(item)) + uleb(len(heap)) + b'\0'
                heap.extend(item)
        return records + b'\0'

    index = b'\0' + toc(tree)
    heap.extend(index + b'\0')
    first = zlib.compress(heap[:65536])
    packed = first + zlib.compress(heap[65536:]) + struct.pack('>H', len(first) - 1)
    return struct.pack('>4sHHQHHIQQIIIIQQQ', b'hpkg', 80, 2, 80 + len(packed), 1, 1, 65536,
                       len(packed), len(heap), 1, 0, 0, 0, len(index), 1, 0) + packed


def image(package):
    raw = bytearray(512 + 32 * 1024)

    def put(at, fmt, *values):
        struct.pack_into('<' + fmt, raw, at, *values)

    put(510, 'H', 0xaa55)
    put(450, 'B3xII', 0xeb, 1, 64)
    put(1024 + 32, 'IIIIQ', 0x42465331, 0x42494745, 1024, 10, 32)
    put(1024 + 68, 'III', 0xdd121031, 0, 5)
    put(1024 + 112, 'IiHH', 0x15b6830e, 0, 2, 1)
    for ino, name in enumerate(['system', 'packages', PACKAGE, None], 2):
        at, block = 512 + ino * 1024, 6 + 2 * (ino - 2)
        data = 512 + block * 1024
        size = 2048 if name else len(package)
        put(at, 'IiHH8xI', 0x3bbe0ad9, 0, ino, 1, 0x4000 if name else 0x8000)
        put(at + 72, 'iHH', 0, block, (size + 1023) // 1024)
        put(at + 208, 'Q', size)
        if name:
            put(data, 'IIIIq', 0x69f6c2e8, 1024, 1, 0, 1024)
            put(data + 1024, 'qqqHH', -1, -1, -1, 1, len(name))
            raw[data + 1052:data + 1052 + len(name)] = name.encode()
            put(data + 1024 + ((35 + len(name)) & ~7), 'Hq', len(name), ino + 1)
        else:
            raw[data:data + size] = package
    return raw


class CheckLive(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        root = self.root = Path(tmp.name)
        native = self.native = root / 'native'
        native.mkdir()
        (native / 'KERNEL-SHA256').write_text(manifest({KEY: KERNEL}))
        files = {KEY: KERNEL, 'servers/app_server': b'app'}
        for name in SPEC['NATIVE']:
            files[name] = name.encode()
            (native / Path(name).name).write_bytes(files[name])
        for link in SPEC['LINKS']:
            files['add-ons/kernel/drivers/dev/' + link] = '../../bin/' + Path(link).name
        rc = manifest({Path(n).name: v for n, v in files.items() if n.endswith('.accelerant')})
        for item in ('EXPECTED', 'SHA256'):
            (native / f'RC2-ACCELERANT-{item}.txt').write_text(rc)
        (native / 'DESKTOP-RUN.sha256').write_text(manifest(
            {n: files[n] for n in ('bin/n150_desktop_run', 'servers/app_server')}))
        src, target = 'a' * 40, 'b' * 40
        (root / 'BCS0-BUILD.txt').write_text(f'BUILD_SOURCE_SHA={src}\nRENKUOS_SOURCE_SHA={target}\n'
                                             'RUN_NUMBER=0\nNATIVE_TARGETS=11\n')
        suite = {k: b'test' for k in ('N150-Run.sh', 'SHA256SUMS', 'run.sh')}
        suite['BUILD.txt'] = f'{src}\n{target}\n{manifest(suite)}'.encode()
        files.update({'data/n150-test/' + k: v for k, v in suite.items()})
        va = ['add-ons/va/renku_iHD_drv_video.so', 'data/n150-direct/N150Player',
              'data/n150-va/iris-client', 'data/n150-va/n150-va-direct']
        aliases = {'data/n150-va/lib/client': '../iris-client'}
        files.update({k: b'va' for k in va})
        files.update(aliases)
        (root / 'VA-STAGED.json').write_text(json.dumps(dict(candidate=src, target=target,
            sha256={k: digest(b'va') for k in va}, aliases=aliases)))
        self.package = hpkg(files)
        self.log = root / 'BCS0-ESP-VERIFY.log'
        self.log.write_text(f'ACTIVE_PACKAGE={PACKAGE} SHA256={digest(self.package)}\n')
        data = image(self.package)
        self.iso = root / SPEC['ISO']
        self.iso.write_bytes(data)
        (root / (SPEC['ISO'] + '.sha256')).write_text(manifest({SPEC['ISO']: data}))
        (root / 'BCS0-ISO-SIZE-BYTES.txt').write_text(str(len(data)))
        self.output = root / 'result.hpkg'

    def check(self, error=''):
        p = subprocess.run([sys.executable, '-B', CHECK, self.iso, self.root,
                            '--save-hpkg', self.output], capture_output=True, text=True)
        if error:
            self.assertEqual(p.returncode, 1)
            self.assertIn('ISO_EVIDENCE_MATCH=FAIL ' + error, p.stderr)
            self.assertNotIn('ISO_EVIDENCE_MATCH=PASS', p.stdout)
            self.assertFalse(self.output.exists())
        else:
            self.assertEqual(p.returncode, 0, p.stderr)
            self.assertIn('ISO_EVIDENCE_MATCH=PASS GPU=NOT_RUN', p.stdout)
            self.assertEqual(self.output.read_bytes(), self.package)

    def test_roundtrip(self):
        self.check()

    def test_kernel_hash(self):
        (self.native / 'KERNEL-SHA256').write_text(manifest({KEY: b'wrong'}))
        self.check(KEY + ': SHA256')

    def test_duplicate_active_record(self):
        self.log.write_text(self.log.read_text() * 2)
        self.check('invalid ACTIVE_PACKAGE')

    def test_changed_native(self):
        (self.native / 'n150_render').write_bytes(b'wrong')
        self.check('native mismatch: add-ons/kernel/drivers/bin/n150_render')

    def test_changed_iso(self):
        self.iso.write_bytes(self.iso.read_bytes()[:-1] + b'!')
        self.check(SPEC['ISO'] + ': SHA256')


if __name__ == '__main__':
    unittest.main()
