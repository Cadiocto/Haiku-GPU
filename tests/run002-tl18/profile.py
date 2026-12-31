# SPDX-License-Identifier: MIT
"""Compile the desktop stage in an independent copy of the M2 control."""
from pathlib import Path
import runpy
from hashlib import sha256
from os import environ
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
    app=os/'src/servers/app'
    pkg=os/'build/jam/packages/Haiku'
    original=pkg.read_bytes()
    run(sys.executable,'-B',base/'app_server/stage-desktop-run.py',os,draw)
    verified = environ.get('TL18_PROFILE') == '1'
    assert pkg.read_bytes()==original and len(draw.read_text().splitlines())==(
        (32 if environ.get('TL18_LATE_ROTATION','1') == '1' else 30) if verified else 27)
    assert ('VerifyDesktopComposition' in (app/'drawing/HWInterface.h').read_text()) == verified
    if verified:
        assert 'TL18 compose_start' in (app/'Desktop.cpp').read_text()
        assert 'TL18 compose_probe' in (app/'drawing/interface/local/AccelerantHWInterface.cpp').read_text()
    assert (app/'Jamfile').read_text().count('Application n150_desktop_run :')==1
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
    try:
        stage['stage'](os,output,False)
    except ValueError as exc:
        assert 'desktop tool in diagnostic build' in str(exc), exc
    else:
        raise AssertionError('desktop tool leaked into TL17')
    assert not output.exists()
    for f in [panel/'NativeDisplayOwner.h',inc/'ScanoutGate.h',mod/'PrivatePpgtt.h',
              app/'drawing/RenderFrameAbi.h',app/'drawing/N150FrameClient.h',
              app/'drawing/N150Qualification.h',app/'N150DesktopRun.cpp',app/'N150DesktopRun.h']:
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
    for file,extra in [(pkg, b'AddFilesToPackage bin : n150_desktop_run ;\n'),
                       (app/'Jamfile', b'Application n150_desktop_run : N150DesktopRun.cpp : libbe.so [ TargetLibstdc++ ] ;\n')]:
        saved=file.read_bytes()
        file.write_bytes(saved+extra)
        try:
            stage['stage'](os,output,True)
        except ValueError as exc:
            assert 'duplicate' in str(exc), exc
        else:
            raise AssertionError('duplicate tool '+str(file))
        assert not output.exists()
        file.write_bytes(saved)
    run(sys.executable,'-B',boot/'stage-live-service.py',os,output,'--desktop')
    run('sha256sum','-c','--quiet',output,cwd=os)
    run('sha256sum','-c','--quiet',draw,cwd=os)
    assert pkg.read_bytes().count(b'n150_desktop_run')==1
    assert pkg.read_bytes().replace(b'\tn150_desktop_run\n',b'').replace(
        b'\t<driver>n150_render\n',b'')==original
    module=(mod/'Run002Module.cpp').read_text()
    assert '&gN150BootExercise.info' not in module
    assert module.count('&gN150BootReport.info')==1
    assert module.count('&gN150RenderService.info')==module.count('&gN150VideoEngine.info')==1
    assert all(f.read_text().startswith('#define N150_DESKTOP_SESSION 1\n')
               and '#define N150_JOINED_LIVE' not in f.read_text()
               for f in [*mod.glob('*.cpp'),panel/'device.cpp',inc/'ScanoutGate.h'])
    for name in ['RcsContext.h','RcsStage.h','IrisReceipts.h']:
        assert (mod/'rcs'/name).read_bytes()==(base/'rcs'/name).read_bytes()
    for path in mod.glob('*.cpp'):
        assert path.read_text().count('#define N150_DESKTOP_RCS 1')==1
        assert path.read_text().count('#define N150_DESKTOP_VCS 1')==1
        assert path.read_text().count('#define N150_DESKTOP_IRIS 1')==1
    for name in ['NativeRcsProvider.h','NativeRcsIrisVm.h','NativeRcsIrisBacking.h']:
        assert (mod/name).read_bytes()==(base/'kernel'/name).read_bytes()
    assert module.count('&gN150LiveMedia.info')==1
    assert (mod/'RenderMediaFile.h').read_bytes()==(base/'render/RenderMediaFile.h').read_bytes()
    assert (mod/'hevc/HevcHcp.h').is_file()
    for path in mod.glob('*.cpp'):
        for role in ('MEDIA_FILE', 'IRIS_PORT', 'LIVE_PORTS'):
            assert path.read_text().count('#define N150_DESKTOP_'+role+' 1')==1
    assert (mod/'Jamfile').read_text().count('NativeFrameArena.cpp')==1
    # Qualify the actual flat desktop stage, not just the list of profiles.
    controls_profile = runpy.run_path(str(base/'integration/stage-private-controls.py'))
    tile = controls_profile['TILES']
    assert all(('#define N150_DESKTOP_TILE_FILE 1' in path.read_text()) == tile
               for path in mod.glob('*.cpp'))
    assert (mod/'Jamfile').read_text().count('NativeTileDefaults.cpp') == int(tile)
    if tile:
        tile_inputs = runpy.run_path(str(base/'integration/stage-tile-headers.py'))['headers']()
        assert len(tile_inputs) == 22
        ledger = set(output.read_text().splitlines())
        for name, body in tile_inputs.items():
            path = mod/name
            # The actual Live stage adds the common service defines only
            # to translation units; headers must match byte for byte.
            expected = body if not name.endswith('.cpp') else (
                '#define N150_DESKTOP_SESSION 1\n#define N150_DESKTOP_RCS 1\n'
                '#define N150_DESKTOP_VCS 1\n#define N150_DESKTOP_IRIS 1\n'
                + controls_profile['LIVE'] + body)
            assert path.read_text() == expected, name
            digest = sha256(path.read_bytes()).hexdigest()
            assert f'{digest}  {path.relative_to(os)}' in ledger, name
        print('DESKTOP_TILE_STAGE=PASS SOURCE_FILES=22 JAM=1 GPU=NOT_RUN')
    else:
        assert not (mod/'NativeTileDefaults.cpp').exists()
        assert not (mod/'media/NativeVp9Probe.h').exists()
    assert (panel/'NativeRenderService.h').read_bytes()==(mod/'NativeRenderService.h').read_bytes()
    if environ.get('N150_PINNED_KERNEL'):
        run('bash',root/'tests/run002-tl18/check-pinned-kernel.sh',mod,environ['N150_PINNED_KERNEL'])
    if environ.get('N150_PRIVATE_CHECK')=='1':
        private=tmp/'private.sha256'
        stage=runpy.run_path(str(base/'integration/stage-private-controls.py'))['stage']
        stage(os,private)
        controls=mod.parent/'n150_private_controls'
        for name in ['RenderMediaFile.h','NativeMediaDesktop.h','NativeMediaAuthority.h','NativeMediaPort.inc']:
            assert (mod/name).read_bytes()==(controls/name).read_bytes()
        assert (controls/'N150PrivateVideo.cpp').read_bytes().endswith((base/'kernel/NativeVcsEngine.cpp').read_bytes())
        assert not any('#define N150_DESKTOP_LIVE_PORTS' in f.read_text() for f in controls.glob('*.cpp'))
        run('sha256sum','-c','--quiet',output,private,cwd=os)
        assert b'n150_private_controls' not in pkg.read_bytes()
        try:
            stage(os,tmp/'again')
        except ValueError as exc:
            assert 'duplicate private stage' in str(exc)
        else:
            raise AssertionError('duplicate private stage accepted')
    run('bash',root/'tests/run002-tl17/joined-objects.sh',mod,'--desktop')
    print('PASS desktop profile staging and mock compilation, manual command only, eight drifts and two duplicates rejected')
