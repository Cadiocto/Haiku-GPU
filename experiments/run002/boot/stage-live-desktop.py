#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Copy only app_server from a disposable component stage into the Live tree."""
from pathlib import Path
import hashlib
import shutil
import subprocess
import sys
import tempfile

root = Path(__file__).resolve().parents[3]
integration = root / 'experiments/run002/integration'
inputs = root / 'tests/run002-m2-desktop/pinned.git'
app = Path('src/servers/app')


def require(ok, why):
    if not ok:
        raise SystemExit(why)


def stage(os, out):
    with tempfile.TemporaryDirectory() as work:
        scratch = Path(work)
        tree = scratch / 'source'
        original = set()
        for line in inputs.read_text().splitlines():
            blob, name = line.split(' ', 1)
            target = tree / name
            target.parent.mkdir(parents=True, exist_ok=True)
            if name == 'src/add-ons/kernel/generic/Jamfile':
                # Already patched for the sole boot owner. The disposable
                # component Jamfile never returns to the Live tree.
                target.write_bytes(b'')
                continue
            require(app in Path(name).parents, 'unexpected input '+name)
            require(subprocess.check_output(['git', 'hash-object', os/name],
                    text=True).strip() == blob, 'upstream drift '+name)
            shutil.copyfile(os/name, target)
            original.add(Path(name))
        subprocess.run([sys.executable, '-B', integration/'stage.py', tree, scratch],
                       check=True)
        manifest = {}
        for line in (scratch/'STAGED.sha256').read_text().splitlines():
            digest, name = line.split('  ', 1)
            rel = Path(name)
            if app not in rel.parents:
                continue
            require('..' not in rel.parts and not rel.is_absolute() and rel not in manifest,
                    'bad output '+name)
            require(rel in original or not (os/rel).exists(), 'collision '+name)
            require(hashlib.sha256((tree/rel).read_bytes()).hexdigest() == digest, name)
            manifest[rel] = digest
        require(original <= manifest.keys() and len(manifest) == len(original)+9,
                'incomplete desktop manifest')
        require(not (os/'src/add-ons/kernel/generic/n150_components').exists(), 'second owner')
        with out.open('x') as listing:
            for rel, digest in manifest.items():
                shutil.copyfile(tree/rel, os/rel)
                listing.write(f'{digest}  {rel}\n')
        subprocess.run(['sha256sum', '--quiet', '-c', out], cwd=os, check=True)
        print('TL17_DESKTOP_STAGED', len(manifest), 'render service absent, CPU fallback')


if __name__ == '__main__':
    stage(Path(sys.argv[1]).resolve(), Path(sys.argv[2]).resolve())
