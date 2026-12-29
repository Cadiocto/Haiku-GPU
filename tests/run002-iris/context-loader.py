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
static void *mesa(const char *name) {
    void *(*next)(const char *) = dlsym(RTLD_NEXT, "eglGetProcAddress");
    return next(name);
}
static void read_image(int x, int y, int w, int h, unsigned fmt, unsigned type, void *pixels) {
    static unsigned calls;
    void (*read)(int,int,int,int,unsigned,unsigned,void *) = mesa("glReadPixels");
    read(x, y, w, h, fmt, type, pixels);
    // The third read follows both glDeleteTextures and eglDestroyImageKHR.
    if (++calls == 3) ((uint8_t *)pixels)[0] ^= 1;
}
// Keep the PBO map read-only. Substitute a copy on exactly one read.
static void *read_pack(unsigned target, intptr_t offset, intptr_t size, unsigned access) {
    static uint8_t prior[128*128*4];
    static unsigned calls;
    void *(*map)(unsigned,intptr_t,intptr_t,unsigned) = mesa("glMapBufferRange");
    void *data = map(target, offset, size, access);
    if (getenv("CORRUPT_PANEL") && data && target == 0x88eb && !offset && size == 4800*1920) {
        static uint8_t panel[4800*1920];
        static unsigned samples;
        if (++samples == 2) {
            memcpy(panel, data, sizeof panel);
            // Logical (456, 324) in the P010 window after rotation by 90.
            panel[(1919-456)*4800+(1199-324)*4+2] ^= 1;
            return panel;
        }
    }
    if (!data || target != 0x88eb || offset || size != sizeof prior) return data;
    ++calls;
    if (calls == 17 && getenv("REPEAT_TEXTURE")) return prior;
    memcpy(prior, data, sizeof prior);
    if (calls == 32 && getenv("CORRUPT_TEXTURE")) {
        prior[sizeof prior-1] ^= 1;
        return prior;
    }
    return data;
}
void *eglGetProcAddress(const char *name) {
    if (!strcmp(name, "eglRenkuIrisCurrentDeviceV1"))
        return getenv("OTHER_DEVICE") ? foreign_device : device;
    if (!strcmp(name, "eglRenkuIrisRcsReceiptV1"))
        return getenv("OTHER_RECEIPT") ? foreign_receipt : receipt;
    if ((getenv("REPEAT_TEXTURE") || getenv("CORRUPT_TEXTURE") || getenv("CORRUPT_PANEL"))
            && !strcmp(name, "glMapBufferRange")) return read_pack;
    if (getenv("CORRUPT_IMAGE") && !strcmp(name, "glReadPixels")) return read_image;
    if (getenv("NO_IMAGE_PROC") && !strcmp(name, "eglCreateImageKHR")) return NULL;
    return mesa(name);
}
// Vary advertised capabilities, reject unnecessary pbuffer allocation
// and check both surfaces on bind. Only the opt-in fault mutates pixels.
enum { EGL_EXTENSIONS = 0x3055, EGL_NONE = 0x3038, EGL_SURFACE_TYPE = 0x3033,
       EGL_PBUFFER_BIT = 0x0001 };
unsigned eglInitialize(void *d, int *major, int *minor) {
    unsigned (*next)(void *, int *, int *) = dlsym(RTLD_NEXT, "eglInitialize");
    unsigned ok = next(d, major, minor);
    if (ok && getenv("EGL14")) { *major = 1; *minor = 4; }
    return ok;
}
const char *eglQueryString(void *d, int attr) {
    if (d && attr == EGL_EXTENSIONS && getenv("PARTIAL_IMAGE"))
        return "EGL_KHR_image_base EGL_KHR_gl_texture_2D_image_other";
    if (d && attr == EGL_EXTENSIONS && getenv("EGL14"))
        return getenv("LEGACY") ? "EGL_KHR_surfaceless_context_extra"
                                : "EGL_KHR_surfaceless_context";
    const char *(*next)(void *, int) = dlsym(RTLD_NEXT, "eglQueryString");
    return next(d, attr);
}
unsigned eglChooseConfig(void *d, const int *attrs, void **cfg, int capacity, int *n) {
    // Refuse a needless pbuffer-only filter in surfaceless mode.
    for (const int *p = attrs; *p != EGL_NONE; p += 2)
        if (*p == EGL_SURFACE_TYPE && (p[1] & EGL_PBUFFER_BIT) && getenv("NO_PBUFFER_CONFIG"))
            return 0;
    unsigned (*next)(void *, const int *, void **, int, int *) = dlsym(RTLD_NEXT, "eglChooseConfig");
    return next(d, attrs, cfg, capacity, n);
}
void *eglCreatePbufferSurface(void *d, void *config, const int *attrs) {
    if (getenv("NO_PBUFFER")) return NULL;
    void *(*next)(void *, void *, const int *) = dlsym(RTLD_NEXT, "eglCreatePbufferSurface");
    return next(d, config, attrs);
}
unsigned eglMakeCurrent(void *d, void *draw, void *read, void *ctx) {
    if (ctx && getenv("NO_PBUFFER") && (draw || read)) return 0;
    if (ctx && getenv("LEGACY") && (!draw || draw != read)) return 0;
    unsigned (*next)(void *, void *, void *, void *) = dlsym(RTLD_NEXT, "eglMakeCurrent");
    return next(d, draw, read, ctx);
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


if sys.argv[2:] == ['--texture-images']:
    mode = '--check-texture-images'
    run(mode, 0, 'PASS adapter=softpipe cycles=2 independent_contexts=4 images=8')
    run(mode, 77, 'UNSUPPORTED stage=egl-texture-images', EGL14='1')
    run(mode, 77, 'UNSUPPORTED stage=egl-texture-images', PARTIAL_IMAGE='1')
    run(mode, 77, 'UNSUPPORTED stage=gl-image-storage', MESA_EXTENSION_OVERRIDE='-GL_EXT_EGL_image_storage')
    run(mode, 77, 'UNSUPPORTED stage=texture-image-dispatch', NO_IMAGE_PROC='1')
    run(mode, 77, 'UNSUPPORTED stage=softpipe-unavailable', OTHER_DEVICE='1')
    run(mode, 1, 'FAIL texture image bytes', CORRUPT_IMAGE='1')
    print('PASS texture image probe, 5 unsupported, post-destroy corruption rejected, HOST_FIXTURE=1 GPU=NOT_RUN')
    sys.exit(0)

run('--verify-loader', 0, 'N150_MESA_LINK=PASS')
run('--software', 0, 'PASS adapter=softpipe')
run('--texture-software', 0, 'texture_frames=32 exact_pixels=524288 panel_frames=4 panel_pixels=9216000 nv12=2 p010=2 rcs_receipts=0', NO_PBUFFER='1')
run('--texture-iris', 77, 'UNSUPPORTED stage=software-renderer')
run('--texture-software', 1, 'frame=32 x=127 y=127 channel=3 expected=255 actual=254', CORRUPT_TEXTURE='1')
run('--texture-software', 1, 'FAIL repeated texture frame', REPEAT_TEXTURE='1')
run('--texture-software', 1, 'FAIL panel SDR pixel', CORRUPT_PANEL='1')
print('PASS texture reader detects last byte corruption and first repeat on reopen, HOST_FIXTURE=1 GPU=NOT_RUN')
for flags in (dict(NO_PBUFFER='1'), dict(EGL14='1', NO_PBUFFER='1', NO_PBUFFER_CONFIG='1'),
              dict(EGL14='1', LEGACY='1')):
    run('--software', 0, 'frames=32 exact_pixels=35840 resizes=6 stale_refused=32', **flags)
run('--software', 77, 'UNSUPPORTED stage=egl-pbuffer', EGL14='1', LEGACY='1', NO_PBUFFER='1')
print('PASS surfaceless GL draw, EGL 1.5 and 1.4 KHR, legacy pbuffer and refusal')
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
        for mode in ('--software', '--compute-software', '--require-iris', '--compute-iris',
                     '--texture-software', '--texture-iris'):
            run(mode, 77, 'UNSUPPORTED stage=egl-private-libraries', exe=exe)
        (other/name).unlink()
print('PASS separate EGL processes and relocated client, 30 refusals, HOST_FIXTURE=1 GPU=NOT_RUN')
