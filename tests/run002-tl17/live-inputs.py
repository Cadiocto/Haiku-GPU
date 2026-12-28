#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Repeat userland staging with an export of just the pinned source inputs."""
import os
from pathlib import Path
import runpy
import shutil
import subprocess
import sys
import tempfile

root=Path(__file__).resolve().parents[2]
base=root/'experiments/run002'
boot=base/'boot'
kernel=base/'kernel'
if not __debug__ or len(sys.argv)<2:
    raise SystemExit('live-inputs.py PINNED_OS [SUPPLEMENTAL_PINNED_FILES]')
pins=runpy.run_path(str(boot/'minimum_live.py'))
player=Path('src/apps/mediaplayer/media_node_framework')
plugin=Path('src/add-ons/media/plugins/ffmpeg')
names=set(map(Path,pins['INPUTS']))
for row in (root/'tests/run002-m2-desktop/pinned.git').read_text().splitlines():
    names.add(Path(row.split(' ',1)[1]))
names.update(plugin/name for name in ['AVCodecDecoder.cpp','AVCodecDecoder.h','Utilities.h'])
names.update(player/name for name in ['NodeManager.cpp','NodeManager.h','PlaybackManager.cpp',
                                      'video/VideoConsumer.cpp','video/VideoConsumer.h','video/VideoProducer.cpp'])
with tempfile.TemporaryDirectory() as work:
    osdir=Path(work)/'tree'
    for name in sorted(names):
        source=next(Path(d)/name for d in sys.argv[1:] if (Path(d)/name).is_file())
        (osdir/name).parent.mkdir(exist_ok=True,parents=True)
        shutil.copyfile(source,osdir/name)
    pins['stage'](osdir)
    # Execute only the inline text transformation, with an explicit revision.
    # Candidate module build, selection and actual git verification run in CI.
    text=(kernel/'stage-image-bcs0.sh').read_text()
    assert text.count("<<'PY'")==1
    code=text.split("<<'PY'\n",1)[1].split('\nPY\n',1)[0]
    def run(*cmd,**kwargs):
        subprocess.run(cmd,check=True,**kwargs)
    run(sys.executable,'-B','-',osdir,kernel/'live-capture-bcs0.sh',kernel/'image-config-bcs0.jam',
        input=code,text=True,env=dict(os.environ, CP37D_HAIKU_REVISION='hrev60072+3340'))
    run(sys.executable,'-B',boot/'check-image-inputs-bcs0.py',osdir)
    for name in (pins['MINIMUM'],pins['SYSTEM']):
        file=osdir/name
        raw=file.read_bytes()
        file.write_bytes(raw+b'\n')
        p=subprocess.run([sys.executable,'-B',boot/'check-image-inputs-bcs0.py',osdir],capture_output=True)
        assert p.returncode and b'unexpected staged minimum content' in p.stderr
        file.write_bytes(raw)
    manifest=Path(work)/'desktop'
    run(sys.executable,'-B',boot/'stage-live-desktop.py',osdir,manifest)
    run('bash',boot/'stage-live-media.sh',osdir)
    run('sha256sum','-c','--quiet',manifest,cwd=osdir)
    cfg=(osdir/'build/jam/UserBuildConfig').read_text()
    assert 'AddHaikuImageSystemPackages harfbuzz ffmpeg6 ;' in cfg
    for target in ['apps/MediaPlayer','servers/media_server','servers/media_addon_server',
                   'add-ons/media/plugins/ffmpeg','add-ons/media/mixer.media_addon']:
        assert target in (boot/'check-live-closure.py').read_text()
    assert 'convertVideoBgra(' in (osdir/plugin/'AVCodecDecoder.cpp').read_text()
    entry=(osdir/pins['SYSTEM']).read_text()
    assert entry.count('launch /system/servers/media_server\n')==1
    assert 'MediaPlayer' not in entry and 'MediaPlayer' not in (osdir/pins['USER']).read_text()
    assert subprocess.run(['bash',boot/'stage-live-media.sh',osdir],capture_output=True).returncode
    print('PASS desktop manifest preserved, media inputs staged, duplicate and two drifts refused')
    # The control checkout is extended only after the clean membership gate.
    stage=runpy.run_path(str(boot/'stage-live-service.py'))
    mod=osdir/stage['MODULE']
    mod.mkdir()
    shutil.copyfile(kernel/'Jamfile.bcs0',mod/'Jamfile')
    shutil.copyfile(kernel/'Run002Module.bcs0.cpp',mod/'Run002Module.cpp')
    for src in [kernel/'CandidateBootProfile.h',kernel/'CandidateEngineOwner.h',
                base/'CopyPacket.h',kernel/'RenderTransaction.h']:
        shutil.copyfile(src,mod/src.name)
    (mod/'CandidateBootExercise.cpp').write_text('#define N150_TL17_LIVE 1\n'+
        (kernel/'CandidateBootExercise.cpp').read_text())
    out=Path(work)/'joined'
    client=osdir/'src/servers/app/drawing/RenderAbi.h'
    abi=client.read_bytes()
    client.write_bytes(abi+b'\n')
    def refuse_service():
        try:
            stage['stage'](osdir,out)
        except ValueError:
            return
        raise AssertionError('stale or duplicate service allowed')
    refuse_service()
    client.write_bytes(abi)
    stage['stage'](osdir,out)
    run('sha256sum','-c','--quiet',out,cwd=osdir)
    out.unlink()
    refuse_service()
    assert (mod/'Run002Module.cpp').read_text().count('&gN150RenderService.info')==1
    assert (mod/'Jamfile').read_text().count('NativeRenderService.cpp')==1
    assert (osdir/'build/jam/packages/Haiku').read_text().count('<driver>n150_render')==1
    print('PASS single service, driver, one binding, stale client and duplicate refused')
