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
if os.environ.get('N150_CHECK_DESKTOP')=='1':
    names.add(Path('src/servers/app/Jamfile'))
    if os.environ.get('TL18_PROFILE') == '1':
        names.update(Path('src/servers/app')/name for name in
                     ('ServerConfig.h', 'WindowBuffer.cpp', 'WindowBuffer.h', 'Desktop.cpp', 'DesktopSettings.cpp', 'DesktopSettingsPrivate.h'))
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
    # Execute the production file selection and per-unit defines. In the
    # Live build each kernel translation unit sees the staged directory only.
    text=(boot/'stage-source-bcs0.sh').read_text()
    start='parent="$os/src/add-ons/kernel/generic"'
    end='cp "$run/kernel/Jamfile.bcs0" "$dst/Jamfile"'
    if os.environ.get('N150_PRIVATE_CHECK')=='1':
        # Include the parent Jamfile registration, stopping before ACPI.
        end='# 7–8. Required ACPI files must exist before the DMAR/MCFG source patch.'
    assert text.count(start)==text.count(end)==1
    assert mod.parent.is_dir()
    run('bash','-euo','pipefail','-s',input=text[text.index(start):text.index(end)+len(end)],
        text=True,env=dict(os.environ, os=str(osdir), repo=str(root), run=str(base),
                           source_sha='0123456789abcdef0123456789abcdef01234567'))
    if os.environ.get('N150_CHECK_DESKTOP')=='1':
        run(sys.executable,'-B',root/'tests/run002-tl18/profile.py',osdir,manifest)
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
    for name in ('RenderTransaction.h','CopyPacket.h','CandidateBootProfile.h','CandidateEngineOwner.h'):
        path=mod/name
        data=path.read_bytes()
        path.write_bytes(b'#error stale shared header\n')
        refuse_service()
        path.write_bytes(data)
    duplicate=mod/'RenderMediaAbi.h'
    duplicate.touch()
    refuse_service()
    duplicate.unlink()
    stage['stage'](osdir,out)
    run('sha256sum','-c','--quiet',out,cwd=osdir)
    out.unlink()
    refuse_service()
    assert (mod/'Run002Module.cpp').read_text().count('&gN150RenderService.info')==1
    assert (mod/'Jamfile').read_text().count('NativeRenderService.cpp')==1
    assert (osdir/'build/jam/packages/Haiku').read_text().count('<driver>n150_render')==1
    assert 'n150_desktop_run' not in (osdir/'build/jam/packages/Haiku').read_text()
    assert not (osdir/'src/servers/app/N150DesktopRun.cpp').exists()
    print('PASS single service, one binding, stale client, four shared headers and duplicates refused')
    run('bash',root/'tests/run002-tl17/joined-objects.sh',mod)
