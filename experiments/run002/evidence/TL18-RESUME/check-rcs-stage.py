#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Usage: python3 -B check-rcs-stage.py PROJECT_ROOT RENKU_INPUTS_ROOT
One pinned source file of eight. No native build, boot, or device access.
"""
from pathlib import Path
import runpy
import hashlib
import tempfile
import sys


def require(ok, label):
    if not ok:
        raise SystemExit('FAIL ' + label)


def main():
    if len(sys.argv) != 3:
        raise SystemExit(__doc__)
    b = Path(sys.argv[1]).resolve() / 'experiments/run002/boot'
    c = 'src/system/kernel/debug/frame_buffer_console.cpp'
    original = (Path(sys.argv[2]) / c).read_bytes()
    manifest = (b / 'renku-gop-inputs.sha256').read_text().splitlines()
    require([line.split() for line in manifest if line.split()[-1] == c] ==
            [[hashlib.sha256(original).hexdigest(), c]], 'pinned console')
    with tempfile.TemporaryDirectory() as work:
        r = Path(work)
        k = r / 'headers/private/kernel'
        k.mkdir(parents=True)
        for f in (b / 'N150GateCore.h', b / 'N150GateKernel.h', b.parent / 'owner/ScanoutGate.h'):
            (k / f.name).write_bytes(f.read_bytes())
        p = r / c
        p.parent.mkdir(parents=True)
        gop = runpy.run_path(str(b / 'apply-renku-gop.py'))
        p.write_text(gop['convert'](c, original.decode()))
        stage = runpy.run_path(str(b / 'stage-rcs-grant.py'))['stage']
        stage(r)
        require(p.read_text().count('RENKU_RCS_GRANT_ITEM') == 1, 'registration')
        require((k / 'N150GateKernel.h').read_text().count('#include "N150RcsGateCore.h"') == 1, 'core')
        for f in (b / 'N150RcsGateCore.h', b.parent / 'kernel/NativeRcsGrant.h'):
            require((k / f.name).read_bytes() == f.read_bytes(), f.name)
        def snapshot():
            return {f: f.read_bytes() for f in r.rglob('*') if f.is_file()}
        before = snapshot()
        try:
            stage(r)
        except SystemExit as exc:
            require(str(exc) == 'missing or duplicate desktop gate anchor', 'duplicate reason')
        else:
            raise SystemExit('FAIL duplicate accepted')
        require(before == snapshot(), 'duplicate modified inputs')
        print('PASS RenkuOS pinned console GOP 1/8, RCS registration, headers, duplicate refused, native=NOT_RUN')


if __name__ == '__main__':
    main()
