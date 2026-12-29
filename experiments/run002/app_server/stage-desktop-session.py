#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Opt-in post-stage for boot/stage-live-desktop.py. No driver is staged here."""
import hashlib
from pathlib import Path
import subprocess
import sys


def require(ok, message):
    if not ok:
        raise SystemExit(message)


def stage(os, manifest):
    here = Path(__file__).resolve().parent
    app = Path('src/servers/app')
    draw = app/'drawing'
    files = set()
    for line in manifest.read_text().splitlines():
        sha, name = line.split('  ', 1)
        rel = Path(name)
        require(app in rel.parents and '..' not in rel.parts and not rel.is_absolute()
                and rel not in files and (os/rel).resolve() == os/rel, 'manifest path '+name)
        require(hashlib.sha256((os/rel).read_bytes()).hexdigest() == sha, 'desktop drift '+name)
        files.add(rel)
    require(len(files) == 20, 'expected clean TL17 stage')
    extra = [here/'N150FrameClient.h', here/'N150FrameClient.cpp',
             here.parent/'render/RenderFrameAbi.h']
    for src in extra:
        require(src.is_file() and not (os/draw/src.name).exists()
                and not (os/draw/src.name).is_symlink(), 'input/collision '+src.name)
    for patch, count in ((here/'desktop-session.patch', 5), (here/'desktop-view.patch', 3),
                         (here/'desktop-compose.patch', 5), (here/'desktop-pacing.patch', 4),
                         (here/'desktop-fragments.patch', 3), (here/'desktop-visible.patch', 6),
                         (here/'desktop-move.patch', 4)):
        paths = {}
        for chunk in patch.read_text().split('diff --git ')[1:]:
            lines = chunk.splitlines()
            rel = Path(lines[3].removeprefix('+++ b/'))
            paths[rel] = lines[1].split()[1].split('..')
        require(len(paths) == count and paths.keys() <= files, 'unexpected patch paths')

        def check(index):
            for rel, hashes in paths.items():
                digest = subprocess.check_output(['git', 'hash-object', os/rel], text=True)
                require(digest.strip() == hashes[index], 'patch input/output drift '+str(rel))
        check(0)
        subprocess.run(['git', 'apply', '--unidiff-zero', '--whitespace=error-all', patch],
                       cwd=os, check=True)
        check(1)
    for src in extra:
        (os/draw/src.name).write_bytes(src.read_bytes())
        files.add(draw/src.name)
    listing = []
    for rel in sorted(files):
        listing.append(hashlib.sha256((os/rel).read_bytes()).hexdigest()+'  '+str(rel)+'\n')
    manifest.write_text(''.join(listing))
    subprocess.run(['sha256sum', '--quiet', '-c', manifest], cwd=os, check=True)
    print('TL18_DESKTOP_STAGED', len(files), 'frame ABI opt-in, GPU=NOT_RUN')


if __name__ == '__main__':
    stage(Path(sys.argv[1]).resolve(), Path(sys.argv[2]).resolve())
