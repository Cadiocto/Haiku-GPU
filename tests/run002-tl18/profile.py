# SPDX-License-Identifier: MIT
"""Compile the desktop stage in an independent copy of the M2 control."""
from pathlib import Path
import runpy
import shutil
import subprocess
import sys
import tempfile

root=Path(__file__).resolve().parents[2]
base=root/'experiments/run002'
boot=base/'boot'
control, manifest=map(Path,sys.argv[1:])
def run(*cmd,**kwargs):
    subprocess.run(cmd,check=True,**kwargs)

with tempfile.TemporaryDirectory() as work:
    tmp=Path(work)
    os=tmp/'desktop'
    shutil.copytree(control,os)
    draw=tmp/'draw.sha256'
    shutil.copyfile(manifest,draw)
    run(sys.executable,'-B',base/'app_server/stage-desktop-session.py',os,draw)
    run('sha256sum','-c','--quiet',draw,cwd=os)
    inc=os/'headers/private/kernel'
    inc.mkdir(parents=True,exist_ok=True)
    for f in [boot/'N150GateCore.h',boot/'N150GateKernel.h',base/'owner/ScanoutGate.h']:
        shutil.copyfile(f,inc/f.name)
    panel=os/'src/add-ons/kernel/drivers/graphics/intel_extreme_n150_candidate'
    shutil.copytree(root/'src/add-ons/kernel/drivers/graphics/intel_extreme',panel)
    for name in ['ScanoutGate.h','NativeDisplayOwner.h','DisplayPublisher.inc',
                 'CandidateBootExercise.h','CandidateBootResult.h','CandidateSubmission.h']:
        shutil.copyfile(base/'owner'/name,panel/name)
    source=(base/'owner/stage-display-candidate.sh').read_text()
    script=source.split('python3 - "$dst" <<\'PY\'\n')[1].split('\nPY\n')[0]
    run(sys.executable,'-B','-',panel,input=script,text=True)
    stage=runpy.run_path(str(boot/'stage-live-service.py'))
    mod=os/stage['MODULE']
    output=tmp/'desktop.sha256'
    for f in [panel/'NativeDisplayOwner.h',inc/'ScanoutGate.h',mod/'PrivatePpgtt.h',
              os/'src/servers/app/drawing/RenderFrameAbi.h']:
        data=f.read_bytes()
        f.write_bytes(data+b'\n')
        try:
            stage['stage'](os,output,True)
        except ValueError as exc:
            assert f.name in str(exc), exc
        else:
            raise AssertionError('stale input '+str(f))
        f.write_bytes(data)
        assert not output.exists()
    run(sys.executable,'-B',boot/'stage-live-service.py',os,output,'--desktop')
    run('sha256sum','-c','--quiet',output,cwd=os)
    module=(mod/'Run002Module.cpp').read_text()
    assert '&gN150BootExercise.info' not in module
    assert module.count('&gN150RenderService.info')==module.count('&gN150VideoEngine.info')==1
    assert all(f.read_text().startswith('#define N150_DESKTOP_SESSION 1\n')
               and '#define N150_JOINED_LIVE' not in f.read_text()
               for f in [*mod.glob('*.cpp'),panel/'device.cpp',inc/'ScanoutGate.h'])
    for name in ['RcsContext.h','RcsStage.h','IrisReceipts.h']:
        assert (mod/'rcs'/name).read_bytes()==(base/'rcs'/name).read_bytes()
    for path in mod.glob('*.cpp'):
        assert path.read_text().count('#define N150_DESKTOP_RCS 1')==1
        assert path.read_text().count('#define N150_DESKTOP_VCS 1')==1
    assert (mod/'Jamfile').read_text().count('NativeFrameArena.cpp')==1
    assert (panel/'NativeRenderService.h').read_bytes()==(mod/'NativeRenderService.h').read_bytes()
    run('bash',root/'tests/run002-tl17/joined-objects.sh',mod,'--desktop')
    print('PASS desktop profile staging and mock compilation, four drifts rejected')
