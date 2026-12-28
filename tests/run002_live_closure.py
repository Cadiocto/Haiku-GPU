#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""TL06 minimum Live. Host fixtures only, no guest execution or mounts."""
from contextlib import redirect_stdout
import io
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


class LicenseOverlay(unittest.TestCase):
    path = 'data/licenses/ISC'

    def add(self, tree, name='haiku', data=b'License text\n', meta=None,
            path=None, version=None):
        version = version or ('0.17.5-2' if name == 'libass' else 'test-1')
        path = path or self.path

        class Package:
            entries = {path: {**({13: data} if data is not None else {}), **(meta or {})}}

            def file(self, member):
                if member == '.PackageInfo':
                    return f'name {name}\nversion {version}\n'.encode()
                return data

        tree.add(f'{name}-{version}-x86_64.hpkg', Package(), None)

    def test_speex_pair(self):
        path = 'data/licenses/Speex'
        pair = [('speex', '1.2.1-2'), ('speexdsp', '1.2.1-1')]
        for order in (pair, pair[::-1]):
            for same in (True, False):
                tree = Tree()
                self.add(tree)
                self.add(tree, 'libass')
                self.add(tree, order[0][0], b'A', path=path, version=order[0][1])
                with self.assertRaises(ValueError):
                    tree.verify_notices()
                data = b'A' if same else b'B'
                self.add(tree, order[1][0], data, path=path, version=order[1][1])
                with tempfile.TemporaryDirectory() as work:
                    out = Path(work) / 'notices'
                    tree.verify_notices(out)
                    self.assertEqual((out / ('Speex.' + order[0][0])).read_bytes(), b'A')
                    self.assertEqual((out / ('Speex.' + order[1][0])).read_bytes(), data)
                with self.assertRaises(ValueError):
                    self.add(tree, 'other', path=path)
            for bad in ({1: 2, 14: 'other'}, {1: 1}, {2: 0o755}, {2: 0o600},
                        {13: None}, {14: 'x'}):
                with self.assertRaises(ValueError):
                    self.add(Tree(), order[0][0], None if 13 in bad else b'A',
                             meta={} if 13 in bad else bad, path=path, version=order[0][1])
            for bad in (b'#!x', b'', b'\0binary', b'\x7fELF', b'\xff'):
                with self.assertRaises(ValueError):
                    self.add(Tree(), order[0][0], bad, path=path, version=order[0][1])
            for path2 in (path + '.more', 'bin/Speex', 'data/licenses/Unknown'):
                tree = Tree()
                self.add(tree, order[0][0], path=path2, version=order[0][1])
                with self.assertRaises(ValueError):
                    self.add(tree, order[1][0], path=path2, version=order[1][1])
            with self.assertRaises(ValueError):
                self.add(Tree(), order[0][0], path=path, version='1.2.1-3')
            with self.assertRaises(ValueError):
                self.add(Tree(), order[0][0], path=path+'/sub', version=order[0][1])

    def test_allowed_pair_both_orders_and_content_audit(self):
        for pair in (('haiku', 'libass'), ('libass', 'haiku')):
            for data, result in ((b'License text\n', 'SAME'), (b'Other text\n', 'DIFFERENT')):
                with self.subTest(pair=pair, result=result):
                    tree = Tree()
                    with redirect_stdout(io.StringIO()) as output:
                        self.add(tree, pair[0])
                        self.add(tree, pair[1], data)
                    self.assertIn('ISC_OVERLAY=' + result, output.getvalue())
                    self.assertIn(audit['sha'](data), output.getvalue())
                    self.assertIn(audit['sha'](b'License text\n'), output.getvalue())
                    self.assertEqual(tree.files, {self.path: 0o644})
                    self.assertFalse(tree.images)

    def test_preserve_both_packages_and_require_both_notices(self):
        for first, last in (('haiku', 'libass'), ('libass', 'haiku')):
            tree = Tree()
            self.add(tree, first, b'first\r\n')
            with self.assertRaisesRegex(ValueError, 'missing ISC notice'):
                tree.verify_notices()
            self.add(tree, last, b'last\n')
            with tempfile.TemporaryDirectory() as work:
                out = Path(work) / 'notices'
                tree.verify_notices(out)
                self.assertEqual((out / ('ISC.' + first)).read_bytes(), b'first\r\n')
                self.assertEqual((out / ('ISC.' + last)).read_bytes(), b'last\n')
                with self.assertRaises(FileExistsError):
                    tree.verify_notices(out)

    def test_invalid_isc_members_both_orders(self):
        for bad in ({1: 1}, {1: 2, 14: '/boot/system/bin/sh'}, {14: 'ISC'},
                    {2: 0o755}, {2: 0o666}, {2: 0o4644}, {13: b''}, {13: b'  \n'},
                    {13: b'\x7fELF'}, {13: b'\0'}, {13: b'\xff'},
                    {13: b'#! /bin/sh\n'}, {13: b'x' * 65537}):
            for first in (True, False):
                with self.subTest(case=list(bad), first=first), self.assertRaises(ValueError):
                    tree = Tree()
                    self.add(tree, 'haiku', bad.get(13, b'x') if first else b'x',
                             bad if first else None)
                    self.add(tree, 'libass', b'x' if first else bad.get(13, b'x'),
                             None if first else bad)

    def test_missing_data_or_third_owner(self):
        for who in ('haiku', 'libass'):
            with self.assertRaises(ValueError):
                self.add(Tree(), who, data=None)
        tree = Tree()
        self.add(tree)
        self.add(tree, 'libass')
        with self.assertRaisesRegex(ValueError, 'ambiguous overlay'):
            self.add(tree, 'another')

    def test_overlay_scope(self):
        for who, version in (('other', None), ('libass', '0.17.5-3')):
            tree = Tree()
            self.add(tree)
            with self.assertRaises(ValueError):
                self.add(tree, who, version=version)
        for path in ('data/licenses/ISC.more', 'lib/ISC', 'lib/libfoo.so',
                     'apps/MediaPlayerHelper', 'data/launch/system', 'bin/n150-report'):
            tree = Tree()
            self.add(tree, path=path)
            with self.assertRaisesRegex(ValueError, 'ambiguous overlay'):
                self.add(tree, 'libass', path=path)

    def test_isc_conflicting_path_components(self):
        for path in ('data', 'data/licenses', self.path + '/child'):
            for first in (True, False):
                tree = Tree()
                with self.subTest(path=path, first=first), self.assertRaises(ValueError):
                    if first:
                        self.add(tree)
                    self.add(tree, 'other', meta={1: 2, 14: 'bin'}, path=path)
                    if not first:
                        self.add(tree)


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
