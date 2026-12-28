// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_IRIS_NODE_H
#define RENKU_RUN002_IRIS_NODE_H
// Internal to the pinned Haiku EGL driver. Never expose the borrowed
// render fd or the per-open identifier to the application.
#include <stddef.h>
#include <stdint.h>
#include <sys/ioctl.h>
#include <unistd.h>
#include <drm.h>
#include <drm_haiku.h>
#include "IrisReceipts.h"

namespace n150_gl {
constexpr unsigned long kQueryRcs=DRM_IOR(0xf9,struct RcsReceipt);
inline bool validIrisNode(const drm_haiku_device_info& v)
{
	static_assert(sizeof(v)==44 && offsetof(drm_haiku_device_info,device_id)==16
		&& offsetof(drm_haiku_device_info,reserved)==36,"unexpected DRM device ABI");
	// The i915 port uses reserved[0] for display_lost. Require both
	// words clear, and never persist or report the file identity.
	return v.minor>=128 && v.minor<=255 && v.node_type==2
		&& !v.domain && !v.bus && v.dev==2 && !v.func && !v.revision_id
		&& v.vendor_id==0x8086 && v.device_id==0x46d4 && v.class_code==0x030000
		&& v.subvendor_id==0x1e50 && v.subdevice_id==0x8039
		&& (v.file_id[0] || v.file_id[1]) && !v.reserved[0] && !v.reserved[1];
}

inline uint32_t irisDeviceCode(int fd)
{
	drm_haiku_device_info info{};
	return fd>=0 && ioctl(fd,DRM_HAIKU_IOCTL_DEVICE_INFO,&info,sizeof(info))==0
		&& validIrisNode(info) ? UINT32_C(0x808646d4) : 0;
}
inline bool irisRcsReceipt(int fd,RcsReceipt& out)
{
	out={};
	RcsReceipt s{};
	if (irisDeviceCode(fd)!=UINT32_C(0x808646d4)
		|| ioctl(fd,kQueryRcs,&s,sizeof(s))!=0 || !s.valid()
		|| irisDeviceCode(fd)!=UINT32_C(0x808646d4)) return false;
	out=s;
	return true;
}
}
#endif
