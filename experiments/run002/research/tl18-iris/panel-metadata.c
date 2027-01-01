/* SPDX-License-Identifier: MIT
 * Linux Intel no-op test only. Report sizes and flags without reading any
 * command buffer, image, mapping or result. No saved state or GPU dispatch. */
static int n150_observe_exec(int fd,unsigned long req,void *arg)
{
   if (!getenv("N150_PANEL_METADATA"))
      return n150_shim_exec(fd,req,arg);
   const struct drm_i915_gem_execbuffer2 *a=arg;
   static unsigned submissions;
   if (!getenv("N150_SERVER16") || !getenv("N150_CAPTURE_CONTEXTS") ||
       !getenv("N150_CAPTURE_READER") || !getenv("N150_RENEW_UPLOADS") ||
       getenv("N150_CAPTURE_INPUTS") || getenv("N150_CAPTURE_DRAW") ||
       getenv("N150_REPEAT_DISPATCH") || req!=DRM_IOCTL_I915_GEM_EXECBUFFER2 ||
       !a || !a->buffers_ptr || !a->buffer_count || a->buffer_count>64 ||
       a->batch_start_offset || !a->batch_len || a->batch_len>131072 ||
       a->batch_len%8 || !a->num_cliprects || a->num_cliprects>128 ||
       !a->cliprects_ptr || ++submissions>128)
      abort();
   struct shim_fd *sf=drm_shim_fd_lookup(fd);
   if (!sf) abort();
   const struct drm_i915_gem_exec_object2 *objs=(void *)(uintptr_t)a->buffers_ptr;
   const struct drm_i915_gem_exec_fence *f=(void *)(uintptr_t)a->cliprects_ptr;
   fprintf(stderr,"XREQ %llu %u %u %#llx %u %u\n",(unsigned long long)a->rsvd1,
      a->batch_start_offset,a->batch_len,(unsigned long long)a->flags,
      a->buffer_count,a->num_cliprects);
   for (unsigned i=0;i<a->num_cliprects;i++)
      fprintf(stderr,"XFENCE %u %u\n",f[i].handle,f[i].flags);
   for (unsigned i=0;i<a->buffer_count;i++) {
      struct shim_bo *bo=drm_shim_bo_lookup(sf,objs[i].handle);
      if (!bo || !bo->size || bo->size%4096 || bo->size>(128u<<20)) abort();
      fprintf(stderr,"XBO %u %u %u %#llx %#llx %u %llu %llu %llu\n",
         i,objs[i].handle,bo->size,(unsigned long long)objs[i].offset,
         (unsigned long long)objs[i].flags,objs[i].relocation_count,
         (unsigned long long)objs[i].alignment,(unsigned long long)objs[i].rsvd1,
         (unsigned long long)objs[i].rsvd2);
      drm_shim_bo_put(bo);
   }
   fprintf(stderr,"XEND\n");
   return 0;
}
