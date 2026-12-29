#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Host regressions for opt-in native Mesa staging. No execution of target ELF."""
import io
import os
import re
from pathlib import Path
import subprocess as sp
import sys
import tarfile
import tempfile
from unittest.mock import patch
import zipfile

import download
import guest_probes as guest
import private_va as va
import private_mesa as mesa

TAG = 'a' * 40


def reject(fn, *args):
    try:
        fn(*args)
    except ValueError:
        return
    raise AssertionError('unexpected acceptance by '+fn.__name__)


def reports():
    with patch.dict(os.environ, {'N150_NATIVE_MESA': '1'}):
        assert mesa.enabled()
    with patch.dict(os.environ, {'N150_NATIVE_MESA': 'true'}):
        reject(mesa.enabled)
    for profile in (False, True):
        lines = [guest.build_tag(TAG)]
        for name, args, status, output in guest.checks(profile):
            lines.extend(['probe='+name, *output, f'end={name} rc={status}'])
        report = ('\n'.join(lines+['probes=complete', ''])).encode()
        guest.validate(report, TAG, profile)
        reject(guest.validate, report, TAG, not profile)
        hook = guest.block(TAG, profile)
        assert (b'--verify-loader' in hook) == profile and (b'--require-iris' in hook) != profile
        sp.run(['/bin/sh', '-n'], input=hook, check=True)
        assert hook.count(b'--software') == int(profile) and b'--compute-iris' not in hook
        assert hook.count(b'--check-texture-images') == int(profile)
        if profile:
            assert hook.index(b'--verify-loader') < hook.index(b'--software') < hook.index(b'--check-texture-images')
            assert len(guest.checks(profile)) == 6
            assert report.count(b'exact_bytes=6534') == 1
            for key in (b'independent_contexts=4', b'images=8', b'R8UI,RG8UI,R16UI,RG16UI',
                        b'exact_bytes=6534', b'updates=4', b'after_destroy=8', b'rejected=24',
                        b'cpu_upload=1', b'cpu_readback=1'):
                assert report.count(key) == 1
                reject(guest.validate, report.replace(key, b'wrong'), TAG, profile)
            # Do not let a historical 5-probe report qualify this build.
            first = report.rindex(b'probe=iris-client')
            last = report.index(b'probes=complete', first)
            reject(guest.validate, report[:first]+report[last:], TAG, profile)
            reject(guest.validate, report[:last]+report[first:], TAG, profile)
            for field in (b'MESA_LINK=PASS', b'EGL=private', b'DRM=private',
                          b'CONTEXT=none', b'GPU=NOT_RUN', b'iris-client rc=0',
                          b'adapter=softpipe', b'exact_pixels=35840', b'resizes=6',
                          b'rcs_receipts=NOT_RUN', b'scanout=NOT_RUN'):
                reject(guest.validate, report.replace(field, b'x'), TAG, profile)


def compile_library(work, name, body, depends=()):
    # Synthetic ELF with controlled DT_NEEDED and real relocations.
    compiler = os.environ.get('CC', 'cc')
    sp.run([compiler, '-fPIC', '-shared', '-nostdlib', '-x', 'c', '-', '-x', 'none',
            '-Wl,-soname,'+name, '-L'+str(work), '-Wl,--no-as-needed',
            *['-l:'+dep for dep in depends], '-o', work/name], input=body.encode(), check=True)
    return (work/name).read_bytes()


def archive(pin, contents):
    raw = io.BytesIO()
    with tarfile.open(fileobj=raw, mode='w:gz', pax_headers={'comment': pin}) as t:
        for path in contents:
            obj = tarfile.TarInfo(path)
            obj.size = 1
            t.addfile(obj, io.BytesIO(b'x'))
    return raw.getvalue()


def fixtures(work):
    compile_library(work, va.ROOT, 'int os;')
    compile_library(work, 'libbe.so', 'int kit;')
    drm = compile_library(work, mesa.DRM, '''
        void drmIoctl(void) {}
        void drmFreeDevice(void) {}
        void drmGetVersion(void) {}
        void drmFreeVersion(void) {}
        void drmHaikuMmap(void) {}
        void drmHaikuMunmap(void) {}
    ''', [va.ROOT])
    header = (va.BOOT.parent/'rcs/IrisClientApi.h').read_text()
    dispatch = header.split('#define N150_EGL_CALLS(X)', 1)[1].split('N150_VIDEO_EGL(X)', 1)[0]
    exports = set(re.findall(r'X\((egl\w+)\)', dispatch))
    assert exports == mesa.CLIENT_EGL
    entry_points = ''.join('void '+name+'(void) {}\n'
                           for name in sorted(exports-{'eglGetProcAddress'}))
    egl = compile_library(work, mesa.EGL, entry_points + '''
        extern void drmGetVersion(void), drmFreeVersion(void);
        extern void drmHaikuMmap(void), drmHaikuMunmap(void);
        extern void drmFreeDevice(void);
        void eglGetProcAddress(void) {
            drmGetVersion(); drmFreeVersion();
            drmHaikuMmap(); drmHaikuMunmap();
            drmFreeDevice();
        }
        char *query[] = {"eglRenkuIrisCurrentDeviceV1", "eglRenkuIrisRcsReceiptV1"};
    ''', [va.ROOT, 'libbe.so', mesa.DRM])
    sdk = ['0'*64+'  /work/'+name for name in ('haiku_devel.hpkg', 'libroot.so',
           'libbe.so', 'libnetwork.so', 'libposix_error_mapper.a', 'mesa_clc', 'vtn_bindgen2')]
    inputs = ['CANDIDATE='+TAG, 'RENKUOS='+va.OS_PIN, 'COMPILER='+va.IMAGE, sdk[0],
              'libdrm='+mesa.LIBDRM, 'mesa='+mesa.MESA, *sdk[1:]]
    values = {'lib/'+mesa.EGL: egl, 'lib/'+mesa.DRM: drm,
              'inputs.txt': '\n'.join(inputs).encode(), 'haiku-egl.patch': b'patch',
              'result.txt': b'NATIVE_MESA_BUILD=PASS\nTARGET=Haiku-x86_64\n'
                            b'IRIS_LOAD=NOT_RUN\nIRIS_HW=NOT_RUN\n'}
    for name in mesa.HEADERS:
        values[name] = (va.BOOT.parent/'rcs'/name).read_bytes()
    for name, args in mesa.ARCHIVES.items():
        values[name] = archive(*args)
    manifest = ''.join(va.sha(data)+'  '+name+'\n' for name, data in values.items())
    values['MESA.sha256'] = manifest.encode()
    assert set(values) == set(mesa.FILES)
    raw = io.BytesIO()
    with zipfile.ZipFile(raw, 'w') as z:
        for name, data in values.items():
            z.writestr('native-mesa/'+name, data)
        for name in ('BUILD.txt', *va.probes.COMPONENTS):
            z.writestr('native-components/'+name, b'x')
        for name in va.probes.CLIENT:
            z.writestr('native-iris/'+name, b'x')
        for name in (*va.NAMES, *va.LICENSES, 'MEDIA.sha256', 'inputs.txt', 'config.h',
                     'config_components.h', 'PLAYER.sha256', 'MediaPlayer',
                     'MediaPlayer-source.tar.gz', 'PLAYER-SOURCES.sha256', 'DECODER.sha256',
                     'ffmpeg-plugin', 'ffmpeg-plugin-source.tar.gz', 'DECODER-SOURCES.sha256'):
            z.writestr('native-components/media/'+name, b'x')
        z.writestr('native-mesa/lib/unrequested', b'x')
    data = raw.getvalue()
    download.extract(data, va.sha(data), work/'control', True)
    assert not (work/'control/native-mesa').exists()
    root = work/'selected'
    download.extract(data, va.sha(data), root, True, True)
    assert not (root/'native-mesa/lib/unrequested').exists()
    clients = {va.BASE+va.probes.IRIS: b'--verify-loader\0--software\0'+b''.join(
        (guest.BASE+lib+'\0').encode() for lib in mesa.LIBS)}
    exercise(root, TAG, clients, work)
    # A self-consistent manifest can still describe mismatched builds.
    # Remove one export outside the four mandatory backend entry points.
    lib = root/'native-mesa/lib'/mesa.DRM
    broken = drm.replace(b'drmFreeDevice', b'badFreeDevice')
    assert broken != drm
    mesa.verify_elf(broken, mesa.DRM, work/'individual', va)
    lib.write_bytes(broken)
    index = root/'native-mesa/MESA.sha256'
    index.write_text(manifest.replace(va.sha(drm), va.sha(broken)))
    reject(mesa.collect, root, TAG, clients, va)
    index.write_text(manifest)
    lib.write_bytes(drm)
    for file in mesa.FILES[1:]:
        p = root/'native-mesa'/file
        p.write_bytes(values[file]+b'!')
        reject(mesa.collect, root, TAG, clients, va)
        p.write_bytes(values[file])
    for key in ('CANDIDATE=', mesa.MESA, mesa.LIBDRM, va.OS_PIN, va.IMAGE, 'libroot.so'):
        reject(mesa.verify_inputs, values['inputs.txt'].replace(key.encode(), b'X'), TAG, va)


def exercise(root, tag, clients, work):
    payload = mesa.collect(root, tag, clients, va)
    reject(mesa.collect, root, '0'*40, clients, va)
    reject(mesa.collect, root, tag, {va.BASE+va.probes.IRIS: b'x'}, va)
    reject(va.libraries, {va.BASE+mesa.DRM: b'x'})
    assert len(va.aliases(payload)) == 5 and len(va.aliases({})) == 3
    assert va.package_jam({va.ADDON: b'x', **payload}).count(
        'AddSymlinkToPackage data n150-va lib') == 5
    tree = va.closure.Tree()
    owners = {}
    app = va.BASE + va.probes.IRIS
    for option in (b'--verify-loader', b'--software'):
        reject(mesa.collect, root, tag, {app: clients[app].replace(option, b'!')}, va)
    tree.images[app] = va.closure.Image(imports={'dlopen', 'dlsym', 'dladdr', 'dlclose', 'setenv'})
    for name in mesa.LIBS:
        path = va.BASE+name
        data = payload[path]
        tree.images[path] = mesa.verify_elf(data, name, work/'elf', va)
        owners[path] = 'haiku'
        tree.files[path] = 0o755
        for bad in (data[:18]+b'xx'+data[20:], data.replace(b'libroot.so', b'libfake.so')):
            reject(mesa.verify_elf, bad, name, work/'bad', va)
        for symbol in mesa.DRM_IMPORTS | ({'drmIoctl'} if name == mesa.DRM else mesa.CLIENT_EGL):
            original = symbol.encode()
            bad = data.replace(original, b'X'+original[1:])
            assert bad != data
            reject(mesa.verify_elf, bad, name, work/'bad', va)
    for link, dest in va.aliases(payload).items():
        tree.links['/boot/system/'+link] = dest
    mesa.routes(tree, owners, va)
    egl = tree.images[va.BASE+mesa.EGL]
    with patch.dict(egl.versions, {mesa.DRM: {'DRM_MISSING'}}):
        reject(mesa.routes, tree, owners, va)
        reject(mesa.check_drm, egl, tree.images[va.BASE+mesa.DRM], va)
    egl.imports.add('drmGetVersion@DRM_MISSING')
    reject(mesa.routes, tree, owners, va)
    egl.imports.remove('drmGetVersion@DRM_MISSING')
    tree.images[app].imports.remove('setenv')
    reject(mesa.routes, tree, owners, va)
    tree.images[app].imports.add('setenv')
    tree.links[guest.BASE+'lib/'+mesa.DRM] = '../'+mesa.EGL
    reject(mesa.routes, tree, owners, va)


if __name__ == '__main__':
    reports()
    with tempfile.TemporaryDirectory() as temp:
        work = Path(temp)
        fixtures(work)
        if len(sys.argv) > 1:
            root, sha = Path(sys.argv[1]).resolve(), sys.argv[2]
            clients = va.probes.collect(root, sha, va)
            assert b'--check-texture-images\0' in clients[va.BASE+va.probes.IRIS]
            exercise(root, sha, clients, work)
    print('MESA_HOST=PASS FIXTURES=1 NATIVE_ARTIFACT=%d TARGET_EXECUTION=0 QEMU=NOT_RUN'
          % (len(sys.argv) > 1))
