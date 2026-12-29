#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Rehearse the manual suite staging without mutating a pinned tree."""
from pathlib import Path
import shutil
import sys
import tempfile
from types import SimpleNamespace
import private_va as v
import suite_live as s
from test_private_va import precursor

up = Path(sys.argv[1]).resolve()
sha = '0123456789abcdef0123456789abcdef01234567'
with tempfile.TemporaryDirectory() as work:
    root = Path(work).resolve()
    src = root/'src/bin'
    src.mkdir(parents=True)
    shutil.copyfile(up/'src/bin/Jamfile', src/'Jamfile')
    pkg = root/v.PACKAGE
    pkg.parent.mkdir(parents=True)
    pkg.write_text(precursor(up))
    (root/'data/system/data').mkdir(parents=True)
    payload = {k: b'test' for k in v.direct_live.ALL | {v.ADDON, v.BASE+v.VA}}
    v.install(root, payload, sha)
    assert pkg.read_text().count('AddFilesToPackage data n150-test :') == 1
    assert (src/'n150_va_check/Jamfile').read_text().count('Application '+s.HELPER+' :') == 1
    for name in s.SOURCES:
        assert (src/'n150_va_check'/name).read_bytes() == (s.APP/name).read_bytes()
    staged = {f.name: f.read_bytes() for f in (root/'data/system/data/n150-test-files').iterdir()}
    key = s.BASE+s.HELPER
    staged[s.HELPER] = b'N150_STATS\0/boot/home/Desktop/N150-Results.zip\0'
    tree = SimpleNamespace(images={key: SimpleNamespace(soname='_APP_', needed=[v.ROOT])},
                           files={key: 0o755}, resolve=lambda path: path)
    for path in s.COMMANDS:
        tree.images[path] = SimpleNamespace()
        tree.files[path] = 0o755
    s.verify(staged, sha, tree, v)
    for missing in ('/bin/bash', '/bin/cp', '/bin/mkdir', '/boot/system/servers/syslog_daemon',
                    '/boot/system/preferences/Screen'):
        tree.files[missing] = 0o644
        try:
            s.verify(staged, sha, tree, v)
        except (ValueError, AssertionError, RuntimeError) as exc:
            assert missing in str(exc)
        else:
            raise AssertionError('accepted non-executable dependency '+missing)
        tree.files[missing] = 0o755
    for name in ('N150-Run.sh', 'av1-10.nvp', 'BUILD.txt', 'run.sh', s.HELPER):
        try:
            s.verify({**staged, name: b'wrong'}, sha, tree, v)
        except (ValueError, AssertionError, RuntimeError):
            continue
        raise AssertionError('accepted changed member '+name)
    print('HOST_SUITE_STAGE=PASS corruption_refused=5 target=NOT_RUN')
