#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Run the real loader branch against host-only DSOs and an isolated stat root."""
import os
from pathlib import Path
import re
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
static uint32_t device(void) { return getenv("WRONG_DEVICE") != NULL; }
static uint32_t receipt(void *p, uint32_t n) { return getenv("FAKE_RECEIPT") != NULL; }
void *eglGetProcAddress(const char *name) {
    if (!strcmp(name, "eglRenkuIrisCurrentDeviceV1")) return device;
    if (!strcmp(name, "eglRenkuIrisRcsReceiptV1") && !getenv("NO_PROC")) return receipt;
    return NULL;
}
'''
shared(egl, body, '-L'+str(root), '-Wl,--no-as-needed', '-l:'+drm)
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

# Exercise the exact __HAIKU__ client branch and guest output with the
# host's real software GL. The shim supplies only the private device query.
# Keep the fixture drm out of the software dispatch's search directory.
cpu = root/'cpu'
cpu.mkdir()
shared(egl, '''
#define _GNU_SOURCE
#include <dlfcn.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
static uint32_t device(void) { return getenv("WRONG_DEVICE") ? 0x808646d4u : 0; }
void *eglGetProcAddress(const char *name) {
    if (!strcmp(name, "eglRenkuIrisCurrentDeviceV1")) return device;
    void *(*next)(const char *) = dlsym(RTLD_NEXT, "eglGetProcAddress");
    return next ? next(name) : NULL;
}
''', '-Wl,--no-as-needed', '-l:libEGL.so.1', '-ldl')
(root/egl).rename(cpu/egl)
for bad in (False, True):
    env = {**os.environ, 'LD_LIBRARY_PATH': str(cpu), 'MESA_SHADER_CACHE_DISABLE': 'true'}
    if bad:
        env['WRONG_DEVICE'] = '1'
    result = sp.run([client, '--software'], cwd=cpu, env=env, text=True, capture_output=True)
    expected = ('UNSUPPORTED stage=softpipe-unavailable\n' if bad else
                'PASS adapter=softpipe cycles=2 contexts=4 frames=32 exact_pixels=35840 '
                'resizes=6 stale_refused=32 rcs_receipts=NOT_RUN scanout=NOT_RUN\n')
    assert (result.returncode, result.stdout, result.stderr) == (77 if bad else 0, expected, ''), result
print('PASS Haiku client software mode, foreign device refusal, HOST_FIXTURE=1 GPU=NOT_RUN')
