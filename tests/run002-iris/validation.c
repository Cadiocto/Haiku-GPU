// SPDX-License-Identifier: MIT
// Compile the actual staged i915_batch_submit validation loop. No DRM access.
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define BITSET_TEST(a,b) (((a)>>(b))&1u)
#define EXEC_OBJECT_WRITE 4
#define EXEC_OBJECT_SUPPORTS_48B_ADDRESS 8
#define EXEC_OBJECT_PINNED 16
#define EXEC_OBJECT_ASYNC 64
#define EXEC_OBJECT_CAPTURE 128
struct iris_bo {
   unsigned gem_handle;
   uint64_t address;
   struct { bool capture; } real;
   bool external;
   struct iris_bo *backing;
};
#define iris_get_backing_bo(x) ((x)->backing ? (x)->backing : (x))
#define iris_bo_is_external(x) ((x)->external)
struct iris_screen { struct iris_bo *workaround_bo; };
struct drm_i915_gem_exec_object2 { unsigned handle; uint64_t offset; unsigned flags; };
struct request {
   unsigned bos_written;
   int max_gem_handle, exec_count;
   struct iris_bo *exec_bos[6];
};

int main(void)
{
   struct iris_bo cmd = {7, 0x1000, {true}, false, NULL};
   struct iris_bo wa = {5, 0x2000, {true}, false, NULL};
   struct iris_bo dst = {3, 0x3000, {false}, false, NULL};
   struct iris_bo peer = {4, 0x4000, {true}, false, NULL};
   struct iris_bo imported = {6, 0x5000, {true}, true, NULL};
   struct iris_bo alias = {.backing=&peer};
   struct iris_screen s = {&wa}, *screen = &s;
   for (unsigned test=0; test<6; ++test) {
      struct request a = {1u<<3, 7, 6, {&cmd,&wa,&peer,&dst,&imported,&wa}}, *batch = &a;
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
      free(validation_list);
   }
   printf("PASS staged Iris validation list, 6 cases, private WA write=%d, GPU=NOT_RUN\n",EXPECT_WA);
}
