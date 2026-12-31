#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Exercise the exact cursor blend and rotated copy from the pinned OS."""
from pathlib import Path
import hashlib
import os
import runpy
import shutil
import subprocess
import sys
import tempfile

here = Path(__file__).resolve().parent
root = here.parents[1]
path = Path('src/servers/app/drawing/HWInterface.cpp')
source = Path(sys.argv[1]).resolve()
assert hashlib.sha256(source.read_bytes()).hexdigest() == '61f76c56dc592ec28193ddd7d3747072260b22bdf68b1495e7b63d71149a8526', 'unexpected stock input'


def methods(src):
    text = src.read_text()
    result = ''
    for sig in ('void\nHWInterface::_DrawCursor(', 'void\nHWInterface::_CopyToFrontRotated('):
        assert text.count(sig) == 1
        begin = text.index(sig)
        result += text[begin:text.index('\n}', begin) + 2] + '\n'
    return result


with tempfile.TemporaryDirectory() as d:
    work = Path(d)
    target = work/path
    target.parent.mkdir(parents=True)
    shutil.copyfile(source, target)
    patch = root/'experiments/run002/app_server/desktop-queue.patch'
    for baseline in (True, False):
        if not baseline:
            subprocess.run(['git', 'apply', '--whitespace=error-all', '--include='+str(path), str(patch)], cwd=work, check=True)
            runpy.run_path(str(root/'experiments/run002/integration/stage.py'))['stage_cursor_alpha'](work)
        (work/'cursor-methods.inc').write_text(methods(target))
        subprocess.run([os.environ.get('CXX', 'g++'), '-std=c++17', '-O2', '-Wall', '-Wextra', '-Werror',
                        '-fsanitize=undefined', '-fno-sanitize-recover=all', '-I'+str(work),
                        str(here/'cursor-alpha.cpp'), '-o', str(work/'cursor')], check=True)
        subprocess.run([str(work/'cursor')] + (['--baseline'] if baseline else []), check=True)
