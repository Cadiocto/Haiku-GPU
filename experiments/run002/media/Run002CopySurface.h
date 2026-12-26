// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_COPY_SURFACE_H
#define RENKU_RUN002_COPY_SURFACE_H

#include "Run002CpuFrame.h"
#include "Run002SurfaceQueue.h"
#include <string.h>

namespace n150_media {

// Synchronous copy from a CPU AVFrame (e.g. after Run002EnsureCpuFrame)
// into an exclusive queue writer. The caller retains its AVFrame reference.
// Reject bad input before touching either destination plane.
inline bool copyCpuSurface(AVFrame* frame,const LinearStorage& dst)
{
	const auto& x=dst.layout;
	if (!frame || frame->hw_frames_ctx || !validStorage(dst)
		|| frame->format!=(x.p010 ? AV_PIX_FMT_P010LE : AV_PIX_FMT_NV12)
		|| frame->width!=int(x.width) || frame->height!=int(x.height)
		|| !Run002CpuPlanes(frame)) return false;

	const size_t component=x.p010 ? 2 : 1;
	const size_t rows[]{x.height,(x.height+1)/2};
	const size_t lengths[]{x.width*component,((x.width+1)/2)*2*component};
	const auto base=reinterpret_cast<uintptr_t>(dst.base);
	for (unsigned p=0;p<2;++p) {
		const auto at=reinterpret_cast<uintptr_t>(frame->data[p]);
		const size_t span=(rows[p]-1)*frame->linesize[p]+lengths[p];
		if (base<at+span && at<base+dst.mapped) return false;
	}
	for (unsigned p=0;p<2;++p) {
		auto* out=dst.base+(p ? x.uvOffset : x.yOffset);
		const auto pitch=p ? x.uvPitch : x.yPitch;
		for (size_t y=0;y<rows[p];++y)
			memcpy(out+y*pitch,frame->data[p]+y*frame->linesize[p],lengths[p]);
	}
	return true;
}

}
#endif
