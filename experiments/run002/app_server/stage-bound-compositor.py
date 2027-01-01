#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Bound windows and optional RAM-only panel client. No activation endpoint."""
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


def stage(tree, manifest, ram_panel=False):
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
        extra = drawing/'RamPanelAbi.h'
        if ram_panel:
            require(not (tree/extra).exists() and (tree/extra).resolve() == tree/extra
                    and tree/extra != manifest, 'existing RAM panel header')
            panel = here/'desktop-card.patch'
            selected = {drawing/'interface/local'/('AccelerantHWInterface.'+ext)
                        for ext in ('h', 'cpp')}
            pins = base['pins'](panel, selected)
            for rel in selected:
                require(blob(scratch/rel) == pins[rel][0], 'RAM panel input drift '+str(rel))
            subprocess.run(['git', 'apply', '--unidiff-zero', '--whitespace=error-all', panel],
                           cwd=scratch, check=True)
            for rel in selected:
                require(blob(scratch/rel) == pins[rel][1], 'RAM panel output drift '+str(rel))
                entries[rel] = digest(scratch/rel)
            (scratch/extra).write_bytes((here.parent/'owner'/extra.name).read_bytes())
            entries[extra] = digest(scratch/extra)
        previous = manifest.read_bytes()
        created = False
        try:
            if ram_panel:
                with (tree/extra).open('xb') as output:
                    created = True
                    output.write((scratch/extra).read_bytes())
            for rel in targets:
                (tree/rel).write_bytes((scratch/rel).read_bytes())
            manifest.write_text(''.join(f'{entries[p]}  {p}\n' for p in sorted(entries)))
            subprocess.run(['sha256sum', '--quiet', '-c', manifest], cwd=tree, check=True)
        except BaseException:
            if created:
                (tree/extra).unlink()
            for rel, data in originals.items():
                (tree/rel).write_bytes(data)
            manifest.write_bytes(previous)
            raise
    print(f'TL18_BOUND_COMPOSITOR=STAGED files={len(entries)} early_probe=0 '
          f'activation_endpoint=NONE GPU=NOT_RUN ram_panel={int(ram_panel)}')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(allow_abbrev=False)
    parser.add_argument('tree', type=Path)
    parser.add_argument('manifest', type=Path)
    parser.add_argument('--stage-bound-windows', action='store_true', required=True)
    parser.add_argument('--ram-panel', action='store_true')
    args = parser.parse_args()
    require(args.tree.is_dir() and args.manifest.is_file() and not args.manifest.is_symlink(),
            'need disposable source and manifest')
    stage(args.tree.resolve(), args.manifest.resolve(), args.ram_panel)
