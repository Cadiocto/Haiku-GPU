#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""TL06 minimum Live. Host fixtures only, no guest execution or mounts."""
from pathlib import Path
import runpy
import sys
import tempfile
import unittest


BOOT = Path(__file__).resolve().parents[1] / 'experiments/run002/boot'
sys.path.insert(0, str(BOOT))
import minimum_live as minimum

audit = runpy.run_path(str(BOOT / 'check-live-closure.py'))
Tree = audit['Tree']
Image = audit['Image']
active_packages = audit['active_packages']


class Closure(unittest.TestCase):
    def setUp(self):
        tree = self.tree = Tree()
        tree.images = {
            'bin/app': Image(('liba.so',), '_APP_', imports={'start'}),
            'lib/liba.so': Image(('libb.so.2',), 'liba.so', versions={'libb.so.2': {'B_2'}},
                                 imports={'process@B_2'}, exports={'start'}),
            'lib/libb.so.2.1': Image((), 'libb.so.2', provides={'B_2'}, exports={'process@B_2'}),
        }
        tree.files = {name: 0o755 for name in tree.images}
        tree.links['/boot/system/lib/libb.so.2'] = 'libb.so.2.1'
        tree.files['lib/libb.so.2'] = 0o777

    def test_activation(self):
        installed = {'base.hpkg', 'unused.hpkg'}
        self.assertEqual(active_packages(installed, None), sorted(installed))
        self.assertEqual(active_packages(installed, b'\nbase.hpkg\n'), ['base.hpkg'])
        for bad in (b'', b'absent.hpkg', b'base.hpkg\nbase.hpkg', b'../base.hpkg'):
            with self.assertRaises(ValueError):
                active_packages(installed, bad)

    def test_transitive(self):
        edges, errors = self.tree.closure()
        self.assertFalse(errors)
        self.assertEqual(len(edges), 2)
        self.assertIn(('lib/liba.so', 'libb.so.2', 'lib/libb.so.2.1'), edges)
        self.assertEqual(self.tree.resolve('/system/lib/libb.so.2'), 'lib/libb.so.2.1')
        self.assertEqual(self.tree.resolve('/bin/app'), 'bin/app')

    def test_no_basename_fallback_to_unsearched_directory(self):
        del self.tree.files['lib/libb.so.2.1']
        self.tree.files['share/libb.so.2'] = 0o755
        self.tree.images['share/libb.so.2'] = self.tree.images['lib/libb.so.2.1']
        self.assertIn('unresolved libb.so.2 <- lib/liba.so', self.tree.closure()[1])

    def test_cycle(self):
        self.tree.links['/boot/system/lib/libb.so.2.1'] = '/system/lib/libb.so.2'
        with self.assertRaisesRegex(ValueError, 'symlink chain'):
            self.tree.resolve('/system/lib/libb.so.2')

    def test_wrong_version(self):
        self.tree.images['lib/libb.so.2.1'].provides.clear()
        self.assertTrue(any('missing versions' in s for s in self.tree.closure()[1]))

    def test_wrong_soname(self):
        self.tree.images['lib/libb.so.2.1'].soname = 'libother.so'
        self.assertTrue(any('wrong SONAME' in s for s in self.tree.closure()[1]))

    def test_transitive_relocation_in_process(self):
        self.tree.images['lib/libb.so.2.1'].exports = {'process@B_1'}
        self.assertTrue(any('unresolved symbols bin/app' in s for s in self.tree.closure()[1]))

    def test_app_local_shadow(self):
        self.tree.files['bin/lib/libb.so.2'] = 0o644
        self.assertIn('non-ELF shadow bin/lib/libb.so.2', self.tree.closure()[1])

    def test_runpath(self):
        tree = self.tree
        tree.links['/packages/a-1/.self'] = '/boot/system'
        tree.files['lib-local/liba.so'] = 0o755
        tree.images['lib-local/liba.so'] = tree.images['lib/liba.so']
        for route in ('$ORIGIN/../lib-local', '%A/../lib-local',
                      '/unused;/packages/a-1/.self/lib-local'):
            tree.images['bin/app'].search = route
            self.assertEqual(tree.provider('bin/app', 'liba.so', 'bin/app'), 'lib-local/liba.so')
        tree.images['bin/app'].search = 'relative'
        with self.assertRaises(ValueError):
            tree.provider('bin/app', 'liba.so', 'bin/app')

    def test_real_host_for_app_import(self):
        path = 'add-ons/input_server/devices/keyboard'
        tree = self.tree
        tree.images[path] = Image(('_APP_',))
        self.assertTrue(tree.closure()[1])
        tree.images['servers/input_server'] = Image(soname='_APP_')
        self.assertFalse(tree.closure()[1])
        tree.images['add-ons/unknown'] = Image(('_APP_',))
        self.assertTrue(tree.closure()[1])

    def test_missing_launch_and_capture(self):
        self.tree.config['data/launch/system'] = b'job bad {\n launch /system/bin/missing\n}\n'
        errors = audit['verify_boot'](self.tree, b'garbage', b'correct')
        self.assertIn('missing launch /system/bin/missing', errors)
        self.assertIn('unexpected UserBootscript or capture', errors)
        self.assertIn('missing executable bin/sh', errors)
        self.assertIn('invalid runtime_loader', errors)

    def test_pin_and_optional_jobs(self):
        fixture = ('service x {\n\tlaunch /system/servers/media_server\n\ton initial_volumes_mounted\n}\n\n')
        required = 'service y {\n\tlaunch /system/servers/input_server\n}\n\n'
        self.assertEqual(minimum.omit_job(fixture + required, 'servers/media_server'), required)
        for malformed in (fixture * 2, required):
            with self.assertRaises(ValueError):
                minimum.omit_job(malformed, 'servers/media_server')
        with tempfile.TemporaryDirectory() as work:
            root = Path(work)
            first = root / minimum.MINIMUM
            first.parent.mkdir(parents=True)
            first.write_bytes(b'changed')
            with self.assertRaises(ValueError):
                minimum.stage(root)
            self.assertEqual(first.read_bytes(), b'changed')


if __name__ == '__main__':
    unittest.main(verbosity=2)
