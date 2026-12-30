/* SPDX-License-Identifier: MIT
 * Mesa no-op fixture only. Inspect local test command metadata. Never submit to a device. */
#include <unistd.h>
#include <errno.h>
static int n150_shim_exec(int fd,unsigned long req,void *arg) {
 const struct drm_i915_gem_execbuffer2 *a=arg;
 if(req!=DRM_IOCTL_I915_GEM_EXECBUFFER2 || !a || !a->buffers_ptr ||
    !a->buffer_count || a->buffer_count>512 || a->num_cliprects>128 ||
    (a->num_cliprects && !a->cliprects_ptr)) return -EINVAL;
 struct shim_fd *sf=drm_shim_fd_lookup(fd);
 if(!sf) return -EINVAL;
 const struct drm_i915_gem_exec_object2 *objs=(void *)(uintptr_t)a->buffers_ptr;
 const struct drm_i915_gem_exec_fence *f=(void *)(uintptr_t)a->cliprects_ptr;
 fprintf(stderr,"XREQ %llu %u %u %#llx %u %u\n",(unsigned long long)a->rsvd1,a->batch_start_offset,
   a->batch_len,(unsigned long long)a->flags,a->buffer_count,a->num_cliprects);
 for(unsigned i=0;i<a->num_cliprects;i++) fprintf(stderr,"XFENCE %u %u\n",f[i].handle,f[i].flags);
 static unsigned batch;
 const bool draw=getenv("N150_CAPTURE_DRAW")!=NULL;
 const bool repeat=getenv("N150_REPEAT_DISPATCH")!=NULL;
 if(repeat && (!draw || batch>=5))abort();
 /* Only the extra 16-frame server fixture. The five-frame sample has
  * three setup jobs plus two per frame. Run 34 peaked at 7232 KiB of
  * read-only state per request. Keep at most 256 MiB including primaries. */
 const bool series16=getenv("N150_SERVER16")!=NULL;
 static unsigned series_bytes;
 const unsigned series_limit=256u<<20;
 if(series16 && (!draw || repeat || !getenv("N150_CAPTURE_CONTEXTS") ||
    !getenv("N150_CAPTURE_READER") || a->buffer_count>20 || a->batch_start_offset ||
    !a->batch_len || a->batch_len>16384 || a->batch_len%8 ||
    (objs[0].flags & EXEC_OBJECT_WRITE)))abort();
 if(batch>=(series16?35:(draw?16:2)) || (draw && getenv("N150_CAPTURE_INPUTS")))abort();
 if(series16) {
   if(a->batch_len>series_limit-series_bytes)abort();
   series_bytes+=a->batch_len;
 }
 for(unsigned i=0;i<a->buffer_count;i++) {
   struct shim_bo *bo=drm_shim_bo_lookup(sf,objs[i].handle);
   if(!bo) abort();
   fprintf(stderr,"XBO %u %u %u %#llx %#llx %u %llu %llu %llu\n",i,objs[i].handle,bo->size,
    (unsigned long long)objs[i].offset,(unsigned long long)objs[i].flags,objs[i].relocation_count,
    (unsigned long long)objs[i].alignment,(unsigned long long)objs[i].rsvd1,(unsigned long long)objs[i].rsvd2);
   if(i==0 && !a->batch_start_offset && a->batch_len && a->batch_len<=bo->size &&
     a->batch_len<=16384 && a->batch_len%4==0) {
     uint32_t q[4096];
     if(pread(shim_device.mem_fd,q,a->batch_len,bo->mem_addr)!=(ssize_t)a->batch_len)abort();
     /* Two small synthetic batches. Kept only in this test's
      * private working directory for the independent XML walk. */
     char triangle[32];
     snprintf(triangle,sizeof(triangle),"triangle%u",batch);
     FILE *data=fopen(draw?triangle:(batch==0?"batch0":"batch1"),"wbx");
     if(!data || fwrite(q,1,a->batch_len,data)!=a->batch_len || fclose(data))abort();
     for(unsigned j=0;j+6<=a->batch_len/4;j++)
       if((q[j]&~0x600u)==0x7a000004 && ((q[j+1]>>14)&3))
         fprintf(stderr,"XPIPE %u %u %#llx %#x %#x %#x\n",4*j,(q[j+1]>>14)&3,
          (unsigned long long)q[j+3]<<32 | q[j+2],q[j+1],q[j+4],q[j+5]);
   }
   /* Read only the synthetic shim's own memory file before the
    * no-op returns. Never follow GEM or application pointers. */
   const bool graphics=draw && getenv("N150_CAPTURE_CONTEXTS")!=NULL;
   const bool full=getenv("N150_CAPTURE_INPUTS")!=NULL;
   const bool immutable=!draw && batch==1 && i && !(objs[i].flags & EXEC_OBJECT_WRITE) &&
      (bo->size==65536 || bo->size==524288 || bo->size==2097152);
   if(full || immutable || repeat || (graphics && (!series16 || !(objs[i].flags & EXEC_OBJECT_WRITE)))) {
     if(series16) {
       if(bo->size>2097152 || bo->size>series_limit-series_bytes)abort();
       series_bytes+=bo->size;
     }
     if(graphics && (repeat || !bo->size || bo->size%4096 || bo->size>(128u<<20)))
       abort();
     if((full || repeat) && (a->buffer_count!=(batch?9:4) || !bo->size ||
         bo->size%4096 || bo->size>2097152))abort();
     char name[32];
     if(graphics)snprintf(name,sizeof(name),"state/%u-%u",batch,i);
     else if(repeat)snprintf(name,sizeof(name),"repeat/%u%u",batch,i);
     else if(immutable)snprintf(name,sizeof(name),"state/%u",i);
     else snprintf(name,sizeof(name),"state/%u%u",batch,i);
     FILE *state=fopen(name,"wbx");
     if(!state)abort();
     unsigned char page[4096];
     for(unsigned at=0;at<bo->size;at+=sizeof(page)) {
       if(pread(shim_device.mem_fd,page,sizeof(page),bo->mem_addr+at)!=(ssize_t)sizeof(page) ||
          fwrite(page,1,sizeof(page),state)!=sizeof(page))abort();
     }
     if(fclose(state))abort();
   }
   drm_shim_bo_put(bo);
 }
 ++batch;
 fprintf(stderr,"XEND\n");
 return 0; /* CPU-only capture. No completion or execution. */
}
