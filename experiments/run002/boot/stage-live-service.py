#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Extend the already verified control tree. Keep Jamfile.bcs0 unchanged."""
from pathlib import Path
import hashlib
import re
import runpy
import sys

BASE = Path(__file__).resolve().parents[1]
MODULE = Path('src/add-ons/kernel/generic/n150_offscreen_review')


def replace_once(body, before, after):
    if body.count(before) != 1:
        raise ValueError('missing or duplicate staging anchor ' + before)
    return body.replace(before, after)


def desktop_stage(tree, target, entries, checked):
    """Extend a pinned, disposable stage including the panel and kernel gate."""
    define = '#define N150_DESKTOP_SESSION 1\n'
    engines = '#define N150_DESKTOP_RCS 1\n#define N150_DESKTOP_VCS 1\n#define N150_DESKTOP_IRIS 1\n'
    controls = runpy.run_path(str(BASE/'integration/stage-private-controls.py'))
    engines += controls['LIVE']
    for name, body in controls['control_headers'](entries).items():
        path = target/name
        if name in entries or path.exists() or path.is_symlink():
            raise ValueError('duplicate media input ' + name)
        entries[name] = body
    if controls['TILES']:
        tile = runpy.run_path(str(BASE/'integration/stage-tile-headers.py'))['headers']()
        for name, body in tile.items():
            path = target/name
            if name in entries or path.exists() or path.is_symlink():
                raise ValueError('duplicate tile input ' + name)
            entries[name] = body
        entries['Jamfile'] = replace_once(entries['Jamfile'], '\tNativeRenderService.cpp\n',
            '\tNativeRenderService.cpp\n\tNativeTileDefaults.cpp\n')
    panel = tree/'src/add-ons/kernel/drivers/graphics/intel_extreme_n150_candidate'
    inc = tree/'headers/private/kernel'
    draw = tree/'src/servers/app/drawing'
    extra = {}
    for path, ref in [(inc/'ScanoutGate.h', BASE/'owner/ScanoutGate.h'),
                      (inc/'N150GateCore.h', BASE/'boot/N150GateCore.h'),
                      (inc/'N150GateKernel.h', BASE/'boot/N150GateKernel.h'),
                      (panel/'DisplayPublisher.inc', BASE/'owner/DisplayPublisher.inc'),
                      (panel/'NativeDisplayOwner.h', BASE/'owner/NativeDisplayOwner.h'),
                      (panel/'ScanoutGate.h', BASE/'owner/ScanoutGate.h'),
                      (draw/'RenderFrameAbi.h', BASE/'render/RenderFrameAbi.h'),
                      (draw/'N150FrameClient.cpp', BASE/'app_server/N150FrameClient.cpp')]:
        if not path.is_file() or path.is_symlink() or path.read_bytes()!=ref.read_bytes():
            raise ValueError('incompatible desktop input '+str(path))
    if (panel/'device.cpp').read_text().count('#include "DisplayPublisher.inc"') != 1:
        raise ValueError('unbound display candidate')
    for name in ['NativeRenderService.h', 'RenderAbi.h', 'RenderFrameAbi.h']:
        if (panel/name).exists() or (panel/name).is_symlink():
            raise ValueError('duplicate panel input '+name)
        extra[panel/name] = entries[name]
    # The private gate layout must be selected by all its consumers,
    # including the VM, console and the independent display candidate.
    for path in [inc/'ScanoutGate.h',panel/'ScanoutGate.h',panel/'NativeDisplayOwner.h',
                 panel/'device.cpp']:
        extra[path] = define + path.read_text()
    entries['Jamfile'] = replace_once(entries['Jamfile'], '\tNativeRenderService.cpp\n',
        '\tNativeRenderService.cpp\n\tNativeFrameArena.cpp\n\tFrameRing.cpp\n\tNativeVcsEngine.cpp\n')
    # Fixed scene and window plus the private VM code. Allocation of
    # the latter needs a registered full provider before VT-d sealing.
    for name in ['RcsContext','RcsStage']:
        body=(BASE/'rcs'/(name+'.cpp')).read_text()
        entries[name+'.cpp']=body.replace('#include "Rcs', '#include "rcs/Rcs')
    entries['Jamfile']=replace_once(entries['Jamfile'], '\tNativeVcsEngine.cpp\n',
        '\tNativeVcsEngine.cpp\n\tNativeRcsWindow.cpp\n\tNativeRcsGgtt.cpp\n'
        '\tPinnedRcsMemory.cpp\n\tRcsContext.cpp\n\tRcsStage.cpp\n')
    # The M2 report stays readable. There is deliberately no registered
    # boot exerciser able to acquire the desktop's engine on another path.
    module = replace_once(entries['Run002Module.cpp'], 'extern n150_candidate_boot_exercise gN150BootExercise;',
                          'extern n150_candidate_boot_exercise gN150BootReport;')
    entries['Run002Module.cpp'] = ('#include "NativeVcsEngine.h"\n' +
        replace_once(module, '&gN150BootExercise.info,', '&gN150BootReport.info,&gN150VideoEngine.info,&gN150LiveMedia.info,'))
    for src in target.glob('*.cpp'):
        if src.is_symlink():
            raise ValueError('unexpected module symlink')
        entries.setdefault(src.name, src.read_text())
    for name, body in list(entries.items()):
        if name.endswith('.cpp'):
            if '#define N150_JOINED_LIVE' in body or '#define N150_DESKTOP_SESSION' in body:
                raise ValueError('mixed owners in '+name)
            entries[name] = define + engines + body
    for name in ['ScanoutGate.h','NativeDisplayOwner.h','NativeDisplayOwner.cpp']:
        ref = (BASE/'owner'/name).read_text()
        if (target/name).read_text()!=ref:
            raise ValueError('stale display owner '+name)
        checked.add(name)
    return extra


def stage(tree, manifest, desktop=False):
    target = tree / MODULE
    jam = target / 'Jamfile'
    module = target / 'Run002Module.cpp'
    boot = target / 'CandidateBootExercise.cpp'
    package = tree / 'build/jam/packages/Haiku'
    if (jam.read_bytes() != (BASE/'kernel/Jamfile.bcs0').read_bytes()
            or not module.read_bytes().endswith((BASE/'kernel/Run002Module.bcs0.cpp').read_bytes())
            or boot.read_text().count('#define N150_TL17_LIVE 1') != 1
            or not boot.read_bytes().endswith((BASE/'kernel/CandidateBootExercise.cpp').read_bytes())
            or not (tree/'src/servers/app/drawing/N150ScreenDamage.cpp').is_file()
            or (tree/MODULE.parent/'n150_components').exists()
            or manifest.exists()):
        raise ValueError('not a clean staged M2 + app_server tree')
    pkg = package.read_text()
    if re.search(r'n150[_-]desktop[_-]run', pkg, re.I):
        raise ValueError('duplicate n150_desktop_run package entry')
    app = tree/'src/servers/app'
    if not desktop and ((app/'N150DesktopRun.cpp').exists() or (app/'drawing/N150Qualification.h').exists()):
        raise ValueError('desktop tool in diagnostic build')
    if desktop:
        # private_va must first see the exact original BCS0 package. Include
        # the manual tool here so SERVICE-STAGED binds the final package Jam.
        for name in ['N150DesktopRun.cpp', 'N150DesktopRun.h', 'drawing/N150Qualification.h',
                     'drawing/N150FrameClient.h']:
            path = app/name
            expected = (BASE/'app_server'/path.name).read_bytes()
            if path.name == 'N150FrameClient.h':
                expected = b'#define N150_DESKTOP_QUALIFY 1\n' + expected
            if path.is_symlink() or not path.is_file() or path.read_bytes() != expected:
                raise ValueError('missing or stale tool binding '+name)
        rule = 'Application n150_desktop_run : N150DesktopRun.cpp : libbe.so [ TargetLibstdc++ ] ;'
        if (app/'Jamfile').read_text().splitlines().count(rule) != 1:
            raise ValueError('missing or duplicate manual command in app Jamfile')
        pkg = replace_once(pkg, '\t$(SYSTEM_BIN)\n\tconsoled\n',
                           '\t$(SYSTEM_BIN)\n\tn150_desktop_run\n\tconsoled\n')
    if re.search(r'n150[_-](?:render|buffer|media)', pkg, re.I):
        raise ValueError('duplicate render payload')
    entries = {}
    # These four dependencies already belong to the flat control stage.
    # Only an exact source match may stop the recursive include walk.
    shared = {
        'CandidateBootProfile.h', 'CandidateEngineOwner.h',
        'RenderTransaction.h', 'CopyPacket.h',
    }
    # Only these nested headers may be staged below the otherwise flat
    # module. Preserve their directory so that ../ resolves in the module.
    nested = {'rcs/RcsContext.h','rcs/RcsStage.h','rcs/IrisReceipts.h','rcs/RcsDrawGenerated.h','rcs/RcsTriangleData.h','rcs/RcsBlendData.h','rcs/RcsDepthData.h','rcs/RcsSharedData.h'}
    checked = set()
    pending = ['NativeRenderDriver.cpp', 'NativeRenderService.cpp',
               'LiveRender.h', 'LiveRender.inc']
    if desktop:
        pending = ['NativeRenderDriver.cpp','NativeRenderService.cpp','NativeFrameArena.cpp',
                   'NativeVcsEngine.cpp','FrameRing.cpp','NativeRcsWindow.cpp','NativeRcsGgtt.cpp',
                   'PinnedRcsMemory.cpp','rcs/RcsDrawGenerated.h','rcs/RcsTriangleData.h','rcs/RcsBlendData.h','rcs/RcsDepthData.h','rcs/RcsSharedData.h']
        if (target/'rcs').exists() or (target/'rcs').is_symlink():
            raise ValueError('unexpected RCS stage')
        shared.update({'MapPinnedPages.h','BcsCsb.h','GgttPlan.h','BcsDeviceState.h',
                       'GgttReservation.h','EngineTopology46d4.h','TransitionClock.h'})
        shared.update({'NativeCache.h','PrivatePpgtt.h','NativeTranslatedDma.h','VtdPredecessor.h',
                       'NativeVtdImage.h','PinnedCopyMemory.h','BcsRing.h','LargeBlt.h','VtdMapPlan.h'})
    while pending:
        name = pending.pop()
        if name in entries:
            continue
        # Media and HCP headers need a separate, flattened include map.
        # Add them only in desktop_stage above, never in the M2 control.
        if name in ('RenderMediaFile.h','NativeMediaDesktop.h','NativeMediaAuthority.h',
                    'NativeMediaPort.inc', 'NativeBoardAuthorities.h'):
            continue
        if name in ('NativeRcsFile.h','NativePeerSession.h','NativeRcsIrisPeer.h','NativeAuthorityPath.h') and not desktop:
            continue
        if desktop and name in nested:
            entries[name]=(BASE/name).read_text()
            if name=='rcs/RcsContext.h':
                pending.extend(['GgttPlan.h','rcs/RcsStage.h'])
            if name=='rcs/RcsStage.h':
                pending.append('PrivatePpgtt.h')
            continue
        if not re.fullmatch(r'[A-Za-z0-9_]+\.(h|inc|cpp)', name):
            raise ValueError('bad include ' + name)
        dest = target / name
        options = [d/name for d in (BASE/'kernel', BASE/'render', BASE) if (d/name).is_file()]
        if desktop and name=='N150AvcIdrProbe.h':
            options=[BASE/'media'/name]
        if len(options) != 1:
            raise ValueError('unknown service dependency ' + name)
        if name in shared:
            if (dest.is_symlink() or not dest.is_file()
                    or dest.read_bytes() != options[0].read_bytes()):
                raise ValueError('missing or stale shared dependency ' + name)
            checked.add(name)
            continue
        if dest.exists() or dest.is_symlink():
            raise ValueError('stale service ' + name)
        body = options[0].read_text()
        entries[name] = body
        pending.extend(re.findall(r'^\s*#\s*include\s+"([^"]+)"', body, re.M))
    define = '#define N150_JOINED_LIVE 1\n'
    if not desktop:
        entries['NativeRenderService.cpp'] = define + entries['NativeRenderService.cpp']
        entries['CandidateBootExercise.cpp'] = define + boot.read_text()
    entries['Jamfile'] = replace_once(jam.read_text(), '\tCandidateBootExercise.cpp\n',
        '\tCandidateBootExercise.cpp\n\tNativeRenderService.cpp\n') + (
        '\nKernelAddon <driver>n150_render : NativeRenderDriver.cpp ;\n')
    entries['Run002Module.cpp'] = '#include "NativeRenderService.h"\n' + replace_once(
        module.read_text(), '&gN150BootExercise.info,', '&gN150BootExercise.info,&gN150RenderService.info,')
    pkg = replace_once(pkg, '\t<driver>n150_run002\n', '\t<driver>n150_run002\n\t<driver>n150_render\n')
    if (tree/'src/servers/app/drawing/RenderAbi.h').read_bytes() != entries['RenderAbi.h'].encode():
        raise ValueError('client/driver ABI drift')
    extra = desktop_stage(tree,target,entries,checked) if desktop else {}
    if desktop and not nested <= entries.keys():
        raise ValueError('missing RCS ABI input')
    with manifest.open('x') as out:
        if desktop:
            for name in ('rcs', 'hevc', 'media'):
                (target/name).mkdir()
            (target/'media/gmmlib').mkdir()
            if 'NativeTileDefaults.cpp' in entries:
                (target/'media/libva').mkdir()
        for path, body in extra.items():
            path.write_text(body)
        for name, body in sorted(entries.items()):
            (target/name).write_text(body)
        package.write_text(pkg)
        for file in [package, *sorted(extra), *(target/name for name in sorted(entries.keys() | checked))]:
            print(hashlib.sha256(file.read_bytes()).hexdigest(), file.relative_to(tree), sep='  ', file=out)
    if desktop:
        print('LIVE_RENDER=desktop owner v8, service v7, media_port/v1, Iris owner, authorization required, frame ABI v1, GPU=NOT_RUN')
        return
    print('LIVE_RENDER=single boot owner, service v3, exclusive M2, desktop CPU fallback')


if __name__ == '__main__':
    if len(sys.argv) not in (3,4) or (len(sys.argv)==4 and sys.argv[3]!='--desktop'):
        raise SystemExit('usage: stage-live-service.py OS MANIFEST [--desktop]')
    stage(Path(sys.argv[1]), Path(sys.argv[2]), len(sys.argv)==4)
