# SPDX-License-Identifier: MIT
"""Compile-only bound profile. Transform a disposable candidate, never RC2."""
from hashlib import sha256
from pathlib import Path
import sys

HERE = Path(__file__).resolve().parent
PANEL = Path('src/add-ons/kernel/drivers/graphics/intel_extreme_n150_candidate')


def once(body, before, after):
    if body.count(before) != 1:
        raise ValueError(f'panel input changed: {before!r}')
    return body.replace(before, after)


def between(body, a, b, text):
    if body.count(a) != 1 or (b and body.count(b) != 1):
        raise ValueError(f'panel boundaries changed: {a} {b}')
    first = body.index(a)
    last = body.index(b, first) if b else len(body)
    return body[:first] + text + body[last:]


def stage(folder):
    pub = (HERE / 'DisplayPublisher.inc').read_text()
    if (folder / 'DisplayPublisher.inc').read_text() != pub:
        raise ValueError('publisher differs')
    pub = once(pub, '#include "NativeRenderService.h"', '''#include "NativeRenderService.h"
#include "RamPanelAbi.h"
#include <team.h>
#include <image.h>
#include <sys/stat.h>
#include <vfs.h>''')
    pub = once(pub, 'bool unbindPanelOwner(intel_info* info)',
               '#include "DisplayRam.inc"\n\nbool unbindPanelOwner(intel_info* info)')
    pub = between(pub, '\tif (sDesktop) {', '\t// gLock -> owner mutex', '''    if (!releaseRam()) {
        sRetained=sPanel->retained=true;
        return false;
    }
#endif
''')
    pub = between(pub, 'status_t cloneOwnedPanel(', '// Called by the first open', '')
    pub = between(pub, '\telse if (!sExerciseChecked', '', '\treturn res;\n}\n}\n')
    panel = (folder / 'N150Panel.inc').read_text()
    panel = between(panel, '\nstatic status_t\nn150_clone(', '', '')
    device = (folder / 'device.cpp').read_text()
    marker = 'if (op == N150_CLONE_PANEL)'
    device = once(device, marker, '''if (op >= n150_panel::Query && op <= n150_panel::Stop)
            return ramControl(info, op, buffer, bufferLength);
        ''' + marker)
    if 'n150_clone(' in panel + device + pub or '->start(' in pub:
        raise ValueError('unexpected legacy path')
    output = {'DisplayPublisher.inc': pub, 'device.cpp': device, 'N150Panel.inc': panel}
    for name in ('DisplayRam.inc', 'RamPanelAbi.h'):
        if (folder / name).exists() or (folder / name).is_symlink():
            raise ValueError('duplicate panel input')
        output[name] = (HERE / name).read_text()
    if any((folder / name).is_symlink() for name in output):
        raise ValueError('unexpected link')
    for name, body in output.items():
        (folder / name).write_text(body)
    return sorted(output)


if __name__ == '__main__':
    if len(sys.argv) != 4 or sys.argv[3] != '--stage-ram-publisher':
        raise SystemExit('usage: stage-ram-publisher.py tree manifest --stage-ram-publisher')
    tree, manifest = map(Path, sys.argv[1:3])
    folder = tree / PANEL
    if manifest.exists() or manifest.is_symlink() or folder.resolve() != tree.resolve() / PANEL:
        raise ValueError('need a disposable candidate and a fresh manifest')
    if not (folder / 'device.cpp').read_text().startswith('#define N150_DESKTOP_SESSION 1\n'):
        raise ValueError('desktop profile missing')
    output = stage(folder)
    with manifest.open('x') as out:
        for name in output:
            print(sha256((folder / name).read_bytes()).hexdigest(), PANEL / name, sep='  ', file=out)
