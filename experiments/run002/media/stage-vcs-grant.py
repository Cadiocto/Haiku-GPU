#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Optional desktop VCS boot item, after staging the GOP and before final hashing."""
from pathlib import Path
import sys

HERE = Path(__file__).resolve().parent


def stage(root):
    inc = root / 'headers/private/kernel'
    header = inc / 'N150GateKernel.h'
    core = inc / 'N150GateCore.h'
    console = root / 'src/system/kernel/debug/frame_buffer_console.cpp'
    for f in (header, core, console):
        if not f.is_file() or f.is_symlink():
            raise ValueError(f'bad VCS input {f}')
    files = (HERE / 'N150VcsGateCore.h', HERE.parent / 'kernel/NativeVcsGrant.h')
    for f in files:
        dest = inc / f.name
        if not f.is_file() or f.is_symlink() or dest.exists() or dest.is_symlink():
            raise ValueError(f'bad or duplicate VCS input {f}')
    anchor = '''		installed = add_boot_item(RENKU_GGTT_GATE_ITEM,
			&n150_gate::sGgttService, sizeof(n150_gate::sGgttService));
		if (installed != B_OK)
			return installed;'''
    replacement = anchor + '''
#ifdef N150_DESKTOP_SESSION
		installed = add_boot_item(RENKU_VCS_GRANT_ITEM,
			&n150_gate::sVcsGrant, sizeof(n150_gate::sVcsGrant));
		if (installed != B_OK)
			return installed;
#endif'''
    source = header.read_text()
    scope = '#include "N150GateCore.h"'
    target = console.read_text()
    if (core.read_bytes() != (HERE.parent / 'boot/N150GateCore.h').read_bytes()
            or target.count(anchor) != 1 or source.count(scope) != 1
            or 'RENKU_VCS_GRANT_ITEM' in target or 'N150VcsGateCore.h' in source):
        raise ValueError('incompatible VCS desktop gate')
    for f in files:
        (inc / f.name).write_bytes(f.read_bytes())
    header.write_text(source.replace(scope, scope + '\n#include "N150VcsGateCore.h"'))
    console.write_text(target.replace(anchor, replacement))


if __name__ == '__main__':
    stage(Path(sys.argv[1]).resolve())
