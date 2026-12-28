#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Use already verified native outputs, never execute a target binary."""
from pathlib import Path
import sys
import tempfile

import probes as p
import private_va as v


def reject(label, fn):
    try:
        fn()
    except ValueError:
        print('REJECT', label)
    else:
        raise AssertionError('accepted '+label)


def test(root, candidate):
    data = p.collect(root, candidate, v)
    v.require(len(data) == 5, 'incomplete probes')
    reject('other revision', lambda: p.collect(root, '0'*40, v))
    with tempfile.TemporaryDirectory() as work:
        scratch = Path(work)
        for name in p.PROGRAMS:
            binary = data[v.BASE+name]
            for label, bad in (('ABI', binary[:18]+b'xx'+binary[20:]),
                               ('provider', binary.replace(b'libroot.so', b'libroot.sy'))):
                reject(label+' '+name, lambda: p.verify(name, bad, scratch/'elf', v))
        reject('wrong device hook', lambda: p.verify(p.IRIS, data[v.BASE+p.IRIS].replace(
            b'eglRenkuIrisCurrentDeviceV1', b'eglRenkuIrisCurrentDeviceV2'), scratch/'elf', v))
        checked = p.COMPONENTS[1]
        child = scratch/checked
        child.parent.mkdir(parents=True)
        child.write_bytes(data[v.BASE+p.AREA])
        line = v.sha(v.regular(child))+'  '+checked+'\n'
        manifest = scratch/p.COMPONENTS[0]
        manifest.write_text(line+line)
        reject('ambiguous', lambda: p.files(scratch, manifest.name, [checked], v))
        manifest.write_text(line)
        child.write_bytes(data[v.BASE+p.SURFACE])
        reject('substituted', lambda: p.files(scratch, manifest.name, [checked], v))
    print('PASS 3 private programs and 10 refusals, no target execution')


if __name__ == '__main__':
    test(Path(sys.argv[1]).resolve(), sys.argv[2])
