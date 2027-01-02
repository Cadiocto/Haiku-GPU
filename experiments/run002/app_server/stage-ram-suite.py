#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Produce the matching RAM-panel boot hook and manually launched suite."""
import argparse
import hashlib
import os
from pathlib import Path
import re
import subprocess as sp
import tempfile


HERE = Path(__file__).resolve().parent
SOURCES = {'live-capture-bcs0.sh': HERE.parent/'kernel'/'live-capture-bcs0.sh',
           'N150-Run.sh': HERE/'N150-Run.sh'}


def require(ok, message):
    if not ok:
        raise ValueError(message)


def blob(path):
    return sp.check_output(['git', 'hash-object', path], text=True).strip()


def stage(destination, *, report=True):
    root = Path(destination).absolute()
    require(root.resolve() == root and root.parent.is_dir() and
            (not root.exists() or root.is_dir() and not any(root.iterdir())),
            'need a new or empty directory without symlinks')
    patch = HERE/'ram-suite.patch'
    chunks = patch.read_text().split('diff --git ')
    require(len(chunks) == 3 and not chunks[0], 'need exactly two patches')
    with tempfile.TemporaryDirectory(dir=root.parent) as tmp:
        scratch = Path(tmp)
        outputs = {}
        for chunk in chunks[1:]:
            title, index, minus, plus = chunk.splitlines()[:4]
            name = plus.removeprefix('+++ b/')
            match = re.fullmatch(r'index ([0-9a-f]{40})\.\.([0-9a-f]{40}) 100644', index)
            require(name in SOURCES and name not in outputs and match and
                    title == f'a/{name} b/{name}' and minus == f'--- a/{name}' and
                    plus == f'+++ b/{name}', 'invalid RAM suite path or pin')
            source = SOURCES[name]
            require(not source.is_symlink() and source.is_file(), 'missing source '+name)
            local = scratch/name
            local.write_bytes(source.read_bytes())
            require(blob(local) == match[1], 'source drift '+name)
            outputs[name] = match[2]
        sp.run(['git', 'apply', '--unidiff-zero', '--whitespace=error-all', patch],
               cwd=scratch, check=True, env=dict(os.environ, GIT_CEILING_DIRECTORIES=str(root.parent)))
        require({p.name for p in scratch.iterdir()} == set(SOURCES), 'unexpected suite file')
        for name, pin in outputs.items():
            local = scratch/name
            require(blob(local) == pin, 'output drift '+name)
            sp.run(['bash' if name == 'N150-Run.sh' else 'sh', '-n', local], check=True)
            local.chmod(0o644)
        scratch.chmod(0o755)
        os.replace(scratch, root)
    if report:
        for name in sorted(SOURCES):
            print(hashlib.sha256((root/name).read_bytes()).hexdigest(), name, sep='  ')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(allow_abbrev=False)
    parser.add_argument('destination', type=Path)
    try:
        stage(parser.parse_args().destination)
    except ValueError as exc:
        parser.error(str(exc))
