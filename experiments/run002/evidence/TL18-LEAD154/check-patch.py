#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Compile-profile guard only. No native build, package, boot or hardware access."""
from pathlib import Path
import tempfile,subprocess as sp,sys,hashlib,shutil,os,runpy
repo,va,tables=map(lambda s:Path(s).resolve(),sys.argv[1:])
root=repo/'experiments/run002'
base=Path('experiments/run002/integration/build-desktop.sh')
patch=Path(__file__).resolve().with_name('native-profile.patch')
os.environ.update(N150_TILE_VA=str(va),N150_MESA_TABLES=str(tables))
files=runpy.run_path(str(root/'integration/stage-tile-headers.py'))['headers']()
with tempfile.TemporaryDirectory() as work:
    w=Path(work)
    (w/base.parent).mkdir(parents=True)
    shutil.copyfile(repo/base,w/base)
    for check in (['--check'],[]):
        sp.run(['git','apply',*check,'--whitespace=error-all',patch],cwd=w,check=True)
    sp.run(['bash','-n',w/base],check=True)
    script=(w/base).read_text()
    assert script.index('export N150_NATIVE_MESA=1')<script.index('boot/stage-live-service.py')
    assert 'NativeVcsEngine NativeTileDefaults RcsContext' in script
    check=script[script.index('service=src/add-ons'):script.index('python3 -B "$run/boot/stage-rcs')]
    tree=w/'source'
    folder=Path('src/add-ons/kernel/generic/n150_offscreen_review')
    files['NativeRenderService.cpp']='#define N150_DESKTOP_TILE_FILE 1\n'
    ledger=[]
    for k,data in files.items():
        path=tree/folder/k
        path.parent.mkdir(parents=True,exist_ok=True)
        path.write_text(data)
        ledger.append(hashlib.sha256(path.read_bytes()).hexdigest()+'  '+str(folder/k)+'\n')
    (w/'service.sha256').write_text(''.join(sorted(ledger)))
    def run(ok):
        p=sp.run(['bash','-euo','pipefail','-c',check],env={**os.environ,'os':str(tree),'out':str(w)},
                 capture_output=True,text=True,cwd=w)
        assert (p.returncode==0)==ok and ('DESKTOP_TILE_INPUTS=PASS' in p.stdout)==ok
    run(True)
    for k in ['NativeRenderService.cpp','NativeTileDefaults.cpp','media/NativeVp9Probe.h','media/TileWire.h']:
        path=tree/folder/k
        path.write_text('changed\n')
        run(False)
        path.write_text(files[k])
    run(True)
    print('PATCH=APPLY_OK SYNTAX=PASS PROFILE_GUARD=2/2 CHANGES_REFUSED=4/4 HOST_FIXTURE=1 NATIVE_REBUILD=NOT_RUN')
