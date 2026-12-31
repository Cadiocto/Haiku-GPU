#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Explicit TL18-only stage. No boot, device access or change to a user's settings."""
from pathlib import Path
import argparse
import hashlib
import subprocess
import tempfile

here = Path(__file__).resolve().parent
app = Path('src/servers/app')
drawing = app/'drawing'
outside = {app/name for name in ('Desktop.cpp', 'DesktopSettings.cpp', 'DesktopSettingsPrivate.h')}
changed = outside | {app/'Compositor.cpp', app/'Compositor.h', drawing/'HWInterface.h',
                     drawing/'interface/local/AccelerantHWInterface.h',
                     drawing/'interface/local/AccelerantHWInterface.cpp'}


def require(ok, message):
    if not ok:
        raise SystemExit(message)


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def blob(path):
    return subprocess.check_output(['git', 'hash-object', path], text=True).strip()


def pins(patch, expected):
    blobs = {}
    for chunk in patch.read_text().split('diff --git ')[1:]:
        lines = chunk.splitlines()
        rel = Path(lines[3].removeprefix('+++ b/'))
        require(rel in expected and rel not in blobs and lines[2] == '--- a/'+str(rel),
                'bad patch path')
        blobs[rel] = lines[1].split()[1].split('..')
    require(blobs.keys() == expected, 'incomplete compositor patch')
    return blobs


def stage(tree, manifest, late=False):
    config = tree/app/'ServerConfig.h'
    require(config.resolve() == config and config.is_file()
            and blob(config) == '7a57dfdc5d164703dcca56700dd4c4e2dc8d2a68',
            'changed stock compositor defaults')
    entries = {}
    for line in manifest.read_text().splitlines():
        sha, name = line.split('  ', 1)
        rel = Path(name)
        path = tree/rel
        require(app in rel.parents and not rel.is_absolute() and '..' not in rel.parts
                and str(rel) == name and rel not in entries and path.resolve() == path
                and path.is_file() and path != manifest and digest(path) == sha,
                'bad desktop input '+name)
        entries[rel] = sha
    require(len(entries) == 27 and changed - outside <= entries.keys()
            and outside.isdisjoint(entries) and app/'Jamfile' in entries,
            'need unmodified TL18 desktop-run stage')
    for rel in (app/'N150DesktopRun.cpp', app/'N150DesktopRun.h', drawing/'N150Qualification.h',
                drawing/'N150FrameClient.cpp', drawing/'N150FrameClient.h', drawing/'RenderFrameAbi.h'):
        src = here.parent/'render'/rel.name if rel.name == 'RenderFrameAbi.h' else here/rel.name
        prefix = b'#define N150_DESKTOP_QUALIFY 1\n' if rel.name == 'N150FrameClient.h' else b''
        require(rel in entries and (tree/rel).read_bytes() == prefix + src.read_bytes(),
                'incompatible desktop profile '+str(rel))
    patch = here/'desktop-verified.patch'
    blobs = pins(patch, changed)
    # Perform every patch and blob check off to the side before updating
    # the disposable checkout or its manifest.
    originals = {}
    with tempfile.TemporaryDirectory() as work:
        scratch = Path(work)
        for rel in changed:
            path = tree/rel
            require(path.resolve() == path and path.is_file() and path != manifest
                    and blob(path) == blobs[rel][0], 'compositor input drift '+str(rel))
            originals[rel] = path.read_bytes()
            (scratch/rel).parent.mkdir(parents=True, exist_ok=True)
            (scratch/rel).write_bytes(originals[rel])
        subprocess.run(['git', 'apply', '--unidiff-zero', '--whitespace=error-all', patch],
                       cwd=scratch, check=True)
        for rel in changed:
            require(blob(scratch/rel) == blobs[rel][1], 'compositor output drift '+str(rel))
        if late:
            turn = here/'desktop-late-rotation.patch'
            targets = {drawing/'interface/local'/('AccelerantHWInterface.'+ext)
                       for ext in ('h', 'cpp')}
            delta = pins(turn, targets)
            for rel in targets:
                require(delta[rel][0] == blobs[rel][1], 'rotation input drift '+str(rel))
            subprocess.run(['git', 'apply', '--unidiff-zero', '--whitespace=error-all', turn],
                           cwd=scratch, check=True)
            blobs.update(delta)
            windows = {app/'WindowBuffer.cpp', app/'WindowBuffer.h'}
            targets |= windows | {app/'Compositor.h', app/'Compositor.cpp', drawing/'HWInterface.h'}
            window = here/'desktop-window.patch'
            delta = pins(window, targets)
            for rel in windows:
                path = tree/rel
                require(rel not in entries and path.resolve() == path and path.is_file()
                        and path != manifest, 'missing window input '+str(rel))
                originals[rel] = path.read_bytes()
                (scratch/rel).write_bytes(originals[rel])
            for rel in targets:
                require(blob(scratch/rel) == delta[rel][0], 'window input drift '+str(rel))
            subprocess.run(['git', 'apply', '--unidiff-zero', '--whitespace=error-all', window],
                           cwd=scratch, check=True)
            blobs.update(delta)
            # Keep the existing late rotation admission behavior, but a
            # failed RAM allocation must not destroy the old back buffer.
            transaction = here/'desktop-rotation-transaction.patch'
            rotation_targets = {drawing/'interface/local'/('AccelerantHWInterface.'+ext)
                                for ext in ('h', 'cpp')}
            delta = pins(transaction, rotation_targets)
            for rel in rotation_targets:
                require(blob(scratch/rel) == delta[rel][0], 'rotation allocation input drift '+str(rel))
            subprocess.run(['git', 'apply', '--unidiff-zero', '--whitespace=error-all', transaction],
                           cwd=scratch, check=True)
            blobs.update(delta)
        for rel in originals:
            require(blob(scratch/rel) == blobs[rel][1], 'final output drift '+str(rel))
            entries[rel] = digest(scratch/rel)
        previous = manifest.read_bytes()
        try:
            for rel in originals:
                (tree/rel).write_bytes((scratch/rel).read_bytes())
            manifest.write_text(''.join(f'{entries[p]}  {p}\n' for p in sorted(entries)))
            subprocess.run(['sha256sum', '--quiet', '-c', manifest], cwd=tree, check=True)
        except BaseException:
            for rel, data in originals.items():
                (tree/rel).write_bytes(data)
            manifest.write_bytes(previous)
            raise
    if late:
        print('TL18_LATE_ROTATION=STAGED ROTATION_CHANGED=0 PROBE=NOT_RUN')
    print(f'TL18_VERIFIED_COMPOSITOR=STAGED files={len(entries)} SETTINGS_WRITTEN=0 GPU=NOT_RUN')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(allow_abbrev=False)
    parser.add_argument('tree', type=Path)
    parser.add_argument('manifest', type=Path)
    parser.add_argument('--enable-verified-compositor', action='store_true', required=True)
    parser.add_argument('--allow-late-rotation', action='store_true')
    args = parser.parse_args()
    require(args.tree.is_dir() and args.manifest.is_file() and not args.manifest.is_symlink(),
            'need disposable source and manifest')
    stage(args.tree.resolve(), args.manifest.resolve(), args.allow_late_rotation)
