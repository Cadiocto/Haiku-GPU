// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_HEVC_READBACK_H
#define RENKU_RUN002_HEVC_READBACK_H
#include "HevcStorage.h"
#include "../media/gmmlib/LinearSurface.h"
#include <stddef.h>
#include <string.h>

namespace n150_media {

// Synchronous copy only after the owner has confirmed retirement, cache
// visibility and exclusive lifetime of the two supplied ranges. The source
// uses legacy uncompressed Tile Y. NV12 and P010 offsets are in bytes.
inline bool hevcReadback(const HevcStorage& storage,const uint8_t* src,size_t size,
	const LinearSurface& output,uint8_t* dst,size_t available)
{
	HevcStorage shape{};
	if (!src || !dst || !validLinearSurface(output) || output.bytes>available
		|| !HevcStorage::plan(output.width,output.height,output.p010 ? 10:8,6,shape)
		|| storage.pitch!=shape.pitch || storage.uvRows!=shape.uvRows
		|| storage.surfaceBytes!=shape.surfaceBytes || size<shape.surfaceBytes
		|| uintptr_t(src)>UINTPTR_MAX-size || uintptr_t(dst)>UINTPTR_MAX-available
		|| (uintptr_t(src)<uintptr_t(dst)+available && uintptr_t(dst)<uintptr_t(src)+size))
		return false;
	const unsigned bytes=output.width*(output.p010 ? 2:1);
	for (unsigned p=0;p<2;++p) {
		const auto* plane=src+(p ? shape.pitch*shape.uvRows:0);
		auto* row=dst+(p ? output.uvOffset:output.yOffset);
		const auto stride=p ? output.uvPitch:output.yPitch;
		for (unsigned i=0;i<output.height/(p+1);++i) {
			const auto* tile=plane+i/32*shape.pitch*32+(i%32)*16;
			for (unsigned x=0;x<bytes;x+=16) {
				const unsigned n=bytes-x<16 ? bytes-x:16;
				memcpy(row+x,tile+(x/16)*512,n);
			}
			if (i+1<output.height/(p+1)) row+=stride;
		}
	}
	return true;
}
}
#endif
