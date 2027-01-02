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
ram = sys.argv[2:] == ['--ram-profile']
assert ram or len(sys.argv)==2
manual = s.MANUAL | s.RAM_PROGRAMS if ram else s.MANUAL
commands = s.COMMANDS + (('/bin/cmp',) if ram else ())
report = s.REPORT + (s.RAM_REPORT if ram else ())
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
    if ram:
        boot = root/s.BOOTSCRIPT
        boot.parent.mkdir(parents=True)
        original = (up/s.BOOTSCRIPT).read_bytes().rstrip()+b'\n\n'+s.capture().rstrip()+b'\n'
        boot.write_bytes(original+b'wrong')
        try:
            v.install(root, payload, sha, ram=True)
        except ValueError as exc:
            assert 'unexpected RAM boot input' in str(exc)
            assert not (root/'data/system/data/n150-va-files').exists()
        else:
            raise AssertionError('accepted changed boot tail')
        boot.write_bytes(original)
    v.install(root, payload, sha, ram=ram)
    if ram:
        pair = s.ram_pair()
        prefix = original.split(b'# CP37D_BCS0_CAPTURE_BEGIN',1)[0]
        assert boot.read_bytes() == prefix+pair['live-capture-bcs0.sh'].rstrip()+b'\n'
        assert (root/'data/system/data/n150-test-files/N150-Run.sh').read_bytes() == pair['N150-Run.sh']
        assert not (root/'data/system/data/n150-test-files/N150-Run.sh').read_bytes() == (s.APP/'N150-Run.sh').read_bytes()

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
    staged[s.HELPER] = b'\0'.join(report)
    binaries = {name: b'\0'.join(markers) for name, markers in manual.items()}
    tree = SimpleNamespace(images={key: SimpleNamespace(soname='_APP_', needed=[v.ROOT])},
                           kernel_images={}, files={key: 0o755}, file_owner={'bin/cmp': s.CMP_PACKAGE},
                           resolve=lambda path: 'bin/cmp' if path == '/bin/cmp' else s.RAM_PANEL if path == '/boot/system/'+s.RAM_PANEL_LINK
                           else path.removeprefix('/boot/system/')
                           if path.removeprefix('/boot/system/') in binaries else path)
    for path in (*commands, *binaries):
        if path == '/bin/cmp':
            path = 'bin/cmp'
        tree.files[path] = 0o755
        if path == s.RAM_PANEL:
            header = b'\x7fELF\x02\x01\x01'+b'\0'*9+b'\x03\0>\0'
            binaries[path] = header+binaries[path]
            tree.kernel_images[path] = v.sha(binaries[path])
        else:
            tree.images[path] = SimpleNamespace()
    s.verify(staged, sha, tree, v, binaries, ram=ram)
    def refuse(files, apps):
        try:
            s.verify(files, sha, tree, v, apps, ram=ram)
        except (ValueError, AssertionError, RuntimeError):
            return
        raise AssertionError('accepted missing native test markers')
    for path, markers in manual.items():
        for marker in markers:
            refuse(staged, {**binaries, path: binaries[path].replace(marker, b'')})
    if ram:
        # Reclassification as user ELF must not admit a kernel panel.
        digest = tree.kernel_images.pop(s.RAM_PANEL)
        tree.images[s.RAM_PANEL] = SimpleNamespace()
        refuse(staged, binaries)
        tree.images.pop(s.RAM_PANEL)
        tree.kernel_images[s.RAM_PANEL] = digest
        # Even a matched digest must not admit a wrong ELF header or missing marker.
        panel = binaries[s.RAM_PANEL]
        for wrong in (panel[:18]+b'\x28\0'+panel[20:],
                      panel[:16]+b'\x02\0'+panel[18:],
                      panel.replace(s.RAM_PROGRAMS[s.RAM_PANEL][0], b'missing')):
            tree.kernel_images[s.RAM_PANEL] = v.sha(wrong)
            refuse(staged, {**binaries, s.RAM_PANEL: wrong})
        tree.kernel_images[s.RAM_PANEL] = digest
        print('HOST_RAM_KERNEL_CLASS=PASS user_misclassification=1 wrong_header=2 missing_marker=1')
        tree.file_owner['bin/cmp'] = 'other.hpkg'
        refuse(staged, binaries)
        tree.file_owner['bin/cmp'] = s.CMP_PACKAGE
        print('HOST_RAM_CMP_PROVIDER=PASS wrong_owner_refused=1')
    for marker in report:
        refuse({**staged, s.HELPER: staged[s.HELPER].replace(marker, b'')}, binaries)
    for missing in (*binaries, '/bin/bash', '/bin/cp', '/bin/mkdir', '/boot/system/servers/syslog_daemon',
                    '/boot/system/preferences/Screen', *((('/bin/cmp',)) if ram else ())):
        resolved = tree.resolve(missing)
        tree.files[resolved] = 0o644
        try:
            s.verify(staged, sha, tree, v, binaries, ram=ram)
        except (ValueError, AssertionError, RuntimeError) as exc:
            assert missing in str(exc)
        else:
            raise AssertionError('accepted non-executable dependency '+missing)
        tree.files[resolved] = 0o755
    for name in ('N150-Run.sh', 'av1-10.nvp', 'BUILD.txt', 'run.sh', s.HELPER):
        try:
            s.verify({**staged, name: b'wrong'}, sha, tree, v, binaries, ram=ram)
        except (ValueError, AssertionError, RuntimeError):
            continue
        raise AssertionError('accepted changed member '+name)
    if ram:
        refuse({**staged, 'N150-Run.sh': (s.APP/'N150-Run.sh').read_bytes()}, binaries)
        assert v.inventory(payload,sha,ram=True).get('ram_profile') == True
        assert 'ram_profile' not in v.inventory(payload,sha)
    print('HOST_SUITE_STAGE=PASS corruption_refused=5 markers_refused=%d target=NOT_RUN'
          % (len(report)+sum(map(len, manual.values())))+(' RAM=1' if ram else ''))
