#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Dormant app_server policy. Does not publish RAM or register an activation endpoint."""
from pathlib import Path
import argparse
import runpy
import subprocess
import tempfile

here = Path(__file__).resolve().parent
base = runpy.run_path(str(here/'stage-verified-compositor.py'))
app, drawing = base['app'], base['drawing']
require, blob, digest = base['require'], base['blob'], base['digest']
header = app/'Desktop.h'
targets = {header, drawing/'N150FrameClient.h', drawing/'BitmapDrawingEngine.cpp',
           app/'Desktop.cpp', app/'DesktopSettings.cpp', drawing/'HWInterface.h', drawing/'HWInterface.cpp',
           *(drawing/'interface/local'/('AccelerantHWInterface.'+ext) for ext in ('h', 'cpp'))}


def stage(tree, manifest):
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
    require(len(entries) == 32 and header not in entries and targets-{header} <= entries.keys()
            and app/'WindowBuffer.cpp' in entries, 'need late rotation and window stage')
    config = tree/app/'ServerConfig.h'
    require(config.resolve() == config and config.is_file()
            and blob(config) == '7a57dfdc5d164703dcca56700dd4c4e2dc8d2a68', 'configuration drift')
    for rel in (drawing/'N150FrameClient.h', drawing/'N150FrameClient.cpp',
                drawing/'N150TiledRenderer.cpp', drawing/'RenderFrameAbi.h'):
        src = here.parent/'render'/rel.name if rel.name == 'RenderFrameAbi.h' else here/rel.name
        prefix = b'#define N150_DESKTOP_QUALIFY 1\n' if rel.name == 'N150FrameClient.h' else b''
        require(rel in entries and (tree/rel).read_bytes() == prefix + src.read_bytes(),
                'incompatible desktop profile '+str(rel))
    patch = here/'desktop-bound.patch'
    blobs = base['pins'](patch, targets)
    originals = {}
    with tempfile.TemporaryDirectory() as work:
        scratch = Path(work)
        for rel in targets:
            path = tree/rel
            require(path.resolve() == path and path.is_file() and path != manifest
                    and blob(path) == blobs[rel][0], 'bound compositor input drift '+str(rel))
            originals[rel] = path.read_bytes()
            (scratch/rel).parent.mkdir(parents=True, exist_ok=True)
            (scratch/rel).write_bytes(originals[rel])
        subprocess.run(['git', 'apply', '--unidiff-zero', '--whitespace=error-all', patch],
                       cwd=scratch, check=True)
        for rel in targets:
            require(blob(scratch/rel) == blobs[rel][1], 'bound compositor output drift '+str(rel))
            entries[rel] = digest(scratch/rel)
        previous = manifest.read_bytes()
        try:
            for rel in targets:
                (tree/rel).write_bytes((scratch/rel).read_bytes())
            manifest.write_text(''.join(f'{entries[p]}  {p}\n' for p in sorted(entries)))
            subprocess.run(['sha256sum', '--quiet', '-c', manifest], cwd=tree, check=True)
        except BaseException:
            for rel, data in originals.items():
                (tree/rel).write_bytes(data)
            manifest.write_bytes(previous)
            raise
    print('TL18_BOUND_COMPOSITOR=STAGED files=33 early_probe=0 activation_endpoint=NONE GPU=NOT_RUN')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(allow_abbrev=False)
    parser.add_argument('tree', type=Path)
    parser.add_argument('manifest', type=Path)
    parser.add_argument('--stage-bound-windows', action='store_true', required=True)
    args = parser.parse_args()
    require(args.tree.is_dir() and args.manifest.is_file() and not args.manifest.is_symlink(),
            'need disposable source and manifest')
    stage(args.tree.resolve(), args.manifest.resolve())
