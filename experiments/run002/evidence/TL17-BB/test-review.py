#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
import runpy
from pathlib import Path
from types import SimpleNamespace
import unittest

api = runpy.run_path(str(Path(__file__).with_name('review-live.py')))
class TestRelease(unittest.TestCase):
    def test_identity(self):
        args = SimpleNamespace(control=False, build='a'*40, tree='b'*40, run='101', attempt='1')
        info = dict(BUILD_SOURCE_SHA=args.build, SOURCE_TREE=args.tree, RUN_ID=args.run,
                    RUN_ATTEMPT=args.attempt, NATIVE_TARGETS='10',
                    IMAGE_TARGET='@minimum-anyboot', RENKUOS_SOURCE_SHA=api['REF'])
        pack = lambda record: ''.join(k+'='+v+'\n' for k,v in record.items()).encode()
        verify = api['check_build']
        self.assertEqual(verify(pack(info), args), info)
        for key in info:
            with self.assertRaises(ValueError):
                verify(pack({**info,key:'wrong'}), args)
            with self.assertRaises(ValueError):
                verify(pack(info)+pack({key:info[key]}), args)

    def test_members(self):
        names = sorted(api['TARGETS'] | {'n150_render'})
        record = ('NATIVE_TARGET_COUNT=10\n'+''.join('ELF64_X86_64 PASS '+n+'\n' for n in names)).encode()
        payload = ('\n'.join(names)+'\n').encode()
        data = {'JAM-TARGETS.txt':payload,'ELF-TARGETS.txt':payload,'native/BCS0-NATIVE-INVENTORY.txt':record}
        verify = api['compare_inventory']
        self.assertEqual(verify(SimpleNamespace(read=data.__getitem__), True),names)
        for field in data:
            for replacement in (b'n150_run002', b'n150_render2', b''):
                fake = {**data, field:data[field].replace(b'n150_render', replacement)}
                with self.assertRaises(ValueError):
                    verify(SimpleNamespace(read=fake.__getitem__),True)

if __name__ == '__main__':
    unittest.main()
