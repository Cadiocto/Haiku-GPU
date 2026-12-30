#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Run the real loader branch against host-only DSOs and an isolated stat root."""
from contextlib import redirect_stdout
import io
import json
import os
from pathlib import Path
import re
import runpy
import shutil
import subprocess as sp
import sys

root = Path(sys.argv[1]).resolve() / 'loader'
root.mkdir()
other = root/'other'
other.mkdir()
src = Path('experiments/run002/rcs')
drm = 'libdrm.so.2'
egl = 'libEGL_n150.so.1'


def shared(leaf, text, *args):
    sp.run([os.environ.get('CC', 'cc'), '-fPIC', '-shared', '-Wl,-soname,'+leaf, '-x', 'c', '-',
            *args, '-o', root/leaf], input=text.encode(), check=True)


shared(drm, 'void drmIoctl(void) {}')
(other/drm).write_bytes((root/drm).read_bytes())
dispatch = set(re.findall(r'X\((egl\w+)\)', (src/'IrisClientApi.h').read_text()))
body = ''.join('void '+name+'(void) {}\n'
               for name in sorted(dispatch-{'eglGetProcAddress', 'eglGetCurrentContext'}))
body += '''
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
void *eglGetCurrentContext(void) { return NULL; }
typedef void (*_EGLProc)(void);
#define RETURN_EGL_SUCCESS(display, value) return (value)
#define PRIVATE __attribute__((visibility("hidden")))
PRIVATE uint32_t renku_iris_current_device_v1(void) { return getenv("WRONG_DEVICE") != NULL; }
PRIVATE uint32_t renku_iris_rcs_receipt_v1(void *p, uint32_t n) { return getenv("FAKE_RECEIPT") != NULL; }
_EGLProc eglGetProcAddress(const char *procname) {
    if (getenv("NO_PROC") && !strcmp(procname, "eglRenkuIrisRcsReceiptV1")) return NULL;
#include "entry.inc"
    return NULL;
}
'''
shared(egl, body, '-I'+str(root.parent), '-L'+str(root), '-Wl,--no-as-needed', '-l:'+drm)
(other/egl).write_bytes((root/egl).read_bytes())
wrapper = root/'root.cpp'
wrapper.write_text('''
#include <sys/stat.h>
#include <cstring>
extern "C" int __real_stat(const char*, struct stat*);
extern "C" int __wrap_stat(const char* path, struct stat* info) {
    constexpr char prefix[] = "/boot/system/data/n150-va/";
    if (!std::strncmp(path,prefix,sizeof(prefix)-1)) path+=sizeof(prefix)-1;
    return __real_stat(path,info);
}
''')
client = root/'client'
sp.run([*sys.argv[2:], src/'iris-client.cpp', wrapper, '-Wl,--wrap=stat', '-ldl', '-o', client],
       check=True)
standalone = root/'standalone'
prefix = root/'private "lib"'
prefix.symlink_to(root/'cpu', target_is_directory=True)
sp.run([*sys.argv[2:], '-DN150_IRIS_LIBDIR='+json.dumps(str(prefix)+'/'), src/'iris-client.cpp',
        '-ldl', '-o', standalone], check=True)


def check(ok, *directories, **flags):
    env = {**os.environ, **flags, 'LD_LIBRARY_PATH': ':'.join(str(p) for p in directories)}
    result = sp.run([client, '--verify-loader'], cwd=root, env=env, text=True, capture_output=True)
    label = 'PASS' if ok else 'FAIL'
    expected = f'N150_MESA_LINK={label} EGL=private DRM=private CONTEXT=none GPU=NOT_RUN\n'
    assert (result.returncode, result.stdout, result.stderr) == (int(not ok), expected, ''), result


check(True, root)
check(False, root, WRONG_DEVICE='1')
check(False, root, FAKE_RECEIPT='1')
check(False, root, NO_PROC='1')
check(False, other, root)
(other/egl).unlink()
check(False, other, root)
print('PASS native loader control, 2 substituted DSOs, 3 private ABI refusals, HOST_FIXTURE=1 GPU=NOT_RUN')

# Exercise all private guest commands in order, against the same pair
# of images. Keep the fixture drm out of the host software GL search path.
sys.path.insert(0, str(src.parent/'boot/media'))
import guest_probes as guest
import test_private_mesa as fixture

# Give the component checks real relocations and the same staged proc table.
# These ELF files only model the Haiku dependencies and are never executed.
native = runpy.run_path(str(Path(__file__).with_name('check-native.py')))
abi = root/'abi'
abi.mkdir()
for name in ('libroot.so', 'libstdc++.so.6', 'libbe.so'):
    fixture.compile_library(abi, name, 'int unused;')
sample = abi/'iris-client'
sp.run([*sys.argv[2:], '-fno-sanitize=all', '-fno-exceptions', '-fno-rtti',
        '-fPIC', '-shared', '-nostdlib', src/'iris-client.cpp', '-L'+str(abi),
        '-Wl,--no-as-needed', '-l:libroot.so', '-l:libstdc++.so.6', '-o', sample], check=True)
tmp = abi/'readelf'
with redirect_stdout(io.StringIO()):
    native['client'](sample, tmp)
    compiled = sample.read_bytes()
    for token in (b'setenv', b'--compute-iris', b'glDispatchCompute', b'--verify-loader',
                  b'--texture-iris', b'--texture-software',
                  b'--check-texture-images', b'glEGLImageTargetTexStorageEXT', b'eglCreateImageKHR', b'eglDestroyImageKHR'):
        sample.write_bytes(compiled.replace(token, b'X'+token[1:]))
        fixture.reject(native['client'], sample, tmp)
symbols = sorted(fixture.mesa.DRM_IMPORTS)
fixture.compile_library(abi, drm, ''.join('void '+s+'(void) {}\n'
                        for s in symbols+['drmIoctl']), ['libroot.so'])
mock = body.replace('#include "entry.inc"', (root.parent/'entry.inc').read_text())
mock += ''.join('extern void '+s+'(void);\n' for s in symbols)
mock += 'void (*drm_uses[])(void) = {' + ','.join(symbols) + '};\n'
deps = ['libroot.so', 'libbe.so', drm]
fixture.compile_library(abi, egl, mock, deps)
with redirect_stdout(io.StringIO()):
    native['libraries'](abi, tmp)
for broken in (mock.replace('visibility("hidden")', 'visibility("default")'),
               mock + 'extern void drmUnknown(void); void call(void) { drmUnknown(); }'):
    fixture.compile_library(abi, egl, broken, deps)
    fixture.reject(native['libraries'], abi, tmp)
print('PASS component ELF checks, 12 refusals, HOST_FIXTURE=1 TARGET_EXECUTION=0')

cpu = root/'cpu'
cpu.mkdir()
host_drm = sp.check_output([os.environ.get('CC', 'cc'), '-print-file-name='+drm], text=True)
(cpu/drm).symlink_to(Path(host_drm.strip()).resolve(strict=True))
shared(egl, '''
#define _GNU_SOURCE
#include <dlfcn.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
static uint32_t device(void) { return getenv("WRONG_DEVICE") ? 0x808646d4u : 0; }
static uint32_t receipt(void *p, uint32_t n) { return getenv("FAKE_RECEIPT") != NULL; }
static const unsigned char *(*real_string)(unsigned);
static const unsigned char *get_string(unsigned pname) {
    if (pname == 0x1f00 && getenv("BAD_VENDOR")) return (const unsigned char *)"Intel";
    if (pname == 0x1f01 && getenv("BAD_RENDERER")) return (const unsigned char *)"swrast";
    return real_string(pname);
}
static void (*real_get)(unsigned, int *);
static void get(unsigned pname, int *out) {
    real_get(pname, out);
    if (pname == 0x821b && getenv("BAD_VERSION")) *out = 2;  /* GL_MAJOR_VERSION */
    if (pname == 0x821c && getenv("GL42")) *out = 2;  /* GL_MINOR_VERSION */
    if (pname == 0x9126 && getenv("BAD_PROFILE")) *out = 2;  /* COMPATIBILITY */
}
void *eglGetProcAddress(const char *name) {
    if (!strcmp(name, "eglRenkuIrisCurrentDeviceV1")) return device;
    if (!strcmp(name, "eglRenkuIrisRcsReceiptV1")) return getenv("NO_PROC") ? NULL : receipt;
    void *(*next)(const char *) = dlsym(RTLD_NEXT, "eglGetProcAddress");
    if (next && !strcmp(name, "glGetString")) {
        real_string = next(name);
        return real_string ? get_string : NULL;
    }
    if (next && !strcmp(name, "glGetIntegerv")) {
        real_get = next(name);
        return real_get ? get : NULL;
    }
    return next ? next(name) : NULL;
}
''', '-Wl,--no-as-needed', '-l:libEGL.so.1', '-l:'+drm, '-ldl')
(root/egl).rename(cpu/egl)


def exercise(args, code, output, **flags):
    # The guest client must override a conflicting renderer before opening EGL.
    env = {**os.environ, 'LD_LIBRARY_PATH': str(cpu), 'MESA_SHADER_CACHE_DISABLE': 'true',
           'GALLIUM_DRIVER': 'llvmpipe', 'LIBGL_ALWAYS_SOFTWARE': '1', **flags}
    result = sp.run([client, *args], cwd=cpu, env=env, text=True, capture_output=True)
    assert (result.returncode, result.stdout, result.stderr) == (
        code, '\n'.join(output)+'\n', ''), (flags, result)


iris = [row for row in guest.checks(True) if row[0] == guest.probes.IRIS]
assert [args for _, args, _, _ in iris] == [('--verify-loader',), ('--software',),
                                         ('--check-texture-images',)]
for _, args, code, output in iris:
    exercise(args, code, output)
    env = {**os.environ, 'LD_LIBRARY_PATH': str(cpu), 'MESA_SHADER_CACHE_DISABLE': 'true'}
    result = sp.run([standalone, *args], cwd=other, env=env, text=True, capture_output=True)
    assert (result.returncode, result.stdout, result.stderr) == (
        code, '\n'.join(output)+'\n', ''), result
for flag in ('WRONG_DEVICE', 'FAKE_RECEIPT', 'NO_PROC', 'BAD_VENDOR', 'BAD_RENDERER'):
    for mode in ('--software', '--check-texture-images'):
        exercise((mode,), 77, ('UNSUPPORTED stage=softpipe-unavailable',), **{flag: '1'})
for flag in ('BAD_VERSION', 'BAD_PROFILE'):
    exercise(('--software',), 77, ('UNSUPPORTED stage=gl-context-33',), **{flag: '1'})
exercise(('--require-iris',), 77, ('UNSUPPORTED stage=software-renderer',), GALLIUM_DRIVER='softpipe')
exercise(('--compute-iris',), 77, ('UNSUPPORTED stage=gl-context-43',), GL42='1')
print('PASS guest loader, softpipe and EGLImage output, 14 refusals, HOST_FIXTURE=1 GPU=NOT_RUN')

# The CI client fetches the complete set of sources in mesa.git. The older
# recovery kit has only Khronos headers and the EGL frontend.
if os.environ.get('KHRONOS_HEADERS'):
    checkout = Path(os.environ['KHRONOS_HEADERS']).parent
    screen = 'src/gallium/drivers/iris/iris_screen.c'
    if (checkout/screen).is_file():
        mesa = root/'mesa'
        for line in (src/'mesa.git').read_text().splitlines():
            _, path = line.split()
            if path.startswith(('src/', 'include/drm-uapi/')):
                (mesa/path).parent.mkdir(exist_ok=True, parents=True)
                shutil.copyfile(checkout/path, mesa/path)
        # This production allocation source is required by full staging.
        # Exercise its exact pinned guard in the same client job.
        resource = 'src/gallium/drivers/iris/iris_resource.c'
        sp.run([sys.executable, '-B', Path(__file__).with_name('check-image-storage.py'),
                mesa/resource], check=True)
        (mesa/'meson.build').touch()
        sp.run([sys.executable, '-B', src/'stage-iris.py', mesa], check=True)
        # The client job runs this before fetching the full Mesa tree. Check
        # the same patched UAPI includes as the target compiler, in both orders.
        for compiler, lang, standard in ((os.environ.get('CC', 'cc'), 'c', 'c11'),
                                         (os.environ.get('CXX', 'c++'), 'c++', 'c++17')):
            for order in ('0', '1'):
                sp.run([compiler, '-x', lang, '-std='+standard, '-fsyntax-only', '-D__HAIKU__',
                        '-U__linux__', '-DB_USE_POSITIVE_POSIX_ERRORS', '-DREVERSE='+order,
                        '-I'+str(mesa/'include'), Path(__file__).with_name('sync-uapi.c')], check=True)
        print('PASS staged Mesa sync UAPI C=2 CXX=2 HOST_FIXTURE=1 GPU=NOT_RUN')
        staged = (mesa/screen).read_text()
        a = staged.index('static struct pipe_screen *\nrenku_iris_init_failed(')
        (root/'screen-cleanup.inc').write_text(staged[a:staged.index('\n#endif', a)])
        a = staged.index('   screen->winsys_fd = -1;', a)
        (root/'screen-open.inc').write_text(staged[a:staged.index('\n#else', a)])
        sp.run([os.environ.get('CC', 'cc'), '-std=c11', '-O2', '-Wall', '-Wextra', '-Werror',
                '-fsanitize=undefined', '-fno-sanitize-recover=all', '-I'+str(root),
                Path(__file__).with_name('screen-init.c'), '-o', root/'screen-init'], check=True)
        sp.run([root/'screen-init'], check=True)
