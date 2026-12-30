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
    av = {}
    for fps, (name, _, _) in s.AV_SPECS.items():
        assert pkg.read_text().count('<tl18-av-file>'+name) == 1
        data = staged.pop(name)
        av['data/'+name] = (len(data), v.sha(data))
    assert pkg.read_text().count('AddDriversToPackage audio hmulti : hda ;') == 1
    assert pkg.read_text().count('AddFilesToPackage add-ons media : hmulti_audio.media_addon ;') == 1
    assert pkg.read_text().count('AddFilesToPackage add-ons media plugins : raw_decoder ;') == 1
    assert 'AddFilesToPackage data : $(n150AV) ;' in pkg.read_text()
    avtree = SimpleNamespace(images={s.AV_ADDON: object(), s.AV_PCM: object()},
                             files={s.AV_DRIVER: 0o755, **dict.fromkeys(av, 0o644)},
                             resolve=lambda path: s.AV_DRIVER if path == '/boot/system/'+s.AV_ALIAS else None)
    owners = dict.fromkeys((*av, s.AV_ALIAS, s.AV_DRIVER, s.AV_ADDON, s.AV_PCM), 'haiku')
    s.verify_av(av, avtree, owners, v)
    for plugin in (s.AV_ADDON, s.AV_PCM):
        image = avtree.images.pop(plugin)
        try:
            s.verify_av(av, avtree, owners, v)
        except ValueError as exc:
            assert plugin in str(exc)
        else:
            raise AssertionError('accepted non-ELF plugin '+plugin)
        avtree.images[plugin] = image
    for path in av:
        for broken in ({k: data for k, data in av.items() if k != path},
                       {**av, path: (av[path][0], '0'*64)}):
            try:
                s.verify_av(broken, avtree, owners, v)
            except ValueError:
                continue
            raise AssertionError('accepted missing or stale '+path)
    for broken in owners:
        try:
            s.verify_av(av, avtree, {**owners, broken: 'other'}, v)
        except ValueError:
            continue
        raise AssertionError('accepted invalid AV staging')
    key = s.BASE+s.HELPER
    staged[s.HELPER] = b'\0'.join(s.REPORT)
    binaries = {name: b'\0'.join(markers) for name, markers in s.MANUAL.items()}
    tree = SimpleNamespace(images={key: SimpleNamespace(soname='_APP_', needed=[v.ROOT])},
                           files={key: 0o755}, resolve=lambda path: path.removeprefix('/boot/system/')
                           if path.removeprefix('/boot/system/') in binaries else path)
    for path in (*s.COMMANDS, *binaries):
        tree.images[path] = SimpleNamespace()
        tree.files[path] = 0o755
    s.verify(staged, sha, tree, v, binaries)
    def refuse(files, apps):
        try:
            s.verify(files, sha, tree, v, apps)
        except (ValueError, AssertionError, RuntimeError):
            return
        raise AssertionError('accepted missing native test markers')
    for path, markers in s.MANUAL.items():
        for marker in markers:
            refuse(staged, {**binaries, path: binaries[path].replace(marker, b'')})
    for marker in s.REPORT:
        refuse({**staged, s.HELPER: staged[s.HELPER].replace(marker, b'')}, binaries)
    for missing in (*binaries, '/bin/bash', '/bin/cp', '/bin/mkdir', '/boot/system/servers/syslog_daemon',
                    '/boot/system/preferences/Screen'):
        tree.files[missing] = 0o644
        try:
            s.verify(staged, sha, tree, v, binaries)
        except (ValueError, AssertionError, RuntimeError) as exc:
            assert missing in str(exc)
        else:
            raise AssertionError('accepted non-executable dependency '+missing)
        tree.files[missing] = 0o755
    for name in ('N150-Run.sh', 'av1-10.nvp', 'BUILD.txt', 'run.sh', s.HELPER):
        try:
            s.verify({**staged, name: b'wrong'}, sha, tree, v, binaries)
        except (ValueError, AssertionError, RuntimeError):
            continue
        raise AssertionError('accepted changed member '+name)
    print('HOST_SUITE_STAGE=PASS corruption_refused=5 markers_refused=%d target=NOT_RUN'
          % (len(s.REPORT)+sum(map(len, s.MANUAL.values()))))
