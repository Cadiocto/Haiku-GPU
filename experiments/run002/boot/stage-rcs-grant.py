#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Add the desktop-only, kernel-private RCS gate after staging the GOP."""
from pathlib import Path
import sys

HERE = Path(__file__).resolve().parent


def stage(root):
    inc = root/'headers/private/kernel'
    header = inc/'N150GateKernel.h'
    core = (inc/'N150GateCore.h').read_text()
    console = root/'src/system/kernel/debug/frame_buffer_console.cpp'
    target = console.read_text()
    anchor = '''		installed = add_boot_item(RENKU_GGTT_GATE_ITEM,
			&n150_gate::sGgttService, sizeof(n150_gate::sGgttService));
		if (installed != B_OK)
			return installed;'''
    replacement = anchor + '''
#ifdef N150_DESKTOP_SESSION
		installed = add_boot_item(RENKU_RCS_GRANT_ITEM,
			&n150_gate::sRcsGrant, sizeof(n150_gate::sRcsGrant));
		if (installed != B_OK)
			return installed;
#endif'''
    source = header.read_text()
    scope = '#include "N150GateCore.h"'
    inputs = (HERE / 'N150RcsGateCore.h', HERE.parent / 'kernel' / 'NativeRcsGrant.h')
    if ('RcsOwned' not in core or target.count(anchor)!=1 or source.count(scope)!=1
            or 'RENKU_RCS_GRANT_ITEM' in target or 'N150RcsGateCore.h' in source):
        raise SystemExit('missing or duplicate desktop gate anchor')
    for src in inputs:
        if not src.is_file() or (inc/src.name).exists() or (inc/src.name).is_symlink():
            raise SystemExit('unexpected gate input '+str(src))
    for src in inputs:
        (inc/src.name).write_bytes(src.read_bytes())
    header.write_text(source.replace(scope, scope+'\n#include "N150RcsGateCore.h"'))
    console.write_text(target.replace(anchor, replacement))


if __name__ == '__main__':
    stage(Path(sys.argv[1]).resolve())
