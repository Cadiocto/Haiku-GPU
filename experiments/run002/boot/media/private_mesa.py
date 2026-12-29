# SPDX-License-Identifier: MIT
"""Same-revision native Mesa payload. Only the private client is a loader."""
import io
import os
from pathlib import Path
import re
import subprocess as sp
import tarfile
import tempfile

import probes

MESA = '236dab66a36e8976c4774f49ebf828bec17f6df1'
LIBDRM = '9f0c5d5f31e45fe6e41f219dee4e6b399b8877f6'
EGL, DRM = 'libEGL_n150.so.1', 'libdrm.so.2'
LIBS = (EGL, DRM)
# loadEgl() resolves every core client entry point before eglInitialize().
# Video-only entry points are outside the offscreen client's dispatch.
CLIENT_EGL = {
    'eglBindAPI', 'eglChooseConfig', 'eglCreateContext', 'eglCreatePbufferSurface',
    'eglDestroyContext', 'eglDestroySurface', 'eglGetCurrentContext', 'eglGetCurrentDisplay',
    'eglGetError', 'eglGetPlatformDisplay', 'eglGetProcAddress', 'eglInitialize',
    'eglMakeCurrent', 'eglQueryString', 'eglReleaseThread', 'eglTerminate',
}
# intel_ioctl dispatches directly through ioctl. These are libdrm entry
# points actually used by egl_haiku and the Haiku Iris i915 winsys.
DRM_IMPORTS = {'drmGetVersion', 'drmFreeVersion', 'drmHaikuMmap', 'drmHaikuMunmap'}
HEADERS = ('IrisNode.h', 'IrisReceipts.h')
ARCHIVES = {
    'mesa-licenses.tar.gz': (MESA, ('mesa/licenses/MIT', 'mesa/docs/license.rst')),
    'libdrm-source.tar.gz': (LIBDRM, ('libdrm/xf86drm.c', 'libdrm/include/drm/drm_haiku.h')),
}
FILES = ('MESA.sha256', 'inputs.txt', 'result.txt', 'haiku-egl.patch',
         *HEADERS, *ARCHIVES, *('lib/'+name for name in LIBS))


def enabled():
    profile = os.environ.get('N150_NATIVE_MESA', '0')
    if profile not in ('0', '1'):
        raise ValueError('N150_NATIVE_MESA must be 0 or 1')
    return profile == '1'


def verify_elf(data, leaf, temp, va):
    va.require(leaf in LIBS and data[:7] == b'\x7fELF\x02\x01\x01'
               and data[16:20] == b'\x03\0>\0', 'wrong Mesa ABI '+leaf)
    image = va.closure.read_image(data, leaf, temp)
    listing = sp.check_output(['readelf', '-WldV', temp], text=True, env={'LC_ALL': 'C'})
    va.require(not re.search(r'\((TEXTREL|RUNPATH|RPATH|FILTER|AUXILIARY|AUDIT|DEPAUDIT)\)|'
                             r'\bTEXTREL\b|\bRWE\b|\bGLIBC_', listing), 'unsafe load '+leaf)
    needed = set(image.needed)
    allowed = {va.ROOT, va.CPP, va.GCC, 'libnetwork.so'}
    required = {va.ROOT}
    if leaf == EGL:
        required |= {DRM, 'libbe.so'}
        allowed |= required
        exports = CLIENT_EGL
        for symbol in (b'eglRenkuIrisCurrentDeviceV1', b'eglRenkuIrisRcsReceiptV1'):
            va.require(symbol+b'\0' in data, 'missing private EGL query')
        imports = {s.partition('@')[0] for s in image.imports}
        va.require(DRM_IMPORTS <= imports, ('missing Mesa DRM backend', DRM_IMPORTS-imports))
    else:
        exports = {'drmIoctl'} | DRM_IMPORTS
    va.require(image.soname == leaf and not image.search and required <= needed <= allowed
               and len(needed) == len(image.needed), (leaf, 'dependency mismatch', image.needed))
    va.require(exports <= image.exports, (leaf, 'missing exports', exports-image.exports))
    return image


def verify_inputs(data, candidate, va):
    lines = data.decode().splitlines()
    va.require(re.fullmatch('[0-9a-f]{40}', candidate)
               and lines[:3] == ['CANDIDATE='+candidate, 'RENKUOS='+va.OS_PIN, 'COMPILER='+va.IMAGE]
               and lines[4:6] == ['libdrm='+LIBDRM, 'mesa='+MESA] and len(lines) == 12,
               'Mesa provenance')
    files = ('haiku_devel.hpkg', 'libroot.so', 'libbe.so', 'libnetwork.so',
             'libposix_error_mapper.a', 'mesa_clc', 'vtn_bindgen2')
    for line, name in zip(lines[3:4]+lines[6:], files):
        va.require(re.fullmatch(r'[0-9a-f]{64}  /.+/'+re.escape(name), line), 'Mesa input '+name)


def check_drm(egl, drm, va):
    # Verify the actual pair before staging. The backend check above only
    # identifies the minimum set of entry points, not all relocated imports.
    imports = {s for s in egl.imports if s.startswith('drm')}
    missing = imports - drm.exports
    va.require(not missing, ('unresolved private DRM imports', sorted(missing)))
    versions = egl.versions.get(DRM, set()) - drm.provides
    va.require(not versions, ('missing private DRM versions', sorted(versions)))
    print('MESA_DRM_IMPORTS=%d PROVIDER=%s' % (len(imports), DRM))


def collect(components, candidate, clients, va):
    base = components/'native-mesa'
    if not base.exists() and components.name == 'native-components':
        base = components.parent/'native-mesa'
    va.require(base.is_dir() and not base.is_symlink() and not (base/'lib').is_symlink(),
               'missing or linked native-mesa')
    fields = probes.files(base, FILES[0], FILES[1:], va)
    verify_inputs(fields['inputs.txt'], candidate, va)
    va.require(fields['result.txt'].splitlines() == [b'NATIVE_MESA_BUILD=PASS',
               b'TARGET=Haiku-x86_64', b'IRIS_LOAD=NOT_RUN', b'IRIS_HW=NOT_RUN'], 'Mesa result')
    for name in HEADERS:
        va.require(fields[name] == va.regular(va.BOOT.parent/'rcs'/name), 'Mesa ABI drift '+name)
    for name, (pin, files) in ARCHIVES.items():
        with tarfile.open(fileobj=io.BytesIO(fields[name]), mode='r:gz') as archive:
            va.require(archive.pax_headers.get('comment') == pin, 'archive pin '+name)
            for path in files:
                obj = archive.getmember(path)
                va.require(obj.isfile() and obj.size, 'archive contents '+path)
    client = clients[va.BASE+probes.IRIS]
    va.require(all(flag+b'\0' in client for flag in (b'--verify-loader', b'--software')) and all(
        ('/boot/system/'+va.BASE+name+'\0').encode() in client for name in LIBS),
        'native client without loader or software check')
    images = {}
    with tempfile.TemporaryDirectory() as work:
        for lib in LIBS:
            images[lib] = elf = verify_elf(fields[lib], lib, Path(work)/'target', va)
            print('MESA_ELF', lib, va.sha(fields[lib]), 'NEEDED='+','.join(elf.needed))
    check_drm(images[EGL], images[DRM], va)
    payload = {va.BASE+name: fields[name] for name in (*LIBS, *ARCHIVES, *HEADERS, 'haiku-egl.patch')}
    payload[va.BASE+'mesa-inputs.txt'] = fields['inputs.txt']
    va.require(not clients.keys() & payload.keys(), 'Mesa payload collision')
    print('PRIVATE_MESA=PASS SOURCE='+candidate+' TARGET_EXECUTION=0 IRIS_HW=NOT_RUN')
    return payload


def routes(tree, owners, va):
    client = va.BASE + probes.IRIS
    va.require({'dlopen', 'dlsym', 'dladdr', 'dlclose', 'setenv'} <=
               {s.partition('@')[0] for s in tree.images[client].imports}, 'missing loader check')
    for lib in LIBS:
        path = va.BASE + lib
        va.require(owners.get(path) == 'haiku' and tree.files.get(path) == 0o755
                   and tree.provider(client, lib, client) == path, 'unisolated '+lib)
    va.require(tree.provider(va.BASE+EGL, DRM, client) == va.BASE+DRM, 'wrong Mesa DRM')
    check_drm(tree.images[va.BASE+EGL], tree.images[va.BASE+DRM], va)
    va.require(not tree.resolve('/boot/system/lib/'+EGL), 'global N150 EGL')
    print('PRIVATE_MESA_ROUTES=PASS GLOBAL_EGL_CHANGES=0 IRIS_HW=NOT_RUN')
