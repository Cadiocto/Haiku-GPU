// SPDX-License-Identifier: MIT
#ifndef RENKU_N150_LINEAR_SURFACE_H
#define RENKU_N150_LINEAR_SURFACE_H
#include <stdint.h>

namespace n150_media {
// CPU-visible, uncompressed semiplanar storage. This never certifies a
// tiled/CCS layout, video engine support, or permission to import a BO.
struct LinearSurface {
	uint64_t bytes;
	uint64_t yOffset, uvOffset;
	uint32_t width,height,yPitch,uvPitch;
	bool p010;
};

inline bool validLinearSurface(const LinearSurface& x)
{
	if (!x.width || !x.height || x.width>16384 || x.height>16384
		|| !x.yPitch || !x.uvPitch || x.yOffset>=x.bytes || x.uvOffset>=x.bytes)
		return false;
	const uint64_t component=x.p010 ? 2 : 1;
	const uint64_t yRow=uint64_t(x.width)*component;
	const uint64_t uvRow=(uint64_t(x.width)+1)/2*(2*component);
	const uint64_t uvRows=(uint64_t(x.height)+1)/2;
	if (yRow>x.yPitch || uvRow>x.uvPitch || (x.yPitch%component)
		|| (x.uvPitch%(2*component)) || (x.yOffset%component)
		|| (x.uvOffset%(2*component))) return false;
	const uint64_t ySpan=uint64_t(x.height-1)*x.yPitch+yRow;
	const uint64_t uvSpan=(uvRows-1)*x.uvPitch+uvRow;
	return ySpan<=x.bytes-x.yOffset && uvSpan<=x.bytes-x.uvOffset
		&& x.yOffset<x.uvOffset && ySpan<=x.uvOffset-x.yOffset;
}
}
#endif
