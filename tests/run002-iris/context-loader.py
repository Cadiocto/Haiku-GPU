#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Check the real client in a second process against host EGL and private stubs."""
from pathlib import Path
import os
import shutil
import subprocess as sp
import sys

root = Path(sys.argv[1]).resolve()/'loader'
client = root/'client'
home, other = root/'package', root/'substitute'
home.mkdir()
other.mkdir()
egl, drm = 'libEGL_n150.so.1', 'libdrm.so.2'
(home/'iris-client').symlink_to(client)
(home/drm).symlink_to((root/'cpu'/drm).resolve(strict=True))


def build(leaf, text, *args):
    sp.run([os.environ.get('CC', 'cc'), '-fPIC', '-shared', '-Wl,-soname,'+leaf,
            '-x', 'c', '-', '-L'+str(home), '-Wl,--no-as-needed', *args, '-o', home/leaf],
           input=text, text=True, check=True)


build('queries.so', '''
#include <stdint.h>
uint32_t foreign_device(void) { return 0; }
uint32_t foreign_receipt(void *p, uint32_t n) { return 0; }
''')
build(egl, '''
#define _GNU_SOURCE
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <dlfcn.h>
extern uint32_t foreign_device(void), foreign_receipt(void *, uint32_t);
static uint32_t device(void) { return 0; }
static uint32_t receipt(void *p, uint32_t n) { return 0; }
void *eglGetProcAddress(const char *name) {
    if (!strcmp(name, "eglRenkuIrisCurrentDeviceV1"))
        return getenv("OTHER_DEVICE") ? foreign_device : device;
    if (!strcmp(name, "eglRenkuIrisRcsReceiptV1"))
        return getenv("OTHER_RECEIPT") ? foreign_receipt : receipt;
    void *(*next)(const char *) = dlsym(RTLD_NEXT, "eglGetProcAddress");
    return next(name);
}
void *eglGetCurrentDisplay(void) {
    void *(*next)(void) = dlsym(RTLD_NEXT, "eglGetCurrentDisplay");
    void *display = next();
    if (display && getenv("BAD_BIND")) return NULL;
    if (!display && getenv("BAD_UNBIND")) return (void *)1;
    return display;
}
''', '-l:libEGL.so.1', '-l:'+drm, '-l:queries.so', '-ldl')

# RenkuOS SetupEnvironment puts %A/lib first. The Live package places
# each library next to the executable and a relative alias under lib/.
aliases = home/'lib'
aliases.mkdir()
for name in (egl, drm, 'queries.so'):
    (aliases/name).symlink_to('../'+name)


def run(mode, rc, marker, exe=home/'iris-client', **flags):
    env = {**os.environ, 'LD_LIBRARY_PATH': str(other)+':'+str(aliases),
           'LIBGL_ALWAYS_SOFTWARE': '1', 'GALLIUM_DRIVER': 'softpipe',
           'MESA_SHADER_CACHE_DISABLE': 'true', **flags}
    p = sp.run([exe, mode], env=env, cwd=home, capture_output=True, text=True)
    assert p.returncode == rc and marker in p.stdout+p.stderr, (flags, p)
    if rc:
        assert 'PASS' not in p.stdout+p.stderr, p


run('--verify-loader', 0, 'N150_MESA_LINK=PASS')
run('--software', 0, 'PASS adapter=softpipe')
for flag in ('OTHER_DEVICE', 'OTHER_RECEIPT'):
    run('--verify-loader', 1, 'N150_MESA_LINK=FAIL', **{flag: '1'})
    run('--software', 77, 'UNSUPPORTED stage=softpipe-unavailable', **{flag: '1'})
run('--software', 1, 'FAIL make current', BAD_BIND='1')
run('--software', 1, 'FAIL release EGL', BAD_UNBIND='1')
# The previous --verify-loader process cannot vouch for a later dlopen().
for exe in (home/'iris-client', client):
    if exe == client:
        # A missing original executable path previously disabled both DSO
        # checks and allowed a substituted softpipe to report success.
        (home/'iris-client').unlink()
        run('--software', 0, 'PASS adapter=softpipe', exe=exe)
    for name in (egl, drm):
        shutil.copyfile(home/name, other/name)
        for mode in ('--software', '--compute-software', '--require-iris', '--compute-iris'):
            run(mode, 77, 'UNSUPPORTED stage=egl-private-libraries', exe=exe)
        (other/name).unlink()
print('PASS separate EGL processes and relocated client, 22 refusals, HOST_FIXTURE=1 GPU=NOT_RUN')
