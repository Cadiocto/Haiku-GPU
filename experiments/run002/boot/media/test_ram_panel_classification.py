#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Replay the exact native panel ELF against the package classifier. No target execution."""
from pathlib import Path
from tempfile import TemporaryDirectory
from types import SimpleNamespace
import sys
import private_va as v
import suite_live as s


def reject(fn):
    try:
        fn()
    except ValueError:
        return
    raise AssertionError('unexpected acceptance')


def replay(panel):
    data = panel.read_bytes()
    files = {'.PackageInfo': b'name haiku\nversion 1-1\n', s.RAM_PANEL: data}
    package = SimpleNamespace(entries={
        '.PackageInfo': {1: 0, 2: 0o644, 13: 1},
        s.RAM_PANEL: {1: 0, 2: 0o755, 13: 1},
        s.RAM_PANEL_LINK: {1: 2, 2: 0o777, 14: '../../bin/intel_extreme_n150_candidate'},
    }, file=files.__getitem__)
    tree = v.closure.Tree()
    with TemporaryDirectory() as work:
        tree.add('haiku-1-1-x86_64.hpkg', package, Path(work)/'elf')
        assert s.RAM_PANEL in tree.kernel_images and s.RAM_PANEL not in tree.images
        def verify(binary):
            s.verify_program(s.RAM_PANEL, s.RAM_PROGRAMS[s.RAM_PANEL], tree, v,
                             {s.RAM_PANEL: binary})
        verify(data)
        for bad in (data[:-1], data.replace(b'ram_clone', b'xxx_clone'),
                    data[:18]+b'\x28\0'+data[20:]):
            assert bad != data
            reject(lambda: verify(bad))
        tree.files[s.RAM_PANEL] = 0o644
        reject(lambda: verify(data))
        tree.files[s.RAM_PANEL] = 0o755
        tree.links['/boot/system/'+s.RAM_PANEL_LINK] = '../../bin/other'
        reject(lambda: verify(data))
    print('ACTUAL_PANEL_REPLAY=PASS SHA256='+v.sha(data)+' NEGATIVES=5 GPU=NOT_RUN')


if __name__ == '__main__':
    assert len(sys.argv) > 1
    for filename in sys.argv[1:]:
        replay(Path(filename))
