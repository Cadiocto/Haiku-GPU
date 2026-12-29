// SPDX-License-Identifier: MIT
// Early failure paths from the pinned Iris screen. No GPU or actual fd.
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

struct pipe_screen { int marker; };
struct iris_screen {
   struct pipe_screen base;
   void *bufmgr, *workaround_bo, *breakpoint_bo;
   struct device { bool has_context_isolation; } *devinfo;
   int fd, winsys_fd, refcount, id;
};
static struct device dev;
static int fail, managers, descriptors, wa, bp, screens;
#define iris_bufmgr_get_for_fd(fd, reuse) (fail==1 ? NULL : (++managers, &managers))
#define iris_bufmgr_get_device_info(m) (&dev)
#define iris_bufmgr_get_fd(m) 18
#define os_dupfd_cloexec(fd) (fail==3 ? -1 : (++descriptors, 0))
#define iris_bufmgr_create_screen_id(m) 1
#define iris_bo_alloc(m,n,sz,align,zone,flags) ((sz)==4096 ? \
   (fail==4 ? NULL : (++wa, &wa)) : (fail==5 ? NULL : (++bp, &bp)))
#define iris_init_identifier_bo(s) (fail!=6)
#define p_atomic_set(p,v) (*(p)=(v))
#define debug_error(msg) ((void)0)

static void iris_bo_unreference(void *b)
{
   if (!b) return;
   assert(managers==1 && (b==&wa || b==&bp) && *(int*)b==1);
   --*(int*)b;
}
static void close(int fd) { assert(fd==0 && descriptors==1); --descriptors; }
static void iris_bufmgr_unref(void *m)
{
   assert(m==&managers && managers==1 && !wa && !bp);
   --managers;
}
static void ralloc_free(void *p) { assert(screens==1); --screens; free(p); }

#include "screen-cleanup.inc"

static struct pipe_screen *create(void)
{
   struct iris_screen *screen=calloc(1,sizeof(*screen));
   assert(screen);
   ++screens;
#include "screen-open.inc"
   return &screen->base;
}

int main(void)
{
   for (int i=0;i<64;i++) for (fail=0;fail<=6;fail++) {
      dev.has_context_isolation=fail!=2;
      struct pipe_screen *s=create();
      if (fail) assert(!s);
      else {
         assert(s && screens==1 && managers==1 && descriptors==1 && wa==1 && bp==1);
         renku_iris_init_failed((struct iris_screen *)s);
      }
      assert(!screens && !managers && !descriptors && !wa && !bp);
   }
   puts("PASS Iris partial screen, 64 cycles, 6 failures, fd 0, no live BOs or managers, GPU=NOT_RUN");
}
