#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Build the RAM-profile test data without touching the live system."""
from pathlib import Path
import argparse
import hashlib
import runpy
import tempfile

import private_va as va
import suite_live as suite


def stage(folder, pair, source):
    require = va.require
    require(folder.resolve() == folder and pair.resolve() == pair and
            folder.parent.is_dir() and not folder.exists(), 'need a fresh destination')
    pair_stage = runpy.run_path(str(suite.APP/'stage-ram-suite.py'))
    with tempfile.TemporaryDirectory() as tmp:
        expected = Path(tmp)/'pair'
        pair_stage['stage'](expected)
        require({f.name for f in pair.iterdir()} == set(pair_stage['SOURCES']), 'unexpected pair')
        for name in pair_stage['SOURCES']:
            require(va.regular(pair/name) == va.regular(expected/name), 'mismatched pair '+name)
        files = suite.files_for_launcher(source, va, expected/'N150-Run.sh')
    require(len(files) == 18, 'missing suite data')
    folder.mkdir()
    for name in sorted(files):
        data = files[name]
        with (folder/name).open('xb') as f:
            f.write(data)
        (folder/name).chmod(0o644)
        require(va.regular(folder/name) == data, 'output drift '+name)
        print(hashlib.sha256(data).hexdigest(), name, sep='  ')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(allow_abbrev=False)
    parser.add_argument('destination', type=Path)
    parser.add_argument('pair', type=Path)
    parser.add_argument('build')
    args = parser.parse_args()
    stage(args.destination.absolute(), args.pair.absolute(), args.build)
