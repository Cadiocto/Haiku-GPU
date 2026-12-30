#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Use the Live ELF reader on individual component outputs, before packaging."""
from pathlib import Path
import sys
import tempfile

sys.path.insert(0, str(Path(__file__).resolve().parents[2]/'experiments/run002/boot/media'))
import private_mesa as mesa
import private_va as va
import probes


def client(path, tmp):
    data = va.regular(path)
    probes.verify(probes.IRIS, data, tmp, va)
    image = va.closure.read_image(data, probes.IRIS, tmp)
    imports = {s.partition('@')[0] for s in image.imports}
    missing = {'dlopen', 'dlsym', 'dladdr', 'dlclose', 'setenv'} - imports
    va.require(not missing, ('missing client imports', missing))
    for arg in ('--verify-loader', '--software', '--compute-software', '--compute-iris',
                '--texture-software', '--texture-iris', '--triangle-software', '--triangle-iris',
                '--blend-software', '--blend-iris', '--depth-software', '--depth-iris',
                '--check-texture-images', 'glEGLImageTargetTexStorageEXT', 'eglCreateImageKHR', 'eglDestroyImageKHR',
                'glBindBufferRange', 'glDispatchCompute', 'glMemoryBarrier',
                *('/boot/system/'+va.BASE+lib for lib in mesa.LIBS)):
        va.require(arg.encode()+b'\0' in data, 'missing private client entry '+arg)
    va.require(b'texture_frames=32 exact_pixels=524288 panel_frames=4 panel_pixels=%u nv12=2 p010=2 '
               in data, 'missing full-panel NV12/P010 texture workload')
    print('IRIS_CLIENT_ELF=PASS TARGET_EXECUTION=0')


def libraries(path, tmp):
    egl, drm = (mesa.verify_elf(va.regular(path/lib), lib, tmp, va) for lib in mesa.LIBS)
    # The loader calls the two private functions through eglGetProcAddress.
    # Neither their lookup keys nor their C implementations are public ABI.
    exposed = {s for s in egl.exports if s.startswith(('renku_iris_', 'eglRenkuIris'))}
    va.require(not exposed, ('private EGL query exported', exposed))
    required = {s.partition('@')[0] for s in egl.imports if s.startswith('drm')}
    va.require(required <= drm.exports, ('unresolved libdrm imports', required - drm.exports))
    print('IRIS_LIBRARY_ELF=PASS EGL_CALLS=%d DRM_IMPORTS=%d TARGET_EXECUTION=0' %
          (len(mesa.CLIENT_EGL), len(required)))


if __name__ == '__main__':
    if len(sys.argv) != 3 or sys.argv[1] not in ('client', 'libraries'):
        sys.exit('usage: check-native.py {client ELF|libraries DIRECTORY}')
    with tempfile.TemporaryDirectory() as work:
        check = client if sys.argv[1] == 'client' else libraries
        check(Path(sys.argv[2]), Path(work)/'image.elf')
