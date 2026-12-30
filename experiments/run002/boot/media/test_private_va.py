#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Host checks using real native outputs. Never execute a target image."""
from pathlib import Path
import shutil
import subprocess as sp
import sys
import tempfile

import private_va as v
import direct_live
from download import extract


def reject(label, operation, message):
    try:
        operation()
    except ValueError as exc:
        v.require(message in str(exc), (label, str(exc)))
        print('REJECT', label)
    else:
        raise AssertionError('accepted '+label)


def precursor(path):
    # Reproduce just the package changes from minimum_live.py and
    # kernel/stage-image-bcs0.sh. Validate the exact output digest as well.
    original = v.regular(path/v.PACKAGE)
    s = original.decode()
    s = s.replace('AddSymlinkToPackage bin : less : more ;\n', '')
    s = s.replace('AddFilesToPackage add-ons kernel busses agp_gart :\n'
                  '\t<agp_gart>intel@x86,x86_64\n\t;\n', '')
    s = s.replace('AddFilesToPackage add-ons kernel generic :\n',
                  'AddFilesToPackage add-ons kernel generic :\n\tn150_offscreen_review\n'
                  '\tn150_display_owner\n\tn150_platform_46d4_contract\n')
    s = s.replace('AddDriversToPackage misc :\n',
                  'AddDriversToPackage misc :\n\t<driver>n150_run002\n')
    v.require(v.sha(s.encode()) == v.STAGED[v.PACKAGE], 'staging precursor mismatch')
    return s


def exercise_copyback(components, tree):
    player = v.regular(components/'media/MediaPlayer')
    plugin = v.regular(components/'media/ffmpeg-plugin')
    media = {v.PLAYER: player, v.DECODER: plugin}
    owners = {v.PLAYER: 'haiku', v.DECODER: 'haiku_datatranslators'}
    packaged = v.closure.Tree()
    packaged.files = {name: 0o755 for name in media}
    packaged.images = {name: v.closure.Image() for name in media}
    v.check_packaged_media(packaged, owners, media)
    for name in media:
        reject('wrong owner '+name,
               lambda: v.check_packaged_media(packaged, {**owners, name: 'other'}, media),
               'wrong Live media member')
        packaged.files[name] = 0o644
        reject('wrong mode '+name, lambda: v.check_packaged_media(packaged, owners, media),
               'wrong Live media member')
        packaged.files[name] = 0o755
    for marker in (b'RENKU_N150_PRIVATE_VA', b'--decode', v.LINK.encode()):
        reject('absent '+marker.decode(), lambda: v.check_copyback(player, plugin.replace(marker, b'x')),
               'missing Media Kit copyback marker')
    reject('other player', lambda: v.check_copyback(b'x', plugin), 'wrong Live MediaPlayer')
    direct = b'n150_player_claim_v2\0'
    for p, d in ((player+direct, plugin), (player, plugin+direct),
                 (player, plugin+b'/boot/system/data/n150-va/n150-va-direct\0')):
        reject('unpackaged direct worker', lambda: v.check_copyback(p, d), 'direct-video API')
    worker = tree.images[v.BASE+v.WORKER]
    worker.exports.remove(v.STREAM)
    v.check_stream(tree, required=False)
    reject('missing decode entry', lambda: v.check_stream(tree, required=True), 'missing private decode')
    worker.exports.add(v.STREAM)
    for path, symbol, reason in ((v.DECODER, 'socketpair', 'missing Media Kit IPC'),
                                 (v.BASE+v.WORKER, 'vaSyncSurface2', 'private decoder incomplete')):
        imports = tree.images[path].imports
        entry = next(s for s in imports if s.partition('@')[0] == symbol)
        imports.remove(entry)
        reject('missing '+symbol, lambda: v.check_stream(tree, required=True), reason)
        imports.add(entry)


def exercise(components, candidate, upstream):
    payload, tree = v.inspect(components, candidate)
    # inspect() has already matched the pinned sources, license hashes,
    # FFmpeg decoder registry and ELF. Check the exact pre-probe file set.
    dav = ('videolan/dav1d=' + v.DAV_PIN) in v.regular(
        components/'media'/'inputs.txt').decode().splitlines()
    expected = {v.member(name) for name in v.NAMES.values()}
    expected.update(v.BASE + name for name in (*v.LICENSES, 'config.h',
                                              'config_components.h', 'NOTICE.txt', 'versions.txt'))
    if dav:
        expected.add(v.BASE + v.DAV_LICENSE)

    def verify_members(names):
        v.require(set(names) == expected, 'private VA payload members')

    verify_members(payload)
    missing = v.BASE + (v.DAV_LICENSE if dav else 'NOTICE.txt')
    reject('one omitted member', lambda: verify_members(set(payload) - {missing}), 'payload members')
    reject('one extra member', lambda: verify_members(set(payload) | {'extra'}), 'payload members')
    reject('same count, wrong name',
           lambda: verify_members((set(payload) - {missing}) | {'other'}), 'payload members')
    print('PRIVATE_VA_MANIFEST=PASS MEMBERS=%d DAV1D=%d' % (len(expected), dav))
    if candidate != v.REF17:
        payload.update(v.probes.collect(components, candidate, v))
        if v.STREAM in tree.images[v.BASE+v.WORKER].exports:
            exercise_copyback(components, tree)
        if v.mesa.enabled():
            payload.update(v.mesa.collect(components, candidate, payload, v))
    if direct_live.enabled():
        v.require(v.mesa.enabled(), 'Direct Live requires native Mesa')
        extra = direct_live.collect(components, candidate, v)
        v.require(not extra.keys() & payload.keys(), 'Direct Live collision')
        payload.update(extra)
        for missing in sorted(direct_live.ALL):
            malformed = {k: data for k, data in payload.items() if k != missing}
            reject('Direct missing '+missing, lambda: v.package_jam(malformed), 'incomplete')
    reject('candidate mismatch', lambda: v.inspect(components, '0'*40), 'CANDIDATE_SHA')
    for name in (v.UTIL, v.CODEC):
        # The same two major SONAMEs are requested by the system plugin.
        # With private files alone, its dependency must remain unresolved.
        reject('system plugin must not see '+name,
               lambda: tree.provider(v.DECODER, name, v.DECODER), 'unresolved')
    link = '/boot/system/'+v.BASE+'lib/'+v.UTIL
    tree.links[link] = '../'+v.CODEC
    reject('wrong SONAME alias', lambda: v.private_edges(tree), 'wrong SONAME')
    del tree.files[v.BASE+'lib/'+v.UTIL]
    del tree.links[link]
    reject('missing private alias', lambda: v.private_edges(tree), 'unresolved')
    with tempfile.TemporaryDirectory() as work:
        root = Path(work).resolve()
        src = root/'src/bin'
        src.mkdir(parents=True)
        shutil.copyfile(upstream/'src/bin/Jamfile', src/'Jamfile')
        (root/v.PACKAGE).parent.mkdir(parents=True)
        (root/v.PACKAGE).write_text(precursor(upstream))
        (root/'data/system/data').mkdir(parents=True)
        # Test Jam injection separately from network collection. The
        # production stage always requires all three full source archives.
        v.install(root, payload)
        text = (root/v.PACKAGE).read_text()
        v.require(text.replace(v.package_jam(payload), '') == precursor(upstream), 'package drift')
        libraries = v.PRIVATE + (v.mesa.LIBS if candidate != v.REF17 and v.mesa.enabled() else ())
        v.require(text.count('AddSymlinkToPackage data n150-va lib') == len(libraries),
                  'wrong private alias count')
        for lib in libraries:
            line = 'AddSymlinkToPackage data n150-va lib : ../'+lib+' : '+lib+' ;'
            v.require(text.splitlines().count(line) == 1, 'wrong alias for '+lib)
        for file, data in payload.items():
            dest = root/'data/system/data/n150-va-files'/Path(file).name
            v.require(v.regular(dest) == data, 'staged bytes '+file)
            if file in direct_live.ALL:
                mode = 0o755 if file in direct_live.app.FILES else 0o644
                v.require(dest.stat().st_mode & 0o777 == mode, 'Direct Live mode '+file)
        for name in (*v.probes.PROGRAMS, *libraries):
            if v.BASE+name in payload:
                dest = root/'data/system/data/n150-va-files'/name
                v.require(dest.stat().st_mode & 0o777 == 0o755, 'private check mode '+name)
        print('HOST_PACKAGE_EDIT=PASS VA_BINARIES=6 CHECKS=%d ALIASES=%d SOURCES=NOT_FETCHED JAM=NOT_RUN'
              % (sum(v.BASE+s in payload for s in v.probes.PROGRAMS), len(libraries)))
        reject('second staging', lambda: v.install(root, payload), 'staged BCS0 package')
        # Exercise the archive checker on the actual local project sources
        # even when the host only has an export of the original Git tree.
        local = root/'source'
        for part in ('media', 'integration', 'render', 'boot/media'):
            rel = 'experiments/run002/'+part
            shutil.copytree(v.REPO/rel, local/rel)
        (local/'tests').mkdir()
        shutil.copyfile(Path(__file__), local/'tests/test_private_va.py')
        sp.run(['git', 'init', '-q', local], check=True)
        sp.run(['git', '-C', local, 'add', '.'], check=True)
        sp.run(['git', '-C', local, '-c', 'user.name=local', '-c', 'user.email=test@invalid',
                'commit', '-qm', 'Temporary source archive check'], check=True)
        commit = sp.check_output(['git', '-C', local, 'rev-parse', 'HEAD'], text=True).strip()
        packed = v.archive(local, 'Haiku-GPU', commit, with_dav=dav)
        reject('archive revision', lambda: v.verify_archive(packed, 'Haiku-GPU', '0'*40), 'source commit')
        print('PROJECT_SOURCE_ARCHIVE_TEST=PASS')
        dso = payload[v.BASE+v.WORKER]
        reject('architecture', lambda: v.inspect_elf(dso[:18]+b'xx'+dso[20:], v.WORKER, root/'elf'),
               'machine')
        reject('dependency', lambda: v.inspect_elf(dso.replace(b'libva.so.2', b'libva.so.1'),
               v.WORKER, root/'elf'), 'DT_NEEDED')
        bad = root/'bad'
        bad.mkdir()
        shutil.copyfile(components/'BUILD.txt', bad/'BUILD.txt')
        shutil.copytree(components/'media', bad/'media')
        licenses = bad/'media'/v.DAV_LICENSE
        if licenses.exists():
            saved = licenses.read_bytes()
            licenses.unlink()
            reject('missing decoder license', lambda: v.inspect(bad, candidate), 'wrong upstream pins')
            licenses.write_bytes(b'changed')
            reject('decoder license', lambda: v.inspect(bad, candidate), 'license drift')
            licenses.write_bytes(saved)
        else:
            licenses.write_bytes(b'changed')
            reject('unmatched decoder license', lambda: v.inspect(bad, candidate), 'wrong upstream pins')
            licenses.unlink()
        config = bad/'media'/'config_components.h'
        original = config.read_bytes()
        old, new = (b'1', b'0') if licenses.exists() else (b'0', b'1')
        changed = original.replace(b'CONFIG_LIBDAV1D_DECODER '+old, b'CONFIG_LIBDAV1D_DECODER '+new)
        v.require(original != changed, 'missing dav1d registration flag')
        config.write_bytes(changed)
        reject('mismatched decoder registry', lambda: v.inspect(bad, candidate), 'private codec registry')
        config.write_bytes(original)
        worker = bad/'media'/v.WORKER
        worker.write_bytes(dso+b'X')
        reject('checksum', lambda: v.inspect(bad, candidate), 'checksum mismatch')
        worker.write_bytes(dso)
        (bad/'media/libva-COPYING').write_bytes(b'changed')
        reject('license', lambda: v.inspect(bad, candidate), 'license drift')
    print('PRIVATE_VA_HOST=PASS TARGET_EXECUTION=0 ISO=NOT_RUN')


if __name__ == '__main__':
    source = Path(sys.argv[1]).resolve()
    upstream = Path(sys.argv[3]).resolve()
    if source.is_file():
        with tempfile.TemporaryDirectory() as work:
            output = Path(work)/'components'
            data = v.regular(source)
            reject('zip digest', lambda: extract(data, '0'*64, output), 'ZIP SHA-256')
            extract(data, sys.argv[4], output, with_checks=sys.argv[2] != v.REF17,
                    with_mesa=sys.argv[2] != v.REF17 and v.mesa.enabled(),
                    with_direct=direct_live.enabled())
            print('COMPONENT_ZIP_SHA256='+v.sha(data))
            exercise(output, sys.argv[2], upstream)
    else:
        exercise(source, sys.argv[2], upstream)
