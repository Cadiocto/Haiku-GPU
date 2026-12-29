#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Read-only loader rehearsal, with an explicit negative control on the failed #133."""
from pathlib import Path
import argparse
import json
import mmap
import re
import shutil
import sys
import tempfile
import zipfile
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[2]/'experiments/run002/boot/media'))
import private_va as va
import direct_live as dl
import download
from test_private_va import precursor, reject

REF134 = 'da7ce5e3e5e289b8cf39761037d845e96b24cd32c0b133be49bdbce1cf318685'
REF132 = '861896170ad614e00903f1c1509cda55dbb58b929801ea22cae757b18e8d7cd5'
ZIP133 = '761a4f47e6cdeb8731b792379f00272d6ec966a8ba89a57c244b133e30770e48'
SHA133 = '1e28e9525d37d0c0ed6231e871a2c7baeccd8743'


def replay_selection():
    pipeline = '.github/workflows/n150-offline-pipeline.yml'
    record = dict(path=pipeline, head_sha=SHA133, event='push', head_branch=download.BRANCH,
                  head_repository={'full_name': download.REPOSITORY}, status='completed',
                  conclusion='success', run_number=1)
    records = [dict(record, run_number=2), record]
    for props in (dict(path=download.WORKFLOW), dict(head_branch='other'), dict(head_sha='0'*40),
                  dict(event='workflow_dispatch'), dict(conclusion='failure'),
                  dict(head_repository={'full_name': 'another/repo'}), dict(status='in_progress')):
        records.append(dict(record, run_number=3, **props))
    with patch.object(download, 'request', return_value=json.dumps({'workflow_runs': records})) as req:
        va.require(download.finished_run(SHA133, True)['run_number'] == 2, 'pipeline selection')
        va.require('n150-offline-pipeline.yml/runs?' in req.call_args.args[0], 'wrong query')
        va.require(download.finished_run(SHA133, False)['path'] == download.WORKFLOW, 'standalone')
        reject('wrong revision', lambda: download.finished_run('1'*40, True), 'no successful')
    print('HOST_RUN_SELECTION=PASS')


def load_reference(iso, tmp, reference):
    owners, tree = {}, va.closure.Tree()
    with iso.open('rb') as f, mmap.mmap(f.fileno(), 0, access=mmap.ACCESS_READ) as raw:
        va.require(va.sha(raw) == {132: REF132, 134: REF134}[reference], 'wrong reference ISO')
        bfs = va.BFS(raw)
        active, _ = va.closure.inspect_bfs(bfs)
        for key, ino in active.items():
            package = va.Package(bfs.stream(ino))
            pkg = re.search(rb'(?m)^name\s+(\S+)', package.file('.PackageInfo')).group(1).decode()
            tree.add(key, package, tmp)
            for name, meta in package.entries.items():
                if meta.get(1, 0) != 1:
                    owners[name] = pkg
            package.chunk.cache_clear()
    va.require(not tree.closure()[1] and not dl.ALL.intersection(owners), 'bad reference providers')
    return tree, owners


def verify_staging(root, os, payload, extra):
    original = va.package_jam(payload)
    va.require('n150-direct' not in original and dl.app.WORKER not in payload, 'legacy layout')
    payload.update(extra)
    for name in sorted(dl.ALL):
        reject('missing '+name, lambda: va.package_jam({k:v for k,v in payload.items() if k != name}),
               'incomplete')
    reject('unknown', lambda: va.package_jam({**payload, dl.BASE+'new': b'x'}), 'unexpected')
    reject('basename', lambda: va.package_jam({**payload, va.BASE+'libmedia.so': b'x'}), 'duplicate')
    pkg = root/va.PACKAGE
    pkg.parent.mkdir(parents=True)
    pkg.write_text(precursor(os))
    (root/'src/bin').mkdir(parents=True)
    shutil.copyfile(os/'src/bin/Jamfile', root/'src/bin/Jamfile')
    (root/'data/system/data').mkdir(parents=True)
    va.install(root, payload)
    text = pkg.read_text()
    for name in sorted(dl.ALL):
        leaf = Path(name).name
        file = root/'data/system/data/n150-va-files'/leaf
        va.require(va.regular(file) == payload[name], 'staging mismatch '+name)
        va.require(file.stat().st_mode & 0o777 == (0o755 if name in dl.app.FILES else 0o644),
                   'file mode '+name)
        tag = '<tl18-direct-files>'+leaf
        if name != dl.app.WORKER:
            dest = 'AddFilesToPackage '+str(Path(name).parent).replace('/', ' ')+' : '
            va.require(sum(l.startswith(dest) and tag in l.split() for l in text.splitlines()) == 1,
                       'wrong Jam destination '+name)
        else:
            va.require(text.count(leaf) == 1 and 'AddFilesToPackage data n150-va : ' in text,
                       'worker assignment')
    print('HOST_DIRECT_LIVE_STAGE=PASS FILES=6 JAM=NOT_RUN')


def exercise(args, temp):
    replay_selection()
    raw = args.artifact.read_bytes()
    target = temp/'components'
    if args.revision == SHA133:
        va.require(args.sha256 == ZIP133, 'expected original #133 ZIP')
        reject('incomplete #133 ZIP', lambda: download.extract(raw, ZIP133, temp/'bad', True, True, True),
               'missing or ambiguous native-direct/')
        # Historical ELFs are used only for the path simulation below. No deployment.
        download.extract(raw, ZIP133, target, True, True)
        with zipfile.ZipFile(args.artifact) as archive:
            for leaf in dl.HEADERS:
                (target/'media'/leaf).write_bytes(archive.read('native-components/media/'+leaf))
            folder = target/'native-direct'
            folder.mkdir()
            for leaf in dl.FILES:
                if leaf not in (dl.FILES[0], dl.app.HPKG):
                    (folder/leaf).write_bytes(archive.read('native-direct/'+leaf))
        contents = dl.app.payload(folder, target/'media')
        extra = dl.members(contents, (folder/'direct-source.tar.gz').read_bytes())
        print('HISTORICAL_133=UNPACKAGED PACKAGE_ACCEPTED=0')
    else:
        download.extract(raw, args.sha256, target, True, True, True)
        extra = dl.collect(target, args.revision, va)
        reject('candidate', lambda: dl.collect(target, '0'*40, va), 'provenance')
        worker = target/'native-direct'/dl.app.FILES[dl.app.WORKER]
        body = worker.read_bytes()
        worker.write_bytes(body+b'X')
        reject('worker', lambda: dl.collect(target, args.revision, va), 'digest')
        worker.write_bytes(body)
    payload, _ = va.inspect(target, args.revision)
    for lib in va.mesa.LIBS:
        payload[va.BASE+lib] = (target/'native-mesa/lib'/lib).read_bytes()
    verify_staging(temp/'stage', args.os, payload, extra)
    tmp = temp/'guest.elf'
    tree, owners = load_reference(args.iso, tmp, args.reference)
    stock = tree.images[va.PLAYER]
    for name, data in payload.items():
        binary = data.startswith(b'\x7fELF')
        tree.files[name] = 0o755 if binary else 0o644
        owners.setdefault(name, 'haiku')
        if binary:
            tree.images[name] = va.closure.read_image(data, name, tmp)
    va.require(tree.images[va.PLAYER] is stock, 'stock application replaced')
    va.check_routes(tree, owners)
    dl.routes(tree, owners, va)
    owners[dl.app.KIT] = 'other'
    reject('kit owner', lambda: dl.routes(tree, owners, va), 'wrong Direct owner')
    owners[dl.app.KIT] = 'haiku'
    tree.config['test'] = b'run /boot/system/data/n150-direct/N150Player'
    reject('unexpected startup', lambda: dl.routes(tree, owners, va), 'startup')
    del tree.config['test']
    del tree.files[dl.app.KIT]
    del tree.images[dl.app.KIT]
    reject('private kit', lambda: dl.routes(tree, owners, va), 'wrong')
    print(f'HOST_LOADER_MODEL=PASS REFERENCE={args.reference} MIXED_IN_MEMORY_ONLY=1 BOOT=NOT_RUN GPU=NOT_RUN')


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    for name in ('os', 'iso', 'artifact'):
        cli.add_argument(name, type=Path)
    cli.add_argument('--reference', type=int, choices=(132, 134), default=132)
    cli.add_argument('--revision', default=SHA133)
    cli.add_argument('--sha256', default=ZIP133)
    with tempfile.TemporaryDirectory() as work:
        exercise(cli.parse_args(), Path(work).resolve())
