# SPDX-License-Identifier: MIT
"""Compile the Renku Iris submission and AUX changes in an isolated Linux test tree."""
import pathlib
import runpy
import subprocess
import sys

here = pathlib.Path(__file__).resolve().parent
src = pathlib.Path(sys.argv[1]) / 'src'
stage = runpy.run_path(str(here.parents[1] / 'rcs/stage-iris.py'))


def pinned(path, oid):
    result = subprocess.check_output(['git', 'hash-object', path], text=True)
    if result.strip() != oid:
        raise ValueError(f'not an unmodified Mesa input: {path}')
    return path.read_text()


def once(data, key, value):
    if data.count(key) != 1:
        raise ValueError(key)
    return data.replace(key, value)


device = src / 'drm-shim/device.c'
shim = src / 'intel/tools/intel_noop_drm_shim.c'
backend = src / 'gallium/drivers/iris/i915/iris_kmd_backend.c'
d = pinned(device, '7dfe85b6a5696848f5f16c8ee1b837a6f391f98f')
s = pinned(shim, '7ccc05f87adfcc0f686378c45242b0a27e5c36c2')
b = pinned(backend, '47c1c060d278609548342e80834a594730c299aa')
if b.count('#ifdef __HAIKU__') != 2:
    raise ValueError('unexpected platform guard')
# Preserve the two original OS checks (includes and drmHaikuMmap).
b = b.replace('#ifdef __HAIKU__', '#if defined(__HAIKU__)')
patched = '#include <errno.h>\n#include <stdio.h>\n#include <stdlib.h>\n#include <string.h>\n' + stage['i915'](b)
if patched.count('#ifdef __HAIKU__') != 2:
    raise ValueError('expected only trace and workaround BO guards')
# Do not change the host ABI or enable Haiku headers in the Linux build.
patched = patched.replace('#ifdef __HAIKU__', '#if 1 /* Linux test of staged i915 */')
# In this pin BO init leaves zero refs, and put frees on *nonzero*.
# create hands a reference to the handle table and drops the creator.
# Each lookup/put pair must leave that table reference alive across execs.
d = once(d, 'bo->size = size;', 'bo->size = size;\n   p_atomic_set(&bo->refcount, 1);')
d = once(d, 'if (p_atomic_dec_return(&bo->refcount) == 0)',
         'if (!p_atomic_dec_zero(&bo->refcount))')
d = once(d, 'create->handle = 1; /* 0 is invalid */',
         'static unsigned serial;\n   create->handle = __atomic_add_fetch(&serial, 1, __ATOMIC_RELAXED);')
d = once(d, 'ioctl_fn_t core_ioctls[] = {',
         (here/'wait.c').read_text() + '\nioctl_fn_t core_ioctls[] = {')
d = once(d, '[_IOC_NR(DRM_IOCTL_SYNCOBJ_WAIT)] = drm_shim_ioctl_stub,',
         '[_IOC_NR(DRM_IOCTL_SYNCOBJ_WAIT)] = n150_shim_wait,')
# Upstream's no-op tool assigns every GL context ID 1. This masks
# switching from the reader to the writer in the two-context client.
# Keep the no-op device, assign distinct IDs as in a real file and log
# their creation. Keep previous one-context fixtures on their old IDs.
s = once(s, 'create->ctx_id = 1; /* Just return a fake non zero ID. */', r"""
   static unsigned n150_context;
   if (getenv("N150_CAPTURE_CONTEXTS")) {
      create->ctx_id = __atomic_add_fetch(&n150_context, 1, __ATOMIC_RELAXED);
      fprintf(stderr, "XCONTEXT %u\n", create->ctx_id);
   } else {
      create->ctx_id = 1;
   }""")
s = once(s, '[DRM_I915_GEM_EXECBUFFER2] = i915_ioctl_noop,',
         '[DRM_I915_GEM_EXECBUFFER2] = n150_shim_exec,')
s = once(s, 'static ioctl_fn_t driver_ioctls[] = {',
         (here/'snapshot.c').read_text() + '\nstatic ioctl_fn_t driver_ioctls[] = {')
for field, bits in [('param->value', 39), ('aperture->aper_size', 27),
                    ('aperture->aper_available_size', 27)]:
    s = once(s, field+' = 1ull << 48;', field+' = 1ull << '+str(bits)+';')
# Test the same engine selection as the isolated Gen120 Haiku library.
# Leave all other platform guards (including Linux OS interfaces) intact.
state = src / 'gallium/drivers/iris/iris_state.c'
selected = once(stage['aux_engine'](state),
                '#if defined(__HAIKU__) && GFX_VERx10 == 120',
                '#if GFX_VERx10 == 120 /* CPU-only N150 AUX study */')
state.write_text(selected)
device.write_text(d)
shim.write_text(s)
backend.write_text(patched)
print('NOOP_INPUTS=PASS VM_BITS=39 APERTURE_MIB=128')
