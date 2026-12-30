#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Prepare the private Haiku EGL and Iris paths in disposable Mesa sources."""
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


def device_info(source):
    # Haiku devfs has no device numbers. Unlike libdrm's generic discovery,
    # our private node has no /dev/dri/renderD alias to stat or open again.
    source = once(source, '#include "util/libdrm.h"', '''#include "util/libdrm.h"
#ifdef __HAIKU__
#include "../../egl/drivers/haiku/IrisNode.h"
#endif''')
    start = '   if (NULL != os_get_option("INTEL_STUB_GPU_JSON")) {'
    end = '   devinfo->no_hw = debug_get_bool_option("INTEL_NO_HW", false);'
    block = source[source.index(start):source.index(end)+len(end)]
    return once(source, block, '''#ifdef __HAIKU__
   /* RenkuOS pinned Iris PCI query. Never manufacture a DRM minor. */
   struct drm_haiku_device_info pci = {0};
   if (!renku_iris_identify(fd, &pci) ||
       !intel_device_info_init_common(pci.device_id, false, devinfo) ||
       (min_ver > 0 && devinfo->ver < min_ver) ||
       (max_ver > 0 && devinfo->ver > max_ver))
      return false;
   devinfo->pci_domain = pci.domain;
   devinfo->pci_bus = pci.bus;
   devinfo->pci_dev = pci.dev;
   devinfo->pci_func = pci.func;
   devinfo->pci_device_id = pci.device_id;
   devinfo->pci_revision_id = pci.revision_id;
   devinfo->no_hw = false;
#else
''' + block + '''
#endif''')


def buffer_manager(source):
    # os_same_file_description on this pin queries the two DRM file IDs.
    # A failed query must not coalesce independent GEM handle namespaces.
    source = once(source, '      if (st.st_rdev == iter_st.st_rdev) {', '''#ifdef __HAIKU__
      if (os_same_file_description(fd, iter_bufmgr->fd) == 0) {
#else
      if (st.st_rdev == iter_st.st_rdev) {
#endif''')
    start = '   if (!intel_get_device_info_from_fd(fd, &devinfo, 8, -1))'
    end = '   bufmgr = iris_bufmgr_create(&devinfo, fd, bo_reuse);'
    block = source[source.index(start):source.index(end)]
    if block.count('return NULL;') != 3:
        raise ValueError('unexpected Iris lock exits')
    return once(source, block, block.replace('return NULL;', 'goto unlock;'))


def i915(source):
    # Keep an opt-in trace of the final ioctl, including failed submissions.
    # No command bytes, CPU addresses or application data are logged.
    source = once(source, '#include <xf86drm.h>', '''#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <xf86drm.h>''')
    unlock = '   simple_mtx_unlock(bo_deps_lock);'
    source = once(source, unlock, unlock + r'''
#ifdef __HAIKU__
   /* Keep blocking stdio outside the BO lock. Batch references are still
    * live until the unreference loop below. Group one record per stream. */
   const char *trace = getenv("N150_IRIS_TRACE");
   if (trace && !strcmp(trace, "1")) {
      const int saved_errno = errno;
      const struct iris_batch_fence *fences =
         (const struct iris_batch_fence *)(uintptr_t)execbuf.cliprects_ptr;
      const struct iris_fine_fence *fine = batch->last_fence;
      struct iris_bo *fbo = fine && fine->ref.res ? iris_resource_bo(fine->ref.res) : NULL;
      const struct iris_address *wa = &screen->workaround_address;
      flockfile(stderr);
      fprintf(stderr, "N150_REQ %s %llu %u %u %#llx %u %u %d\n",
              iris_batch_name_to_string(batch->name), (unsigned long long)execbuf.rsvd1,
              execbuf.batch_start_offset, execbuf.batch_len, (unsigned long long)execbuf.flags,
              execbuf.buffer_count, execbuf.num_cliprects, ret);
      for (int i = 0; i < batch->exec_count; i++) {
         struct iris_bo *bo = iris_get_backing_bo(batch->exec_bos[i]);
         fprintf(stderr, "N150_INPUT %u %llu %#llx %d\n", bo->gem_handle,
                 (unsigned long long)bo->size, (unsigned long long)bo->address,
                 !!BITSET_TEST(batch->bos_written, i));
      }
      for (unsigned i = 0; i < validation_count; i++) {
         const struct drm_i915_gem_exec_object2 *o = &validation_list[i];
         fprintf(stderr, "N150_BO %u %#llx %#llx\n", o->handle,
                 (unsigned long long)o->offset, (unsigned long long)o->flags);
      }
      for (unsigned i = 0; i < execbuf.num_cliprects; i++)
         fprintf(stderr, "N150_SYNC %u %u\n", fences[i].handle, fences[i].flags);
      fprintf(stderr, "N150_SCRATCH %u %#llx\n", wa->bo ? wa->bo->gem_handle : 0,
              wa->bo ? (unsigned long long)(wa->bo->address + wa->offset) : 0ULL);
      fprintf(stderr, "N150_FINE %u %#llx %u\n",
              fbo ? iris_get_backing_bo(fbo)->gem_handle : 0,
              fbo ? (unsigned long long)(fbo->address + fine->ref.offset) : 0ULL,
              fine ? fine->seqno : 0);
      fprintf(stderr, "N150_END\n");
      funlockfile(stderr);
      errno = saved_errno;
   }
   /* A private, disposable test process must never signal a syncobj
    * for an unsubmitted request or replace the context after EIO.
    * Stop before _iris_batch_flush runs either recovery path. VFS
    * release and the independent kernel return remain mandatory.
    * Only an explicit unsupported request can be a clean refusal. */
   if (ret) {
      const char *stop = getenv("N150_IRIS_STOP_ON_ERROR");
      if (stop && !strcmp(stop, "1")) {
         if (ret == -EOPNOTSUPP)
            fputs("FAIL unsupported Iris submission\n", stderr);
         _Exit(ret == -EOPNOTSUPP ? 1 : 2);
      }
   }
#endif
   /* N150 trace end */''')
    # Iris omits the scratch page from its normal write-dependency bitmap.
    # A PIPE_CONTROL post-sync write still needs a writable VM binding.
    written = '      bool written = BITSET_TEST(batch->bos_written, i);'
    return once(source, written, written + '''
#ifdef __HAIKU__
      /* Private RenkuOS Iris. Match the scratch BO itself before GEM
       * deduplication. Keep the dependency bitmap and ASYNC unchanged. */
      if (bo == screen->workaround_bo)
         written = true;
#endif''')


def aux_engine(path):
    # Mesa 25.3.6 init_aux_map_state selects the base by physical engine,
    # but invalidate_aux_map_state_per_engine used the logical batch name.
    # A compute slot on RCS0 must use the same engine for both operations.
    source = checked(path, 'cae1297a63b6de899c48c85ca52fc86097fbac0a')
    start = 'invalidate_aux_map_state_per_engine(struct iris_batch *batch)\n{'
    begin = source.index(start)
    end = source.index('\n}', begin)
    body = source[begin:end]
    return once(source, body, once(body, '   switch (batch->name) {', '''   enum iris_batch_name aux_engine = batch->name;
#if defined(__HAIKU__) && GFX_VERx10 == 120
   /* GPGPU on the N150 private RCS0. Select its existing flush and
    * register pair together, without changing pipeline or batch state. */
   if (aux_engine == IRIS_BATCH_COMPUTE &&
       batch->screen->devinfo->pci_device_id == 0x46d4 &&
       !iris_bufmgr_compute_engine_supported(batch->screen->bufmgr))
      aux_engine = IRIS_BATCH_RENDER;
#endif
   switch (aux_engine) {'''))


# Keep 2D texture allocations independent on the supported device. This
# changes allocation flags only; submission and completion checks stay intact.
IMAGE_STORAGE_GUARD = '''
#ifdef __HAIKU__
   if (screen->devinfo->pci_device_id == 0x46d4 &&
       templ->target == PIPE_TEXTURE_2D &&
       !(templ->bind & PIPE_BIND_PROTECTED))
      flags |= BO_ALLOC_NO_SUBALLOC | BO_ALLOC_ZEROED;
#endif

'''.lstrip('\n')


def image_storage(path):
    source = checked(path, '5ee545963479c0687370fd85179f66752bf11e8c')
    marker = '   if ((templ->bind & PIPE_BIND_SHARED) ||\n       util_format_get_num_planes(templ->format) > 1)'
    return once(source, marker, IMAGE_STORAGE_GUARD + marker)


def sync_headers(root):
    # Haiku has neither Linux ioctl headers nor BSD sys/ioccom.h in
    # POSIX. The pinned Mesa drm.h defines both types and Linux encodings.
    # Validate all inputs before changing either header.
    base = root / 'include/drm-uapi'
    checked(base/'drm.h', 'dd4addf2bf4422992f4f54fbe6ffdca4875c99a2')
    patches = []
    for name, blob in [('sync_file.h', 'e318ac273a252b90ccec6db72c795fad11a0b430'),
                       ('dma-buf.h', 'b7eb4ffbcfaefc6eba4f1133594c555a42aa1450')]:
        path = base / name
        before = '#else /* One of the BSDs */'
        after = '#elif defined(__HAIKU__)\n\n#include "drm.h"\n\n' + before
        patches.append((path, once(checked(path, blob), before, after)))
    return patches


def iris_screen_init(path):
    source = checked(path, '709e473071ccc81c1175a201523d24cd74d4f14e')
    # No PRIME or native fence descriptor support in this private fd.
    # Internal syncobjs and fine fences remain enabled.
    for cap in ('native_fence_fd', 'memobj', 'fence_signal'):
        field = '   caps->' + cap
        source = once(source, field + ' = true;', '#ifdef __HAIKU__\n' + field
                      + ' = false;\n#else\n' + field + ' = true;\n#endif')
    # Until the first driconf assignment, only the manager, its two BOs
    # and the duplicate winsys descriptor may be live. The normal destructor
    # also touches compiler, queue and transfer state that does not exist yet.
    start = '   screen->bufmgr = iris_bufmgr_get_for_fd(fd, bo_reuse);'
    end = '   screen->driconf.dual_color_blend_by_location ='
    block = source[source.index(start):source.index(end)]
    if block.count('return NULL;') != 5:
        raise ValueError('unexpected Iris screen initialization exits')
    duplicate = '   screen->winsys_fd = os_dupfd_cloexec(fd);'
    guarded = '   screen->winsys_fd = -1;\n' + once(block, duplicate, duplicate + '''
   if (screen->winsys_fd < 0)
      return NULL;''')
    guarded = guarded.replace('return NULL;', 'return renku_iris_init_failed(screen);')
    source = once(source, block, '#ifdef __HAIKU__\n' + guarded + '#else\n' + block + '#endif\n')
    create = 'struct pipe_screen *\niris_screen_create('
    return once(source, create, '''#ifdef __HAIKU__
static struct pipe_screen *
renku_iris_init_failed(struct iris_screen *screen)
{
   iris_bo_unreference(screen->breakpoint_bo);
   iris_bo_unreference(screen->workaround_bo);
   if (screen->winsys_fd >= 0)
      close(screen->winsys_fd);
   if (screen->bufmgr)
      iris_bufmgr_unref(screen->bufmgr);
   ralloc_free(screen);
   return NULL;
}
#endif

''' + create)


def screen(source):
    start = '/* GPUs whose Linux DRM driver is ported as a Haiku add-on:'
    end = '// #pragma mark EGLSurface'
    block = source[source.index(start):source.index(end)]
    return once(source, block, '''// Only the desktop owner's private render descriptor. The winsys must
// have duplicated this very open, not selected a cached neighboring one.
static struct pipe_screen *
haiku_drm_screen_create(bool *drm_present, bool *iris)
{
   *drm_present = false;
   *iris = false;
   int fd = open("/dev/misc/n150_render", O_RDWR | O_CLOEXEC);
   if (fd < 0)
      return NULL;
   struct pipe_screen *screen = NULL;
   const uint64_t generation = n150_gl::irisOpenId(fd);
   if (generation) {
      drmVersionPtr version = drmGetVersion(fd);
      if (version) {
         if (version->name && strcmp(version->name, "i915") == 0)
            screen = iris_haiku_screen_create(fd);
         drmFreeVersion(version);
      }
   }
   if (screen && (!screen->get_screen_fd ||
                  n150_gl::irisOpenId(screen->get_screen_fd(screen)) != generation ||
                  n150_gl::irisOpenId(fd) != generation)) {
      screen->destroy(screen);
      screen = NULL;
   }
   close(fd);
   *iris = screen != NULL;
   return screen;
}
#endif

''')


def stage(root, *, egl_fixture=False):
    init = aux = storage = None
    headers = []
    if not egl_fixture:
        if (root / 'meson.build').exists() or (root / 'include/drm-uapi/sync_file.h').exists():
            headers = sync_headers(root)
        device = root / 'src/intel/dev/intel_device_info.c'
        manager = root / 'src/gallium/drivers/iris/iris_bufmgr.c'
        backend = manager.parent / 'i915/iris_kmd_backend.c'
        initializer = manager.parent / 'iris_screen.c'
        state = manager.parent / 'iris_state.c'
        resource = manager.parent / 'iris_resource.c'
        if (root / 'meson.build').exists() or resource.exists() or resource.is_symlink():
            storage = image_storage(resource)
        if (root / 'meson.build').exists() or state.exists() or state.is_symlink():
            aux = aux_engine(state)
        # Full Meson builds require the pinned file. Older test kits contain
        # only a partial source tree with no top-level meson.build.
        if (root / 'meson.build').exists() or initializer.exists() or initializer.is_symlink():
            init = iris_screen_init(initializer)
        submit = i915(checked(backend, '47c1c060d278609548342e80834a594730c299aa'))
        pci = device_info(checked(device, '379d9f6baa8936a6fd248eba38e0757c582b147d'))
        cache = buffer_manager(checked(manager, 'a4983ebd0f7635809600f474a544d3dbc61c52dd'))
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
    text = once(screen(text), 'haiku_drm_screen_create(&hgl_dpy->drm_present)',
                'haiku_drm_screen_create(&hgl_dpy->drm_present, &hgl_dpy->iris)')
    # Keep the actual implementation in the patch emitted by both builders.
    # This includes the softpipe fallback for the QEMU pass on non-Intel VGA.
    fixture = Path(__file__).resolve().parents[1] / 'research' / 'tl18-iris' / 'texture-image.inc'
    images = fixture.read_text()
    if fixture.is_symlink() or images.count('n150_install_images(') != 1:
        raise ValueError(f'bad image implementation {fixture}')
    init_start = 'static EGLBoolean\nhaiku_initialize_impl('
    text = once(text, init_start, '''static struct st_context *
n150_context_for_image(_EGLContext *context)
{
   auto *c = haiku_egl_context(context);
   return c && c->ctx ? c->ctx->st : nullptr;
}

''' + images + '\n' + init_start)
    options = '   struct st_config_options options = {};'
    text = once(text, options,
                '   n150_install_images(disp, hgl_dpy->disp->fscreen);\n' + options)
    swap = '   .SwapBuffers = haiku_swap_buffers,'
    text = once(text, swap, swap + '''
   .CreateImageKHR = n150_create_image,
   .DestroyImageKHR = n150_destroy_image,''')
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
    if not egl_fixture:
        for header, body in headers:
            header.write_text(body)
        device.write_text(pci)
        manager.write_text(cache)
        backend.write_text(submit)
        if init is not None:
            initializer.write_text(init)
        if aux is not None:
            state.write_text(aux)
        if storage is not None:
            resource.write_text(storage)


if __name__ == '__main__':
    stage(Path(sys.argv[1]))
