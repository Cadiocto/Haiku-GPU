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


def stage(tree, manifest):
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
    blobs = {}
    for chunk in patch.read_text().split('diff --git ')[1:]:
        lines = chunk.splitlines()
        rel = Path(lines[3].removeprefix('+++ b/'))
        require(rel in changed and rel not in blobs and lines[2] == '--- a/'+str(rel),
                'bad patch path')
        blobs[rel] = lines[1].split()[1].split('..')
    require(blobs.keys() == changed, 'incomplete compositor patch')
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
            entries[rel] = digest(scratch/rel)
        previous = manifest.read_bytes()
        try:
            for rel in changed:
                (tree/rel).write_bytes((scratch/rel).read_bytes())
            manifest.write_text(''.join(f'{entries[p]}  {p}\n' for p in sorted(entries)))
            subprocess.run(['sha256sum', '--quiet', '-c', manifest], cwd=tree, check=True)
        except BaseException:
            for rel, data in originals.items():
                (tree/rel).write_bytes(data)
            manifest.write_bytes(previous)
            raise
    print('TL18_VERIFIED_COMPOSITOR=STAGED files=30 SETTINGS_WRITTEN=0 GPU=NOT_RUN')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(allow_abbrev=False)
    parser.add_argument('tree', type=Path)
    parser.add_argument('manifest', type=Path)
    parser.add_argument('--enable-verified-compositor', action='store_true', required=True)
    args = parser.parse_args()
    require(args.tree.is_dir() and args.manifest.is_file() and not args.manifest.is_symlink(),
            'need disposable source and manifest')
    stage(args.tree.resolve(), args.manifest.resolve())
