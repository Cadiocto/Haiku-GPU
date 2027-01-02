#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Complete the RAM profile in a disposable Live checkout, without booting."""
from hashlib import sha256
from pathlib import Path
import argparse
import runpy
import subprocess as sp
import sys

BASE = Path(__file__).resolve().parents[1]


def require(ok, message):
    if not ok:
        raise ValueError(message)


def read_manifest(path, root):
    entries = {}
    require(path.is_file() and not path.is_symlink(), 'missing manifest')
    for line in path.read_text().splitlines():
        digest, name = line.split('  ', 1)
        rel = Path(name)
        source = root/rel
        require(not rel.is_absolute() and '..' not in rel.parts and name == str(rel)
                and name not in entries and source.resolve() == source and source.is_file()
                and sha256(source.read_bytes()).hexdigest() == digest, 'input drift '+name)
        entries[name] = digest
    require(entries, 'empty manifest')
    return entries


def stage(root, desktop, service, panel):
    # The package stager must already have selected BOTH RAM scripts. Check
    # their exact bytes again before switching the app_server or panel.
    pair_stage = runpy.run_path(str(BASE/'app_server/stage-ram-suite.py'))['stage']
    import tempfile
    with tempfile.TemporaryDirectory() as work:
        pair = Path(work)/'pair'
        pair_stage(pair)
        capture = (pair/'live-capture-bcs0.sh').read_bytes().rstrip()+b'\n'
        boot = (root/'data/config/boot/UserBootscript').read_bytes()
        marker = b'# CP37D_BCS0_CAPTURE_BEGIN'
        prefix, sep, tail = boot.partition(marker)
        minimum = runpy.run_path(str(BASE/'boot/minimum_live.py'))
        require(boot.count(marker) == 1 and sep+tail == capture
                and sha256(prefix).hexdigest() == minimum['INPUTS'][minimum['BOOTSCRIPT']],
                'mixed RAM boot script')
        launcher = root/'data/system/data/n150-test-files/N150-Run.sh'
        require(launcher.is_file() and not launcher.is_symlink()
                and launcher.read_bytes() == (pair/'N150-Run.sh').read_bytes(), 'mixed RAM launcher')
    require(not panel.exists() and not panel.is_symlink(), 'panel manifest collision')
    read_manifest(desktop, root)
    before = read_manifest(service, root)
    panel_root = 'src/add-ons/kernel/drivers/graphics/intel_extreme_n150_candidate/'
    require({panel_root+'device.cpp', panel_root+'NativeDisplayOwner.h'} <= before.keys(),
            'missing staged panel service inputs')
    sp.run([sys.executable,'-B',BASE/'app_server/stage-bound-compositor.py',root,desktop,
            '--stage-bound-windows','--ram-panel'],check=True)
    sp.run([sys.executable,'-B',BASE/'owner/stage-ram-publisher.py',root,panel,
            '--stage-ram-publisher'],check=True)
    sp.run([sys.executable,'-B',BASE/'app_server/stage-ram-control.py',root,desktop,
            '--stage-ram-control'],check=True)
    changed = read_manifest(panel, root)
    # Every unchanged service input must still match. Only the exact panel
    # stage may replace an existing hash in this manifest.
    final = before | changed
    for name,digest in final.items():
        require(sha256((root/name).read_bytes()).hexdigest() == digest, 'service changed '+name)
    service.write_text(''.join(f'{digest}  {name}\n' for name,digest in sorted(final.items())))
    require(len(read_manifest(desktop,root)) == 36 and len(changed) == 5, 'incomplete RAM sources')
    require(len(read_manifest(service,root)) == len(final), 'incomplete service manifest')
    print('RAM_LIVE_SOURCE_STAGE=PASS DESKTOP=36 PANEL=5 AUTOSTART=0 GPU=NOT_RUN')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(allow_abbrev=False)
    parser.add_argument('tree',type=Path)
    parser.add_argument('desktop',type=Path)
    parser.add_argument('service',type=Path)
    parser.add_argument('panel',type=Path)
    args = parser.parse_args()
    stage(*(p.absolute() for p in (args.tree,args.desktop,args.service,args.panel)))
