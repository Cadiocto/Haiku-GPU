// SPDX-License-Identifier: MIT
// Compile against air/OS libdrm at 9f0c5d5f31e45fe6e41f219dee4e6b399b8877f6.
#include "NativeRcsFile.h"
#include "IrisNode.h"
#include <i915_drm.h>
using namespace n150_copy::rcs_file;
static_assert(Query==n150_gl::kQueryRcs);
static_assert(sizeof(Device)==sizeof(drm_haiku_device_info));
static_assert(sizeof(Extension)==sizeof(drm_i915_gem_context_create_ext_setparam));
static_assert(sizeof(Object)==sizeof(drm_i915_gem_exec_object2));
static_assert(offsetof(Object,va)==offsetof(drm_i915_gem_exec_object2,offset));
static_assert(offsetof(ExecBuffer,context)==offsetof(drm_i915_gem_execbuffer2,rsvd1));
static_assert(offsetof(SyncWait,first)==offsetof(drm_syncobj_wait,first_signaled));
static_assert(Create==DRM_IOCTL_I915_GEM_CREATE && Read==DRM_IOCTL_I915_GEM_PREAD
	&& Write==DRM_IOCTL_I915_GEM_PWRITE && Close==DRM_IOCTL_GEM_CLOSE);
static_assert(ContextCreate==DRM_IOCTL_I915_GEM_CONTEXT_CREATE
	&& ContextExt==DRM_IOCTL_I915_GEM_CONTEXT_CREATE_EXT
	&& ContextDestroy==DRM_IOCTL_I915_GEM_CONTEXT_DESTROY
	&& SetParam==DRM_IOCTL_I915_GEM_CONTEXT_SETPARAM && GetParam==DRM_IOCTL_I915_GEM_CONTEXT_GETPARAM);
static_assert(VmCreate==DRM_IOCTL_I915_GEM_VM_CREATE && VmDestroy==DRM_IOCTL_I915_GEM_VM_DESTROY);
static_assert(Exec==DRM_IOCTL_I915_GEM_EXECBUFFER2 && ExecWr==DRM_IOCTL_I915_GEM_EXECBUFFER2_WR);
static_assert(SyncCreate==DRM_IOCTL_SYNCOBJ_CREATE && SyncDestroy==DRM_IOCTL_SYNCOBJ_DESTROY
	&& Wait==DRM_IOCTL_SYNCOBJ_WAIT && Reset==DRM_IOCTL_SYNCOBJ_RESET);
static_assert(MmapOffset==DRM_IOCTL_I915_GEM_MMAP_OFFSET && Info==DRM_HAIKU_IOCTL_DEVICE_INFO
	&& Map==DRM_HAIKU_IOCTL_MAP && Unmap==DRM_HAIKU_IOCTL_UNMAP);
static_assert(VersionOp==DRM_IOCTL_VERSION && GetCap==DRM_IOCTL_GET_CAP
	&& QueryI915==DRM_IOCTL_I915_QUERY && GetI915==DRM_IOCTL_I915_GETPARAM
	&& ApertureOp==DRM_IOCTL_I915_GEM_GET_APERTURE && Signal==DRM_IOCTL_SYNCOBJ_SIGNAL
	&& SetDomain==DRM_IOCTL_I915_GEM_SET_DOMAIN && Advise==DRM_IOCTL_I915_GEM_MADVISE
	&& SetCaching==DRM_IOCTL_I915_GEM_SET_CACHING);
static_assert(sizeof(Version)==sizeof(drm_version) && offsetof(Version,name)==offsetof(drm_version,name)
	&& sizeof(Cap)==sizeof(drm_get_cap) && sizeof(Get)==sizeof(drm_i915_getparam)
	&& sizeof(Items)==sizeof(drm_i915_query) && sizeof(Item)==sizeof(drm_i915_query_item)
	&& sizeof(Engines)==sizeof(drm_i915_query_engine_info)+sizeof(drm_i915_engine_info)
	&& offsetof(Topology,sliceMask)==sizeof(drm_i915_query_topology_info));
static_assert(I915_PARAM_CS_TIMESTAMP_FREQUENCY==51 && I915_PARAM_HAS_CONTEXT_ISOLATION==50
	&& I915_PARAM_MMAP_GTT_VERSION==40 && I915_CONTEXT_PARAM_PRIORITY==6
	&& I915_CONTEXT_PARAM_RECOVERABLE==8 && I915_CONTEXT_PARAM_GTT_SIZE==3);
static_assert(I915_CONTEXT_PARAM_ENGINES==10 && I915_EXEC_DEFAULT==0 && I915_EXEC_RENDER==1
	&& I915_ENGINE_CLASS_RENDER==0 && sizeof(i915_engine_class_instance)==4
	&& offsetof(i915_context_param_engines,engines)==8);
static_assert(I915_CONTEXT_PARAM_VM==9 && I915_PARAM_HAS_EXEC_SOFTPIN==37);
static_assert(GemBusy==DRM_IOCTL_I915_GEM_BUSY && GemWait==DRM_IOCTL_I915_GEM_WAIT
	&& Stats==DRM_IOCTL_I915_GET_RESET_STATS && RenderTime==DRM_IOCTL_I915_REG_READ);
static_assert(sizeof(Timeout)==sizeof(drm_i915_gem_wait) && sizeof(Pair)==sizeof(drm_i915_gem_busy)
	&& sizeof(ResetStats)==sizeof(drm_i915_reset_stats) && sizeof(Timestamp)==sizeof(drm_i915_reg_read)
	&& offsetof(ResetStats,counters)==offsetof(drm_i915_reset_stats,reset_count)
	&& offsetof(Timeout,relativeNs)==offsetof(drm_i915_gem_wait,timeout_ns)
	&& (0x2358|I915_REG_READ_8B_WA)==0x2359);
#include "RcsSceneClient.h"
namespace w=n150_gl::scene_wire;
static_assert(uint32_t(w::Query)==Query && uint32_t(w::GetI915)==GetI915
	&& uint32_t(w::Create)==Create && uint32_t(w::Read)==Read && uint32_t(w::Write)==Write
	&& uint32_t(w::ContextCreate)==ContextCreate && uint32_t(w::ContextDestroy)==ContextDestroy
	&& uint32_t(w::SetParam)==SetParam && uint32_t(w::GetParam)==GetParam
	&& uint32_t(w::Exec)==Exec && uint32_t(w::SyncCreate)==SyncCreate
	&& uint32_t(w::SyncDestroy)==SyncDestroy && uint32_t(w::Wait)==Wait && uint32_t(w::Close)==Close);
static_assert(sizeof(w::Get)==sizeof(Get) && sizeof(w::Gem)==sizeof(Gem)
	&& sizeof(w::Transfer)==sizeof(Transfer) && sizeof(w::Pair)==sizeof(Pair)
	&& sizeof(w::Param)==sizeof(Param) && sizeof(w::Object)==sizeof(Object)
	&& sizeof(w::ExecBuffer)==sizeof(ExecBuffer) && sizeof(w::SyncWait)==sizeof(SyncWait)
	&& offsetof(w::ExecBuffer,context)==offsetof(ExecBuffer,context)
	&& offsetof(w::Transfer,data)==offsetof(Transfer,data)
	&& offsetof(w::Object,va)==offsetof(Object,va));
