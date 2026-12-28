#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Add a private current-device query to a disposable air/OS Mesa checkout."""
from hashlib import sha1
from pathlib import Path
import shutil
import sys

# airos-works/mesa 236dab66a36e8976c4774f49ebf828bec17f6df1 (25.3.6)
ORIGINAL = '851c45496207cffab3647656bbfc91bdc50a88db'
EGLAPI = '61afc1efff446d7e11f1344e34f3d94f79af0850'


def once(text, before, after):
    if text.count(before) != 1:
        raise ValueError(f'wrong Mesa source near {before!r}')
    return text.replace(before, after)


def checked(path, expected):
    raw = path.read_bytes()
    if path.is_symlink() or sha1(b'blob %d\0' % len(raw) + raw).hexdigest() != expected:
        raise ValueError(f'expected unmodified {path} at {expected}')
    return raw.decode()


def stage(root):
    directory = root / 'src/egl/drivers/haiku'
    path = directory / 'egl_haiku.cpp'
    target = directory / 'IrisNode.h'
    if target.exists() or target.is_symlink():
        raise ValueError(f'already staged {target}')
    api = root / 'src/egl/main/eglapi.c'
    # Mesa's egl.sym hides nonstandard symbols. Keep the helper private,
    # using the standard lookup path only on the built-in Haiku backend.
    search = '   if (strncmp(procname, "egl", 3) == 0) {'
    entry = once(checked(api, EGLAPI), search, '''#ifdef _EGL_BUILT_IN_DRIVER_HAIKU
   if (strcmp(procname, "eglRenkuIrisCurrentDeviceV1") == 0) {
      extern uint32_t renku_iris_current_device_v1(void);
      RETURN_EGL_SUCCESS(NULL, (_EGLProc)renku_iris_current_device_v1);
   }
   if (strcmp(procname, "eglRenkuIrisRcsReceiptV1") == 0) {
      extern uint32_t renku_iris_rcs_receipt_v1(void *, uint32_t);
      RETURN_EGL_SUCCESS(NULL, (_EGLProc)renku_iris_rcs_receipt_v1);
   }
#endif

''' + search)
    text = once(checked(path, ORIGINAL), '#include "iris/drm/iris_drm_public.h"\n}',
                '#include "iris/drm/iris_drm_public.h"\n}\n#include "IrisNode.h"')
    text = once(text, '   bool drm_present;', '   bool drm_present;\n   bool iris;')
    text = once(text, 'haiku_drm_screen_create(bool *drm_present)',
                'haiku_drm_screen_create(bool *drm_present, bool *iris)')
    text = once(text, '   *drm_present = false;', '   *drm_present = false;\n   *iris = false;')
    text = once(text, 'haiku_drm_screen_create(&hgl_dpy->drm_present)',
                'haiku_drm_screen_create(&hgl_dpy->drm_present, &hgl_dpy->iris)')
    text = once(text, '''      if (strcmp(version->name, "i915") == 0)
         screen = iris_haiku_screen_create(fd);''', '''      if (strcmp(version->name, "i915") == 0) {
         screen = iris_haiku_screen_create(fd);
         *iris = screen != NULL;
      }''')
    text += '''
// RenkuOS private ABI v1. The caller must own the current EGL context.
// Re-query the actual winsys file on every check, including after a reset.
static int
renku_iris_current_fd(void)
{
#ifdef GALLIUM_IRIS
   _EGLContext *current = _eglGetCurrentContext();
   if (!current || !current->Resource.Display)
      return -1;
   auto *d = haiku_egl_display(current->Resource.Display);
   auto *c = haiku_egl_context(current);
   if (!d || !d->iris || !d->disp || !d->disp->fscreen || !c || !c->ctx || !c->ctx->st)
      return -1;
   struct pipe_screen *s = c->ctx->st->screen;
   if (!s || s != d->disp->fscreen->screen || !s->get_screen_fd)
      return -1;
   return s->get_screen_fd(s);
#else
   return -1;
#endif
}

extern "C" uint32_t
renku_iris_current_device_v1(void)
{
   return n150_gl::irisDeviceCode(renku_iris_current_fd());
}

extern "C" uint32_t
renku_iris_rcs_receipt_v1(void *data, uint32_t size)
{
   n150_gl::RcsReceipt s{};
   if (!data || size != sizeof(s) || !n150_gl::irisRcsReceipt(renku_iris_current_fd(), s))
      return 0;
   memcpy(data, &s, sizeof(s));
   return 1;
}
'''
    receipt = target.with_name('IrisReceipts.h')
    if receipt.exists() or receipt.is_symlink():
        raise ValueError(f'already staged {receipt}')
    shutil.copyfile(Path(__file__).with_name('IrisNode.h'), target)
    shutil.copyfile(Path(__file__).with_name('IrisReceipts.h'), receipt)
    path.write_text(text)
    api.write_text(entry)


if __name__ == '__main__':
    stage(Path(sys.argv[1]))
