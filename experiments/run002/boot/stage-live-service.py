#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Extend the already verified control tree. Keep Jamfile.bcs0 unchanged."""
from pathlib import Path
import hashlib
import re
import sys

BASE = Path(__file__).resolve().parents[1]
MODULE = Path('src/add-ons/kernel/generic/n150_offscreen_review')


def replace_once(body, before, after):
    if body.count(before) != 1:
        raise ValueError('missing or duplicate staging anchor ' + before)
    return body.replace(before, after)


def stage(tree, manifest):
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
    if re.search(r'n150[_-](?:render|buffer|media)', pkg, re.I):
        raise ValueError('duplicate render payload')
    entries = {}
    # These four dependencies already belong to the flat control stage.
    # Only an exact source match may stop the recursive include walk.
    shared = {
        'CandidateBootProfile.h', 'CandidateEngineOwner.h',
        'RenderTransaction.h', 'CopyPacket.h',
    }
    checked = set()
    pending = ['NativeRenderDriver.cpp', 'NativeRenderService.cpp',
               'LiveRender.h', 'LiveRender.inc']
    while pending:
        name = pending.pop()
        if name in entries:
            continue
        if not re.fullmatch(r'[A-Za-z0-9_]+\.(h|inc|cpp)', name):
            raise ValueError('bad include ' + name)
        dest = target / name
        options = [d/name for d in (BASE/'kernel', BASE/'render', BASE) if (d/name).is_file()]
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
    with manifest.open('x') as out:
        for name, body in sorted(entries.items()):
            (target/name).write_text(body)
        package.write_text(pkg)
        for file in [package, *(target/name for name in sorted(entries.keys() | checked))]:
            print(hashlib.sha256(file.read_bytes()).hexdigest(), file.relative_to(tree), sep='  ', file=out)
    print('LIVE_RENDER=single boot owner, service v3, exclusive M2, desktop CPU fallback')


if __name__ == '__main__':
    stage(Path(sys.argv[1]), Path(sys.argv[2]))
