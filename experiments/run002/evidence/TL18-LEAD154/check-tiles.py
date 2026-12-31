#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Compile staged defaults on the host. Pinned dependencies supplied locally."""
import os
from pathlib import Path
import runpy
import subprocess as sp
import sys
import tempfile

repo,va,tables=map(lambda s:Path(s).resolve(),sys.argv[1:])
root=repo/'experiments/run002'
os.environ.pop('N150_TILE_VA',None)
os.environ.pop('N150_MESA_TABLES',None)
def profile(flag):
    os.environ['N150_NATIVE_MESA']=flag
    return runpy.run_path(str(root/'integration/stage-private-controls.py'))
cold=profile('0')
live=profile('1')
assert not cold['TILES'] and live['TILES']
assert live['LIVE']==cold['LIVE']+'#define N150_DESKTOP_TILE_FILE 1\n'
os.environ.update(N150_TILE_VA=str(va),N150_MESA_TABLES=str(tables))
stage=runpy.run_path(str(root/'integration/stage-tile-headers.py'))
assert len(stage['PINS'])==4
files=stage['headers']()
assert {'NativeTileDefaults.cpp','media/NativeVp9Probe.h','media/TileWire.h'}<=files.keys()
print('PROFILE desktop154=off desktop_session=on verified_external_blobs=4 tile_files='+str(len(files)),flush=True)
with tempfile.TemporaryDirectory() as work:
    temp=Path(work)
    for k,data in files.items():
        path=temp/k
        path.parent.mkdir(parents=True,exist_ok=True)
        path.write_text(data)
    (temp/'RenderMediaVld.h').write_bytes((root/'render/RenderMediaVld.h').read_bytes())
    main=temp/'main.cpp'
    main.write_text("""
#include "media/Gen12Entropy.h"
#include <cassert>
#include <cstdio>
namespace n150_tiles { bool loadNativeTileDefaults(Gen12Defaults&); }
int main() {
    static n150_tiles::Gen12Defaults d{};
    assert(n150_tiles::loadNativeTileDefaults(d));
    printf("HOST_TILE_DEFAULTS=PASS bytes=%zu Haiku=NOT_BUILT GPU=NOT_RUN\\n",sizeof(d));
}
""")
    sp.run(['g++','-std=c++17','-Wall','-O2','-fsanitize=undefined','-fno-sanitize-recover=all',
            'NativeTileDefaults.cpp','main.cpp','-o','probe'],cwd=temp,check=True)
    sp.run([temp/'probe'],check=True)
