#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Add the pinned stock cmp dependency only to the staged RAM Live image."""
from hashlib import sha256
from pathlib import Path
import sys

MINIMUM = 'build/jam/images/definitions/minimum'
REPOSITORY = 'build/jam/repositories/HaikuPorts/x86_64'
MINIMUM_SHA = '530353c324e50a2fa94440bc0e79d90c0c6eb560ba098a994d33a21add0d0955'
REPOSITORY_SHA = 'f8a8dc5f1746b8a0fee3699ffc3d026f397722635f30f4d226f4a34ea47eab83'
RULE = b'\n# Explicit RAM launcher comparison dependency.\nAddHaikuImageSystemPackages diffutils ;\n'


def stage(root):
    root = Path(root).absolute()
    def exact(name, digest):
        path = root/name
        if not path.is_file() or path.resolve() != path or sha256(path.read_bytes()).hexdigest() != digest:
            raise ValueError('unexpected RAM cmp input '+name)
        return path
    minimum = exact(MINIMUM, MINIMUM_SHA)
    repository = exact(REPOSITORY, REPOSITORY_SHA)
    if repository.read_bytes().count(b'\tdiffutils-3.12-1\n') != 1:
        raise ValueError('missing stock diffutils pin')
    minimum.write_bytes(minimum.read_bytes()+RULE)
    print('RAM_CMP_STAGE=PASS PACKAGE=diffutils-3.12-1 OUTPUT_SHA256='+sha256(minimum.read_bytes()).hexdigest())


if __name__ == '__main__':
    stage(Path(sys.argv[1]))
