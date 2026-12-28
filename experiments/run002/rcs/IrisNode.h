// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_IRIS_NODE_H
#define RENKU_RUN002_IRIS_NODE_H
// Internal to the pinned Haiku EGL driver and Intel device discovery.
// Never expose the borrowed render fd or per-open ID to an application.
#include <stddef.h>
#include <stdint.h>
#include <sys/ioctl.h>
#include <unistd.h>
#include <drm.h>
#include <drm_haiku.h>

// The i915 port uses reserved[0] for display_lost. Require both words
// clear. NativeRcsFile sets file_id to this descriptor's open generation.
static inline uint64_t
renku_iris_identify(int fd,struct drm_haiku_device_info* v)
{
	if (!v || fd<0 || ioctl(fd,DRM_HAIKU_IOCTL_DEVICE_INFO,v,sizeof(*v))!=0
		|| v->minor<128 || v->minor>255 || v->node_type!=2
		|| v->domain || v->bus || v->dev!=2 || v->func || v->revision_id
		|| v->vendor_id!=0x8086 || v->device_id!=0x46d4 || v->class_code!=0x030000
		|| v->subvendor_id!=0x1e50 || v->subdevice_id!=0x8039
		|| v->reserved[0] || v->reserved[1]) return 0;
	return (uint64_t)v->file_id[0] | ((uint64_t)v->file_id[1]<<32);
}

#ifdef __cplusplus
#include "IrisReceipts.h"
namespace n150_gl {
static_assert(sizeof(drm_haiku_device_info)==44 && offsetof(drm_haiku_device_info,device_id)==16
	&& offsetof(drm_haiku_device_info,reserved)==36,"unexpected DRM device ABI");
constexpr unsigned long kQueryRcs=DRM_IOR(0xf9,struct RcsReceipt);
inline uint64_t irisOpenId(int fd)
{
	drm_haiku_device_info info{};
	return renku_iris_identify(fd,&info);
}
inline uint32_t irisDeviceCode(int fd)
{
	return irisOpenId(fd) ? UINT32_C(0x808646d4) : 0;
}
inline bool irisRcsReceipt(int fd,RcsReceipt& out)
{
	out={};
	const auto generation=irisOpenId(fd);
	RcsReceipt s{};
	if (!generation || ioctl(fd,kQueryRcs,&s,sizeof(s))!=0 || !s.valid()
		|| s.openGeneration!=generation || irisOpenId(fd)!=generation) return false;
	out=s;
	return true;
}
}
#endif
#endif
