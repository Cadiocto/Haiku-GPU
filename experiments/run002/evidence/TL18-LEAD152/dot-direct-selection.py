#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Verify historical native component ZIPs through the actual Live payload collector.
No target binaries executed. The two inputs are the original Actions ZIPs.
"""
from hashlib import sha256
from pathlib import Path
import sys
import tempfile

root = Path(__file__).resolve().parents[4]
sys.path.insert(0, str(root/'experiments/run002/boot/media'))
import direct_live as dl
import download
import private_va as va

pins = (
    ('1278e824a1a68745fdf67656b9e662c41a011765', 'aedff7748f65d4d868bac15d044ccd2b5461ac16cc1f212fbbcd16fef808344a'),
    ('07404c58f229dfe76e7e6c1f0994fca5d16dfa81', '965c1a8763de85f50158e1ecbd48c35463c1d1bc34df93aded785ae9e30ebf31'),
)


def refused(action, expected):
    try:
        action()
    except ValueError as exc:
        if expected not in str(exc):
            raise
        print('REFUSED', expected)
    else:
        raise AssertionError('accepted: '+expected)


def main(paths):
    if len(paths) != len(pins):
        raise SystemExit('usage: dot-direct-selection.py native151.zip native152.zip')
    with tempfile.TemporaryDirectory() as work:
        trees, live = [], []
        for n, (path, (rev, digest)) in enumerate(zip(paths, pins), 151):
            tree = Path(work)/str(n)
            download.extract(Path(path).read_bytes(), digest, tree, True, True, True)
            files = dl.collect(tree, rev, va)
            assert set(files) == dl.ALL
            for name in sorted(files):
                print(n, name, len(files[name]), sha256(files[name]).hexdigest())
            trees.append(tree)
            live.append(files)
        for name in (dl.app.PLAYER, dl.app.PLUGIN):
            leaf = dl.app.FILES[name]
            assert live[0][name] != live[1][name], name
            for tree, files in zip(trees, live):
                assert files[name] == (tree/'native-direct'/leaf).read_bytes(), name
                assert files[name] != (tree/'media'/leaf).read_bytes(), name
            print('DIFFERENT_PRIVATE_VERSIONS', name)
        refused(lambda: dl.collect(trees[1], pins[0][0], va), 'provenance')
        refused(lambda: dl.collect(trees[0], pins[1][0], va), 'provenance')
        for name in (dl.app.PLAYER, dl.app.PLUGIN):
            leaf = dl.app.FILES[name]
            dest = trees[1]/'native-direct'/leaf
            original = dest.read_bytes()
            try:
                for stale in (live[0][name], (trees[1]/'media'/leaf).read_bytes()):
                    dest.write_bytes(stale)
                    refused(lambda: dl.collect(trees[1], pins[1][0], va), 'digest')
            finally:
                dest.write_bytes(original)
        assert dl.collect(trees[1], pins[1][0], va) == live[1]
        print('DIRECT_LIVE_SELECTION=PASS stale/swapped=6 native=2 TARGET_EXECUTION=0 ISO=NOT_RUN GPU=NOT_RUN')


if __name__ == '__main__':
    main(sys.argv[1:])
