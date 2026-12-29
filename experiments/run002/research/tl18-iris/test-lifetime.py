# SPDX-License-Identifier: MIT
"""Compile the actual init/get/put functions with one synthetic table ref."""
from pathlib import Path
import subprocess
import sys
import tempfile

device = (Path(sys.argv[1]) / 'src/drm-shim/device.c').read_text()
program = r"""
#include <assert.h>
#include <errno.h>
#include <stdlib.h>
struct shim_bo {unsigned refcount; size_t size,mem_addr;};
static int frees;
static void retired(struct shim_bo *bo) {assert(!bo->refcount); ++frees;}
static struct {void (*driver_bo_free)(struct shim_bo*);} shim_device = {retired};
#define util_vma_heap_alloc(a,b,c) 4096
#define util_vma_heap_free(a,b,c) ((void)0)
#define mtx_lock(x) ((void)0)
#define mtx_unlock(x) ((void)0)
#define p_atomic_set(x,y) (*(x) = (y))
#define p_atomic_inc(x) (++*(x))
#define p_atomic_dec_return(x) (--*(x))
#define p_atomic_dec_zero(x) (--*(x)==0)
"""
for name in ['init','get','put']:
    pos = device.index('\ndrm_shim_bo_'+name+'(')
    program += device[device.rindex('\n',0,pos):device.index('\n}',pos)+2]+'\n'
program += r"""
int main(void) {
   struct shim_bo *bo = calloc(1,sizeof *bo);
   assert(bo && !drm_shim_bo_init(bo,4096));
   drm_shim_bo_get(bo);          /* handle */
   drm_shim_bo_put(bo);          /* creator */
   assert(frees == 0 && bo->refcount == 1);
   for (unsigned j=0; j<65536; ++j) {
      drm_shim_bo_get(bo);      /* same increment as lookup */
      drm_shim_bo_put(bo);
      assert(frees == 0 && bo->refcount == 1);
   }
   drm_shim_bo_put(bo);
   assert(frees == 1);
}
"""
with tempfile.TemporaryDirectory() as d:
    exe = Path(d)/'bo'
    subprocess.run(['cc','-x','c','-std=c11','-Wall','-Werror','-o',exe,'-'],
                   check=True, text=True, input=program)
    subprocess.run([exe], check=True)
print('NOOP_BO_LIFETIME=PASS LOOKUPS=65536 RELEASES=1')
