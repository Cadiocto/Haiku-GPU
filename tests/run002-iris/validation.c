// SPDX-License-Identifier: MIT
// Compile the actual staged i915_batch_submit and execbuf construction with a mock ioctl.
#include <assert.h>
#include <errno.h>
#include <i915_drm.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define BITSET_TEST(a,b) (((a)>>(b))&1u)
#define ALIGN(a,b) (((a)+(b)-1)&~((b)-1))
#define util_dynarray_begin(a) ((a)->data)
#define iris_batch_num_fences(b) ((b)->exec_fences.count)
#define simple_mtx_unlock(lock) (*(lock) = false)
_Static_assert(sizeof(struct drm_i915_gem_exec_object2) == 56, "exec object ABI");
_Static_assert(sizeof(struct drm_i915_gem_execbuffer2) == 64, "execbuf ABI");
struct iris_bo {
   uint32_t gem_handle;
   uint64_t address;
   struct { bool capture; } real;
   bool external;
   struct iris_bo *backing;
   uint64_t size;
};
#define iris_get_backing_bo(x) ((x)->backing ? (x)->backing : (x))
#define iris_bo_is_external(x) ((x)->external)
struct iris_address { struct iris_bo *bo; uint64_t offset; };
struct intel_device_info;
struct iris_screen {
   struct iris_bo *workaround_bo;
   struct iris_address workaround_address;
   int fd;
   const struct intel_device_info *devinfo;
};
struct iris_batch_fence { uint32_t handle,flags; };
_Static_assert(sizeof(struct iris_batch_fence) == sizeof(struct drm_i915_gem_exec_fence),
               "syncobj ABI");
struct pipe_resource { struct iris_bo *bo; };
struct iris_fine_fence { struct {struct pipe_resource *res; uint32_t offset;} ref; uint32_t seqno; };
#define iris_resource_bo(x) ((x)->bo)
#define iris_batch_name_to_string(x) (assert(!locked), (x)==0 ? "render":"compute")
struct request {
   unsigned bos_written;
   uint32_t max_gem_handle;
   int exec_count;
   struct iris_bo *exec_bos[6];
   struct iris_fine_fence *last_fence;
   unsigned name, primary_batch_size;
   struct { uint32_t ctx_id, exec_flags; } i915;
   struct { struct iris_batch_fence *data; unsigned count; } exec_fences;
};

static int
i915_gem_execbuf_ioctl(int fd, const struct intel_device_info *info,
                       struct drm_i915_gem_execbuffer2 *execbuf)
{
   assert(fd==17 && !info && execbuf->buffers_ptr && execbuf->buffer_count==5);
   assert(execbuf->batch_start_offset==0 && execbuf->batch_len==64);
   assert(execbuf->num_cliprects==execbuf->rsvd1 && execbuf->cliprects_ptr);
   assert(execbuf->flags==0xc1801 && !execbuf->rsvd2);
   if (getenv("FIXTURE_FAIL_COMPUTE") && execbuf->rsvd1==2) {
      errno=getenv("FIXTURE_UNSUPPORTED") ? EOPNOTSUPP : EIO;
      return -1;
   }
   return 0;
}

int main(void)
{
   struct iris_bo cmd = {7, 0x1000, {true}, false, NULL, 4096};
   struct iris_bo wa = {5, 0x2000, {true}, false, NULL, 4096};
   struct iris_bo dst = {3, 0x3000, {false}, false, NULL, 4096};
   struct iris_bo peer = {4, 0x4000, {true}, false, NULL, 4096};
   struct iris_bo imported = {6, 0x5000, {true}, true, NULL, 4096};
   struct iris_bo alias = {.backing=&peer};
   struct iris_screen s = {&wa,{&wa,128},17,NULL}, *screen = &s;
   struct pipe_resource res = {&dst};
   for (unsigned test=0; test<6; ++test) {
      struct iris_fine_fence sq={{&res,8},1};
      struct iris_batch_fence list[]={{test+2,2},{2,1}};
      struct request a = {
         1u<<3, 7, 6, {&cmd,&wa,&peer,&dst,&imported,&wa}, &sq,test,61,
         {1+test,I915_EXEC_RENDER}, {list,1+test}
      }, *batch = &a;
      switch (test) {
      case 1: a.exec_bos[1]=&peer; a.exec_bos[2]=&wa; break;
      case 2: a.exec_bos[1]=&peer; a.exec_bos[5]=&dst; break;
      case 3: a.exec_bos[5]=&alias; a.bos_written|=1u<<5; break;
      case 4: a.exec_bos[1]=&alias; a.exec_bos[2]=&imported; break;
      case 5: s.workaround_bo=NULL; break;
      }
      const unsigned bitmap=a.bos_written;
#include "validation.inc"
      assert(batch->bos_written==bitmap && validation_count==(test==2 ? 4u:5u));
      unsigned seen=0;
      for (unsigned j=0; j<validation_count; ++j) {
         const struct drm_i915_gem_exec_object2 *o=&validation_list[j];
         assert(o->handle>=3 && o->handle<=7 && !(seen & (1u<<o->handle)));
         seen |= 1u<<o->handle;
         const bool scratch=EXPECT_WA && o->handle==5 && s.workaround_bo;
         const bool write=scratch || o->handle==3 || (o->handle==4 && test==3);
         const unsigned flags=0x18 | (o->handle==3 ? 0:128) |
                              (o->handle==6 ? 0:64) | (write ? 4:0);
         assert(o->flags==flags);
         for (int i=0; i<a.exec_count; ++i) {
            const struct iris_bo *b=iris_get_backing_bo(a.exec_bos[i]);
            if (b->gem_handle==o->handle) assert(b->address==o->offset);
         }
      }
      assert(seen==(test==2 ? 0xd8u:0xf8u));
      if (test<2) {
         bool locked=true, *bo_deps_lock=&locked;
         const bool refused=test==1 && getenv("FIXTURE_FAIL_COMPUTE");
#include "submit.inc"
         const int expected=getenv("FIXTURE_UNSUPPORTED") ? EOPNOTSUPP : EIO;
         assert(!locked && ret==(refused ? -expected : 0));
         assert(!refused || (ret < 0 && errno==expected));
      }
      free(validation_list);
   }
   printf("PASS staged Iris validation list, 6 cases, private WA write=%d, GPU=NOT_RUN\n",EXPECT_WA);
}
