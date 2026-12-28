#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Apply both drawing patches and the sampler to unmodified pinned source files."""
from pathlib import Path
import shutil
import subprocess
import sys

repo = Path(__file__).resolve().parents[2]
pin = Path(sys.argv[1]).resolve()
work = Path(sys.argv[2]).resolve()
tree, out = work / 'renku', work / 'staged'
out.mkdir()
inventory = Path(__file__).with_name('pinned.git')
for line in inventory.read_text().splitlines():
    blob, name = line.split(' ', 1)
    source = pin / name
    if subprocess.check_output(['git', 'hash-object', source], text=True).strip() != blob:
        raise SystemExit('expected RenkuOS/Source 1bc93cc8 for ' + name)
    (tree / name).parent.mkdir(parents=True, exist_ok=True)
    shutil.copyfile(source, tree / name)
subprocess.run([sys.executable, '-B', repo / 'experiments/run002/integration/stage.py',
                tree, out], check=True)
subprocess.run(['sha256sum', '--quiet', '-c', out / 'STAGED.sha256'], cwd=tree, check=True)
app = tree / 'src/servers/app'
compositor = (app / 'Compositor.cpp').read_text()
accelerant = (app / 'drawing/interface/local/AccelerantHWInterface.cpp').read_text()


def method(source, name):
    if source.count(name) != 1:
        raise SystemExit('ambiguous method ' + name)
    start = source.index(name)
    return source[start:source.index('\n}', start) + 2] + '\n'


if 'fFirstDamage = system_time();' not in compositor or '*submitted = fFirstDamage;' not in compositor:
    raise SystemExit('missing damage timestamp')
(work / 'methods.inc').write_text(
    method(compositor, 'void\nCompositor::_Run()')
    + method(compositor, 'status_t\nCompositor::_WaitForFrame()')
    + method(accelerant, 'void\nAccelerantHWInterface::ReportDesktopTraffic()'))
