#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Use the pinned RenkuOS console and the real desktop transformations."""
import hashlib
from pathlib import Path
import runpy
import sys
import tempfile

base = Path(__file__).resolve().parents[2] / 'experiments/run002'
boot = base / 'boot'
name = 'src/system/kernel/debug/frame_buffer_console.cpp'
digest = next(line.split()[0] for line in (boot / 'renku-gop-inputs.sha256').read_text().splitlines()
              if line.split()[1] == name)
raw = (Path(sys.argv[1]) / name).read_bytes()
if not __debug__ or hashlib.sha256(raw).hexdigest() != digest:
    raise ValueError('console source drift')
stage = runpy.run_path(str(base / 'media/stage-vcs-grant.py'))['stage']
rcs = runpy.run_path(str(boot / 'stage-rcs-grant.py'))['stage']
gop = runpy.run_path(str(boot / 'apply-renku-gop.py'))['console']
for combined in (True, False):
    with tempfile.TemporaryDirectory() as work:
        root = Path(work)
        inc = root / 'headers/private/kernel'
        inc.mkdir(parents=True)
        for header in ['N150GateCore.h', 'N150GateKernel.h']:
            (inc / header).write_bytes((boot / header).read_bytes())
        console = root / name
        console.parent.mkdir(parents=True)
        console.write_text(gop(raw.decode()))
        if combined:
            shutdown=console.parents[1]/'shutdown.cpp'
            shutdown.write_bytes((Path(sys.argv[1])/'src/system/kernel/shutdown.cpp').read_bytes())
            rcs(root)
            staged=shutdown.read_text()
            assert staged.index('n150_before_shutdown(reboot)')<staged.index('gKernelShutdown = true')
            assert 'RENKU_EARLY_STOP_ITEM' in console.read_text()
        for src in [inc / 'N150GateCore.h', inc / 'N150GateKernel.h', console]:
            valid = src.read_bytes()
            src.write_bytes(b'changed\n')
            try:
                stage(root)
            except ValueError:
                pass
            else:
                raise AssertionError('stale input')
            assert not (inc / 'NativeVcsGrant.h').exists()
            src.write_bytes(valid)
        stage(root)
        assert console.read_text().count('RENKU_VCS_GRANT_ITEM') == 1
        assert console.read_text().count('RENKU_RCS_GRANT_ITEM') == int(combined)
        try:
            stage(root)
        except ValueError:
            pass
        else:
            raise AssertionError('duplicate VCS gate')
print('PASS pinned GOP VCS grant standalone and after RCS, six stale inputs and two duplicates refused')
