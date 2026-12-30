#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Compile-only sibling of the staged desktop. No module or install rule."""
from pathlib import Path
import hashlib
import os
import re
import sys

BASE = Path(__file__).resolve().parents[1]
NAME = 'n150_private_controls'
PARENT = Path('src/add-ons/kernel/generic')
STAGE = 'n150_offscreen_review'
PREFIX = '#define N150_DESKTOP_MEDIA_FILE 1\n#define N150_DESKTOP_IRIS_PORT 1\n'
UNITS = {'File': 'NativeRenderDriver.cpp', 'Service': 'NativeRenderService.cpp',
         'Video': 'NativeVcsEngine.cpp'}
JAM = f'''SubDir HAIKU_TOP src add-ons kernel generic {NAME} ;
UsePrivateKernelHeaders ;
KernelMergeObject {NAME}.o :
    N150PrivateFile.cpp N150PrivateService.cpp N150PrivateOwners.cpp N150PrivateVideo.cpp
    ;
'''
OWNERS = '''// SPDX-License-Identifier: MIT
#define N150_DESKTOP_SESSION 1
#define N150_DESKTOP_RCS 1
#define N150_DESKTOP_IRIS 1
#define N150_DESKTOP_VCS 1
#include "NativeMediaDesktop.h"
#include "hevc/NativeHevcProbe.h"
#include "NativeMediaIssuer.h"
#include "NativeRcsIrisSession.h"
#include "NativeRcsIrisPeer.h"
#include "NativeIrisIssuer.h"
namespace n150_media {
// Relocatable qualification object only. No board record or worker supplied.
NativeMediaIssuer gN150Issuer;
MediaAuthority gN150IssuerTable=NativeMediaIssuer::table<gN150Issuer>();
bool compileMediaDelegation(const MediaReference& board,const NativeMediaIssuer::Results& samples,
    const MediaPermission& worker,bool withdraw)
{
    const auto& o=worker.offer;
    if (withdraw) return gN150Issuer.revoke(o.serial);
    if (!o.serial) return gN150Issuer.qualify(board,samples);
    return gN150Issuer.delegate(worker.publisher,worker.team,o.epoch,o.serial,o.profiles,o.width,o.height);
}
MediaFileProvider compileMediaOwner(NativeMediaDesktop::Policy& p)
{
    return NativeMediaDesktop::provider(p);
}
}
namespace n150_copy {
NativeIrisIssuer gN150IrisIssuer;
RcsIrisAuthority gN150IrisIssuerTable=NativeIrisIssuer::table<gN150IrisIssuer>();
bool compileIrisPeer(NativeRcsIrisPeer& peer,CandidateEngineOwner& owner,
    const RcsIrisPeerPolicy& policy,const n150_rcs_grant& gate)
{
    return peer.connect(owner,policy,gate);
}
bool compileIrisOwner(NativeRcsIrisSession& s,const RcsIrisSessionOwner& o,
    NativeRcsDesktop& d)
{
    return s.open(o,d);
}
}
'''


TILES = os.environ.get('N150_NATIVE_MESA') == '1' or bool(os.environ.get('N150_TILE_VA'))
LIVE = PREFIX + '#define N150_DESKTOP_LIVE_PORTS 1\n'
if TILES:
    LIVE += '#define N150_DESKTOP_TILE_FILE 1\n'


def control_headers(inputs):
    result = {}
    for name in ('kernel/NativeMediaDesktop.h', 'kernel/NativeMediaAuthority.h',
                 'kernel/NativeMediaIssuer.h', 'kernel/NativeIrisIssuer.h',
                 'kernel/NativeRcsIrisMeasurements.h', 'kernel/NativeBoardAuthorities.h',
                 'kernel/NativeMediaPort.inc', 'kernel/NativeVcsSelection.h',
                 'render/RenderMediaFile.h',
                 'media/gmmlib/LinearSurface.h'):
        short = name if name.startswith('media/') else Path(name).name
        if short in result:
            raise ValueError('mixed controls ' + short)
        result[short] = (BASE/name).read_text()
    # The Live tree flattens kernel/ and render/. Preserve the remaining
    # subdirectories and use the exact same staged headers for both users.
    for stem in ('HevcAddresses', 'HevcBatch', 'HevcHcp', 'HevcPrivateVm',
                 'HevcReadback', 'HevcStorage', 'NativeHevcDesktop', 'NativeHevcEngine',
                 'NativeHevcProbe', 'NativeHcpPolicy', 'NativeHcpQualification'):
        name = 'hevc/' + stem + '.h'
        def flatten(m):
            if m[1] not in inputs:
                raise ValueError('missing shared input ' + m[1])
            return '#include "../' + m[1] + '"'
        result[name] = re.sub(r'^#include "\.\./(?:kernel|render)/([A-Za-z0-9_]+\.h)"$',
                              flatten, (BASE/name).read_text(), flags=re.M)
    return result


def stage(tree, manifest):
    parent = tree / PARENT
    target = parent / NAME
    source = parent / STAGE
    jam = parent / 'Jamfile'
    if any(p.exists() or p.is_symlink() for p in (target, manifest)):
        raise ValueError('duplicate private stage')
    if source.is_symlink() or jam.is_symlink() or not source.is_dir():
        raise ValueError('unexpected module directory')
    body = jam.read_text()
    if NAME in body or body.count(f'SubInclude HAIKU_TOP src add-ons kernel generic {STAGE} ;') != 1:
        raise ValueError('unexpected parent Jamfile')
    inputs = {'Jamfile': JAM, 'N150PrivateOwners.cpp': PREFIX + OWNERS}
    for path in source.rglob('*'):
        if path.is_symlink():
            raise ValueError('linked input ' + str(path))
        if path.suffix in ('.h', '.inc'):
            inputs[path.relative_to(source).as_posix()] = path.read_text()
    for name in ('NativeRenderService.h', 'NativeRcsIrisSession.h', 'NativeRcsIrisPeer.h', 'NativeRcsIrisPort.h', 'NativeHcpStorage.h'):
        if inputs.get(name) != (BASE/'kernel'/name).read_text():
            raise ValueError('stale ' + name)
    for header in ('NativeMediaIssuer.h', 'NativeIrisIssuer.h', 'NativeRcsIrisMeasurements.h'):
        inputs[header] = (BASE/'kernel'/header).read_text()
    for name, origin in UNITS.items():
        src = (source/origin).read_text()
        expected = ''.join('#define N150_DESKTOP_' + role + ' 1\n'
                           for role in ('SESSION', 'RCS', 'VCS', 'IRIS'))
        if src != expected + LIVE + (BASE/'kernel'/origin).read_text():
            raise ValueError('stale ' + origin)
        inputs['N150Private' + name + '.cpp'] = PREFIX + expected + (BASE/'kernel'/origin).read_text()
    for name, value in control_headers(inputs).items():
        if inputs.get(name) != value:
            raise ValueError('stale live controls ' + name)
    target.mkdir()
    for name, value in inputs.items():
        dest = target / name
        dest.parent.mkdir(parents=True, exist_ok=True)
        dest.write_text(value)
    jam.write_text(body + f'\nSubInclude HAIKU_TOP src add-ons kernel generic {NAME} ;\n')
    with manifest.open('x') as out:
        for path in [jam, *(target/name for name in sorted(inputs))]:
            print(hashlib.sha256(path.read_bytes()).hexdigest(), path.relative_to(tree), sep='  ', file=out)
    print('PRIVATE_INPUTS', len(inputs), 'OBJECT_ONLY INSTALL=0 DEVICE=0')


if __name__ == '__main__':
    stage(Path(sys.argv[1]), Path(sys.argv[2]))
