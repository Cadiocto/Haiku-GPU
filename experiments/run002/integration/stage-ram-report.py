#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Compile the Live suite writer in a disposable, uninstalled build tree."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1]/'boot/media'))
import private_va as va
import suite_live as suite


def stage(root):
    bindir = root/'src/bin'
    jam = bindir/'Jamfile'
    check = bindir/'n150_va_check'
    va.require(bindir.resolve() == bindir and va.sha(va.regular(jam)) == va.BIN_JAM_SHA,
               'expected pinned bin/Jamfile')
    check.mkdir()
    (check/'Jamfile').write_text('SubDir HAIKU_TOP src bin n150_va_check ;\n')
    suite.install_report(check, va)
    with jam.open('a') as out:
        out.write('\nSubInclude HAIKU_TOP src bin n150_va_check ;\n')
    for path in [jam, check/'Jamfile', *(check/name for name in suite.SOURCES)]:
        print(va.sha(va.regular(path)), path.relative_to(root), sep='  ')


if __name__ == '__main__':
    root, = sys.argv[1:]
    stage(Path(root).resolve())
